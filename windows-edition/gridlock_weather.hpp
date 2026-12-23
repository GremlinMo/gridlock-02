// The weather: sunshine, rain, thunderstorms, snow and fog, coming and going by itself or as the options say. Included before struct Front.
//   Lengths differ a lot: a shower can be over in half a minute, a storm can hang over the city for twenty. A storm comes closer, stands overhead and moves off
//   again. Lightning is a train of strokes that light the streets from where they strike; its thunder arrives as late as the distance says, a crack when it is
//   near and a long roll when it is far.
#pragma once
enum Sky { SKY_AUTO, SKY_CLEAR, SKY_RAIN, SKY_FOG, SKY_STORM, SKY_SNOW, SKY_N };
static const char *const L_THUNDER_v[] = {"Whoa! That was close!", "Jeez, that made me jump!", "Did you see that?!", "Get inside, people!", "That hit something!", "I hate thunder!", "Oh, that's a big one!",
    "One Mississippi, two Mississippi...", "Nope. Nope. Nope.", "My whole block's gonna lose power!"};
static const Lines L_THUNDER{L_THUNDER_v, (int)(sizeof L_THUNDER_v / sizeof *L_THUNDER_v)};
static struct Weather {
  int now = SKY_CLEAR;
  float left = 150, whole = 150, bolt = 6, flash = 0, age = 99, swell = 0, tease = 0;
  vec3 from;           // where the last lightning struck
  bool seen = false;   // it shows as a bolt; otherwise it lit the clouds from inside
  uint32_t seed = 1;
  struct Pulse {
    float at, k, fall;
  } pulse[8];
  int pulses = 0;
  struct Clap {
    float in, vol, pan, pitch, shake;
    int sfx;
  };
  std::vector<Clap> claps;
  Rng r{2002};
  float span(int k) {  // how long it lasts, in seconds
    const float u = r.f();
    if (k == SKY_CLEAR) return u < .3f ? r.r(80, 160) : u < .8f ? r.r(160, 330) : r.r(330, 620);
    if (k == SKY_FOG) return r.r(90, 260);
    if (u < .34f) return r.r(35, 90);       // a quick one
    if (u < .72f) return r.r(120, 330);
    return r.r(420, k == SKY_SNOW ? 800 : 1250);  // it goes on for ages
  }
  // How close the storm stands: 0 on the horizon, 1 overhead.
  float near_() const { return whole < 1 ? .5f + .5f * sinf(swell * .035f) : smooth(0, .30f, 1 - left / whole) * smooth(0, .22f, left / whole) * (.75f + .25f * sinf(swell * .06f)); }
  void strike(float D, float dir, bool cloud) {
    from = hero.p + vec3{cosf(dir) * D, 0, sinf(dir) * D};
    seen = !cloud;
    if (seen) {  // it takes the highest roof around
      float top = -1;
      const vec3 c = from;
      for (int i = 0; i < 9; i++) {
        const vec3 q = c + vec3{r.r(-1, 1), 0, r.r(-1, 1)} * std::min(45.f, D * .3f);
        const float y = 420 - W.ray({q.x, 420, q.z}, {0, -1, 0}, 420);
        if (y > top) top = y, from = {q.x, y, q.z};
      }
    } else
      from.y = 300;
    seed++;
    age = 0;
    const float k = cloud ? .30f : clampf(1.12f - D / 2600, .34f, 1.f);
    pulses = 0;
    float t = 0;
    const int n = cloud ? 3 + r.i(4) : 2 + r.i(4);
    if (!cloud) pulse[pulses++] = {0, k * .22f, 9}, t = r.r(.05f, .11f);  // the feeler on its way down
    for (int i = 0; i < n && pulses < 8; i++) {
      pulse[pulses++] = {t, k * (i == 0 && !cloud ? 1.f : r.r(.35f, .95f)), cloud ? r.r(4, 9) : i + 1 == n ? 4.2f : r.r(9, 17)};
      t += r.r(.05f, cloud ? .22f : .15f);
    }
    const vec3 v = from - hero.p;
    const vec3 f = flat(v);
    gEnv.bolt = norm(vec3{f.x, std::max(len(f) * .34f, seen ? 110.f : 180.f), f.z});
    const float L = len(vec3{f.x, std::min(150.f, from.y), f.z}), side = clampf(dot(norm(f), vec3{-sinf(mcam.yaw), 0, cosf(mcam.yaw)}), -1, 1);
    Clap c;
    c.in = L / 340;
    c.pan = side * .55f;
    c.sfx = !cloud && L < 480 ? SX_CRACK : SX_THUNDER;
    c.vol = c.sfx == SX_CRACK ? clampf(1.35f - L / 700, .7f, 1.2f) : clampf(1.05f - L / 3600, .16f, .95f);
    c.pitch = r.r(.92f, 1.08f) - (c.sfx == SX_THUNDER ? .10f * sat(L / 3000) : 0);
    c.shake = c.sfx == SX_CRACK ? smooth(480, 90, L) : 0;
    claps.push_back(c);
    if (c.sfx == SX_CRACK) claps.push_back({c.in + r.r(.7f, 1.3f), .55f, c.pan * .5f, r.r(.85f, .98f), 0, SX_THUNDER});  // and it rolls on through the streets
    if (seen && L < 420) {
      fx.sparks(from + vec3{0, .5f, 0}, {0, 7, 0}, 22);
      fx.sparks(from + vec3{0, .5f, 0}, {r.r(-3, 3), 4, r.r(-3, 3)}, 16);
    }
  }
  void clap(const Clap &c) {
    snd.play(c.sfx, c.vol, c.pan, c.pitch);
    if (c.shake <= .01f) return;
    player.shake = std::max(player.shake, .30f * c.shake);
    gRumble(.85f * c.shake, .7f);
    int said = 0;
    for (int i = 0; i < NPC_N; i++) {  // it goes through everybody
      auto &n = life.npc[i];
      if (!n.on || n.rag >= 0 || n.hp <= 0 || len(n.p - hero.p) > 42) continue;
      life.startle(n, from, .9f * c.shake + .1f);
      if (said < 1 + (c.shake > .6f) && !n.say && !n.puppet && len(n.p - hero.p) < 18 && r.chance(.5f)) {
        n.say = L_THUNDER.v[r.i(L_THUNDER.n)];
        n.sayT = 2.2f;
        said++;
      }
    }
    if (c.shake > .45f && player.alarm.id < 0 && r.chance(.65f)) {  // and sets off the alarm of a parked car
      int best = -1;
      float bd = 60;
      for (auto &q : cars.v)
        if (q.on && q.driver < 0 && q.id != hero.veh && !q.wrecked && q.s().cls == VC_CAR && len(q.p - hero.p) < bd && len(q.v) < .3f) bd = len(q.p - hero.p), best = q.id;
      if (best >= 0) player.alarm.id = best, player.alarm.gen = cars.v[best].gen, player.alarm.t = r.r(6, 13);
    }
  }
  void step(int want, float dt) {
    if (want == SKY_AUTO) {
      if (whole < 1) whole = left = std::max(left, 40.f);
      if ((left -= dt) <= 0) {  // sunshine between everything else
        const int was = now;
        const float u = r.f();
        now = was == SKY_RAIN && u < .40f    ? SKY_STORM
              : was == SKY_STORM && u < .35f ? SKY_RAIN
              : was != SKY_CLEAR             ? SKY_CLEAR
              : u < .34f                     ? SKY_RAIN
              : u < .62f                     ? SKY_STORM
              : u < .88f                     ? SKY_SNOW
                                             : SKY_FOG;
        left = whole = span(now);
      }
    } else
      now = want, left = 60, whole = 0;
    swell += dt;
    auto to = [&](float &v, float w, float k) { v = v < w ? std::min(w, v + k * dt) : std::max(w, v - k * dt); };
    const bool wet = now == SKY_RAIN || now == SKY_STORM;
    to(gEnv.rain, now == SKY_STORM ? 1.f : now == SKY_RAIN ? .78f : 0, wet ? .12f : .10f);
    to(gEnv.wet, wet ? 1.f : gEnv.cover > .05f ? .30f : 0, wet ? .08f : .025f);
    to(gEnv.fog, now == SKY_FOG ? .75f : 0, .12f);
    to(gEnv.snow, now == SKY_SNOW ? 1.f : 0, .14f);
    to(gEnv.cover, now == SKY_SNOW ? 1.f : 0, now == SKY_SNOW ? .035f : wet ? .05f : .02f);
    if (now == SKY_STORM && gEnv.rain > .3f && (bolt -= dt) <= 0) {
      const float k = near_(), u = r.f();
      bolt = u < .22f ? r.r(.7f, 2.2f) : r.r(3.5f, lerp(17.f, 9.f, k));
      const bool cloud = r.chance(lerp(.62f, .30f, k));
      const float D = cloud ? r.r(500, 3600) : r.chance(.34f * k) ? r.r(85, 330) : r.r(lerp(1500.f, 380.f, k), lerp(3600.f, 1500.f, k));
      strike(D, r.chance(.62f) ? mcam.yaw + r.r(-.75f, .75f) : r.r(0, TAU), cloud);
    }
    age += dt;
    flash = 0;
    for (int i = 0; i < pulses; i++)
      if (age >= pulse[i].at) flash += pulse[i].k * expf(-(age - pulse[i].at) * pulse[i].fall);
    if (flash < .012f || age > 2.5f) flash = 0;
    gEnv.flash = std::min(flash, 1.25f);
    for (size_t i = 0; i < claps.size();)
      if ((claps[i].in -= dt) <= 0) {
        const Clap c = claps[i];
        claps.erase(claps.begin() + i);
        clap(c);
      } else
        i++;
  }
  void set(int k) {  // at once
    now = k;
    whole = left = k == SKY_AUTO ? 1 : 60;
    if (k != SKY_AUTO) whole = 0;
    gEnv.rain = k == SKY_STORM ? 1 : k == SKY_RAIN ? .78f : 0;
    gEnv.wet = gEnv.rain > 0;
    gEnv.fog = k == SKY_FOG ? .75f : 0;
    gEnv.snow = gEnv.cover = k == SKY_SNOW;
  }
  // The bolt: a channel broken again and again at its middle, with arms that reach out and downwards.
  static void crack(MB &b, Rng &q, vec3 a, vec3 e, float bend, float w0, float w1, int depth, std::vector<vec3> *path) {
    if (depth == 0) {
      b.cyl(a, e, w0, w1, 4, false);
      if (path) path->push_back(e);
      return;
    }
    const vec3 m = (a + e) * .5f + vec3{q.r(-1, 1), q.r(-.35f, .35f), q.r(-1, 1)} * bend;
    crack(b, q, a, m, bend * .54f, w0, (w0 + w1) * .5f, depth - 1, path);
    crack(b, q, m, e, bend * .54f, (w0 + w1) * .5f, w1, depth - 1, path);
  }
  void draw(MB &b, const View &v) const {
    if (flash < .03f || !seen) return;
    Rng q(seed);
    const float D = std::max(60.f, len(flat(from - v.eye))), w = D * .00115f, k = std::min(1.f, flash);
    const vec3 top = from + vec3{q.r(-70, 70), 430 - from.y * .4f, q.r(-70, 70)};
    const bool feeler = age < pulse[1].at;  // still on its way down
    b.st = S(0xdfe8ff, M_GLOW, .5f, (feeler ? 9.f : 46.f) * k);
    std::vector<vec3> path{top};
    crack(b, q, top, from, 62, w * 1.25f, w * .9f, 6, &path);
    const int arms = 5 + q.i(5);
    b.st = S(0xc8d6ff, M_GLOW, .5f, (feeler ? 7.f : 20.f) * k);
    for (int i = 0; i < arms; i++) {
      const vec3 s = path[6 + q.i((int)path.size() * 3 / 4)];
      const float a = q.r(0, TAU), l = q.r(40, 150);
      const vec3 e = s + vec3{cosf(a) * l, -q.r(.5f, 1.2f) * l, sinf(a) * l};
      crack(b, q, s, e, l * .16f, w * .55f, w * .16f, 4, nullptr);
    }
    if (!feeler)
      for (int i = 4; i < (int)path.size(); i += 10) R.glow(path[i], vec3{.55f, .66f, 1.f} * (1.1f * k), 26 + D * .03f);
    if (!feeler) R.glow(from, vec3{.75f, .82f, 1.f} * (2.2f * k), 14 + D * .02f);
  }
} gWeather;
