  // ---- aiming help. Included inside the man on foot (struct Player of gridlock.cpp), after chestOf() and gunOut() ----
  // Left trigger, or Q on the keyboard, holds on to somebody: whoever attacks him comes before bystanders, and nobody is picked through a wall. A flick of the
  // right stick goes on to the next one that way, pushing it up aims at the head, and when one falls the next attacker is picked. Without a lock the shots of a
  // pad player bend a little towards whoever the cross hairs nearly touch.
  enum { AIM_LOCK, AIM_SOFT, AIM_FREE };
  inline static int aimHelp = AIM_LOCK;  // from the options
  bool lockHeli = false, flicked = false, overOne = false;
  float lockSee = 0, lockUp = 0, lockGone = 0, flickT = 0, hitT = 9, slowT = 0;
  bool hitDown = false;  // the last shot that hit somebody put him down
  bool locked() const { return lockNpc >= 0 || lockCar >= 0 || lockHeli; }
  void unlock() { lockNpc = lockCar = -1, lockHeli = false, lockSee = lockGone = lockUp = 0; }
  // -1 out of the fight, 0 somebody in the street, 1 a policeman with nothing against him, 2 somebody who is after him
  int foe(int i) const {
    const auto &n = life.npc[i];
    if (i >= NPC_N) {
      const auto &a = police.a[i - NPC_N];
      if (a.out || a.hp <= 0) return -1;
      return a.role == AR_THUG ? a.hostile ? 2 : 0 : hero.heat > 0 && a.job != Actor::FLEE ? 2 : 1;
    }
    if (n.hp <= 0) return -1;
    return n.mode == Life::M_FIGHT || n.mode == Life::M_CHASE ? 2 : 0;
  }
  vec3 headOf(int i) const {
    const auto &n = life.npc[i];
    if (n.rag >= 0) return i < NPC_N ? life.rag[n.rag].p[J_HEAD] : police.rag[police.a[i - NPC_N].rag].p[J_HEAD];
    return n.p + vec3{0, 1.64f, 0};
  }
  bool plain(vec3 o, int i) const {  // nothing in the way, at least of his head. Cars count too
    for (vec3 to : {chestOf(i), headOf(i)}) {
      const vec3 d = to - o;
      const float l = len(d);
      if (l < .2f) return true;
      if (W.clear(o, to) && carsRay(o, d / l, l, nullptr, hero.veh) > l - .3f) return true;
    }
    return false;
  }
  vec3 seatOf(const Vehicle &c) const { return c.at({c.s().seat.x, std::max(c.s().cy + .25f, c.s().seat.y + .45f), c.s().cls == VC_CAR ? c.s().seat.z : 0.f}); }
  bool hunts(const Vehicle &c) const { return hero.heat > 0 && c.driver == DR_COP && !c.wrecked && len(flat(c.p - hero.p)) < 90; }
  struct Mark {
    int npc = -1, car = -1;
    bool heli = false;
    float s = 1e9f;
    explicit operator bool() const { return npc >= 0 || car >= 0 || heli; }
  };
  // How far a point lies off the direction d, up and down counting half; side: to the right of it when positive.
  static float off(vec3 e, vec3 d, float &side) {
    side = wrapPi(atan2f(e.z, e.x) - atan2f(d.z, d.x));
    const float up = atan2f(e.y, len(flat(e))) - atan2f(d.y, len(flat(d)));
    return sqrtf(side * side + up * up * .25f);
  }
  float reach() const {
    const int w = hero.weapon;
    return !gunOut() ? 9.f : isThrown(w) ? 34.f : w == WP_SHOTGUN ? 40.f : w == WP_SNIPER ? 170.f : w == WP_RIFLE || w == WP_ROCKET || w == WP_MINIGUN ? 95.f : 62.f;
  }
  // The best one round direction d as seen from the camera. dir: 0 any, else only to that side of it, the nearest first.
  Mark seek(vec3 d, float range, float cone, bool foes, int dir = 0) const {
    const vec3 eye = hero.p + vec3{0, 1.5f, 0}, from = len(camEye - eye) < 6 ? camEye : eye;
    Mark m;
    auto rate = [&](vec3 at, float l, float gain) {
      float side;
      const float a = off(at - from, d, side);
      if (a > cone || l > range) return 1e9f;
      if (dir && side * dir < .02f) return 1e9f;
      return (dir ? a * 2.6f : a * 1.9f) + l * (gunOut() ? .012f : .09f) - gain;
    };
    for (int i = 0; i < NPC_ALL; i++) {
      const auto &n = life.npc[i];
      if (!n.on || n.rag >= 0 || i == lockNpc) continue;
      const int f = foe(i);
      if (f < 0 || (foes && f < 2)) continue;
      const vec3 at = chestOf(i);
      const float l = len(at - eye);
      if (f < 2 && !dir && l > 32) continue;  // far away only those who are after him
      const float s = rate(at, l, f == 2 ? .95f : f == 1 ? -.55f : 0.f);
      if (s < m.s && plain(eye, i)) m = Mark(), m.s = s, m.npc = i;
    }
    if (gunOut() && !isThrown(hero.weapon)) {
      for (auto &c : cars.v) {
        if (!c.on || c.id == hero.veh || c.id == lockCar) continue;
        const bool bad = hunts(c), big = hero.weapon == WP_ROCKET && c.driver > 0 && !foes && !c.wrecked;
        if (!bad && !big) continue;  // an empty car at the kerb is nobody's enemy
        const vec3 at = seatOf(c);
        const float l = len(at - eye), s = rate(at, l, bad ? .45f : hero.weapon == WP_ROCKET ? .3f : 0.f);
        if (s < m.s && W.clear(eye, at)) m = Mark(), m.s = s, m.car = c.id;
      }
      if (police.heli.on && !police.heli.down && hero.heat > 0 && !lockHeli) {
        const vec3 at = police.heli.p + vec3{0, 1.2f, 0};
        const float l = len(at - eye), s = rate(at, std::min(l, 40.f), hero.weapon == WP_ROCKET ? 1.4f : .35f);
        if (l < 150 && s < m.s && W.clear(eye, at)) m = Mark(), m.s = s, m.heli = true;
      }
    }
    return m;
  }
  bool hold(const Mark &m) {
    if (!m) return false;
    unlock();
    lockNpc = m.npc, lockCar = m.car, lockHeli = m.heli;
    return true;
  }
  vec3 lockAt() const {
    if (lockNpc >= 0) return lerp(chestOf(lockNpc), headOf(lockNpc) - vec3{0, .02f, 0}, life.npc[lockNpc].rag >= 0 ? 0.f : smooth(.15f, .85f, lockUp));
    if (lockHeli) return police.heli.p + vec3{0, 1.2f, 0};
    vec3 p = seatOf(cars.v[lockCar]);
    if (hero.weapon == WP_ROCKET) p = cars.v[lockCar].p + vec3{0, .5f, 0} + cars.v[lockCar].v * std::min(1.2f, len(cars.v[lockCar].p - hero.p) / 42.f);
    return p;
  }
  // Every tick. on: the lock button is held; hit: it has just gone down.
  void keepLock(bool on, bool hit, float dt) {
    if (!on) {
      unlock();
      return;
    }
    const vec3 eye = hero.p + vec3{0, 1.5f, 0};
    if (hit) {
      unlock();
      if (!hold(seek(hero.look, reach(), .62f, false)) && !hold(seek(yawDir(hero.yaw), reach(), .9f, false))) hold(seek(hero.look, std::min(reach(), 24.f), 4, true));
    }
    if (!locked()) return;
    bool gone = false, far_ = false, seen = true;
    if (lockNpc >= 0) {
      const auto &n = life.npc[lockNpc];
      far_ = !n.on || len(chestOf(lockNpc) - eye) > reach() * 1.25f + 4;
      gone = !far_ && (foe(lockNpc) < 0 || n.rag >= 0);
      seen = far_ || plain(eye, lockNpc);
    } else if (lockCar >= 0) {
      const Vehicle &c = cars.v[lockCar];
      far_ = !c.on || len(c.p - eye) > reach() * 1.4f;
      gone = !far_ && (c.wrecked || c.driver <= 0);
      seen = far_ || W.clear(eye, seatOf(c));
    } else
      gone = !police.heli.on || police.heli.down, seen = W.clear(eye, police.heli.p + vec3{0, 1.2f, 0});
    lockGone = gone ? lockGone + dt : 0;
    lockSee = seen ? 0 : lockSee + dt;
    const float wait = lockNpc >= 0 && foe(lockNpc) >= 0 ? 1.1f : .16f;  // knocked over he may get up again
    if (far_ || lockGone > wait || lockSee > 1.0f) {
      const Mark m = seek(norm(aimAt - camEye), reach(), 1.1f, true);
      if (!hold(m)) unlock();
    }
  }
  // Once a picture, before the camera hears of the mouse or the right stick: while locked they choose, otherwise they slow down over somebody.
  void stick(float &mx, float &my, float dt) {
    hitT += dt;
    if (hero.mode != PM_FOOT) return;
    if (locked()) {
      const float v = mx / std::max(dt, 1e-3f) / 650, u = -my / std::max(dt, 1e-3f) / 520, need = gPadUI ? .55f : 2.4f;
      if (fabsf(v) < need * .45f)
        flicked = false, flickT = 0;
      else if (fabsf(v) > need && !flicked && (flickT += dt) > .035f) {
        flicked = true;
        if (hold(seek(norm(aimAt - camEye), reach(), 1.5f, false, v > 0 ? 1 : -1))) snd.play(SX_CLICK, .25f, 0, 1.7f);
      }
      if (fabsf(u) > .25f)
        lockUp = clampf(lockUp + u * 4.2f * dt, 0, 1);
      else if (gPadUI)
        lockUp = damp(lockUp, 0, 2.2f, dt);
      mx = my = 0;
    } else if (gPadUI && aimHelp != AIM_FREE && aimW > .5f) {
      slowT = damp(slowT, overOne ? 1.f : 0.f, 14, dt);
      mx *= 1 - .45f * slowT, my *= 1 - .40f * slowT;
    }
  }
  // The point of somebody's body nearest to the line of sight, if the cross hairs all but touch him. wide: fired from the hip.
  bool bend(vec3 &at, bool wide) {
    overOne = false;
    if (!gPadUI || aimHelp == AIM_FREE || !gunOut() || isThrown(hero.weapon)) return false;
    const vec3 eye = hero.p + vec3{0, 1.5f, 0}, d = norm(at - camEye);
    float best = 1e9f;
    for (int i = 0; i < NPC_ALL; i++) {
      const auto &n = life.npc[i];
      if (!n.on || n.rag >= 0) continue;
      const int f = foe(i);
      if (f < 0 || (wide && f < 2)) continue;
      const vec3 c = chestOf(i);
      const float l = len(c - camEye);
      if (l > reach() || dot(c - camEye, d) < 1) continue;
      const vec3 on = camEye + d * dot(c - camEye, d), body{c.x, clampf(on.y, n.p.y + .75f, n.p.y + 1.66f), c.z};
      const float a = len(on - body) / l, room = .30f / l + (wide ? .17f : aimHelp == AIM_SOFT ? .050f : .034f) * (f == 2 ? 1.25f : 1.f);
      if (a > room || a / room > best || !plain(eye, i)) continue;
      best = a / room, at = lerp(at, body, .92f), overOne = true;
    }
    return overOne;
  }
