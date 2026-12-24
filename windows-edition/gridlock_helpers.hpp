#pragma once
#include <algorithm>
#include <atomic>
#include <functional>
#include <thread>
#include <vector>
// Threads that stay for the whole game and take over parts of a picture that do not depend on each other. Whoever hands work out does its share too and comes
// back when all of it is done, so nothing here outlives the call. With one or two processor cores there are no helpers and everything runs where it is called.
struct Helpers {
  struct Batch {
    const std::function<void(int)> *f = nullptr;
    int n = 0, busy = 0;  // busy: helpers inside it, under the lock
    std::atomic<int> at{0};
  };
  static constexpr int MAX = 6;
  SRWLOCK mu = SRWLOCK_INIT;
  CONDITION_VARIABLE more = CONDITION_VARIABLE_INIT, less = CONDITION_VARIABLE_INIT;
  std::vector<Batch *> open;
  std::vector<std::thread> th;
  bool quit = false;

  void begin() {
    if (!th.empty()) return;
    const int n = std::min(MAX, (int)std::thread::hardware_concurrency() - 2);
    for (int i = 0; i < n; i++) th.emplace_back([this] { loop(); });
  }
  ~Helpers() {
    AcquireSRWLockExclusive(&mu);
    quit = true;
    ReleaseSRWLockExclusive(&mu);
    WakeAllConditionVariable(&more);
    for (auto &t : th) t.join();
  }
  static void work(Batch &b) {
    for (int i; (i = b.at.fetch_add(1)) < b.n;) (*b.f)(i);
  }
  void loop() {
    AcquireSRWLockExclusive(&mu);
    while (!quit) {
      Batch *b = nullptr;
      for (Batch *q : open)
        if (q->at.load() < q->n) {
          b = q;
          break;
        }
      if (!b) {
        SleepConditionVariableSRW(&more, &mu, INFINITE, 0);
        continue;
      }
      b->busy++;
      ReleaseSRWLockExclusive(&mu);
      work(*b);
      AcquireSRWLockExclusive(&mu);
      if (!--b->busy) WakeAllConditionVariable(&less);
    }
    ReleaseSRWLockExclusive(&mu);
  }
  void put(Batch &b) {
    AcquireSRWLockExclusive(&mu);
    open.push_back(&b);
    ReleaseSRWLockExclusive(&mu);
    if (b.n > 1)
      WakeAllConditionVariable(&more);
    else
      WakeConditionVariable(&more);
  }
  void take(Batch &b) {  // what nobody has begun is done here; then waits for the rest
    work(b);
    AcquireSRWLockExclusive(&mu);
    open.erase(std::remove(open.begin(), open.end(), &b), open.end());
    while (b.busy) SleepConditionVariableSRW(&less, &mu, INFINITE, 0);
    ReleaseSRWLockExclusive(&mu);
  }
  // f(0) .. f(n - 1), in no particular order.
  void each(int n, const std::function<void(int)> &f) {
    if (n < 2 || th.empty()) {
      for (int i = 0; i < n; i++) f(i);
      return;
    }
    Batch b;
    b.f = &f;
    b.n = n;
    put(b);
    take(b);
  }
};
static Helpers helpers;
// Work that goes on beside the caller until done() asks for its result.
struct Aside {
  Helpers::Batch b;
  std::function<void(int)> f;
  bool on = false;
  void start(int n, std::function<void(int)> g) {
    done();
    f = std::move(g);
    b.f = &f;
    b.n = n;
    b.at = 0;
    on = true;
    if (!helpers.th.empty()) helpers.put(b);
  }
  void done() {
    if (!on) return;
    helpers.take(b);
    on = false;
  }
  ~Aside() { done(); }
};
