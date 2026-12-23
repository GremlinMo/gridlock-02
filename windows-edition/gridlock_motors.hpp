// Recorded engines. Included by gridlock.cpp in front of the engine synthesizer.
//   Every family has loops of a steady note at several speeds, one start (starter motor, the engine catching, settling down) and one stop, cut from real recordings
//   by tools/make_engines.py. Between two loops both play, tuned to the same speed. Without data/sounds.gpk the synthesizer does it all.
#pragma once
enum MotorFamily { MF_SIX, MF_FOUR, MF_SPORT, MF_MUSCLE, MF_V8, MF_FOUR4, MF_DIESEL, MF_BIKE, MF_TWIN, MF_MOPED, MF_N };
struct MotorTape {
  struct Loop {
    Wave x;
    float rel = 1;
  };
  std::vector<Loop> loop;
  Wave start, stop;
  float catches = 0;  // seconds into the start when the engine runs by itself
};
// Which recording a vehicle uses, how it is tuned and how much of the synthesizer stays underneath: it follows the foot on the gas better than any recording.
struct MotorCast {
  int family;
  float tune, tape, synth;
};
static const MotorCast CAST[VK_N] = {{MF_SIX, .97f, .92f, .34f},   {MF_FOUR, .94f, .85f, .34f},  {MF_FOUR, 1.10f, .92f, .34f}, {MF_SPORT, 1, 1.05f, .36f},     {MF_MUSCLE, .94f, 1.15f, .42f},
                                     {MF_V8, .92f, .92f, .36f},    {MF_V8, .86f, .66f, .28f},    {MF_V8, 1, 1.00f, .40f},      {MF_FOUR4, 1.12f, 1.00f, .40f}, {MF_DIESEL, 1, 1.15f, .45f},
                                     {MF_DIESEL, .88f, 1.05f, .45f}, {MF_BIKE, 1, 1.05f, .40f}, {MF_TWIN, .92f, 1.20f, .40f}, {MF_MOPED, 1, .85f, .40f},     {-1, 1, 0, 1}};
struct MotorRack {
  MotorTape fam[MF_N];
  std::atomic<bool> up{false};
  void load() {
    if (up.load()) return;
    gridpack::Pack p;
    if (!p.open(gridpack::where("sounds.gpk"))) return;
    static const char *N[MF_N] = {"six", "four", "sport", "muscle", "v8", "four4", "diesel", "bike", "twin", "moped"};
    for (int k = 0; k < MF_N; k++) {
      MotorTape &m = fam[k];
      m = MotorTape();
      for (int i = 0; i < 16; i++) {
        const gridpack::Head *h = p.find(std::string(N[k]) + "_" + std::to_string(i));
        if (!h) break;
        MotorTape::Loop l;
        l.rel = std::max(.1f, h->a);
        if (p.read(*h, l.x) && l.x.size() > 400) m.loop.push_back(std::move(l));
      }
      if (const auto *h = p.find(std::string("start_") + N[k])) p.read(*h, m.start), m.catches = clampf(h->a, 0, 2);
      if (const auto *h = p.find(std::string("stop_") + N[k])) p.read(*h, m.stop);
    }
    up.store(true, std::memory_order_release);
  }
  const MotorTape *of(int kind) const {
    if (kind < 0 || kind >= VK_N || !up.load(std::memory_order_acquire)) return nullptr;
    const int f = CAST[kind].family;
    return f < 0 || fam[f].loop.empty() ? nullptr : &fam[f];
  }
  float catches(int kind) const {  // how long the starter turns, 0 without a recording
    const MotorTape *m = of(kind);
    return m && !m->start.empty() ? m->catches / CAST[kind].tune : 0;
  }
};
static MotorRack motorRack;
// One engine off the tape.
struct TapeDeck {
  double at[16] = {}, sAt = -1, eAt = -1;
  float lp[2] = {}, startG = 1, w0[16] = {}, body = 0;
  void turnOver() { sAt = 0, startG = 1, eAt = -1; }
  void cutOff() { eAt = 0, sAt = -1; }
  static float take(const Wave &x, double &p, double step, bool round) {
    const int n = (int)x.size();
    if (n < 2) return 0;
    if (!(p >= 0 && p < n)) {  // the place comes from another recording: this engine was a different one a moment ago
      if (!round) return 0;
      p = 0;
    }
    const int i = (int)p;
    if (i >= n - 1 && !round) return 0;
    const float f = (float)(p - i), a = x[i], b = x[i + 1 < n ? i + 1 : 0];
    p += step;
    if (round)
      while (p >= n) p -= n;
    return a + (b - a) * f;
  }
  // Adds n samples to o. rel: speed of the engine, 1 = idling. Returns how far the engine runs by itself, 0..1: nothing while the starter turns.
  float run(const MotorTape &m, const MotorCast &c, float *o, int n, float rel, float load, float rev, float g0, float g1, float dop) {
    const float SR = 44100, inv = 1.f / n;
    float alone = 1;
    if (sAt >= 0) {
      const float t = (float)(sAt / SR), end = m.start.size() / SR;
      alone = std::max(smooth(m.catches + .25f, end, t), t > m.catches ? smooth(.03f, .16f, rev) : 0.f);
      startG += ((t > m.catches ? 1 - smooth(.03f, .16f, rev) : 1.f) - startG) * (1 - expf(-9 * n / SR));
      const double step = c.tune * dop;
      const float g = c.tape * .46f * startG;
      for (int i = 0; i < n; i++) o[i] += take(m.start, sAt, step, false) * g;
      if (t >= end - .02f) sAt = -1;
    }
    if (eAt >= 0) {
      const double step = c.tune * dop;
      for (int i = 0; i < n; i++) o[i] += take(m.stop, eAt, step, false) * c.tape * .24f;
      if (eAt >= m.stop.size() - 2.0) eAt = -1;
    }
    if (std::max(g0, g1) < .002f || alone <= 0) {
      for (float &w : w0) w = 0;
      return alone;
    }
    const int L = std::min(16, (int)m.loop.size());
    float w[16], s = 0;
    for (int i = 0; i < L; i++) {  // the loops nearest to this speed, equal in power
      const float d = log2f(std::max(.05f, rel) / m.loop[i].rel);
      w[i] = std::max(0.f, 1 - fabsf(d) / .50f);
      if ((i == 0 && d < 0) || (i == L - 1 && d > 0)) w[i] = 1;
      w[i] *= w[i];
      s += w[i] * w[i];
    }
    if (s <= 0) return alone;
    s = 1 / sqrtf(s);
    // Off the gas the sound is dull and far down, on the gas it opens up.
    const float cut = lerp(900, 5200, powf(load, .7f)) * (.75f + 1.1f * rev) + 700 * (1 - rev), a = 1 - expf(-TAU * std::min(15000.f, cut) / SR), lv = c.tape * (.26f + .50f * load + .22f * rev);
    body += (lv * alone - body) * .5f;
    float buf[1024];
    for (int from = 0; from < n; from += 1024) {
      const int k = std::min(1024, n - from);
      memset(buf, 0, sizeof(float) * k);
      for (int i = 0; i < L; i++) {
        const float t1 = w[i] * s;
        if (t1 < 1e-4f && w0[i] < 1e-4f) {
          w0[i] = 0;
          continue;
        }
        const double step = std::min(3.0, (double)(rel / m.loop[i].rel * c.tune * dop));
        const float t0 = w0[i];
        for (int j = 0; j < k; j++) buf[j] += take(m.loop[i].x, at[i], step, true) * (t0 + (t1 - t0) * (from + j) * inv);
      }
      for (int j = 0; j < k; j++) {
        lp[0] += (buf[j] - lp[0]) * a;
        lp[1] += (lp[0] - lp[1]) * a;
        o[from + j] += (lp[1] * .82f + buf[j] * .10f * (.2f + load)) * body * (g0 + (g1 - g0) * (from + j) * inv);
      }
    }
    for (int i = 0; i < L; i++) w0[i] = w[i] * s < 1e-4f ? 0 : w[i] * s;
    return alone;
  }
};
