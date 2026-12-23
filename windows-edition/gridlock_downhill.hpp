// The downhill runs: through the red arch on wheels, down the road, through the other one. The clock runs, and the city pays for speed.
#pragma once
struct Downhill {
  int at = -1;
  float t = 0, s = 0, slow = 0, best[2] = {0, 0}, top = 0;
  bool wheels() const { return hero.mode == PM_BOARD || hero.riding(); }
  void step(float dt) {
    if (at < 0) {
      if (!wheels() || len(hero.v) < .8f) return;
      for (int i = 0; i < 2; i++) {
        vec3 d;
        const RunHill &h = runHill(i);
        const vec3 p = h.at(10, &d);
        const float a = dot(hero.p - p, d);
        if (len(flat(hero.p - p)) > 5 || fabsf(hero.p.y - p.y) > 2.5f || a < 0 || a > 1.5f || dot(hero.v, d) < .5f) continue;
        at = i;
        t = slow = top = 0;
        gDash.say(h.name, "Down you go", 0xff6a3a, 2);
        snd.play(SX_STAR, .7f);
      }
      return;
    }
    const RunHill &h = runHill(at);
    t += dt;
    top = std::max(top, len(hero.v));
    const float off = h.near_({hero.p.x, hero.p.z}, &s);
    slow = len(hero.v) < 1 ? slow + dt : 0;
    if (s > h.L - 7 && off < 7) {
      const bool rec = best[at] <= 0 || t < best[at];
      const long pay_ = (long)(rec ? 60 + top * 6 + std::max(0.f, h.L / 6 - t) * 5 : 15);
      if (rec) best[at] = t;
      places.pay(pay_);
      gDash.say(fmt("%.2f SECONDS", t), fmt("%s%d mph at the fastest. $%ld", rec ? "New best! " : "", (int)(top * 2.237f), pay_), 0x62d884, 3.4f);
      snd.play(SX_CASH, .8f);
      at = -1;
    } else if (off > 22 || slow > 5 || !wheels() || t > 150) {
      gDash.hint("Run over. Back to the top for another go", 3);
      at = -1;
    }
  }
  void paint(GLuint fb, int pw, int ph) {
    if (at < 0) return;
    ink.begin(fb, pw, ph);
    const float x = ink.W * .5f;
    ink.box(x - 120, 118, 240, 62, 10, Ink::C(0x101016, .8f), {0, 0, 0, -1}, 2, Ink::C(0xff6a3a, .7f));
    ink.text(FN_CAPS, 30, x, 140, Ink::C(0xf4f0e6), fmt("%.1f", t), 0);
    ink.text(FN_CAPS, 13, x, 164, Ink::C(0xf4f0e6, .75f), fmt("%d FT TO GO   %d MPH", (int)(std::max(0.f, runHill(at).L - 7 - s) * 3.28f), (int)(len(hero.v) * 2.237f)), 0);
    ink.flush();
  }
};
static Downhill downhill;
