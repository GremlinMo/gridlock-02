// Scripted play for testing, only in builds with -DGRIDLOCK_DEV. The window stays hidden, nothing is saved, no sound is started, a real controller is ignored.
// Gridlock02-dev.exe --script file.txt outdir     One command per line, # starts a comment:
//   at x y z [yaw]     stand on foot there            board | foot          with or without the skateboard
//   hour h             rain r wet w fog f             set KEY / clear KEY / tap KEY    (UP DOWN LEFT RIGHT OLLIE KICK HEEL MANUAL ENTER ACT FIRE AIM Q X ...)
//   run seconds        shot name                      pad HEXBUTTONS lx ly rx ry lt rt (nopad takes it away)
//   ride kind          sit in a new vehicle           cash n | heat n | gun w ammo | look yaw pitch | page n | say (prints where he is)
//   do name [n]        whatever devDo() knows
#pragma once
#ifdef GRIDLOCK_PROBE
#include GRIDLOCK_PROBE
#endif
#ifndef GRIDLOCK_EXTRAS
static bool devDo(const std::string &, float) { return false; }
#endif
#include <csignal>
struct Dev {
  static int key(const std::string &s) {
    static const char *n[] = {"UP",   "DOWN",   "LEFT",  "RIGHT", "OLLIE", "KICK", "HEEL",  "SHOVE", "TRE",  "HARD", "IMP", "INDY", "METHOD",
                              "MANUAL", "REPLAY", "CAM",  "RESET", "MUSIC", "PAUSE", "FULL", "HELP",  "ENTER", "BOARD", "HORN", "ACT", "Q",
                              "X",    "V",      "T",     "PHONE", "1",     "2",     "3",    "4",     "5",     "6",    "OK",   "FIRE", "AIM", "IFONE", "BUILD", "FOCUS", "PERF"};
    for (int i = 0; i < (int)(sizeof n / sizeof *n); i++)
      if (s == n[i]) return i;
    fprintf(stderr, "no key %s\n", s.c_str());
    return -1;
  }
  static void save(const std::string &file, int w, int h) {
    std::vector<uint8_t> px((size_t)w * h * 4);
    glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
    gd::Bitmap b(w, h, PixelFormat32bppRGB);
    gd::BitmapData d;
    gd::Rect r(0, 0, w, h);
    b.LockBits(&r, gd::ImageLockModeWrite, PixelFormat32bppRGB, &d);
    for (int y = 0; y < h; y++) {
      const uint8_t *s = &px[(size_t)(h - 1 - y) * w * 4];
      uint8_t *o = (uint8_t *)d.Scan0 + y * d.Stride;
      for (int x = 0; x < w; x++, s += 4, o += 4) {
        o[0] = s[2];
        o[1] = s[1];
        o[2] = s[0];
        o[3] = 255;
      }
    }
    b.UnlockBits(&d);
    static const CLSID png = {0x557cf406, 0x1a04, 0x11d3, {0x9a, 0x73, 0x00, 0x00, 0xf8, 0x1e, 0xf3, 0x2e}};
    b.Save(std::wstring(file.begin(), file.end()).c_str(), &png, nullptr);
  }
  // Longest thin bright line of a picture: a run of pixels near white whose neighbours three pixels to either side are much darker.
  static float lines(const std::vector<uint8_t> &px, int w, int h, int &at, bool &upright) {
    auto lum = [&](int x, int y) {
      const uint8_t *q = &px[((size_t)y * w + x) * 4];
      return (int)std::min(q[0], std::min(q[1], q[2]));
    };
    float best = 0;
    for (int o = 0; o < 2; o++) {
      const int A = o ? w : h, B = o ? h : w;
      for (int a = 4; a < A - 4; a++) {
        int n = 0, gap = 0;
        for (int b = 0; b < B; b++) {
          const int c = o ? lum(a, b) : lum(b, a), d = o ? lum(a - 4, b) : lum(b, a - 4), e = o ? lum(a + 4, b) : lum(b, a + 4);
          if (c > 175 && c - d > 45 && c - e > 45) {
            n += 1 + gap;
            gap = 0;
          } else if (++gap > 6)
            n = gap = 0;
          if ((float)n / B > best) best = (float)n / B, at = a, upright = o;
        }
      }
    }
    return best;
  }
  static LONG WINAPI fell(EXCEPTION_POINTERS *e) {  // a crash: where, for addr2line
    const uintptr_t base = (uintptr_t)GetModuleHandleW(nullptr);
    fprintf(stderr, "crash 0x%lx at %llx, touching %llx\n", (unsigned long)e->ExceptionRecord->ExceptionCode, (unsigned long long)((uintptr_t)e->ExceptionRecord->ExceptionAddress - base + 0x140000000ull),
            (unsigned long long)(e->ExceptionRecord->NumberParameters > 1 ? e->ExceptionRecord->ExceptionInformation[1] : 0));
    CONTEXT c = *e->ContextRecord;
    for (int i = 0; i < 24 && c.Rip; i++) {
      DWORD64 im = 0;
      PRUNTIME_FUNCTION f = RtlLookupFunctionEntry(c.Rip, &im, nullptr);
      fprintf(stderr, " %llx", (unsigned long long)(c.Rip - base + 0x140000000ull));
      if (!f) break;
      void *h = nullptr;
      DWORD64 fr = 0;
      RtlVirtualUnwind(UNW_FLAG_NHANDLER, im, c.Rip, f, &c, &h, &fr, nullptr);
    }
    fprintf(stderr, "\n");
    fflush(stderr);
    return EXCEPTION_EXECUTE_HANDLER;
  }
  static void gaveUp(int) {  // abort(), by whoever: the same list of addresses
    CONTEXT c;
    RtlCaptureContext(&c);
    EXCEPTION_RECORD r{};
    r.ExceptionCode = 0xAB0247;
    r.ExceptionAddress = (void *)c.Rip;
    EXCEPTION_POINTERS e{&r, &c};
    fell(&e);
    fprintf(stderr, "in thread %lu\n", GetCurrentThreadId());
    fflush(stderr);
    _exit(77);
  }
  static void watch() {
    SetUnhandledExceptionFilter(fell);
    signal(SIGABRT, gaveUp);
    std::set_terminate([] {
      fprintf(stderr, "terminate\n");
      fflush(stderr);
      abort();
    });
  }
  static int run(const char *script, const std::string &out, int pw, int ph, float scale) {
    GLuint fb = 0, tx = 0;
    glGenTextures(1, &tx);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, tx);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, pw, ph, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glGenFramebuffers(1, &fb);
    glBindFramebuffer(GL_FRAMEBUFFER, fb);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tx, 0);
    FILE *f = fopen(script, "rb");
    if (!f) {
      fprintf(stderr, "no script %s\n", script);
      return 2;
    }
    Input &in = game.in;
    in = Input();
    gridPad.testConnected = false;
    game.padActive = true;
    front.leave();
    game.mode = Game::PLAY;
    bool held[K_COUNT] = {}, once[K_COUNT] = {}, scan = false;
    int scanned = 0, hits = 0, trace = 0;
    std::vector<int16_t> tape;  // the game as it sounds, while "rec" is on
    std::string tapeAt;
    auto frame = [&] {
      for (int k = 0; k < K_COUNT; k++) {
        if ((held[k] || once[k]) && !in.down[k]) in.hit[k] = true;
        in.down[k] = held[k] || once[k];
      }
      R.budget = 1000;
      game.frame(1 / 60.f, fb, pw, ph, scale);
      gridvoice::engine.settle();
      if (!tapeAt.empty()) {
        float l[735], r[735];
        snd.render(l, r, 735);
        for (int i = 0; i < 735; i++) tape.push_back((int16_t)(clampf(l[i], -1, 1) * 32767)), tape.push_back((int16_t)(clampf(r[i], -1, 1) * 32767));
      }
      film.take(tx);
      if (scan && ++scanned % 6 == 0) {
        static std::vector<uint8_t> px;
        px.resize((size_t)pw * ph * 4);
        glBindFramebuffer(GL_FRAMEBUFFER, fb);
        glReadPixels(0, 0, pw, ph, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
        int at = 0;
        bool up = false;
        float k = lines(px, pw, ph, at, up);
        if (k > .30f && hits < 12) {
          fprintf(stderr, "LINE %s at %d, %.0f%% of the screen, t %.2f\n", up ? "upright" : "across", up ? at : ph - 1 - at, k * 100, gTime);
          save(out + "/line_hit_" + std::to_string(hits++) + ".png", pw, ph);
        }
      }
      for (int k = 0; k < K_COUNT; k++) {
        if (once[k]) in.down[k] = false;
        once[k] = false;
      }
    };
    char line[512];
    double t0 = now();
    while (fgets(line, sizeof line, f)) {
      if (char *c = strchr(line, '#')) *c = 0;
      char w[64] = "", a[200] = "";
      float v[8] = {};
      if (sscanf(line, "%63s", w) < 1) continue;
      const std::string cmd = w;
      const char *rest = line + strspn(line, " \t") + cmd.size();
      sscanf(rest, "%199s", a);
      int n = sscanf(rest, "%f %f %f %f %f %f %f %f", v, v + 1, v + 2, v + 3, v + 4, v + 5, v + 6, v + 7);
      n = std::max(0, n);
      if (cmd == "film") {
        const auto end = [&] {
          film.close();
          if (tapeAt.empty()) return;
          if (FILE *o = fopen((out + "/" + tapeAt + ".wav").c_str(), "wb")) {
            const uint32_t n = (uint32_t)tape.size() * 2, head[] = {0x46464952, n + 36, 0x45564157, 0x20746d66, 16, 0x00020001, 44100, 176400, 0x00100004, 0x61746164, n};
            fwrite(head, 4, 11, o);
            fwrite(tape.data(), 2, tape.size(), o);
            fclose(o);
          }
          tape.clear();
          tapeAt.clear();
        };
        end();
        if (std::string(a) != "stop") {
          float mbit = 50;
          sscanf(rest, "%*s %f", &mbit);
          film.name = a;
          if (!film.open(out + "/" + a + ".mp4", pw, ph, mbit)) return 3;
          tapeAt = a;
        }
        voices_.recording = !tapeAt.empty();
      } else if (cmd == "skip") {  // lets time go by without wasting it on pictures nobody sees
        const float was = scale;
        const int all = (int)(v[0] * 60), last = std::min(all, 24);
        scale = std::min(was, 320.f / pw);
        for (int i = 0; i < all - last; i++) frame();
        scale = was;
        for (int i = 0; i < last; i++) frame();
      } else if (cmd == "hud")
        film.hideHud = v[0] < .5f;
      else if (cmd == "hints")
        gNoHints = v[0] < .5f;
      else if (cmd == "cam" || cmd == "camto") {
        const bool go = cmd == "camto";
        float q[8] = {0, 0, 0, 0, 0, 0, 0, 0}, secs = 0;
        const int k = go ? sscanf(rest, "%f %f %f %f %f %f %f %f %f", &secs, q, q + 1, q + 2, q + 3, q + 4, q + 5, q + 6, q + 7) - 1
                         : sscanf(rest, "%*s %f %f %f %f %f %f %f %f", q, q + 1, q + 2, q + 3, q + 4, q + 5, q + 6, q + 7);
        if (!go) film.how = a[0] == 'o' ? 0 : a[0];
        Film::Shot s{{q[0], q[1], q[2]}, {q[3], q[4], q[5]}, k > 6 ? q[6] : go ? film.b.fov : 1.f, k > 7 ? q[7] : go ? film.b.roll : 0.f};
        film.a = go ? film.at : s;
        film.b = s;
        if (!go) film.at = s, film.fresh = true;
        film.t = 0, film.T = secs;
      } else if (cmd == "soft")
        film.soft = v[0];
      else if (cmd == "dof")
        film.dofK = v[0], film.dofD = n > 1 ? v[1] : 0;
      else if (cmd == "cap") {
        const char *w0 = rest + strspn(rest, " \t");
        std::string s = w0 + strcspn(w0, " \t"), q;
        film.cap.clear();
        for (char c : s + "|") {
          if (c == '\n' || c == '\r') continue;
          if (c != '|') {
            q += c;
            continue;
          }
          while (!q.empty() && q.back() == ' ') q.pop_back();
          while (!q.empty() && q[0] == ' ') q.erase(0, 1);
          if (!q.empty()) film.cap.push_back(q);
          q.clear();
        }
        film.capT = 0, film.capL = v[0];
      } else if (cmd == "logo")
        film.logoT = 0, film.logoL = v[0];
      else if (cmd == "fade")
        film.fadeT = 0, film.fadeL = std::max(.001f, v[0]), film.fade0 = v[1], film.fade1 = v[2];
      else if (cmd == "flash")
        film.flash = v[0];
      else if (cmd == "motormix") {  // one engine player handed from vehicle to vehicle, as happens when cars come and go
        motorRack.load();
        TapeDeck k;
        Rng q(3);
        float o[512], worst = 0;
        long past = 0;
        for (int i = 0; i < 60000; i++) {
          const int kind = q.i(VK_BMX);
          const MotorTape *m = motorRack.of(kind);
          if (!m) continue;
          for (int j = 0; j < (int)m->loop.size() && j < 16; j++) past += k.at[j] >= m->loop[j].x.size();
          if (q.i(9) == 0) k.turnOver();
          if (q.i(9) == 0) k.cutOff();
          memset(o, 0, sizeof o);
          k.run(*m, CAST[kind], o, 512, q.r(.8f, 8), q.f(), q.f(), .5f, .5f, q.r(.8f, 1.2f));
          for (float x : o) worst = std::max(worst, fabsf(x));
        }
        fprintf(stderr, "motormix: loudest %.2f, handed over past the end of the next recording %ld times\n", worst, past);
      } else if (cmd == "pitch")
        mcam.pitch = v[0];
      else if (cmd == "capx")
        film.capX = v[0];
      else if (cmd == "rate")
        gEnv.rate = v[0];
      else if (cmd == "music")
        snd.music = v[0] > .5f;
      else if (cmd == "soundtrack") {  // station song first-bar seconds name
        char nm[64] = "tune";
        sscanf(rest, "%*s %*s %*s %*s %63s", nm);
        auto band = std::make_unique<Band>();
        band->wipe();
        const auto fm = Band::form((int)v[0], (int)v[1]);
        fprintf(stderr, "station %d song %d: %.0f beats a minute, %d bars, %.2f s a bar\n", (int)v[0], (int)v[1], fm.bpm, fm.bars, Band::barLen((int)v[0], (int)v[1]));
        std::vector<float> all, bar;
        int s1 = (int)v[1], b1 = (int)v[2];
        while (all.size() < v[3] * 88200) {
          band->bar((int)v[0], s1, b1, bar);
          all.insert(all.end(), bar.begin(), bar.end());
          if (++b1 >= fm.bars) b1 = 0, s1 = (s1 + 1) % 12;
        }
        all.resize((size_t)(v[3] * 44100) * 2);
        for (float x : all) tape.push_back((int16_t)(clampf(x, -1, 1) * 32767));
        if (FILE *o = fopen((out + "/" + nm + ".wav").c_str(), "wb")) {
          const uint32_t n2 = (uint32_t)tape.size() * 2, head[] = {0x46464952, n2 + 36, 0x45564157, 0x20746d66, 16, 0x00020001, 44100, 176400, 0x00100004, 0x61746164, n2};
          fwrite(head, 4, 11, o);
          fwrite(tape.data(), 2, tape.size(), o);
          fclose(o);
        }
        tape.clear();
      } else if (cmd == "at") {
        if (hero.veh >= 0) {
          cars.v[hero.veh].driver = DR_NONE;
          cars.v[hero.veh].in = VehCtl();
        }
        W.stream({v[0], v[1], v[2]}, {0, 0, 0}, true);
        player.toFoot({v[0], v[1], v[2]}, n > 3 ? v[3] : 0);
        player.board = true;
        hero.p.y = W.ground(v[0], v[2], v[1] + .5f).y;
        mcam.yaw = cam.yaw = hero.yaw;
        mcam.pitch = .12f;
      } else if (cmd == "ride") {
        vec3 p = hero.p;
        int i = cars.spawn((int)v[0], p, hero.yaw);
        if (i >= 0) player.enter(i);
        fprintf(stderr, "ride %d -> %d\n", (int)v[0], i);
      } else if (cmd == "hour")
        gEnv.hour = v[0];
      else if (cmd == "rain")
        gEnv.rain = v[0];
      else if (cmd == "wet")
        gEnv.wet = v[0];
      else if (cmd == "fog")
        gEnv.fog = v[0];
      else if (cmd == "set" || cmd == "clear" || cmd == "tap") {
        int k = key(a);
        if (k >= 0) {
          if (cmd == "tap") {
            once[k] = true;
            frame();
          } else
            held[k] = cmd == "set";
        }
      } else if (cmd == "run") {
        for (int i = (int)(v[0] * 60 + .5f); i > 0; i--) {
          frame();
          if (trace > 0 && i % trace == 0) {
            const int k = hero.veh;
            fprintf(stderr, "  t %.2f mode %d v %.1f y %.2f hp %.2f cash %ld", gTime, (int)hero.mode, len(hero.v), hero.p.y, hero.hp, hero.cash);
            if (k >= 0) fprintf(stderr, " man %d nose %.2f bal %.2f side %.2f lean %.2f", gBikes[k].man, gBikes[k].th, gBikes[k].mBal, gBikes[k].ln, gBikes[k].leanIn);
            fprintf(stderr, "\n");
          }
        }
      } else if (cmd == "motors") {  // every engine by itself: start, idle, up to the red line, off the gas, a pull through the middle, idle, stop
        motorRack.load();
        for (int k = 0; k < VK_BMX; k++) {
          auto rd = std::make_unique<Ride>();
          std::vector<int16_t> w;
          float peak = 0;
          double part[6] = {};
          int pn[6] = {};
          const MotorSpec &m = MOTOR[k];
          float rpm = m.idle, acc = 0;
          for (int i = 0; i < 44100 / 441 * 17; i++) {
            const float t = i * .01f;
            RideIn q;
            q.key = 5;
            q.kind = k;
            q.own = true;
            q.engine = t > .5f && t < 15.5f;
            q.starts = t > .5f;
            q.since = t - .5f;
            q.load = t < 5 ? 0 : t < 8 ? 1 : t < 10 ? 0 : t < 13 ? .55f : 0;
            const float want = t < 5 ? m.idle : t < 8 ? lerp(m.idle, m.red, (t - 5) / 3) : t < 10 ? lerp(m.red, m.idle, (t - 8) / 2) : t < 13 ? m.idle + (m.red - m.idle) * .4f * smooth(10, 11.5f, t) : m.idle;
            rpm += (want - rpm) * .15f;
            q.rpm = rpm;
            q.gain = 1;
            float x[441] = {};
            rd->in = q;
            if (i == 0) rd->in.engine = false;
            rd->run_(x, 441, [&](const Ride::Cue &) {});
            const int z = t < .5f ? 0 : t < 2 ? 1 : t < 5 ? 2 : t < 8 ? 3 : t < 13 ? 4 : 5;
            for (float s : x) {
              s *= rd->gain;
              peak = std::max(peak, fabsf(s));
              part[z] += s * s;
              pn[z]++;
              w.push_back((int16_t)(clampf(s, -1, 1) * 32767));
            }
          }
          (void)acc;
          fprintf(stderr, "motor %2d peak %.2f rms: start %.3f idle %.3f up %.3f cruise %.3f end %.3f\n", k, peak, sqrt(part[1] / pn[1]), sqrt(part[2] / pn[2]), sqrt(part[3] / pn[3]), sqrt(part[4] / pn[4]), sqrt(part[5] / pn[5]));
          if (FILE *o = fopen((out + "/motor_" + std::to_string(k) + ".wav").c_str(), "wb")) {
            const uint32_t n = (uint32_t)w.size() * 2, head[] = {0x46464952, n + 36, 0x45564157, 0x20746d66, 16, 0x00010001, 44100, 88200, 0x00100002, 0x61746164, n};
            fwrite(head, 4, 11, o);
            fwrite(w.data(), 2, w.size(), o);
            fclose(o);
          }
        }
      } else if (cmd == "live") {  // the real audio thread, muted, at the real pace, for n seconds
        snd.start();
        if (snd.unit) waveOutSetVolume(snd.unit, 0);
        long worst = 0;
        for (int i = (int)(v[0] * 60); i > 0; i--) {
          const double a0 = now();
          frame();
          const double used = now() - a0;
          worst = std::max(worst, (long)(used * 1000));
          if (used < 1 / 60.) Sleep((DWORD)((1 / 60. - used) * 1000));
        }
        int held = 0;
        for (auto &q : snd.talker) held += q.st != 0;
        fprintf(stderr, "live: device %s, said %ld, late %ld, lines on %d, places taken %d, slowest frame %ld ms\n", snd.unit ? "ok" : "none", voices_.said, voices_.late, voices_.busy(), held, worst);
        if (snd.unit) waveOutSetVolume(snd.unit, 0xffffffff);
        snd.stop();
      } else if (cmd == "rec" || cmd == "stop") {
        if (!tapeAt.empty()) {
          if (FILE *o = fopen((out + "/" + tapeAt + ".wav").c_str(), "wb")) {
            const uint32_t n = (uint32_t)tape.size() * 2, head[] = {0x46464952, n + 36, 0x45564157, 0x20746d66, 16, 0x00020001, 44100, 176400, 0x00100004, 0x61746164, n};
            fwrite(head, 4, 11, o);
            fwrite(tape.data(), 2, tape.size(), o);
            fclose(o);
            fprintf(stderr, "recorded %s, %.1f s\n", tapeAt.c_str(), tape.size() / 88200.f);
          }
          tape.clear();
        }
        tapeAt = cmd == "rec" ? a : "";
        voices_.recording = cmd == "rec";
      } else if (cmd == "shot") {
        frame();
        glBindFramebuffer(GL_FRAMEBUFFER, fb);
        save(out + "/" + a + ".png", pw, ph);
        fprintf(stderr, "shot %s\n", a);
      } else if (cmd == "pad") {
        unsigned b = 0;
        sscanf(rest, "%x", &b);
        float q[7] = {};
        sscanf(rest, "%*s %f %f %f %f %f %f", q, q + 1, q + 2, q + 3, q + 4, q + 5);
        gridPad.testConnected = true;
        gridPad.testButtons = b;
        gridPad.testLeft = {q[0], q[1]};
        gridPad.testRight = {q[2], q[3]};
        gridPad.testLT = q[4];
        gridPad.testRT = q[5];
      } else if (cmd == "nopad")
        gridPad.testConnected = false;
      else if (cmd == "cash")
        hero.cash = (long)v[0];
      else if (cmd == "heat")
        hero.heat = v[0], police.last = hero.p, police.unseen = 0;
      else if (cmd == "gun") {
        int g = std::max(0, std::min(WP_N - 1, (int)v[0]));
        hero.has[g] = true;
        hero.ammo[g] = (int)v[1];
        hero.weapon = g;
      } else if (cmd == "look")
        mcam.yaw = cam.yaw = v[0], mcam.pitch = v[1];
      else if (cmd == "page") {
        game.mode = Game::PAUSE;
        front.openPause();
        if ((int)v[0] == Front::CHART)
          front.openMap(true);
        else
          front.go((Front::Page)(int)v[0]);
        if (n > 1) front.tab = (int)v[1];
      } else if (cmd == "sky") {  // sky n: the weather of the options page, there at once
        front.sky = (int)v[0];
        for (int i = 0; i < 600; i++) gWeather.step(front.sky, .1f);
      } else if (cmd == "scan")
        scan = v[0] > 0;
      else if (cmd == "trace")
        trace = (int)v[0];
      else if (cmd == "scale")
        scale = v[0];
      else if (cmd == "play")
        game.mode = Game::PLAY;
      else if (cmd == "board") {
        sk8.respawn(hero.p, hero.yaw);
        hero.mode = PM_BOARD;
      } else if (cmd == "bench") {  // bench n: n pictures with a clock on every pass, then n more as fast as they come
        const int m = std::max(1, (int)v[0]);
        passClock.rows.clear();
        passClock.on = true;
        for (int i = 0; i < m; i++) passClock.begin(), frame(), passClock.end();
        passClock.on = false;
        double c = 0, g = 0;
        for (auto &q : passClock.rows) c += q.cpu, g += q.gpu;
        for (auto &q : passClock.rows)
          if (q.cpu > c * .004 || q.gpu > g * .004) fprintf(stderr, "  %-18s cpu %6.3f  gpu %6.3f ms\n", q.name.c_str(), q.cpu * 1000 / m, q.gpu * 1000 / m);
        glFinish();
        std::vector<double> each;
        const double t1 = now();
        for (int i = 0; i < m; i++) {
          const double a_ = now();
          frame();
          glFlush();
          each.push_back(now() - a_);
        }
        glFinish();
        const double all = now() - t1;
        std::sort(each.begin(), each.end());
        fprintf(stderr, "bench %dx%d of %dx%d: cpu %.2f gpu %.2f ms, %.0f pictures a second, slowest of a hundred %.2f ms, %d vehicles %d people\n", R.W, R.H, pw, ph, c * 1000 / m, g * 1000 / m, m / all,
                each[(size_t)(m * .99)] * 1000, (int)std::count_if(std::begin(cars.v), std::end(cars.v), [](const auto &q) { return q.on; }), (int)std::count_if(std::begin(life.npc), std::end(life.npc), [](const auto &q) { return q.on; }));
      } else if (cmd == "gfx") {  // gfx i v: setting i of struct Gfx; -1: a quality level; -2: how much brighter than white the picture may be
        if (v[0] < -1)
          R.headroom = std::max(1.f, v[1]);
        else if (v[0] < 0)
          gfx.preset((int)v[1]);
        else
          gfx.v[std::min((int)Gfx::N - 1, (int)v[0])] = (int)v[1];
      } else if (cmd == "row") {  // row n: the graphics page with row n chosen
        if (front.page != Front::GRAPHICS) front.go(Front::GRAPHICS);
        front.opt = (int)v[0];
        front.topRow = std::max(0, front.opt - 4);
        front.hdrAsk = n > 1 ? v[1] : 0;
      } else if (cmd == "hdr") {  // hdr k: the picture through the way out for HDR, k times white at most, and what arrives there
        static HdrScreen T;
        const HWND win = WindowFromDC(wglGetCurrentDC());
        T.looked = -9;
        T.look(win);
        fprintf(stderr, "screen: HDR possible %d on %d peak %.0f white %.0f\n", T.screen.can, T.screen.on, T.screen.peak, T.screen.white);
        const GLuint was = fb;
        float times = 5;
        sscanf(rest, "%*s %f", &times);
        R.headroom = times;
        const bool good = T.open(win, pw, ph);
        if (good) {
          for (int i = 0; i < 4; i++) {
            fb = T.canvas.fb;
            frame();
            if (!T.show(200, i & 1)) break;
          }
          D3D11_TEXTURE2D_DESC d{};
          T.tex->GetDesc(&d);
          d.Usage = D3D11_USAGE_STAGING, d.BindFlags = 0, d.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
          ID3D11Texture2D *s = nullptr;
          D3D11_MAPPED_SUBRESOURCE q{};
          if (T.dev && T.dev->CreateTexture2D(&d, nullptr, &s) == S_OK) {
            T.cx->CopyResource(s, T.tex);
            T.cx->Map(s, 0, D3D11_MAP_READ, 0, &q);
            std::vector<uint8_t> px((size_t)pw * ph * 3), hot = px;
            double sum = 0, over = 0, most = 0;
            for (int y = 0; y < ph; y++)
              for (int x = 0; x < pw; x++)
                for (int c = 0; c < 3; c++) {
                  const uint16_t b = ((const uint16_t *)((const char *)q.pData + (size_t)y * q.RowPitch))[x * 4 + c];
                  const double l = (b >> 15 ? -1 : 1) * ((b >> 10 & 31) ? ldexp(1024 + (b & 1023), (b >> 10 & 31) - 25) : ldexp(b & 1023, -24)) * 80;  // nits
                  sum += l, over += l > 201, most = std::max(most, l);
                  px[((size_t)y * pw + x) * 3 + c] = (uint8_t)(255 * pow(std::max(0., std::min(1., l / 200)), 1 / 2.2) + .5);
                  hot[((size_t)y * pw + x) * 3 + c] = (uint8_t)std::max(0., std::min(255., (l - 200) / (times * 200 - 200) * 255));
                }
            T.cx->Unmap(s, 0);
            s->Release();
            fprintf(stderr, "HDR picture: mean %.1f nits, brightest %.0f, %.2f %% above white\n", sum / (pw * ph * 3.), most, over * 100 / (pw * ph * 3.));
            for (auto *p : {&px, &hot}) {
              FILE *o = fopen((out + "/" + a + (p == &px ? "_hdr.ppm" : "_over.ppm")).c_str(), "wb");
              fprintf(o, "P6 %d %d 255\n", pw, ph);
              fwrite(p->data(), 1, p->size(), o);
              fclose(o);
            }
          }
          T.close();
        } else
          fprintf(stderr, "HDR failed: %s\n", T.why);
        fb = was;
        R.headroom = 1;
#ifdef GRIDLOCK_PROBE
#define PROBE_COMMANDS
#include GRIDLOCK_PROBE
#undef PROBE_COMMANDS
#endif
      } else if (cmd == "say")
        fprintf(stderr, "t %.1f mode %d p %.2f %.2f %.2f yaw %.2f v %.2f hp %.2f cash %ld heat %.2f weapon %d veh %d hour %.2f frame ms %.2f gpu %.2f\n", gTime,
                (int)hero.mode, hero.p.x, hero.p.y, hero.p.z, hero.yaw, len(hero.v), hero.hp, hero.cash, hero.heat, hero.weapon, hero.veh, gEnv.hour,
                (now() - t0) * 1000, R.gpuMs);
      else if (cmd == "do") {
        float q = 0;
        sscanf(rest, "%*s %f", &q);
        if (!devDo(a, q)) fprintf(stderr, "cannot do %s\n", a);
      } else
        fprintf(stderr, "unknown command %s\n", cmd.c_str());
      if (GLenum e = glGetError()) fprintf(stderr, "GL error 0x%x after %s", e, line);
    }
    fclose(f);
    return 0;
  }
};
