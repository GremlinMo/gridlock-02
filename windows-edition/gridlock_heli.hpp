// The police helicopters: parked on the roofs of the stations, reached by a ladder, flown with a machine gun and rockets.
#pragma once

struct Choppers {
  struct Pad {
    const Kit::Station *s;
    bool there = true;
    float gone = 0;
  };
  std::vector<Pad> pad;
  struct Mine {
    bool on = false, land = true, rocket = false, told = false;
    vec3 p, v;
    quat q;
    float yaw = 0, hp = 1, spin = 0, rot = 0, pitch = 0, roll = 0, fire = 0, load = 0, away = 0, warn = 0, hum = 0;
    int left = 24, side = 1, from = 0;
  } m;  // the one he has taken
  Rng r{99};
  const Kit::Station *lad = nullptr;
  float ly = 0, lv = 0, rung = 0;
  static constexpr float REACH = 5.0f;  // of the blades

  void init() {
    for (auto &s : Kit::stations()) pad.push_back({&s});
  }
  static quat facing(float yaw, float pitch, float roll) { return qmul(qaxis({0, 1, 0}, -yaw), qmul(qaxis({0, 0, 1}, -pitch), qaxis({1, 0, 0}, roll))); }
  static float padYaw(const Kit::Station &s) { return atan2f(s.r.z, s.r.x); }
  static bool by(vec3 p, float yaw, vec3 who) {  // he stands at the door of a helicopter there
    const vec3 d = who - p, f = yawDir(yaw);
    const float a = dot(d, f), b = -d.x * f.z + d.z * f.x;
    return fabsf(d.y) < 1.4f && a > -2.6f && a < 3.2f && fabsf(b) < 2.6f;
  }
  int reach() const {  // -1 none, 1000 the one he flew here, else a pad
    if (hero.mode != PM_FOOT || lad) return -1;
    if (m.on && by(m.p, m.yaw, hero.p)) return 1000;
    for (size_t i = 0; i < pad.size(); i++)
      if (pad[i].there && by(pad[i].s->pad, padYaw(*pad[i].s), hero.p)) return (int)i;
    return -1;
  }
  void board(int i) {
    if (i != 1000) {
      if (m.on) boom(false);
      pad[i].there = false;
      pad[i].gone = 0;
      m = Mine();
      m.on = true;
      m.from = i;
      m.p = pad[i].s->pad;
      m.yaw = padYaw(*pad[i].s);
      m.q = facing(m.yaw, 0, 0);
      police.crime(3, 4, hero.p, true);
      gDash.talk("DISPATCH", "Somebody just took our helicopter. Yes. The HELICOPTER.");
    }
    if (hero.weapon != WP_FISTS) player.draw_(WP_FISTS);
    player.mode(PM_HELI);
    hero.veh = -1;
    hero.p = m.p;
    hero.v = m.v;
    mcam.yaw = m.yaw;
    mcam.pitch = .2f;
    snd.play(SX_DOOR, .8f);
    if (!m.told) {
      m.told = true;
      gDash.hint("[SPACE] Up  [X] Down  [W] [A] [S] [D] Fly  [CLICK] Fire  [Q] Guns or rockets", 9);
    }
  }
  float floorAt(vec3 p) const { return std::max(W.ground(p.x, p.z, p.y + .7f).y, waterY(p.x, p.z) - .3f); }
  void alight() {
    if (m.p.y - floorAt(m.p) > 1.2f || len(m.v) > 5) {
      gDash.hint("Land it first", 2);
      return;
    }
    const vec3 f = yawDir(m.yaw), s{-f.z, 0, f.x};
    for (float k : {-1.9f, 1.9f}) {
      vec3 q = m.p + s * k + f * .6f;
      q.y = W.ground(q.x, q.z, m.p.y + .6f).y;
      if (fabsf(q.y - m.p.y) > 1.2f && k < 0) continue;
      player.toFoot(q, m.yaw);
      break;
    }
    if (hero.mode == PM_HELI) player.toFoot(m.p + s * 1.9f, m.yaw);
    snd.play(SX_DOOR, .8f);
  }
  void boom(bool his) {
    if (!m.on) return;
    const vec3 p = m.p + vec3{0, 1.4f, 0}, v = m.v;
    const bool in = hero.mode == PM_HELI;
    m.on = false;
    pad[m.from].gone = 0;
    if (!his && !in) return;
    fx.explode(p, 1.7f);
    noiseAt(SX_BOOM, p, 1.2f);
    if (in) {
      player.toFoot(m.p, m.yaw);
      hero.p = m.p + vec3{0, .5f, 0};
      player.sk = player.world(player.loc);
      player.thrown(v * .35f + vec3{r.r(-2, 2), 4, r.r(-2, 2)}, {r.r(-3, 3), 0, r.r(-3, 3)});
      hero.hurt(.75f);
    }
    gEvents.push(EV_EXPLODE, p, 1.2f, -1, 0);
  }
  void harm(float d, vec3 at_) {
    m.hp -= d;
    fx.sparks(at_, r.dir() * 2.f, 8);
    player.shake = std::max(player.shake, std::min(.5f, .12f + d));
  }
  bool shot(vec3 o, vec3 d, float &t, float dmg) {  // a bullet that may meet it
    if (!m.on) return false;
    const vec3 c = m.p + vec3{0, 1.35f, 0} - o;
    const float k = dot(c, d);
    if (k < 0 || k > t || len(c - d * k) > 1.5f) return false;
    t = std::max(0.f, k - 1.3f);
    harm(dmg * .06f, o + d * k);
    noiseAt(SX_RICO, o + d * k, .5f);
    return true;
  }

  // ---- in the air: called by Player::step ----
  void fly(const Input &in, float dt) {
    if (!m.on) {
      player.toFoot(hero.p, hero.yaw);
      return;
    }
    auto amt = [&](Key a, Key b) { return inputAmount(in, a) - inputAmount(in, b); };
    const float g = floorAt(m.p), up = m.p.y - g;
    m.spin = std::min(1.f, m.spin + dt * .55f);
    m.rot = fmodf(m.rot + dt * 31 * m.spin, TAU);
    const float lift = smooth(.75f, 1, m.spin), fwd = amt(K_UP, K_DOWN), side = amt(K_RIGHT, K_LEFT), rise = amt(K_OLLIE, K_X), turn = amt(K_SHOVE, K_KICK);
    vec3 f = yawDir(m.yaw), s{-f.z, 0, f.x};
    const vec3 v0 = m.v;
    const bool low = up < .35f;
    vec3 want = f * (fwd > 0 ? fwd * 44 : fwd * 22) + s * (side * 15);
    want.y = rise > 0 ? rise * 13 : rise * 12;
    if (low && rise <= .05f) want = {0, std::min(want.y, -1.f), 0};
    m.v = damp(m.v, want * lift + vec3{0, (1 - lift) * -9, 0}, low && rise <= 0 ? 5.f : .85f, dt);
    m.v.y = damp(m.v.y, want.y * lift - (1 - lift) * 9, 1.6f, dt);
    const float w = (turn * 1.5f + side * .95f * smooth(1, 6, up + len(flat(m.v)))) * lift;
    m.yaw = wrapPi(m.yaw + w * dt);
    const vec3 ac = (m.v - v0) / dt;
    m.pitch = damp(m.pitch, clampf(dot(m.v, f) * .0075f + dot(ac, f) * .016f, -.38f, .46f) * (low ? .15f : 1), 3.2f, dt);
    m.roll = damp(m.roll, clampf(dot(m.v, s) * .010f + side * .22f + turn * .05f, -.5f, .5f) * (low ? .1f : 1), 3.2f, dt);
    m.p += m.v * dt;
    // walls and the ground
    const vec3 hub = m.p + vec3{0, 2.4f, 0};
    for (int i = 0; i < 8; i++) {
      const vec3 d{cosf(i * PI / 4), 0, sinf(i * PI / 4)};
      const float t = std::min(W.ray(hub, d, REACH), W.ray(m.p + vec3{0, 1, 0}, d, 3.4f) + (REACH - 3.4f));
      if (t < REACH - .01f) {
        const float in_ = dot(m.v, d);
        m.p -= d * std::min(REACH - t, .25f);
        if (in_ > 0) {
          if (in_ > 5) {
            harm((in_ - 4) * .028f, hub + d * t);
            noiseAt(SX_CRASH, hub, std::min(1.f, in_ * .06f), 1.1f);
          }
          m.v -= d * (in_ * 1.35f);
        }
      }
    }
    if (len(flat(m.v)) > 6)  // whatever is right in front of the nose
      if (const vec3 d = norm(m.v); W.ray(m.p + vec3{0, 1.2f, 0}, d, 3.2f) < 3.2f) {
        const float k = len(m.v);
        harm((k - 4) * .035f, m.p + d * 3);
        noiseAt(SX_CRASH, m.p, .9f);
        m.v = m.v * -.35f;
      }
    if (m.p.y < g + .02f) {
      const float hit = -m.v.y;
      if (hit > 6.5f) {
        harm((hit - 5) * .07f, m.p);
        noiseAt(SX_CRASH, m.p, .8f);
      } else if (hit > 1.5f)
        noiseAt(SX_THUD, m.p, .5f, .7f);
      m.p.y = g;
      m.v.y = std::max(0.f, m.v.y);
      if (waterY(m.p.x, m.p.z) > g) m.hp -= dt * .4f;
    }
    m.land = up < .3f;
    if (m.p.y > 330) m.v.y = std::min(m.v.y, 0.f);
    const float X0 = -1960, X1 = 2180, Z0 = -1380, Z1 = 1250;
    if (m.p.x < X0) m.v.x = std::max(m.v.x, 6.f);
    if (m.p.x > X1) m.v.x = std::min(m.v.x, -6.f);
    if (m.p.z < Z0) m.v.z = std::max(m.v.z, 6.f);
    if (m.p.z > Z1) m.v.z = std::min(m.v.z, -6.f);
    m.q = facing(m.yaw, m.pitch, m.roll);
    hero.p = m.p;
    hero.v = m.v;
    hero.yaw = m.yaw;
    if (up < 7 && m.spin > .6f && fmodf(gTime, .09f) < dt) {  // dust
      const float a = r.r(0, TAU);
      fx.dust({m.p.x + cosf(a) * 3.5f, g + .1f, m.p.z + sinf(a) * 3.5f}, vec3{cosf(a), .15f, sinf(a)} * 6.f, .5f * (1 - up / 7));
    }
    guns(in, dt);
    if (m.hp <= 0 || hero.dead) boom(true);
  }
  vec3 target(float range, vec3 *dir = nullptr) const {  // what the middle of the screen points at
    const vec3 e = mcam.oldEye, d = norm(mcam.oldAt - mcam.oldEye);
    if (dir) *dir = d;
    const float skip = dot(m.p - e, d) + 4;
    const vec3 o = e + d * std::max(0.f, skip);
    float t = W.sight(o, d, range);
    int c = -1;
    t = carsRay(o, d, t, &c);
    vec3 at = o + d * t;
    if (police.heli.on && !police.heli.down) {
      const vec3 q = police.heli.p + vec3{0, 1.4f, 0};
      const float k = dot(q - o, d);
      if (k > 0 && k < t && len(q - o - d * k) < 3.5f + k * .02f) at = q;
    }
    return at;
  }
  void guns(const Input &in, float dt) {
    if (in.hit[K_Q]) {
      m.rocket = !m.rocket;
      snd.play(SX_RELOAD, .6f);
    }
    m.fire = std::max(0.f, m.fire - dt);
    m.load = std::max(0.f, m.load - dt);
    if (!in.down[K_FIRE] || m.spin < .5f) return;
    const vec3 at = target(m.rocket ? 320 : 260);
    if (m.rocket) {
      if (m.load > 0) return;
      if (m.left <= 0) {
        if (in.hit[K_FIRE]) snd.play(SX_CLICK, .7f), gDash.hint("No rockets left. A police roof has more", 2.5f);
        return;
      }
      m.left--;
      m.load = .55f;
      m.side = -m.side;
      const vec3 o = m.p + qrot(m.q, {1.2f, .75f, 1.45f * m.side}), d = norm(at - o);
      mayhem.launch(WP_ROCKET, o + d * 1.2f, d, at, 0, m.v);
      gEvents.push(EV_SHOT, o, 1.4f, -1, 0);
      player.shake = std::max(player.shake, .14f);
      return;
    }
    if (m.fire > 0) return;
    m.fire += .075f;
    m.side = -m.side;
    const vec3 o = m.p + qrot(m.q, {2.5f, .30f, .10f * m.side});
    const vec3 d = norm(norm(at - o) + r.dir() * .009f);
    player.aimDir = d;
    player.bullet(o, d, 280, .34f, 0, -1);
    fx.flash(o + d * .3f, d);
    snd.play(SX_SMG, .75f, .05f * m.side, .72f);
    if (r.chance(.3f)) gEvents.push(EV_SHOT, o, 1, -1, 0);
    player.shake = std::max(player.shake, .035f);
  }

  // ---- the ladder: called by Player::step while he hangs on it ----
  vec3 onLadder() const { return lad->foot + lad->out * (Kit::LADDER_Z + .36f) + vec3{0, ly, 0}; }
  void grab(const Kit::Station *s, float y) {
    lad = s;
    ly = y;
    lv = rung = 0;
    if (hero.weapon != WP_FISTS) player.draw_(WP_FISTS);
    player.ladder = true;
    mcam.yaw = s->yaw();
  }
  void drop_() {
    lad = nullptr;
    player.ladder = false;
  }
  void climb(const Input &in, float dt) {
    if (!lad) {
      player.ladder = false;
      return;
    }
    const float H = lad->roof - lad->foot.y, v = (inputAmount(in, K_UP) - inputAmount(in, K_DOWN)) * (in.down[K_MANUAL] ? 4.2f : 2.6f);
    lv = damp(lv, v, 12, dt);
    ly += lv * dt;
    rung += fabsf(lv) * dt;
    if (rung > .6f) {
      rung -= .6f;
      snd.play(SX_STEP_METAL, .5f, 0, r.r(.9f, 1.1f));
    }
    hero.p = onLadder();
    hero.v = {0, lv, 0};
    hero.yaw = lerpAng(hero.yaw, lad->yaw(), 1 - expf(-14 * dt));
    if (ly > H - .15f && lv > 0) {  // over the edge
      const vec3 q = lad->foot - lad->out * 1.3f;
      const float yaw = lad->yaw(), to = lad->roof;
      drop_();
      player.toFoot({q.x, to, q.z}, yaw);
      player.blend(.25f);
    } else if ((ly < .05f && lv < 0) || in.hit[K_ENTER] || in.hit[K_ACT]) {
      const vec3 q = hero.p + lad->out * .15f;
      const float yaw = hero.yaw;
      const bool high = ly > .4f;
      drop_();
      if (!high) player.toFoot({q.x, CURB + .02f, q.z}, yaw);
    }
  }

  bool keys(const Input &in) {
    if (hero.dead || hero.busted) return false;
    if (hero.mode == PM_HELI) {
      if (in.hit[K_ENTER]) {
        alight();
        return true;
      }
      return false;
    }
    if (hero.mode != PM_FOOT) {
      if (lad) drop_();
      return false;
    }
    if (lad) return false;
    if (in.hit[K_ENTER])
      if (int i = reach(); i >= 0) {
        board(i);
        return true;
      }
    if (in.hit[K_ACT] || in.hit[K_OLLIE])
      if (float y; const Kit::Station *s = ladderBy(y)) {
        grab(s, y);
        return true;
      }
    return false;
  }
  const Kit::Station *ladderBy(float &y) const {
    if (hero.mode != PM_FOOT || lad) return nullptr;
    for (auto &q : pad) {
      const vec3 a = q.s->foot + q.s->out * Kit::LADDER_Z, b = q.s->foot - q.s->out * .9f;
      if (len(flat(hero.p - a)) < 1.15f && fabsf(hero.p.y - q.s->foot.y) < 1.2f) {
        y = .1f;
        return q.s;
      }
      if (len(flat(hero.p - b)) < 1.25f && fabsf(hero.p.y - q.s->roof) < 1.2f) {
        y = q.s->roof - q.s->foot.y - .3f;
        return q.s;
      }
    }
    return nullptr;
  }
  void step(float dt) {
    if (hero.mode != PM_FOOT && lad) drop_();
    for (auto &q : pad) {
      if (!q.there && !(m.on && m.from == (int)(&q - &pad[0]))) q.gone += dt;
      if (!q.there && q.gone > 100 && len(hero.p - q.s->pad) > 90) q.there = true;  // the city buys another one
      const float d = len(flat(hero.p - q.s->pad));
      if (d < 260 && q.there) gDash.blip(q.s->pad, 0x9ad0ff, BI_CHOPPER, false, "POLICE CHOPPER");
      if (d < 5 && hero.mode == PM_HELI && m.land && (m.left < 24 || m.hp < 1)) {
        m.left = 24;
        m.hp = 1;
        gDash.hint("Rockets loaded, dents hammered out", 3);
        snd.play(SX_RELOAD, .8f);
      }
    }
    if (m.on && hero.mode != PM_HELI) {
      m.spin = std::max(0.f, m.spin - dt * .3f);
      m.rot = fmodf(m.rot + dt * 31 * m.spin, TAU);
      const float g = floorAt(m.p);
      if (m.p.y > g + .02f) {
        m.v.y -= 9 * dt;
        m.p += m.v * dt;
        if (m.p.y <= g) {
          if (m.v.y < -8) boom(true);
          m.p.y = g;
          m.v = {0, 0, 0};
        }
      }
      m.away = len(hero.p - m.p) > 420 ? m.away + dt : 0;
      if (m.away > 60) boom(false);
      gDash.blip(m.p, 0x9ad0ff, BI_CHOPPER, true, "YOUR CHOPPER");
    }
    if (m.on && m.hp < .35f && fmodf(gTime, .06f) < dt) fx.smoke(m.p + qrot(m.q, {-1, 2.4f, 0}), {0, 1.5f, 0}, .9f, .85f, 1.6f);
    if (hero.dead || hero.busted || hero.mode != PM_FOOT || shops.ui()) return;
    if (reach() >= 0)
      gDash.hint(m.on && by(m.p, m.yaw, hero.p) ? "[F] Get back in the chopper" : "[F] Steal the police chopper", .25f);
    else if (float y; ladderBy(y))
      gDash.hint(y > 1 ? "[E] Climb down the ladder" : "[E] Climb the ladder to the police roof", .25f);
  }
  void write(Snap &s) const {
    s.law.mine = m.on;
    s.law.mp = m.p;
    s.law.mq = m.q;
    s.law.mrot = m.rot;
    s.law.mspin = m.spin;
  }
  GpuMesh body, blades, arms;
  void make() {
    Mesh o, b, k, a;
    chopperMesh(o, b, k);
    body.upload(o);
    blades.upload(b);
    MB g(&a);
    g.st = S(0x23262c, M_METAL, .45f, 0, .5f);
    for (float z : {-1.f, 1.f}) {
      g.box({.15f, .98f, z * 1.2f}, {.28f, .035f, .32f});
      g.cyl({-.75f, .78f, z * 1.45f}, {.95f, .78f, z * 1.45f}, .20f, .20f, 16);
      g.st = S(0x0c0d10, M_PLAIN, .8f);
      for (int i = 0; i < 7; i++) {
        const float t = i * TAU / 6, q = i < 6 ? .125f : 0;
        g.cyl({.95f, .78f + sinf(t) * q, z * 1.45f + cosf(t) * q}, {.958f, .78f + sinf(t) * q, z * 1.45f + cosf(t) * q}, .045f, .045f, 9);
      }
      g.st = S(0x23262c, M_METAL, .45f, 0, .5f);
    }
    g.ball({1.75f, .46f, 0}, {.26f, .20f, .22f}, 12, 8);
    for (float z : {-.07f, .07f}) g.cyl({1.8f, .38f, z}, {2.62f, .30f, z}, .035f, .030f, 9);
    arms.upload(a);
  }
  void draw(MB &b, const Snap &s, const View &v) {
    (void)b;
    if (!body.n) make();
    auto one = [&](const mat4 &X, float rot) {
      R.inst(&body, X);
      R.inst(&arms, X);
      R.inst(&blades, X * mTrans({0, 3.04f, 0}) * mQuat(qaxis({0, 1, 0}, rot)));
    };
    for (auto &q : pad)
      if (q.there && len(q.s->pad - v.eye) < 420) one(mTrans(q.s->pad) * mQuat(facing(padYaw(*q.s), 0, 0)), .4f);
    if (s.law.mine) {
      one(mTrans(s.law.mp) * mQuat(s.law.mq), s.law.mrot);
      if (s.law.mspin > .3f && gEnv.night() > .25f) {
        const vec3 o = s.law.mp + qrot(s.law.mq, {2.2f, .4f, 0}), d = norm(qrot(s.law.mq, {1, -.42f, 0}));
        R.light(o, vec3{1, .96f, .86f} * 16.f, 90, d, .93f);
      }
    }
    if (gEnv.night() > .2f)
      for (auto &q : pad)
        if (len(q.s->pad - v.eye) < 130) R.light(q.s->pad + vec3{0, 3.6f, 0}, vec3{.6f, .8f, 1} * (3.f * gEnv.night()), 14);
  }
  void paint(GLuint fb, int pw, int ph) {
    if (hero.mode != PM_HELI || !m.on) return;
    ink.begin(fb, pw, ph);
    auto C = [](unsigned c, float a = 1) { return Ink::C(c, a); };
    const float cx = ink.W * .5f, cy = ink.H * .5f, q = m.rocket ? 13.f : 8.f;
    for (int i = 0; i < 4; i++) {
      const vec2 d{i == 0 ? 1.f : i == 1 ? -1.f : 0.f, i == 2 ? 1.f : i == 3 ? -1.f : 0.f};
      ink.line({cx + d.x * q, cy + d.y * q}, {cx + d.x * (q + 9), cy + d.y * (q + 9)}, 4, C(0x000000, .5f));
      ink.line({cx + d.x * q, cy + d.y * q}, {cx + d.x * (q + 9), cy + d.y * (q + 9)}, 2, C(m.rocket ? 0xff8a3a : 0xffffff));
    }
    const float w = 250, h = 112, x = ink.W - w - 26, y = ink.H - h - 60;
    ink.box(x, y, w, h, 10, C(0x101016, .82f), {0, 0, 0, -1}, 2, C(0x9ad0ff, .5f));
    ink.text(FN_CAPS, 17, x + 16, y + 20, C(0x9ad0ff), "POLICE CHOPPER", -1);
    ink.icon(m.rocket ? IC_ROCKET : IC_MINIGUN, x + 32, y + 52, 34, C(0xffc020));
    ink.text(FN_CAPS, 17, x + 58, y + 46, C(0xf4f0e6), m.rocket ? "ROCKETS" : "MACHINE GUN", -1);
    ink.text(FN_CAPS, 14, x + 58, y + 64, C(0xf4f0e6, .75f), m.rocket ? std::to_string(m.left) + " LEFT" : "NO LIMIT", -1);
    ink.text(FN_CAPS, 14, x + w - 16, y + 46, C(0xf4f0e6), fmt("%d FT", (int)((m.p.y - floorAt(m.p)) * 3.28f)), 1);
    ink.text(FN_CAPS, 14, x + w - 16, y + 64, C(0xf4f0e6), fmt("%d MPH", (int)(len(m.v) * 2.237f)), 1);
    ink.box(x + 16, y + 86, w - 32, 11, 4, C(0x2a2a34));
    ink.box(x + 16, y + 86, std::max(4.f, (w - 32) * sat(m.hp)), 11, 4, C(m.hp > .5f ? 0x62d884 : m.hp > .25f ? 0xf0a02a : 0xff3b2a));
    ink.flush();
  }
};
static Choppers choppers;
static void gFly(const Input &in, float dt) { choppers.fly(in, dt); }
static void gLadder(const Input &in, float dt) { choppers.climb(in, dt); }
static float gLadderY() { return choppers.ly; }
static bool gChopShot(vec3 o, vec3 d, float &t, float dmg) { return choppers.shot(o, d, t, dmg); }
