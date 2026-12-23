// ============================================================================
//  WOUNDS, EXPLOSIVES, ANIMALS AND AMBULANCES
//      What a hit does to somebody beyond knocking him over, the money he drops,
//      rockets, grenades and burning bottles, dogs and pigeons that can be hurt,
//      and the ambulance crews that put everybody back on their feet.
// ============================================================================
#pragma once

struct Mayhem {
  Rng r{8086};
  // ---- wounds ----
  struct Wound {
    int id, joint;
    vec3 off, n;
    float size, t;
  };  // id: the person's number, so that a replay finds him again. off, n: from the joint, in the frame of the body
  std::vector<Wound> wounds;
  struct Bleed {
    int slot, id;
    float left, next, pool;
  };
  std::vector<Bleed> bleeds;
  int looted[64] = {}, lootAt = 0;
  float carT[NPC_ALL] = {};
  static const Look &lookOf(int who) { return who < NPC_N ? life.npc[who].look : police.a[who - NPC_N].look; }
  static vec3 heart(int who) { return player.chestOf(who); }
  void gore(vec3 at, vec3 dir, float k) {
    fx.burst(at, dir * (1.4f + 2.4f * k) + vec3{0, .9f, 0}, (int)(7 + 16 * k), 1.1f + 1.3f * k, {.30f, .004f, .006f}, .95f, .016f + .010f * k, Fx::DROP, 9.8f, .75f);
    fx.burst(at, dir * .7f, (int)(2 + 4 * k), .5f, {.34f, .02f, .02f}, .30f, .06f + .06f * k, Fx::VAPOUR, .3f, .4f);
    vec3 o = at + flat(dir) * r.r(.3f, .5f + k);
    for (int i = 0; i < 1 + (int)(4 * k); i++) {
      vec3 p = o + flat(r.dir()) * r.r(.05f, .3f + .6f * k);
      p.y = at.y;
      p.y = W.ground(p.x, p.z, p.y + .1f).y;
      if (at.y - p.y < 3) fx.blood(p, r.r(.03f, .08f + .10f * k), r.r(.6f, .95f));
    }
  }
  void wound(int who, vec3 at, vec3 dir, float dmg, bool cut) {
    if (who < 0 || who >= NPC_ALL || !life.npc[who].on) return;
    const float k = sat(dmg * (cut ? 1.25f : .8f));
    gore(at, dir, cut ? .35f + .65f * k : k * .8f);
    const auto &n = life.npc[who];
    if (cut || dmg > .18f) {
      const float up = n.rag >= 0 ? .9f : at.y - n.p.y;
      Wound w;
      w.id = n.id;
      w.joint = up > 1.45f ? J_HEAD : up > .85f ? J_CHEST : up > .6f ? J_PELVIS : r.chance(.5f) ? J_KNL : J_KNR;
      vec3 l = qrot(qaxis({0, 1, 0}, n.yaw), dir * -1.f);
      w.n = norm(vec3{l.x, .1f, l.z} + r.dir() * .35f);
      w.off = {0, r.r(-.10f, .10f), 0};
      w.size = (w.joint == J_HEAD ? .035f : .055f) + .05f * k;
      w.t = gTime;
      if (wounds.size() > 90) wounds.erase(wounds.begin());
      wounds.push_back(w);
    }
    for (auto &b : bleeds)
      if (b.slot == who && b.id == n.id) {
        b.left = std::max(b.left, 3 + 9 * k);
        return;
      }
    if (cut || dmg > .25f) {
      if (bleeds.size() > 24) bleeds.erase(bleeds.begin());
      bleeds.push_back({who, n.id, 3 + 9 * k, .3f, .10f});
    }
  }
  void bleeding(float dt) {
    for (size_t i = 0; i < bleeds.size();) {
      Bleed &b = bleeds[i];
      const auto &n = life.npc[b.slot];
      b.left -= dt;
      if (b.left <= 0 || !n.on || n.id != b.id) {
        bleeds[i] = bleeds.back();
        bleeds.pop_back();
        continue;
      }
      if ((b.next -= dt) <= 0) {
        const bool down = n.rag >= 0 || (b.slot < NPC_N && n.mode == Life::M_DOWN);
        vec3 p = heart(b.slot);
        const float g = W.ground(p.x, p.z, p.y + .2f).y;
        if (down && p.y - g < .6f) {
          b.pool = std::min(b.pool + .045f, .62f);
          fx.blood({p.x + r.r(-.05f, .05f), g, p.z + r.r(-.05f, .05f)}, b.pool, .92f);
          b.next = .45f;
        } else {
          fx.blood({n.p.x + r.r(-.12f, .12f), n.p.y, n.p.z + r.r(-.12f, .12f)}, r.r(.025f, .06f), .85f);
          b.next = r.r(.35f, .8f);
        }
      }
      i++;
    }
  }
  // Whoever goes down lets go of his wallet. Once.
  void loot(int who, bool car) {
    const auto &n = life.npc[who];
    for (int q : looted)
      if (q == n.id + 1) return;
    looted[lootAt++ & 63] = n.id + 1;
    const Look &l = lookOf(who);
    const long amt = who >= NPC_N ? 60 + r.i(90) : l.topT == 4 || l.topT == 3 ? 45 + r.i(110) : 8 + r.i(52);
    vec3 at = heart(who);
    if (car) {
      hero.cash += amt;
      places.earned += amt;
      snd.play(SX_CASH, .4f, 0, 1.25f);
      gDash.hint(fmt("+$%ld", amt), 1.6f);
      fx.burst(at, {0, 2.6f, 0}, 7, 1.6f, {.20f, .42f, .20f}, 1, .07f, Fx::LEAF, 1.6f, 2.2f);
    } else {
      const int k = 2 + r.i(2);
      for (int i = 0; i < k && places.coins.size() < 60; i++) {
        vec3 d = norm(flat(hero.p - at) + flat(r.dir()) * .8f);
        places.coins.push_back({at, d * r.r(.8f, 2.f) + vec3{0, r.r(1.6f, 2.8f), 0}, std::max(1L, amt / k), 0});
      }
    }
  }
  void hits() {
    for (const Event &e : gEvents.last) {
      if (e.type != EV_PED_HIT || e.who < 0 || e.who >= NPC_ALL || !life.npc[e.who].on) continue;
      const bool wheels = e.by != 0 ? e.mag != 6 : hero.riding();
      if (wheels && gTime - carT[e.who] > .5f && e.mag > 2.4f) {  // bullets and fists have done theirs already
        carT[e.who] = gTime;
        vec3 v = e.by == 0 ? hero.v : flat(life.npc[e.who].p - e.p);
        wound(e.who, heart(e.who), norm(flat(v) + vec3{.01f, .1f, 0}), sat((e.mag - 2) / 11), e.mag > 6);
      }
      if (e.by == 0) want.push_back({e.who, life.npc[e.who].id, wheels, .12f});
    }
    for (size_t i = 0; i < want.size();) {  // the wallet falls when he does
      Want &w = want[i];
      const auto &n = life.npc[w.who];
      const bool down = n.on && n.id == w.id && (n.rag >= 0 || (w.who < NPC_N && n.mode == Life::M_DOWN));
      if (down) loot(w.who, w.car);
      if (down || (w.t -= DT) <= 0) {
        want[i] = want.back();
        want.pop_back();
      } else
        i++;
    }
  }
  struct Want {
    int who, id;
    bool car;
    float t;
  };
  std::vector<Want> want;

  // ---- things that blow up ----
  struct Shot {
    int kind, by;
    vec3 p, v;
    float t, spin;
    int bounce;
  };
  std::vector<Shot> shots;
  struct Fire {
    vec3 p;
    float t;
    int by;
  };
  std::vector<Fire> fires;
  struct Torch {
    int who, id;
    float t;
  };
  std::vector<Torch> torches;
  GpuMesh rocket, frag, bottle;
  // by: 0 the player. power 1 is a car's fuel tank.
  void blast(vec3 p, float power, int by) {
    fx.explode(p, power);
    noiseAt(SX_BOOM, p, 1.2f, r.r(.9f, 1.05f));
    gEvents.push(EV_EXPLODE, p, 1, -1, by);
    const float R = 7 + 4 * power;
    for (auto &o : cars.v) {
      if (!o.on) continue;
      vec3 c = o.at({0, o.s().cy, 0}), d = c - p;
      float l = std::max(0.f, len(d) - o.s().half.x * .5f);
      if (l > R) continue;
      const float k = (1 - l / R) * std::min(1.4f, 1700 / o.s().mass) * power;
      if (o.mode != VM_SIM) {
        o.mode = VM_SIM;
        o.lane = -1;
      }
      o.idle = 0;
      vec3 n = norm(d + vec3{0, .8f + l * .3f, 0});
      o.v += n * (8 * k);
      o.w += cross(vec3{0, 1, 0}, n) * (2.2f * k) + r.dir() * k;
      if (!o.wrecked) cars.hurt(o.id, c - norm(d) * o.s().half.z, norm(d), (o.id == hero.veh ? .55f : 1.05f) * k, by);
    }
    W.near(p.x, p.z, 4.5f, [&](int, const Solid &s) {
      if (s.prop >= 0 && !W.props[s.prop].broken && len(W.props[s.prop].p - p) < 4.5f) smash.push_back(s.prop);
      return false;
    });
    for (int q : smash) debris.prop(q, norm(W.props[q].p - p + vec3{0, .4f, 0}) * 7.f, p);
    smash.clear();
  }
  std::vector<int> smash;
  void launch(int weapon, vec3 from, vec3 dir, vec3 to, int by = 0, vec3 carry = {0, 0, 0}) {
    Shot s;
    s.kind = weapon;
    s.by = by;
    s.p = from;
    s.t = 0;
    s.spin = r.r(0, 6);
    s.bounce = 0;
    if (weapon == WP_ROCKET) {
      s.v = norm(dir) * 52.f + carry * .5f;
      noiseAt(SX_BACKFIRE, from, 1, .7f);
      noiseAt(SX_WHOOSH, from, .9f, .8f);
      fx.smoke(from - dir * .8f, dir * -5.f, .6f, .1f, 1.1f);
      fx.flash(from, dir);
    } else {
      vec3 d = to - from;
      float L = len(flat(d));
      if (L > 34) {
        d = d * (34 / L);
        L = 34;
      }
      const float T = clampf(L / 15, .40f, 2.1f);
      s.v = d / T + vec3{0, 4.9f * T, 0};
      noiseAt(SX_SWING, from, .5f, .8f);
    }
    shots.push_back(s);
  }
  // What a flying thing runs into between p and p + d * L: 1 a wall or the ground, 2 a car, 3 somebody. t: how far it gets.
  int meets(vec3 p, vec3 d, float L, int by, float &t, vec3 &n) {
    int sol = -1, car = -1, hit = 0;
    t = W.ray(p, d, L, true, &sol);
    n = {0, 1, 0};
    if (t < L) {
      hit = 1;
      vec3 q = p + d * t;
      if (sol >= 0) {
        const Solid &s = W.sol[sol];
        n = q.y > s.top(0) - .06f && d.y < 0 ? vec3{0, 1, 0} : norm(flat(d) * -1.f);
        if (s.t == SOL_BOX || s.t == SOL_WEDGE) {
          float u, v;
          s.local(q.x, q.z, u, v);
          if (n.y < .5f) n = s.hx - fabsf(u) < s.hz - fabsf(v) ? vec3{s.cs * sgn(u), 0, s.sn * sgn(u)} : vec3{-s.sn * sgn(v), 0, s.cs * sgn(v)};
        }
      }
    }
    const float g = W.ground(p.x + d.x * t, p.z + d.z * t, p.y + .3f).y;
    if (p.y + d.y * t < g + .02f) {
      const float gy = W.ground(p.x, p.z, p.y + .3f).y;
      t = d.y < 0 ? clampf((p.y - gy) / -d.y, 0, t) : 0;
      n = {0, 1, 0};
      hit = 1;
    }
    float u = carsRay(p, d, t, &car, by == 0 && hero.veh >= 0 ? hero.veh : -1);
    if (car >= 0 && u < t) {
      t = u;
      hit = 2;
      n = -d;
    }
    if (police.heli.on && !police.heli.down) {
      const vec3 c = police.heli.p + vec3{0, 1.4f, 0} - p;
      const float a = clampf(dot(c, d), 0, t);
      if (len(c - d * a) < 2.3f) {
        t = a;
        hit = 4;
        n = -d;
      }
    }
    for (int i = 0; i < NPC_ALL; i++)
      if (life.npc[i].on && life.npc[i].rag < 0) {
        vec3 c = life.npc[i].p + vec3{0, .95f, 0} - p;
        float a = clampf(dot(c, d), 0, t);
        vec3 e = c - d * a;
        if (len(flat(e)) < .34f && fabsf(e.y) < .95f && a < t) {
          t = a;
          hit = 3;
          n = -d;
        }
      }
    return hit;
  }
  void flying(float dt) {
    for (size_t i = 0; i < shots.size();) {
      Shot &s = shots[i];
      s.t += dt;
      s.spin += dt * 11;
      if (s.kind != WP_ROCKET) s.v.y -= 9.8f * dt;
      bool gone = false;
      const float L = len(s.v) * dt;
      vec3 d = L > 1e-6f ? s.v * (dt / L) : vec3{0, -1, 0}, n;
      float t = 0;
      int h = L > 1e-6f ? meets(s.p, d, L, s.by, t, n) : 0;
      s.p += d * (h ? std::max(0.f, t - .03f) : L);
      if (waterY(s.p.x, s.p.z) > s.p.y) {
        fx.splash({s.p.x, waterY(s.p.x, s.p.z), s.p.z}, 1.4f);
        gone = true;
        if (s.kind == WP_ROCKET) blast(s.p, .8f, s.by);
      } else if (s.kind == WP_ROCKET) {
        if (fmodf(s.t, .025f) < dt) fx.smoke(s.p - d * .5f, d * -1.5f, .34f, .16f, 1.4f);
        fx.fire(s.p - d * .45f, d * -3.f, .16f, .10f);
        fx.shine(s.p, {3.2f, 1.7f, .6f}, 7, .08f);
        if (h || s.t > 5) {
          blast(s.p, 1.15f, s.by);
          gone = true;
        }
      } else if (s.kind == WP_MOLOTOV) {
        fx.fire(s.p + vec3{0, .14f, 0}, s.v * .2f, .10f, .16f);
        if (h) {
          noiseAt(SX_GLASS, s.p, .9f);
          fx.shards(s.p, {0, 1.5f, 0}, 9);
          kindle(s.p, s.by);
          gone = true;
        }
      } else {
        if (h) {
          const float vn = dot(s.v, n);
          if (vn < 0) s.v = (s.v - n * vn) * .62f - n * (vn * .34f);
          if (++s.bounce < 7 && fabsf(vn) > .6f) noiseAt(SX_CLICK, s.p, .5f, .6f);
          if (n.y > .5f && fabsf(vn) < .8f) s.v = {s.v.x * .96f, std::max(0.f, s.v.y), s.v.z * .96f};
        }
        if (s.t > 2.6f) {
          blast(s.p + vec3{0, .1f, 0}, 1, s.by);
          gone = true;
        }
      }
      if (gone) {
        shots[i] = shots.back();
        shots.pop_back();
      } else
        i++;
    }
  }
  void kindle(vec3 p, int by) {
    p.y = W.ground(p.x, p.z, p.y + .4f).y;
    if (fires.size() > 7) fires.erase(fires.begin());
    fires.push_back({p, 0, by});
    fx.litter(p, 1.6f, .7f, {.03f, .03f, .03f});
    fx.mark(p, {0, 0, 0}, 0, .8f, SF_ASPHALT, 1.9f);
    noiseAt(SX_WHOOSH, p, 1, .6f);
    gEvents.push(EV_SHOT, p, 1, -1, by);
  }
  void alight(int who) {
    const auto &n = life.npc[who];
    for (auto &q : torches)
      if (q.who == who && q.id == n.id) return;
    torches.push_back({who, n.id, 4.2f});
    life.hit(who, heart(who), r.dir() * .8f, .12f);
    if (who < NPC_N) {
      life.npc[who].guts = .5f;
      life.flee(who, n.p + r.dir(), 10);
      life.shout(n, .8f);
    }
  }
  void burning(float dt) {
    for (size_t i = 0; i < fires.size();) {
      Fire &f = fires[i];
      f.t += dt;
      const float k = smooth(0, .4f, f.t) * smooth(10, 7.5f, f.t), R = 1.9f;
      for (int q = fx.rate(11, 34 * k, dt); q > 0; q--) {
        vec3 o = flat(r.dir()) * (R * sqrtf(r.f()));
        fx.fire(f.p + o, {r.r(-.2f, .2f), r.r(.8f, 1.7f), r.r(-.2f, .2f)}, r.r(.22f, .5f), r.r(.35f, .6f));
        if (r.chance(.18f)) fx.smoke(f.p + o + vec3{0, 1.1f, 0}, {0, 1.4f, 0}, .5f, .8f, 1.8f);
      }
      if (fmodf(f.t, .1f) < dt) fx.shine(f.p + vec3{0, .7f, 0}, vec3{3.4f, 1.5f, .4f} * k, 10, .2f);
      if (fmodf(f.t, .25f) < dt && k > .3f) {
        for (int n = 0; n < NPC_ALL; n++)
          if (life.npc[n].on && len(flat(life.npc[n].p - f.p)) < R + .2f && fabsf(life.npc[n].p.y - f.p.y) < 1.5f) alight(n);
        for (auto &c : cars.v)
          if (c.on && !c.wrecked && len(flat(c.p - f.p)) < R + c.s().half.z) c.health = std::max(0.f, c.health - .035f), c.blame = f.by;
        if (hero.veh < 0 && len(flat(hero.p - f.p)) < R && fabsf(hero.p.y - f.p.y) < 1.2f) {
          hero.hurt(.055f);
          player.shake = std::max(player.shake, .08f);
        }
      }
      if (f.t > 10) {
        fires[i] = fires.back();
        fires.pop_back();
      } else
        i++;
    }
    for (size_t i = 0; i < torches.size();) {
      Torch &q = torches[i];
      const auto &n = life.npc[q.who];
      q.t -= dt;
      if (n.on && n.id == q.id) {
        vec3 c = heart(q.who);
        if (fmodf(q.t, .05f) < dt) fx.fire(c + r.dir() * .2f, {0, 1.3f, 0}, r.r(.16f, .30f), .3f);
        if (fmodf(q.t, .9f) < dt) life.hit(q.who, c, r.dir() * .5f, .20f);
      }
      if (q.t <= 0 || !n.on || n.id != q.id) {
        torches[i] = torches.back();
        torches.pop_back();
      } else
        i++;
    }
  }

  // ---- animals ----
  struct Beast {
    enum { DOG, PIGEON };
    enum { ROAM, BOLT, DOWN, HEEL };
    int kind = DOG, st = ROAM, id = 0, owner = -1, ownerId = 0, link = -1;
    vec3 p, v, from;
    float yaw = 0, ph = 0, hp = 1, t = 0, s = 0, lat = 0, sp = 0, limp = 0, bleed = 0, roll = 0, bark = 4;
  };  // BOLT: running from whoever hurt him; DOWN: on his side and in need of a vet; HEEL: on his way back to his master
  std::vector<Beast> beasts;
  float strayT = 2;
  void yelp(vec3 p, float vol = .8f) { noiseAt(SX_BARK, p, vol, r.r(1.5f, 1.9f)); }
  static float dogR(int id) { return .24f + .16f * petSize(id); }
  // The dog on somebody's leash becomes an animal of its own as soon as it is hurt.
  int unleash(int slot) {
    auto &n = life.npc[slot];
    Beast b;
    b.id = n.id;
    b.p = n.pet;
    b.yaw = n.petYaw;
    b.ph = n.petPh;
    b.owner = slot;
    b.ownerId = n.id;
    n.kit &= ~KT_DOG;
    if (beasts.size() > 13) beasts.erase(beasts.begin());
    beasts.push_back(b);
    return (int)beasts.size() - 1;
  }
  int ray(vec3 o, vec3 d, float &t) {
    int best = -1, dog = -1, bird = -1;
    auto ball = [&](vec3 c, float rad) {
      vec3 e = c - o;
      float a = dot(e, d);
      if (a < 0 || a > t || len(e - d * a) > rad) return false;
      t = a;
      return true;
    };
    for (size_t i = 0; i < beasts.size(); i++)
      if (beasts[i].kind == Beast::DOG && ball(beasts[i].p + vec3{0, .3f, 0}, dogR(beasts[i].id))) best = (int)i;
    for (int i = 0; i < NPC_N; i++)
      if (life.npc[i].on && life.npc[i].kit & KT_DOG && life.npc[i].rag < 0 && ball(life.npc[i].pet + vec3{0, .3f, 0}, dogR(life.npc[i].id))) dog = i;
    for (int i = 0; i < BIRD_N; i++)
      if (life.bird[i].st >= 0 && ball(life.bird[i].p + vec3{0, .08f, 0}, .16f)) bird = i;
    return bird >= 0 ? 2000 + bird : dog >= 0 ? 1000 + dog : best;
  }
  int near(vec3 p, vec3 f, float reach) {
    float bd = reach + .3f;
    int o = -1;
    auto see = [&](vec3 q, int id) {
      vec3 d = q - p;
      float l = len(flat(d));
      if (l < bd && fabsf(d.y) < 1 && (l < .3f || dot(norm(flat(d)), f) > .2f)) {
        bd = l;
        o = id;
      }
    };
    for (size_t i = 0; i < beasts.size(); i++) see(beasts[i].p, (int)i);
    for (int i = 0; i < NPC_N; i++)
      if (life.npc[i].on && life.npc[i].kit & KT_DOG && life.npc[i].rag < 0) see(life.npc[i].pet, 1000 + i);
    for (int i = 0; i < BIRD_N; i++)
      if (life.bird[i].st == 0) see(life.bird[i].p, 2000 + i);
    return o;
  }
  void hurt(int i, vec3 at, vec3 dir, float dmg, int by) {
    if (i >= 2000) {
      Bird(i - 2000, dir);
      return;
    }
    if (i >= 1000) i = unleash(i - 1000);
    if (i < 0 || i >= (int)beasts.size()) return;
    Beast &b = beasts[i];
    gore(at, dir, sat(.25f + dmg * .5f));
    yelp(b.p, 1);
    b.hp -= dmg * 1.3f;
    b.bleed = 9;
    b.from = b.p - flat(dir) * 2.f;
    b.v = flat(dir) * std::min(6.f, 1.5f + dmg * 5) + vec3{0, 1.2f, 0};
    b.t = 0;
    b.st = b.hp <= 0 ? Beast::DOWN : Beast::BOLT;
    if (b.st == Beast::DOWN) downs++;
    if (b.owner >= 0 && by == 0) {
      auto &n = life.npc[b.owner];
      if (n.on && n.id == b.ownerId && n.rag < 0) {
        n.say = r.chance(.5f) ? "My DOG! You maniac!" : "Biscuit! NO!";
        n.sayT = 2.6f;
        n.guts = std::max(n.guts, .8f);
        life.shout(n, .7f);
        life.provoke(b.owner, hero.p);
      }
    }
    if (by == 0) life.report(b.p, 30, .4f);
  }
  int downs = 0;
  void Bird(int i, vec3 dir) {
    auto &q = life.bird[i];
    if (q.st < 0) return;
    Beast b;
    b.kind = Beast::PIGEON;
    b.id = i;
    b.p = q.p;
    b.yaw = q.yaw;
    b.hp = 0;
    b.st = Beast::DOWN;
    b.v = flat(dir) * 2.f + vec3{0, 1.5f, 0};
    b.bleed = 1.2f;
    q.st = -1;
    if (beasts.size() > 13) beasts.erase(beasts.begin());
    beasts.push_back(b);
    fx.burst(b.p + vec3{0, .15f, 0}, dir * 1.2f + vec3{0, 1, 0}, 12, 1.4f, {.42f, .45f, .50f}, .95f, .035f, Fx::LEAF, 1.1f, 2.4f);
    gore(b.p + vec3{0, .1f, 0}, dir, .15f);
    noiseAt(SX_PIGEON, b.p, .7f, 1.4f);
  }
  bool runOver(vec3 p, float rad, vec3 &v, int &by) const {
    for (auto &c : cars.v)
      if (c.on && fabsf(c.p.x - p.x) < 7 && fabsf(c.p.z - p.z) < 7 && fabsf(c.p.y - p.y) < 1.5f && len(c.v) > 2.6f) {
        vec3 l = c.local(p);
        if (fabsf(l.x) < c.s().half.x + rad && fabsf(l.z) < c.s().half.z + rad * .6f) {
          v = c.v;
          by = c.driver == DR_PLAYER ? 0 : c.driver;
          return true;
        }
      }
    return false;
  }
  void stroll(Beast &b, float sp, float dt) {
    const auto &l = life.at(b.link);
    vec3 g = life.spot(l, b.s, b.lat), d = flat(g - b.p);
    const float L = len(d);
    b.sp = damp(b.sp, sp * (b.limp > 0 ? .55f : 1.f), 4, dt);
    b.s += b.sp * dt * (L > 2.5f ? .3f : 1.f);
    if (L > .02f) b.p += d * (std::min(b.sp * 1.15f * dt, L) / L);
    if (L > .1f) b.yaw += wrapPi(Life::toYaw(d) - b.yaw) * (1 - expf(-5 * dt));
    if (b.s > l.len) {
      int q = life.choose(false, b.link);
      b.link = q >= 0 ? q : life.net.find(b.p, 30);
      b.s = 0;
    }
  }
  void animals(float dt) {
    if (life.tick % 2 == 0)
      for (int i = 0; i < NPC_N; i++) {
        auto &n = life.npc[i];
        if (!n.on || !(n.kit & KT_DOG) || len(n.pet - hero.p) > 70) continue;
        vec3 v;
        int by = -1;
        if (runOver(n.pet, .22f, v, by)) hurt(1000 + i, n.pet + vec3{0, .3f, 0}, norm(flat(v) + vec3{.01f, 0, 0}), .5f + len(v) * .05f, by);
      }
    for (int i = 0; i < BIRD_N; i++)
      if (life.bird[i].st == 0 && (life.tick + i) % 3 == 0) {
        vec3 v;
        int by = -1;
        if (runOver(life.bird[i].p, .02f, v, by)) Bird(i, norm(flat(v) + vec3{.01f, 0, 0}));
      }
    for (const Event &e : gEvents.last)
      if (e.type == EV_EXPLODE || e.type == EV_SHOT) {
        const float R = e.type == EV_EXPLODE ? 6.5f : 0;
        for (size_t i = 0; i < beasts.size(); i++) {
          Beast &b = beasts[i];
          vec3 d = b.p - e.p;
          float l = len(d);
          if (l < R)
            hurt((int)i, b.p + vec3{0, .3f, 0}, norm(d + vec3{0, .3f, 0}), 1.2f * (1 - l / R) + .2f, e.by);
          else if (l < 26 && b.kind == Beast::DOG && b.st == Beast::ROAM)
            b.st = Beast::BOLT, b.from = e.p, b.t = 0;
        }
        if (R > 0) {
          for (int i = 0; i < NPC_N; i++)
            if (auto &n = life.npc[i]; n.on && n.kit & KT_DOG && len(n.pet - e.p) < R) hurt(1000 + i, n.pet + vec3{0, .3f, 0}, norm(n.pet - e.p + vec3{0, .3f, 0}), .9f, e.by);
          for (int i = 0; i < BIRD_N; i++)
            if (life.bird[i].st >= 0 && len(life.bird[i].p - e.p) < R) Bird(i, norm(life.bird[i].p - e.p + vec3{0, .3f, 0}));
        }
      }
    // a couple of strays are always about
    if ((strayT -= dt) < 0) {
      strayT = 3;
      int own = 0;
      for (auto &b : beasts) own += b.kind == Beast::DOG && b.owner < 0;
      if (own < 2 && beasts.size() < 10) {
        vec3 p = hero.p + yawDir(r.r(0, TAU)) * r.r(24, 60);
        int l = life.net.find(p, 16);
        if (l >= 0 && life.at(l).kind != WalkNet::CROSS && !life.seen(life.at(l).p + life.at(l).d * 2.f)) {
          Beast b;
          b.id = r.i(4000);
          b.link = l;
          b.s = std::min(2.f, life.at(l).len);
          b.lat = r.r(life.at(l).lo, life.at(l).hi);
          b.p = life.spot(life.at(l), b.s, b.lat);
          b.yaw = Life::toYaw(life.at(l).d);
          beasts.push_back(b);
        }
      }
    }
    for (size_t i = 0; i < beasts.size();) {
      Beast &b = beasts[i];
      b.t += dt;
      b.limp -= dt;
      if (len(b.p - hero.p) > 110 || (b.kind == Beast::PIGEON && b.t > 70)) {
        beasts[i] = beasts.back();
        beasts.pop_back();
        continue;
      }
      if (b.bleed > 0) {
        b.bleed -= dt;
        if (fmodf(b.bleed, .5f) < dt) fx.blood(b.p + vec3{r.r(-.08f, .08f), 0, r.r(-.08f, .08f)}, b.st == Beast::DOWN ? .10f + .02f * (9 - b.bleed) : r.r(.02f, .05f), .85f);
      }
      const float g = W.ground(b.p.x, b.p.z, b.p.y + .5f).y;
      if (b.v.y != 0 || b.p.y > g + .02f || len(b.v) > .3f) {  // knocked through the air
        b.v.y -= 9.8f * dt;
        vec3 q = b.p + b.v * dt, n;
        W.collide(q, .15f, .2f, .4f, n);
        b.p = q;
        if (b.p.y <= g) {
          b.p.y = g;
          b.v = {b.v.x * (1 - 5 * dt), 0, b.v.z * (1 - 5 * dt)};
          if (len(b.v) < .3f) b.v = {0, 0, 0};
        }
      }
      vec3 v;
      int by = -1;
      if (b.kind == Beast::DOG && b.t > .6f && runOver(b.p, .2f, v, by)) hurt((int)i, b.p + vec3{0, .3f, 0}, norm(flat(v) + vec3{.01f, 0, 0}), .5f + len(v) * .05f, by);
      if (b.kind == Beast::DOG) {
        b.roll = damp(b.roll, b.st == Beast::DOWN ? 1.f : 0.f, 7, dt);
        if (b.st == Beast::DOWN) {
          b.sp = 0;
          b.ph = 1 + .15f * sinf(b.t * 5);
          if (fmodf(b.t, 3.1f) < dt) noiseAt(SX_BARK, b.p, .22f, 2.1f);
          if (b.t > 60) heal(b);  // licked his wounds long enough
        } else if (b.st == Beast::BOLT) {
          vec3 d = norm(flat(b.p - b.from) + vec3{.01f, 0, 0});
          b.sp = damp(b.sp, b.limp > 0 || b.bleed > 0 ? 3.4f : 6.f, 5, dt);
          vec3 q = b.p + yawDir(b.yaw) * (b.sp * dt), n;
          if (W.collide(q, .2f, .3f, .5f, n)) b.from = q - n * 3.f;
          b.yaw += wrapPi(Life::toYaw(d) - b.yaw) * (1 - expf(-6 * dt));
          b.p = {q.x, b.p.y, q.z};
          if (b.t > 6) {
            b.st = b.owner >= 0 ? Beast::HEEL : Beast::ROAM;
            b.limp = b.bleed > 0 || b.hp < 1 ? 60 : 0;
            b.link = life.net.find(b.p, 34);
            b.s = 0;
            b.t = 0;
          }
        } else if (b.st == Beast::HEEL) {
          auto &n = life.npc[std::max(0, b.owner)];
          if (!n.on || n.id != b.ownerId) {
            b.owner = -1;
            b.st = Beast::ROAM;
            b.link = life.net.find(b.p, 34);
          } else {
            vec3 d = flat(n.p - b.p);
            if (len(d) < 1.3f && n.rag < 0) {
              n.kit |= KT_DOG;
              n.pet = b.p;
              n.petYaw = b.yaw;
              n.petPh = b.ph;
              beasts[i] = beasts.back();
              beasts.pop_back();
              continue;
            }
            b.sp = damp(b.sp, len(d) > 1 ? (b.limp > 0 ? 1.6f : 3.f) : 0, 5, dt);
            b.yaw += wrapPi(Life::toYaw(d) - b.yaw) * (1 - expf(-6 * dt));
            vec3 q = b.p + yawDir(b.yaw) * (b.sp * dt), z;
            W.collide(q, .18f, .3f, .5f, z);
            b.p = {q.x, b.p.y, q.z};
          }
        } else {
          if (b.link < 0) b.link = life.net.find(b.p, 40);
          const bool sniff = fmodf(b.t + b.id, 11) > 8;
          if (b.link >= 0) stroll(b, sniff ? 0 : 1.5f, dt);
          if ((b.bark -= dt) < 0) {
            b.bark = r.r(5, 16);
            if (len(b.p - hero.p) < 22) noiseAt(SX_BARK, b.p, .5f, r.r(.9f, 1.15f));
          }
        }
        b.p.y = damp(b.p.y, W.ground(b.p.x, b.p.z, b.p.y + .5f).y, b.v.y == 0 ? 14 : 0, dt);
        b.ph += b.sp * dt * 7.6f / petSize(b.id);
      } else if (b.t > 45 && b.st == Beast::DOWN)
        heal(b);
      if (b.kind == Beast::PIGEON && b.st == Beast::HEEL) {
        b.p += vec3{cosf(b.yaw) * 3, 3.4f, sinf(b.yaw) * 3} * dt;
        b.ph += dt * 36;
        if (b.t > 8) b.t = 99;
      }
      i++;
    }
  }
  void heal(Beast &b) {
    b.hp = .7f;
    b.t = 0;
    b.bleed = 0;
    b.limp = 25;
    b.st = b.kind == Beast::PIGEON || b.owner >= 0 ? Beast::HEEL : Beast::ROAM;
    b.link = life.net.find(b.p, 34);
    b.s = 0;
  }
  void drawAnimals(MB &b, const View &v) {
    for (auto &q : beasts) {
      const float L = len(q.p - v.eye);
      if (L > 70) continue;
      if (q.kind == Beast::PIGEON) {
        BirdS o;
        o.p = q.p + (q.st == Beast::DOWN ? vec3{0, -.05f, 0} : vec3{0, 0, 0});
        o.yaw = q.yaw;
        o.fly = q.st == Beast::DOWN ? .75f : 1.f;
        o.flap = q.st == Beast::DOWN ? 1.4f + (q.t < 25 ? .35f * sinf(q.t * 21) * (fmodf(q.t, 3) < .7f ? 1.f : 0.f) : 0) : q.ph;
        o.peck = 1;
        pigeon(b, o, q.id, L < 12);
        continue;
      }
      NpcS n;
      n.id = (int16_t)q.id;
      n.pet = q.p;
      n.petYaw = q.yaw;
      n.petPh = q.ph;
      n.phase = 0;
      const float z = petSize(q.id), hop = q.limp > 0 || q.bleed > 0 ? fabsf(sinf(q.ph * .5f)) * .03f : 0;
      mat4 X = mAt(q.p + vec3{0, (.10f * q.roll + hop) * z, 0}, q.yaw) * mQuat(qaxis({1, 0, 0}, q.roll * 1.45f)) * mQuat(qaxis({0, 0, 1}, -hop * 2));
      dog(b, n, L < 14, &X);
      if (q.hp < 1) {
        mat4 k = X;
        for (int i = 0; i < 12; i++) k.m[i] *= z;
        b.X = k;
        b.st = S(0x6a0a0c, M_CLOTH, .35f);
        b.ball({.10f, .47f, .07f}, {.075f, .055f, .035f}, 8, 5);
        b.ball({-.20f, .44f, -.05f}, {.05f, .045f, .04f}, 8, 5);
        b.X = mat4();
      }
      fx.shade(q.p + vec3{0, .02f, 0}, yawDir(q.yaw) * (.36f * z), vec3{-sinf(q.yaw), 0, cosf(q.yaw)} * (.12f * z), .16f, .45f);
    }
  }

  // ---- the ambulance ----
  struct Crew {
    enum { NONE, DRIVE, WORK, HOME, OFF };
    int st = NONE, car = -1;
    uint32_t gen = 0;
    Pilot pilot;
    vec3 to;
    float t = 0, still = 0, jam = 0;
    int med[2] = {-1, -1}, medId[2] = {}, pat[2] = {-1, -1};
    float work[2] = {};
  } amb[2];
  std::vector<uint32_t> livery;  // every ambulance there has been lately, so that a replay paints them too
  GpuMesh dress;
  float callT = 0;
  int saved = 0;
  struct Patient {
    int who, id;
    float t;
    bool taken;
  };
  std::vector<Patient> pats;  // who >= 1000: an animal, id its number
  static bool out(int i) {
    const auto &n = life.npc[i];
    return n.on && n.hp <= 0 && (n.rag >= 0 || n.mode == Life::M_DOWN);
  }
  bool lying(const Patient &p) const {
    if (p.who < 1000) return out(p.who) && life.npc[p.who].id == p.id;
    for (auto &b : beasts)
      if (b.kind == Beast::DOG && b.id == p.id && b.st == Beast::DOWN) return true;
    return false;
  }
  vec3 where(const Patient &p) const {
    if (p.who < 1000) return heart(p.who);
    for (auto &b : beasts)
      if (b.kind == Beast::DOG && b.id == p.id) return b.p;
    return hero.p;
  }
  void census() {
    for (int i = 0; i < NPC_N; i++)
      if (out(i) && len(life.npc[i].p - hero.p) < 160) {
        bool known = false;
        for (auto &p : pats) known |= p.who == i && p.id == life.npc[i].id;
        if (!known) pats.push_back({i, life.npc[i].id, 0, false});
      }
    for (auto &b : beasts)
      if (b.kind == Beast::DOG && b.st == Beast::DOWN) {
        bool known = false;
        for (auto &p : pats) known |= p.who >= 1000 && p.id == b.id;
        if (!known) pats.push_back({1000, b.id, 0, false});
      }
    pats.erase(std::remove_if(pats.begin(), pats.end(), [&](const Patient &p) { return !lying(p); }), pats.end());
  }
  void revive(const Patient &p) {
    saved++;
    if (p.who >= 1000) {
      for (auto &b : beasts)
        if (b.id == p.id && b.kind == Beast::DOG) heal(b);
      return;
    }
    auto &n = life.npc[p.who];
    n.hp = .7f;
    n.by = -1;
    n.mood = false;
    n.car = -1;
    n.downT = 20;
    if (n.rag >= 0) life.rag[n.rag].t = std::max(life.rag[n.rag].t, 1.f);
    for (size_t i = 0; i < bleeds.size(); i++)
      if (bleeds[i].slot == p.who) bleeds[i].left = 0;
    for (auto &w : wounds)
      if (w.id == n.id) w.size *= .55f;  // cleaned and bandaged
  }
  bool spawn(Crew &c, vec3 at) {
    vec3 p;
    float yaw = 0;
    const vec3 keep = police.last;
    bool ok = police.spot(55, 110, 0, p, yaw) || police.spot(45, 170, 0, p, yaw);
    police.last = keep;
    if (!ok) return false;
    while (((cars.gens + 1) * 2654435761u) >> 17 & 3) cars.gens++;  // a van without a plumber's name on it
    int i = cars.spawn(VK_VAN, p, yaw, VM_SIM, rgb(0xf0f0ea));
    if (i < 0) return false;
    Vehicle &v = cars.v[i];
    v.driver = DR_CIVIL;
    v.mission = v.engine = v.siren = true;
    v.v = v.fwd() * 11;
    for (float &w : v.wv) w = 11 / v.s().wheelR;
    c = Crew();
    c.st = Crew::DRIVE;
    c.car = i;
    c.gen = v.gen;
    c.to = at;
    float s;
    if (int l = gMap.nearest(at, &s, {0, 0, 0}, false, 90); l >= 0) c.to = gMap.at(l, std::max(0.f, s - 7));
    livery.push_back(v.gen);
    if (livery.size() > 24) livery.erase(livery.begin());
    return true;
  }
  static Look medicLook(Rng &r) {
    Look l = roleLook(RL_NURSE, r);
    l.topT = 2;
    l.top = rgb(0xf0f0ea);
    l.top2 = rgb(0xd83a1c);
    l.longS = true;
    l.pants = rgb(0x1c2a4a);
    l.shoeT = 1;
    l.shoe = rgb(0x141416);
    l.wear = WR_VEST | WR_BADGE | WR_BELT;
    l.hatT = 2;
    l.hat = rgb(0x1c2a4a);
    return l;
  }
  void crewStep(Crew &c, float dt) {
    if (c.st == Crew::NONE) return;
    Vehicle &v = cars.v[c.car];
    auto fire = [&] {
      for (int k = 0; k < 2; k++)
        if (c.med[k] >= 0 && life.npc[c.med[k]].on && life.npc[c.med[k]].id == c.medId[k]) life.release(c.med[k]);
      for (auto &p : pats) p.taken = false;
      c.st = Crew::NONE;
    };
    if (!v.on || v.gen != c.gen) {
      fire();
      return;
    }
    c.t += dt;
    const float D = len(flat(v.p - c.to)), sp = len(v.v);
    if (c.st != Crew::OFF && c.st != Crew::HOME && (v.wrecked || v.driver == DR_PLAYER || v.health < .1f || v.up().y < .3f)) {
      if (v.driver == DR_CIVIL) v.driver = DR_NONE;
      if (c.st == Crew::DRIVE) c.st = Crew::NONE;  // nobody is coming. The next call sends another one
      if (c.st == Crew::NONE) {
        v.siren = v.mission = false;
        return;
      }
    }
    if (c.st == Crew::DRIVE) {
      float near_ = 1e9f;
      for (auto &p : pats) near_ = std::min(near_, len(flat(where(p) - v.p)));
      c.still = sp < 1.2f ? c.still + dt : 0;
      const bool there = near_ < 13 || D < 9 || (D < 42 && c.still > 2) || c.still > 7;
      if (pats.empty() && c.t > 4) {
        c.st = Crew::OFF;
        c.t = 0;
        return;
      }
      if (there) {
        v.in = VehCtl();
        v.in.brk = 1;
        if (sp < .8f) {
          c.st = Crew::WORK;
          c.t = 0;
          v.in.hand = true;
          v.engine = true;
          v.door = .9f;
          noiseAt(SX_DOOR, v.p, .8f);
          for (int k = 0; k < 2; k++) {
            vec3 q = v.at({k ? 1.0f : -v.s().half.x - .7f, 0, k ? -1.6f : 0});
            q.y = W.ground(q.x, q.z, v.p.y + .6f).y;
            c.med[k] = life.hire(medicLook(r), q, v.yaw() + PI);
            if (c.med[k] >= 0) {
              c.medId[k] = life.npc[c.med[k]].id;
              life.npc[c.med[k]].hp = 4;
            }
            c.pat[k] = -1;
          }
        }
        return;
      }
      if (c.still > 4 && c.jam <= 0 && unseen(v.p, 40)) {  // hopelessly stuck round the corner
        vec3 p;
        float yaw;
        if (police.spot(40, 90, 0, p, yaw)) {
          v.p = p;
          v.q = qaxis({0, 1, 0}, -yaw);
          v.v = v.fwd() * 9;
          c.pilot.reset();
          c.jam = 6;
          c.still = 0;
        }
      }
      c.jam -= dt;
      v.in = c.pilot.drive(v, c.to, {0, 0, 0}, std::min(23.f, 5 + D * .4f), true, dt);
      return;
    }
    if (c.st == Crew::WORK || c.st == Crew::HOME) {
      if (v.driver == DR_CIVIL) {
        v.in = VehCtl();
        v.in.brk = 1;
        v.in.hand = true;
      }
      int busy = 0;
      for (int k = 0; k < 2; k++) {
        const int m = c.med[k];
        if (m < 0 || !life.npc[m].on || life.npc[m].id != c.medId[k]) {
          c.med[k] = -1;
          continue;
        }
        auto &n = life.npc[m];
        if (n.rag >= 0 || n.mode != Life::M_PUPPET) {
          n.hp = std::max(n.hp, .5f);
          busy++;
          continue;
        }
        n.pose = PK_NONE;
        int pi = -1;
        for (size_t q = 0; q < pats.size(); q++)
          if (pats[q].who * 4096 + pats[q].id == c.pat[k]) pi = (int)q;
        if (pi < 0 && c.st == Crew::WORK) {
          float bd = 60;
          for (size_t q = 0; q < pats.size(); q++) {
            float l = len(flat(where(pats[q]) - n.p)) + (pats[q].taken ? 25 : 0);
            if (l < bd) {
              bd = l;
              pi = (int)q;
            }
          }
          c.pat[k] = -1;
          c.work[k] = 0;
          if (pi >= 0) {
            c.pat[k] = pats[pi].who * 4096 + pats[pi].id;
            pats[pi].taken = true;
          }
        }
        if (pi < 0) {  // back to the van
          vec3 q = v.at({k ? 1.0f : -v.s().half.x - .5f, 0, k ? -1.5f : 0});
          if (len(flat(q - n.p)) > .9f && c.t < 60) {
            walk(n, q, 2.2f, dt);
            busy++;
          } else {
            n.v = {0, 0, 0};
            if (c.st == Crew::HOME) {
              life.drop(m);
              c.med[k] = -1;
              noiseAt(SX_DOOR, v.p, .6f);
            }
          }
          continue;
        }
        busy++;
        vec3 at = where(pats[pi]), d = flat(at - n.p);
        const float L = len(d);
        vec3 side{-d.z, 0, d.x};
        if (L > (k ? .85f : .75f)) {
          walk(n, at + norm(side) * (pats[pi].taken && k ? .3f : 0.f), L > 5 ? 4.4f : 2.4f, dt);
          c.work[k] = std::max(0.f, c.work[k]);
        } else {
          n.v = {0, 0, 0};
          n.yaw = lerpAng(n.yaw, Life::toYaw(d), 1 - expf(-9 * dt));
          n.pose = PK_AIM;
          n.a = -.95f + .10f * sinf(c.work[k] * 7);
          n.b = .1f;
          n.cheer = 1;
          if (c.work[k] == 0) {
            static const char *say[] = {"Stay with me.", "You're gonna be fine.", "On three. One, two...", "Pulse is good.", "Don't sit up yet."};
            static const char *vet[] = {"Who's a good boy? You are.", "Easy, pup. Easy.", "I'm a paramedic, not a vet. Hold still."};
            n.say = pats[pi].who >= 1000 ? vet[r.i(3)] : say[r.i(5)];
            n.sayT = 2.4f;
          }
          c.work[k] += dt;
          if (c.work[k] > 4.2f) {
            revive(pats[pi]);
            pats.erase(pats.begin() + pi);
            c.pat[k] = -1;
            c.work[k] = 0;
          }
        }
      }
      if (c.st == Crew::WORK && pats.empty() && c.t > 3) {
        c.st = Crew::HOME;
        c.t = 0;
        v.siren = false;
      }
      if ((c.st == Crew::HOME && busy == 0 && c.med[0] < 0 && c.med[1] < 0) || c.t > 75) {
        if (c.t > 75) fire();
        c.st = Crew::OFF;
        c.t = 0;
        v.door = 0;
        c.pilot.reset();
        v.siren = false;
        noiseAt(SX_DOOR, v.p, .7f);
      }
      return;
    }
    // off to the next one
    if (v.driver != DR_CIVIL || v.wrecked) {
      v.mission = false;
      c.st = Crew::NONE;
      return;
    }
    if (len(v.p - hero.p) > 60 && unseen(v.p, 50)) {
      cars.remove(c.car);
      c.st = Crew::NONE;
      return;
    }
    if ((c.jam -= dt) <= 0) {
      c.jam = 30;
      static std::vector<int> ln;
      gMap.around(v.p + yawDir(v.yaw()) * 200.f, 80, ln);
      if (!ln.empty()) {
        int l = ln[(size_t)r.i((int)ln.size())];
        c.to = gMap.at(l, gMap.lane[l].len * .5f);
      }
    }
    v.in = c.pilot.drive(v, c.to, {0, 0, 0}, 13, false, dt);
  }
  // One step of somebody else's legs towards a place, round cars and along walls.
  static void walk(Life::Npc &n, vec3 to, float sp, float dt) {
    vec3 d = flat(to - n.p);
    const float L = len(d);
    if (L < .02f) {
      n.v = {0, 0, 0};
      return;
    }
    d = d / L;
    sp = std::min(sp, L * 3 + .3f);
    vec3 q = n.p + d * (sp * dt), z;
    W.collide(q, .25f, .35f, 1.5f, z);
    const vec3 q1 = police.outOfCars(q, .27f);
    if (len(flat(q1 - q)) > .001f) {  // a car in the way: along its side
      vec3 o = norm(flat(q1 - q)), s{-o.z, 0, o.x};
      if (dot(s, d) < 0) s = -s;
      q = q1 + s * (sp * .8f * dt);
    }
    n.v = flat(q - n.p) / dt;
    if (len(n.v) > sp * 1.2f) n.v = norm(n.v) * sp;
    n.p.x = q.x;
    n.p.z = q.z;
    n.p.y = damp(n.p.y, W.ground(q.x, q.z, n.p.y + .5f).y, 18, dt);
    if (len(n.v) > .2f) n.yaw = lerpAng(n.yaw, Life::toYaw(n.v), 1 - expf(-9 * dt));
  }
  void ambulances(float dt) {
    if (life.tick % 20 == 0) census();
    for (auto &p : pats) p.t += dt;
    callT -= dt;
    float waiting = 0;
    vec3 at;
    for (auto &p : pats)
      if (!p.taken && p.t > waiting) {
        waiting = p.t;
        at = where(p);
      }
    int on = 0;
    for (auto &c : amb) on += c.st == Crew::DRIVE || c.st == Crew::WORK;
    if (waiting > (on ? 14 : 2.5f) && callT <= 0 && on < 2) {
      callT = 3;
      for (auto &c : amb)
        if (c.st == Crew::NONE) {
          if (spawn(c, at)) {
            callT = 12;
            if (!on) gDash.talk("DISPATCH", r.chance(.5f) ? "Ambulance is rolling. Two minutes out." : "EMS responding. Keep the street clear.", 2.6f);
          }
          break;
        }
    }
    for (auto &p : pats)
      if (p.t > 80) {  // no road leads here: he comes round by himself
        revive(p);
        p.t = -30;
      }
    for (auto &c : amb) {
      crewStep(c, dt);
      if (c.st == Crew::DRIVE || c.st == Crew::WORK) gDash.blip(cars.v[c.car].p, 0xff5a4a, BI_HOSPITAL);
    }
  }
  void makeDress() {
    Mesh t;
    MB m(&t);
    const VehSpec &sp = VEH[VK_VAN];
    const float z = sp.half.z + .035f, y = sp.cy;
    const int NX = 10;
    auto panel = [&](float s, float x0, float x1, float y0, float y1, vec4 u, bool sign) {
      for (int i = 0; i < NX; i++) {
        const float a = (float)i / NX, b = (float)(i + 1) / NX;
        auto P = [&](float k, float q) { return vec3{lerp(x0, x1, s > 0 ? k : 1 - k), q, z * s}; };
        if (sign)
          m.quadUV(P(a, y0), P(b, y0), P(b, y1), P(a, y1), {lerp(u.x, u.z, a), u.y, lerp(u.x, u.z, b), u.w});
        else
          m.quad(P(a, y0), P(b, y0), P(b, y1), P(a, y1));
      }
    };
    for (float s : {-1.f, 1.f}) {
      m.st = S(0xd8341c, M_CARPAINT, .35f);
      panel(s, -2.55f, .55f, y - .16f, y - .02f, {}, false);
      m.st = S(0x1c3a8a, M_CARPAINT, .35f);
      panel(s, -2.55f, .55f, y - .24f, y - .185f, {}, false);
      m.st = S(0xffffff, M_SIGN, .45f, .15f);
      panel(s, -2.35f, .15f, y + .12f, y + .56f, tAmbulance, true);
    }
    m.st = S(0xffffff, M_SIGN, .45f, .15f);
    m.quadUV({-sp.half.x - .03f, y + .02f, -.62f}, {-sp.half.x - .03f, y + .02f, .62f}, {-sp.half.x - .03f, y + .26f, .62f}, {-sp.half.x - .03f, y + .26f, -.62f}, tAmbulance);
    dress.upload(t);
  }
  void drawAmbulances(MB &b, const Snap &s, const View &v) {
    for (int i = 0; i < VEH_MAX; i++) {
      const VehS &o = s.veh_[i];
      if (o.kind != VK_VAN || o.burn > .5f || std::find(livery.begin(), livery.end(), o.gen) == livery.end()) continue;
      const float D = len(o.p - v.eye);
      if (D > 240) continue;
      mat4 X = mTrans(o.p) * mQuat(o.q);
      const vec3 *dn = o.dent >= 0 ? gDents.d[o.dent].d : nullptr;
      const VehSpec &sp = VEH[VK_VAN];
      R.inst(&dress, X, {1, 1, 1, 0}, dn && D < 90 ? R.defRow(sp.half, sp.cy, dn) : -1);
      const float x = .35f, top = sp.cy + sp.half.y - .07f, blink = fmodf(s.t * 2.4f + i * .37f, 1.f);
      const bool on = o.lights & VL_SIREN;
      b.X = X;
      b.st = S(0xe8e8e2, M_METAL, .5f, 0, .1f);
      b.box({x, top + .05f, 0}, {.15f, .045f, .66f});
      for (float z : {-1.f, 0.f, 1.f}) {
        const bool lit = on && (z != 0 || blink < .18f);
        b.st = S(z == 0 ? 0xffffff : 0xff2418, lit ? M_GLOW : M_PLAIN, .3f, lit ? z == 0 ? 1.6f : .30f : 0);
        b.box({x, top + .13f, z * .42f}, {.12f, .055f, .18f});
      }
      b.X = mat4();
      if (on) SirenBar::run(o.p + qrot(o.q, vec3{x, top + .13f, 0}), o.q, .42f, s.t, i * 29, false, gEnv.night(), D < 90);
    }
  }

  // ---- all of it ----
  void init() {
    Mesh m;
    MB b(&m);
    b.st = S(0x4a5a34, M_PAINT, .5f);
    b.cyl({-.32f, 0, 0}, {.20f, 0, 0}, .05f, .05f, 12);
    b.st = S(0x9a2a1c, M_PAINT, .45f);
    b.cyl({.20f, 0, 0}, {.42f, 0, 0}, .05f, .008f, 12);
    b.st = S(0x2a2c30, M_METAL, .5f);
    for (int i = 0; i < 4; i++) {
      float a = TAU * i / 4 + .78f;
      vec3 o{0, cosf(a), sinf(a)};
      b.quad(vec3{-.32f, 0, 0} + o * .05f, vec3{-.36f, 0, 0} + o * .13f, vec3{-.26f, 0, 0} + o * .13f, vec3{-.16f, 0, 0} + o * .05f);
      b.quad(vec3{-.16f, 0, 0} + o * .05f, vec3{-.26f, 0, 0} + o * .13f, vec3{-.36f, 0, 0} + o * .13f, vec3{-.32f, 0, 0} + o * .05f);
    }
    rocket.upload(m);
    makeDress();
  }
  void step(float dt) {
    hits();
    bleeding(dt);
    flying(dt);
    burning(dt);
    animals(dt);
    ambulances(dt);
  }
  void draw(MB &b, const Snap &s, const View &v) {
    if (!player.gun[WP_BAT].n) player.makeGuns();
    if (!replay.on) {
      for (auto &q : shots) {
        const vec3 d = norm(q.v + vec3{1e-4f, 0, 0});
        if (q.kind == WP_ROCKET)
          R.inst(&rocket, mTrans(q.p) * mQuat(qbasis(d, fabsf(d.y) > .95f ? vec3{1, 0, 0} : vec3{0, 1, 0})));
        else
          R.inst(&player.gun[q.kind], mTrans(q.p) * mQuat(qaxis(norm(vec3{.3f, .2f, 1}), q.bounce > 5 ? 1.4f : q.spin)));
      }
      drawAnimals(b, v);
    }
    for (auto &w : wounds) {  // stains on clothes
      if (s.t < w.t) continue;
      for (int i = 0; i < NPC_ALL; i++) {
        const NpcS &o = s.npc[i];
        if (o.id != w.id || len(o.p - v.eye) > 26) continue;
        const Look &l = i < NPC_N ? gWardrobe[o.look] : police.faces[o.id & 63];
        const Skel k = i < NPC_N ? personSkel(o, l, s) : npcSkel(o, l, s);
        const vec3 *j = k.j;
        vec3 up = w.joint == J_HEAD ? j[J_HEAD] - j[J_NECK] : w.joint == J_KNL ? j[J_HIPL] - j[J_KNL] : w.joint == J_KNR ? j[J_HIPR] - j[J_KNR] : j[J_CHEST] - j[J_PELVIS];
        up = norm(up);
        vec3 rt = norm(j[J_SHR] - j[J_SHL]), f = norm(cross(up, rt)), n = norm(f * w.n.x + rt * w.n.z);
        const float rad = w.joint == J_HEAD ? .085f : w.joint == J_CHEST ? .125f + .02f * l.bulk + .05f * l.belly : w.joint == J_PELVIS ? .125f + .06f * l.belly : .062f * l.baggy;
        b.X = mTrans(j[w.joint] + up * (w.off.y + (w.joint == J_CHEST ? -.04f : .03f)) + n * rad) * mQuat(qbasis(n, up));
        b.st = S(0x6a0708, M_CLOTH, .28f);
        b.ball({0, 0, 0}, {.022f, w.size, w.size * .85f}, 9, 6);
        b.st = S(0x4c0406, M_CLOTH, .25f);
        b.ball({0, -w.size * .7f, 0}, {.016f, w.size * .9f, w.size * .32f}, 7, 5);
        b.X = mat4();
        break;
      }
    }
    drawAmbulances(b, s, v);
  }
};
static Mayhem mayhem;
static void gWound(int who, vec3 at, vec3 dir, float dmg, bool cut) { mayhem.wound(who, at, dir, dmg, cut); }
static void gLaunch(int weapon, vec3 from, vec3 dir, vec3 to) { mayhem.launch(weapon, from, dir, to); }
static int gBeastRay(vec3 o, vec3 d, float &t) { return mayhem.ray(o, d, t); }
static void gBeastHit(int i, vec3 at, vec3 dir, float dmg, int by) { mayhem.hurt(i, at, dir, dmg, by); }
static int gBeastNear(vec3 p, vec3 dir, float reach) { return mayhem.near(p, dir, reach); }
