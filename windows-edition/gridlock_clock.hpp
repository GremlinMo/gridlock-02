#pragma once
// Where the time of a picture goes, for test builds only: PASS("name") books everything since the last PASS, on the processor and on the graphics card, under
// that name. In the game itself it is nothing at all.
#ifdef GRIDLOCK_DEV
#include <chrono>
#include <string>
#include <utility>
#include <vector>
struct PassClock {
  struct Row {
    std::string name;
    double cpu = 0, gpu = 0;
  };
  bool on = false;
  std::vector<Row> rows;
  std::vector<std::pair<int, GLuint>> open;
  std::vector<GLuint> spare;
  double last = 0;
  PFNGLQUERYCOUNTERPROC counter = nullptr;
  static double sec() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
  void stamp(int row) {
    if (spare.empty()) {
      spare.resize(64);
      glGenQueries(64, spare.data());
    }
    counter(spare.back(), GL_TIMESTAMP);
    open.push_back({row, spare.back()});
    spare.pop_back();
  }
  void begin() {
    if (!on) return;
    if (!counter) counter = (PFNGLQUERYCOUNTERPROC)wglGetProcAddress("glQueryCounter");
    stamp(-1);
    last = sec();
  }
  void mark(const char *n) {
    if (!on || open.empty()) return;
    const double t = sec();
    size_t i = 0;
    while (i < rows.size() && rows[i].name != n) i++;
    if (i == rows.size()) rows.push_back({n});
    rows[i].cpu += t - last;
    stamp((int)i);
    last = sec();
  }
  void end() {
    if (!on) return;
    GLuint64 was = 0;
    for (auto &q : open) {
      GLuint64 t = 0;
      glGetQueryObjectui64v(q.second, GL_QUERY_RESULT, &t);
      if (q.first >= 0) rows[q.first].gpu += (t - was) * 1e-9;
      was = t;
      spare.push_back(q.second);
    }
    open.clear();
  }
};
static PassClock passClock;
#define PASS(n) passClock.mark(n)
#else
#define PASS(n) ((void)0)
#endif
