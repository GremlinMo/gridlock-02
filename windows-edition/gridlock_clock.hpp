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
    static const bool strict = getenv("GRIDLOCK_GLERR") != nullptr;  // tells after which part OpenGL complains
    if (strict)
      if (GLenum e = glGetError()) fprintf(stderr, "GL error 0x%x in \"%s\"\n", e, n);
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
#include <psapi.h>
// GRIDLOCK_MEM=1: where the memory goes, whenever it has grown by 6 MB since the last mark.
static void memNote(const char *n) {
  static const bool on = getenv("GRIDLOCK_MEM") != nullptr;
  if (!on) return;
  static long long was = 0;
  PROCESS_MEMORY_COUNTERS_EX m{};
  K32GetProcessMemoryInfo(GetCurrentProcess(), (PROCESS_MEMORY_COUNTERS *)&m, sizeof m);
  const long long k = (long long)m.PrivateUsage >> 20;
  if (k - was >= 6 || was - k >= 6) fprintf(stderr, "mem %5lld MB %+5lld  in use %5lld  %s\n", k, k - was, (long long)m.WorkingSetSize >> 20, n), was = k;
}
#define PASS(n) (memNote(n), passClock.mark(n))
#else
#define PASS(n) ((void)0)
#endif
