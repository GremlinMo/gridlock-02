      // The instruments of the guitar store and its neighbours' alarm; included in the switch of Foley::make. One note each, the game bends it to pitch.
      case SX_EGTR:
      case SX_AGTR:
      case SX_BGTR: {
        const bool e = kind == SX_EGTR, bass = kind == SX_BGTR;
        const float f0 = bass ? 55.f : e ? 146.83f : 146.83f, T60 = bass ? 2.6f : e ? 4.2f : 2.8f;
        Wave w = len(bass ? 1.4f : e ? 1.7f : 1.8f);
        auto pluck = [&](float f, float amp, float bright, float pos, float at) {
          const int N = (int)(SR / f - .5f), i0 = (int)(at * SR);
          const float g = powf(10, -3 / (f * T60));
          std::vector<float> buf(N + 1);
          float lp = 0;
          for (float &x : buf) {
            lp += (nz() - lp) * bright;
            x = lp;
          }
          std::vector<float> c = buf;
          const int d = std::max(1, (int)(N * pos));
          for (int i = 0; i <= N; i++) buf[i] = c[i] - c[(i + N + 1 - d) % (N + 1)] * .8f;
          float pr = 0;
          int k = 0;
          for (size_t i = i0; i < w.size(); i++) {
            const float x = buf[k], y = (x * .5f + pr * .5f) * g;
            pr = x;
            w[i] += x * amp;
            buf[k] = y;
            k = (k + 1) % (N + 1);
          }
        };
        if (e) {
          pluck(f0, 1, .75f, .13f, 0);
          pluck(f0 * 1.4983f, .55f, .7f, .13f, .004f);
          pluck(f0 * 2.003f, .35f, .7f, .13f, .007f);
          float m = 1e-6f;
          for (float q : w) m = std::max(m, fabsf(q));
          Svf cab, hp;
          cab.set(3300, .8f);
          hp.set(95, .7f);
          for (float &q : w) {
            const float x = tanhf(q / m * 14) * .7f + tanhf(q / m * 3 + .3f) * .3f;
            hp.bp(x);
            q = cab.lp(x - hp.s2);
          }
          room(w, .16f);
          add(w, .62f);
        } else if (bass) {
          pluck(f0, 1, .30f, .2f, 0);
          mode(w, 0, f0, 2.2f, .5f);
          for (float &q : w) q = tanhf(q * 1.6f);
          add(w, .8f);
        } else {
          pluck(f0, 1, .85f, .18f, 0);
          pluck(f0 * 2.002f, .22f, .9f, .1f, .003f);
          mode(w, 0, 98, 16, .22f);
          mode(w, 0, 196, 20, .16f);
          room(w, .10f);
          add(w, .66f);
        }
      } break;
      case SX_KEYS: {  // an electric piano: two operators
        Wave w = len(1.7f);
        const float f = 146.83f;
        for (size_t i = 0; i < w.size(); i++) {
          const float t = i / SR, m = sinf(TAU * f * 14 * t) * .22f * expf(-t * 22) + sinf(TAU * f * t) * 1.1f * expf(-t * 2.6f);
          w[i] = (sinf(TAU * f * t + m) + .35f * sinf(TAU * f * 2.002f * t + m * .5f)) * expf(-t * 2.4f) * std::min(1.f, t * 700);
        }
        room(w, .10f);
        add(w, .6f);
      } break;
      case SX_KICKDRUM: {
        Wave w = len(.42f);
        float ph = 0;
        for (size_t i = 0; i < w.size(); i++) {
          const float t = i / SR;
          ph += (48 + 130 * expf(-t * 34)) / SR;
          w[i] = sinf(TAU * ph) * expf(-t * 9);
        }
        burst(w, 0, 2600, .7f, 260, .35f);
        add(w, .95f);
      } break;
      case SX_SNARE:
        for (int v = 0; v < 2; v++) {
          Wave w = len(.34f);
          mode(w, 0, 186 + v * 6, 24, .7f);
          mode(w, 0, 332, 32, .4f);
          burst(w, 0, 3200, .5f, 19, 1.0f);
          burst(w, 0, 6400, .7f, 26, .5f);
          room(w, .10f);
          add(w, .85f);
        }
        break;
      case SX_HIHAT:
        for (int v = 0; v < 2; v++) {
          Wave w = len(.16f);
          for (float f : {4210.f, 5430.f, 6890.f, 8210.f, 9770.f}) mode(w, 0, f * (1 + v * .01f), 44, .16f);
          burst(w, 0, 9000, .8f, 42, .8f);
          add(w, .42f);
        }
        break;
      case SX_TOM: {
        Wave w = len(.6f);
        float ph = 0;
        for (size_t i = 0; i < w.size(); i++) {
          const float t = i / SR;
          ph += (112 + 40 * expf(-t * 18)) / SR;
          w[i] = sinf(TAU * ph) * expf(-t * 7);
        }
        burst(w, 0, 1500, .7f, 90, .3f);
        room(w, .08f);
        add(w, .85f);
      } break;
      case SX_CYMBAL: {
        Wave w = len(1.9f);
        static const float f[] = {417, 1130, 1873, 2744, 3911, 4870, 6130, 7420, 8960};
        for (int i = 0; i < 9; i++) mode(w, 0, f[i], 2.6f + i * .5f, .10f);
        burst(w, 0, 6200, .4f, 3.6f, .8f, .002f);
        burst(w, 0, 9800, .6f, 5, .5f, .001f);
        add(w, .6f);
      } break;
      case SX_ALARM: {
        Wave w = len(.40f);
        for (int k = 0; k < 9; k++)
          for (int j = 0; j < 3; j++) mode(w, .002f + k * .043f, (k & 1 ? 2210 : 2060) * (j ? j * 1.51f : 1), 16 + j * 14, j ? .22f : .5f);
        add(w, .7f);
      } break;
