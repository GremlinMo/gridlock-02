// Everything added to the city since its first edition is held together here: Game calls extras.init, keys, early, step, draw and paint.
#pragma once
#define GRIDLOCK_EXTRAS
#include "gridlock_mayhem.hpp"
#include "gridlock_shops.hpp"
#include "gridlock_heli.hpp"
#include "gridlock_downhill.hpp"
#include "gridlock_spots.hpp"
#include "gridlock_town.hpp"
#include "gridlock_talk.hpp"

struct Extras {
  void init() {
    mayhem.init();
    shops.init();
    choppers.init();
    town.init();
    gridvoice::engine.start();
#ifndef GRIDLOCK_DEV
    talk.r = Rng((unsigned)time(nullptr));  // tests repeat themselves, the street does not
#endif
  }
  bool ui() const { return shops.ui() || town.ui() || ramps.on; }
  bool menu() const { return shops.menu.on || town.phone; }
  bool building() const { return ramps.on; }
  bool teases() const { return talk.offers() || spots.near_ >= 0 || missions.failT > 0; }  // D-pad left means T just now, not the music
  static void strip(Input &in) { Ramps::strip(in); }
  float pace() const { return town.pace(); }
  void snap(GLuint fb, int pw, int ph) { town.snap(fb, pw, ph); }
  bool jamming() const { return shops.jam.on; }
  bool keys(const Input &in) {
    if (shops.keys(in)) return true;
    if (shops.ui()) return false;
    if (ramps.on || in.hit[K_BUILD]) return ramps.keys(in);
    return town.keys(in) || choppers.keys(in);
  }  // true: the keys are taken, the player gets none this tick
  void early(const Input &in, float dt) { shops.step(in, dt); }  // before the jobs, which clear what was pressed
  void step(const Input &in, float dt) {
    (void)in;
    mayhem.step(dt);
    choppers.step(dt);
    downhill.step(dt);
    ramps.step(dt);
    spots.step(in, dt);
    town.step(in, dt);
    talk.step(in, dt);
    voices_.want = gVoiceWant;
    voices_.step(dt);
  }
  void draw(MB &b, const Snap &s, const View &v) {
    static const vec4 *const print[] = {nullptr, &tBijanTee, &tBijanTeeW, &tBijanTee};
    gHeroPrint = print[gShirt & 3];
    shops.draw(b, s, v);
    mayhem.draw(b, s, v);
    choppers.draw(b, s, v);
    ramps.draw(b, v);
    spots.draw(b, v);
    town.draw(b, v);
    gWeather.draw(b, v);
  }
  void write(Snap &s) const { choppers.write(s); }
  void paint(GLuint fb, int pw, int ph) {
    shops.paint(fb, pw, ph);
    choppers.paint(fb, pw, ph);
    downhill.paint(fb, pw, ph);
    ink.begin(fb, pw, ph);
    spots.paint();
    ramps.paint();
    town.paint(0);
    if (!town.ui() && !gFinder) talk.paint();
    ink.flush();
  }
};
static Extras extras;
static void gShopShot(vec3 o, vec3 d, float t, float dmg, int by) { shops.shot(o, d, t, dmg, by); }
static float gShopRay(vec3 o, vec3 d, float L) { return shops.look(o, d, L); }
static bool gBlocksLens(vec3 p, vec3 eye, vec3 him) {
  if (shops.at < 0) return false;
  const vec3 d = flat(p - eye), e = flat(him - eye);
  const float l = len(d), L = len(e);
  if (eye.y > p.y + 2.15f || len(flat(p - him)) < .02f) return false;
  if (l < .95f) return true;
  if (L < .3f || l > std::min(L - .25f, 2.0f)) return false;
  const float k = dot(d, e) / L;
  return k > 0 && len(d - e * (k / L)) < .30f;
}
static bool gShopBash(vec3 p, vec3 dir, float reach, float dmg) { return town.bash(p, dir, reach, dmg) || shops.bash(p, dir, reach, dmg); }
static float gStrength() { return town.power; }
static void gStreetMarks(std::vector<Blip> &b) {
  for (auto &q : Spots::list())
    if (&q != &Spots::list()[0]) b.push_back({q.p, 0xffb030, BI_SKATE, false, q.name});
  for (auto &q : Town::yards()) b.push_back({q.p, 0xff8a3a, BI_HOOP, false, q.name});
  for (auto &q : Town::piers()) b.push_back({q.p, 0x6ac0f0, BI_FISH, false, q.name});
}
static void gStreetPut(float *a, float *ramp) {
  const float v[] = {1, (float)town.fans, (float)town.outfit, (float)town.hoopBest, (float)town.fishBest, (float)town.fishN, (float)town.shots, town.power, roundf(town.focus * 20) / 20, (float)spots.slamBest, (float)spots.wins, downhill.best[0], downhill.best[1]};
  const int n = (int)(sizeof v / sizeof *v);
  for (int i = 0; i < n; i++) a[i] = v[i];
  for (int i = 0; i < 6; i++) a[n + i] = (float)spots.tier[i];
  a[n + 6] = gVoiceWant ? 0.f : 1.f;
  a[n + 7] = (float)Player::aimHelp;
  a[n + 8] = gfx.on(Gfx::LENS) ? 0.f : 1.f;
  for (size_t i = 0; i < ramps.all.size() && i < 24; i++) {
    const auto &o = ramps.all[i];
    const float q[] = {(float)o.kind + 1, o.p.x, o.p.y, o.p.z, o.yaw};
    for (int k = 0; k < 5; k++) ramp[i * 5 + k] = q[k];
  }
}
static void gStreetGet(const float *a, const float *ramp) {
  ramps.clear();
  const bool have = a[0] > 0;
  town.fans = have ? (int)a[1] : 12;
  town.was.told = false;  // what the save brings along is no news: nobody posts his old record again
  town.hoopBest = (int)a[3];
  town.fishBest = (int)a[4];
  town.fishN = (int)a[5];
  town.shots = (int)a[6];
  town.power = sat(a[7]);
  town.focus = have ? sat(a[8]) : .6f;
  spots.slamBest = (long)a[9];
  spots.wins = std::max(0, (int)a[10]);
  downhill.best[0] = std::max(0.f, a[11]);
  downhill.best[1] = std::max(0.f, a[12]);
  for (int i = 0; i < 6; i++) spots.tier[i] = std::max(0, std::min(3, (int)a[13 + i]));
  gVoiceWant = a[19] < .5f;
  Player::aimHelp = std::max(0, std::min(2, (int)a[20]));
  town.wear(have ? (int)a[2] : 0);
  for (int i = 0; i < 24; i++)
    if (const int k = (int)ramp[i * 5] - 1; k >= 0 && k < Ramps::KINDS) ramps.put(k, {ramp[i * 5 + 1], ramp[i * 5 + 2], ramp[i * 5 + 3]}, ramp[i * 5 + 4]);
}
static void gExtraPut(long &bank, int &shirt, int &beanie) { bank = shops.bank, shirt = gShirt, beanie = gBeanie; }
static void gExtraGet(long bank, int shirt, int beanie) {
  shops.bank = bank;
  gShirt = shirt;
  gBeanie = beanie != 0;
  if (gShirt || gBeanie) Shops::wear();
}

#ifdef GRIDLOCK_DEV
// Test commands: do name [n]
static bool devDo(const std::string &w, float n) {
  static Rng r(5);
  const vec3 f = yawDir(hero.yaw), s{-f.z, 0, f.x};
  if (w == "people" || w == "dogs") {  // n of them in a row in front of him
    for (int i = 0; i < (int)n; i++) {
      vec3 p = hero.p + f * (w == "dogs" ? 3.f : 4.f) + s * ((i - (n - 1) * .5f) * 1.6f);
      p.y = W.ground(p.x, p.z, p.y + 1).y;
      int k = life.hire(randomLook(r), p, hero.yaw + PI);
      if (k < 0) continue;
      auto &q = life.npc[k];
      if (w == "dogs") {
        q.puppet = false;
        q.kit = KT_DOG;
        q.mode = Life::M_STAND;
        q.home = q.goal = q.p;
        q.pet = q.p - f * 1.2f;
        q.want = 0;
      }
    }
    return true;
  }
  if (w == "voices") {  // what is being said, and how it went
    fprintf(stderr, "  voices: state %d men %d women %d | said %ld late %ld now %d | talks %d kind %d rude %d fights %d gifts %d | stage %d turn %d who %d chat %d near %d offers %d duo %d fans %d\n",
            (int)gridvoice::engine.state, (int)gridvoice::engine.men, (int)gridvoice::engine.women, voices_.said, voices_.late, voices_.busy(), talk.talks, talk.kind_, talk.rudes, talk.fights,
            talk.gifts, talk.stage, talk.turn, talk.who, talk.cur, talk.near_, talk.offers(), talk.duo.a, town.fans);
    for (auto &l : voices_.line)
      if (l.on) fprintf(stderr, "    %d: \"%s\" %.1f of %.1f s\n", l.who, l.say, l.t, l.dur);
    if (talk.mine[0]) fprintf(stderr, "    E \"%s\"  T \"%s\"\n", talk.mine[0], talk.mine[1]);
    return true;
  }
  if (w == "meet") {  // stand two metres in front of the nearest person who has time; n: how brave he is
    int b = -1;
    float bd = 1e9f;
    const bool bench = n >= 10;
    for (int i = 0; i < NPC_N; i++)
      if (life.npc[i].on && Talk::fine(i) && (bench ? life.npc[i].mode == Life::M_SIT : life.npc[i].mode == Life::M_WALK && life.npc[i].mate < 0) && len(life.npc[i].p - hero.p) < bd) bd = len(life.npc[i].p - hero.p), b = i;
    if (b < 0) return fprintf(stderr, "  nobody\n"), true;
    auto &q = life.npc[b];
    if (!bench) q.guts = n;
    const vec3 d = yawDir(q.yaw);
    player.toFoot(q.p + d * 2.3f, wrapPi(q.yaw + PI));
    hero.p.y = W.ground(hero.p.x, hero.p.z, q.p.y + 1).y;
    mcam.yaw = cam.yaw = hero.yaw;
    talk.openT = 99;
    return true;
  }
  if (w == "hello") {  // the nearest person begins, with conversation n
    int b = -1;
    float bd = 1e9f;
    for (int i = 0; i < NPC_N; i++)
      if (life.npc[i].on && Talk::fine(i) && len(life.npc[i].p - hero.p) < bd) bd = len(life.npc[i].p - hero.p), b = i;
    int c = (int)n;
    while (c < CHATS_N && !CHATS[c].open) c++;
    if (b >= 0) talk.end(), talk.hello(b, n > 0 ? c % CHATS_N : talk.choose(b, true));
    return true;
  }
  if (w == "gift") {  // a conversation that ends well and brings gift n
    int b = -1;
    float bd = 1e9f;
    for (int i = 0; i < NPC_N; i++)
      if (life.npc[i].on && Talk::fine(i) && len(life.npc[i].p - hero.p) < bd) bd = len(life.npc[i].p - hero.p), b = i;
    for (int c = 0; c < CHATS_N && b >= 0; c++)
      if (CHATS[c].gift == (int)n && !CHATS[c].open) {
        talk.end();
        talk.take(b, c, Talk::MORE);
        talk.gift = (int)n;
        const long cash = hero.cash;
        const float hp = hero.hp, fo = town.focus;
        const int fans = town.fans;
        const bool pin = gDash.pinOn;
        for (int k = 0; k < 12 && talk.gifts == 0; k++) talk.give();
        fprintf(stderr, "  gift %d: cash %+ld hp %+.2f focus %+.2f fans %+d pin %d>%d  '%s'\n", (int)n, hero.cash - cash, hero.hp - hp, town.focus - fo, town.fans - fans, pin, gDash.pinOn, gDash.tip.c_str());
        talk.gifts = 0;
        talk.end();
        return true;
      }
    fprintf(stderr, "  nobody or no such gift\n");
    return true;
  }
  if (w == "openers") {
    talk.openT = n;
    return true;
  }
  if (w == "gossip") {
    talk.gossipT = 0;
    return true;
  }
  if (w == "voiceoff") {
    gVoiceWant = n < .5f;
    return true;
  }
  if (w == "flat") {  // looks for level, empty ground off the road for the ball court, within n metres
    const vec3 c = hero.p;
    int found = 0;
    for (float R0 = 0; R0 < n && found < 10; R0 += 6)
      for (int k = 0; k < 24 && found < 10; k++) {
        const vec3 q = c + vec3{cosf(TAU * k / 24) * R0, 0, sinf(TAU * k / 24) * R0};
        for (float yaw : {0.f, PI / 2, PI, -PI / 2}) {
          const vec3 F = yawDir(yaw), S_{-F.z, 0, F.x};
          const float y = W.ground(q.x, q.z, c.y + 3).y;
          bool ok = true;
          for (float u = -1.4f; u <= 9.6f && ok; u += .9f)
            for (float v = -7.8f; v <= 7.8f && ok; v += .9f) {
              vec3 t = q + F * u + S_ * v, nn;
              t.y = y;
              const Ground g = W.ground(t.x, t.z, y + 1);
              ok = fabsf(g.y - y) < .03f && g.surf != SF_GRASS && g.surf != SF_DIRT && !W.collide(t, .5f, .1f, 3, nn) && gMap.nearest(t, nullptr, {0, 0, 0}, true, 7) < 0 && y > waterY(t.x, t.z) + .1f;
            }
          if (ok) {
            printf("  flat at %.1f %.2f %.1f yaw %.2f, %.0f m off\n", q.x, y, q.z, yaw, R0);
            found++;
            break;
          }
        }
      }
    printf("  %d found\n", found);
    fflush(stdout);
    return true;
  }
  if (w == "reach") {  // can he walk from here to the courts?
    const vec3 c = hero.p;
    const int R0 = (int)n, D = 2 * R0 + 1;
    std::vector<float> h((size_t)D * D, -999);
    std::deque<std::pair<int, int>> q{{R0, R0}};
    h[(size_t)R0 * D + R0] = c.y;
    int seen = 0;
    while (!q.empty()) {
      const auto [i, k] = q.front();
      q.pop_front();
      seen++;
      const float y = h[(size_t)k * D + i];
      for (auto [a, b] : {std::pair{1, 0}, {-1, 0}, {0, 1}, {0, -1}}) {
        const int u = i + a, v = k + b;
        if (u < 0 || v < 0 || u >= D || v >= D || h[(size_t)v * D + u] > -900) continue;
        vec3 t{c.x + u - R0, 0, c.z + v - R0}, nn;
        t.y = W.ground(t.x, t.z, y + .5f).y;
        if (fabsf(t.y - y) > .5f || W.collide(t, .3f, .4f, 1.7f, nn)) continue;
        h[(size_t)v * D + u] = t.y;
        q.push_back({u, v});
      }
    }
    int found = 0;  // and level places with walls or fences round them, not on a road, that he can get to
    for (int k = 12; k < D - 12 && found < 14; k += 4)
      for (int i = 12; i < D - 12 && found < 14; i += 4) {
        const float y = h[(size_t)k * D + i];
        if (y < -900) continue;
        const vec3 q{c.x + i - R0, y, c.z + k - R0};
        for (float yaw : {0.f, PI / 2, PI, -PI / 2}) {
          const vec3 F = yawDir(yaw), S_{-F.z, 0, F.x};
          bool ok = true;
          for (float u = -1.4f; u <= 9.6f && ok; u += 1.1f)
            for (float v = -7.8f; v <= 7.8f && ok; v += 1.04f) {
              const vec3 t = q + F * u + S_ * v;
              vec3 m = t, nn;
              const Ground g = W.ground(t.x, t.z, y + 1);
              const int a = (int)roundf(t.x - c.x) + R0, b = (int)roundf(t.z - c.z) + R0;
              ok = fabsf(g.y - y) < .03f && g.surf != SF_GRASS && g.surf != SF_DIRT && !W.collide(m, .5f, .1f, 3, nn) && a >= 0 && b >= 0 && a < D && b < D && h[(size_t)b * D + a] > -900 && gMap.nearest(t, nullptr, {0, 0, 0}, true, 9) < 0;
              for (auto &o : cars.v) ok = ok && !(o.on && len(flat(o.p - t)) < 4);
            }
          if (ok) {
            printf("  court at %.1f %.2f %.1f yaw %.2f\n", q.x, y, q.z, yaw);
            found++;
            i += 12;
            break;
          }
        }
      }
    for (auto &y : Town::yards()) {
      const vec3 t = Town::at(y, 5, 0, 0) - c;
      const int u = (int)roundf(t.x) + R0, v = (int)roundf(t.z) + R0;
      printf("  %s: %s\n", y.name, u < 0 || v < 0 || u >= D || v >= D ? "too far" : h[(size_t)v * D + u] > -900 ? "can walk there" : "NO WAY IN");
    }
    printf("  %d cells\n", seen);
    fflush(stdout);
    return true;
  }
  if (w == "yard") {  // on the court, n metres out from the ring; from 100: the second court
    const auto &y = Town::yards()[n >= 100];
    if (n >= 100) n -= 100;
    W.stream(y.p, {0, 0, 0}, true);
    player.toFoot(Town::at(y, Town::BACK + n, 0, 0), wrapPi(y.yaw + PI));
    hero.p.y = W.ground(hero.p.x, hero.p.z, 60).y;
    mcam.yaw = cam.yaw = hero.yaw;
    return true;
  }
  if (w == "bag") {
    const auto &y = Town::yards()[0];
    W.stream(y.p, {0, 0, 0}, true);
    const vec3 p = Town::at(y, Town::BAG_U + 1.15f, Town::BAG_V, 0);
    player.toFoot(p, wrapPi(y.yaw + PI));
    mcam.yaw = cam.yaw = hero.yaw;
    return true;
  }
  if (w == "pier") {
    const auto &q = Town::piers()[(int)n % Town::piers().size()];
    W.stream(q.p, {0, 0, 0}, true);
    player.toFoot(q.p, q.yaw);
    hero.p.y = W.ground(q.p.x, q.p.z, 20).y;
    mcam.yaw = cam.yaw = q.yaw + .5f;
    return true;
  }
  if (w == "spot") {
    const auto &q = Spots::list()[(int)n % Spots::list().size()];
    W.stream(q.p, {0, 0, 0}, true);
    sk8.respawn(Spots::spotAt(q), 0);
    hero.mode = PM_BOARD;
    hero.p = sk8.pos;
    return true;
  }
  if (w == "tier") {
    for (int &t : spots.tier) t = (int)n;
    return true;
  }
  if (w == "free") {  // no job on, and the police may come
    missions.told |= 1;
    missions.quit("");
    missions.restT = 0;
    police.cap = 5;
    police.loose = true;
    return true;
  }
  if (w == "edge") {  // where the ground ends to the west
    float last = 99;
    for (float x = hero.p.x; x > hero.p.x - n; x -= .5f) {
      const float y = W.ground(x, hero.p.z, 6).y;
      vec3 t{x, y, hero.p.z}, nn;
      const bool c = W.collide(t, .3f, .3f, 1.8f, nn);
      if (fabsf(y - last) > .3f || c) printf("  x %.1f y %.2f%s\n", x, y, c ? " blocked" : "");
      last = y;
    }
    fflush(stdout);
    return true;
  }
  if (w == "lookcaller") {
    if (town.caller.slot < 0) return printf("  no caller\n"), true;
    const vec3 q = life.npc[town.caller.slot].p, d = q - hero.p;
    hero.p = q - norm(flat(d)) * 5.f;
    hero.p.y = W.ground(hero.p.x, hero.p.z, q.y + 1).y;
    mcam.yaw = cam.yaw = hero.yaw = atan2f(d.z, d.x);
    mcam.pitch = .02f;
    return true;
  }
  if (w == "put") {  // a ramp of kind n, seven metres ahead of him
    ramps.put((int)n, hero.p + yawDir(hero.yaw) * 7.f, hero.yaw);
    auto &o = ramps.all.back();
    printf("  piece %d at %.1f %.2f %.1f\n", o.kind, o.p.x, o.p.y, o.p.z);
    return true;
  }
  if (w == "onramp") {  // on the board, n metres before the last piece, rolling at it
    if (ramps.all.empty()) return printf("  no piece\n"), true;
    const auto &o = ramps.all.back();
    sk8.respawn(o.p - yawDir(o.yaw) * n, o.yaw);
    hero.mode = PM_BOARD;
    sk8.vel = yawDir(o.yaw) * 6.f;
    mcam.yaw = cam.yaw = o.yaw;
    return true;
  }
  if (w == "best") {
    downhill.best[0] = n;
    return true;
  }
  if (w == "raise") {
    sk8.pos.y += n;
    sk8.vel.y = 0;
    sk8.st = SK_AIR;
    return true;
  }
  if (w == "bail") {
    sk8.vel += yawDir(sk8.yaw) * n;
    sk8.bail("Ouch!");
    return true;
  }
  if (w == "speed") {
    sk8.vel = yawDir(sk8.yaw) * n;
    return true;
  }
  if (w == "score") {
    sk8.score += (long)n;
    return true;
  }
  if (w == "trick") {  // lands what the rival has called; n > 0: calls something hard himself
    if (n > 0) gTricks.push_back("Double Kickflip");
    else gTricks.push_back(spots.g.call);
    return true;
  }
  if (w == "autofish") {  // a man with ordinary reactions (n seconds late) tries every kind forty times
    for (int k = 0; k < 8; k++) {
      int got = 0;
      float sum = 0;
      for (int q = 0; q < 40; q++) {
        devDo("hook", (float)k);
        town.rod.far_ = 9 + q % 7;
        town.rod.ph = q * .7f;
        std::deque<float> eye((size_t)(n / DT) + 1, .4f);
        const int had = town.fishN;
        bool on = true;
        float t = 0;
        for (; t < 90 && town.rod.st == 3; t += DT) {
          eye.push_back(town.rod.pull);
          eye.pop_front();
          if (eye.front() > .72f) on = false;
          if (eye.front() < .45f) on = true;
          Input i;
          i.down[K_ACT] = on;
          town.fish(i, DT);
        }
        got += town.fishN > had;
        sum += t;
      }
      printf("  %s: %d of 40, %.0f s\n", Town::kinds()[k].name, got, sum / 40);
    }
    fflush(stdout);
    return true;
  }
  if (w == "hook") {  // a fish of kind n is on the line
    town.rod.st = 3;
    town.rod.kind = (int)n;
    town.rod.lb = Town::kinds()[(int)n].hi * .8f;
    town.rod.pull = .4f;
    town.rod.t = town.rod.slack = 0;
    return true;
  }
  if (w == "outfit") {
    town.wear((int)n);
    return true;
  }
  if (w == "focus") {
    town.focus = n;
    return true;
  }
  if (w == "witness") {  // somebody near by has seen it
    police.crime(n, 1, hero.p);
    return true;
  }
  if (w == "aimring") {  // looks at the ring
    const vec3 d = Town::at(Town::yards()[town.ball.yard], Town::BACK, 0, 0) - hero.p;
    mcam.yaw = cam.yaw = hero.yaw = atan2f(d.z, d.x);
    return true;
  }
  if (w == "power") {
    town.power = n;
    return true;
  }
  if (w == "town") {
    printf("  fans %d fit %d power %.3f focus %.2f slow %d pace %.2f | hoop held %d up %.2f pts %d left %.0f best %d | rod st %d kind %d lb %.1f pull %.2f far %.1f n %d | bag run %d key %d | calls %d caller %d | evade %.2f unseen %.1f | posts %d | hands %.1f cop %.0f car %.0f | guns %d hill %.1f fish %d\n", town.fans, town.outfit, town.power, town.focus, town.slow,
           town.ease, town.ball.held, town.ball.up, town.match.pts, town.match.left, town.hoopBest, town.rod.st, town.rod.kind, town.rod.lb, town.rod.pull, town.rod.far_, town.fishN, town.bagRun, town.bagKey, (int)police.calls.size(), town.caller.slot, police.evade, police.unseen, (int)town.feed.size(), town.upT, town.copD, town.carD, (int)std::count(hero.has, hero.has + WP_N, true), downhill.best[0], town.fishBest);
    fflush(stdout);
    return true;
  }
  if (w == "skate") {
    printf("  st %d v %.1f score %ld combo %d %s | spot %d t %.0f tier %d | letters %d turn %d mine %d his %d call '%s' wait %.1f | slam best %ld | ramps %d fits %d | grind %d nollie %d\n", sk8.st, len(sk8.vel), sk8.score, sk8.cb.on, sk8.comboTitle().c_str(), spots.at, spots.t, spots.tier[0], spots.g.on, spots.g.turn, spots.g.mine,
           spots.g.his, spots.g.call.c_str(), spots.g.wait, spots.slamBest, (int)ramps.all.size(), ramps.fits, sk8.gType, sk8.nollie);
    printf("  last '%s' %ld | slam on %d t %.1f hit %.0f drop %.1f bones %d\n", sk8.last.title.c_str(), sk8.last.pts, spots.slam.on, spots.slam.t, spots.slam.hit, spots.slam.drop, spots.slam.bones);
    fflush(stdout);
    return true;
  }
  if (w == "rooms") {
    for (auto &q : Kit::rooms()) printf("  room %d kind %d %s at %.0f %.0f w %.1f D %.1f H %.1f yaw %.2f\n", q.n, q.kind, q.name, q.at(q.door, 0, 2).x, q.at(q.door, 0, 2).z, q.w, q.D, q.H, q.yaw(0, -1));
    return true;
  }
  if (w == "room" || w == "front") {  // stands at the counter of room n, or outside its door
    const auto &q = Kit::rooms()[(int)n % Kit::rooms().size()];
    vec3 p = w == "front" ? q.at(q.door, 0, 4.2f) : q.at(shops.v[q.n].service[0].x, .03f, shops.v[q.n].service[0].z);
    player.toFoot(p, q.yaw(0, -1));
    mcam.yaw = q.yaw(0, -1);
    return true;
  }
  if (w == "sky") {
    front.sky = (int)n;
    gWeather.set((int)n);
    return true;
  }
  if (w == "turn") {
    mcam.yaw = wrapPi(mcam.yaw + n);
    return true;
  }
  if (w == "hurt") {
    hero.hp = n;
    return true;
  }
  if (w == "law") {
    printf("  law loose %d cap %.0f heat %.2f hp %.2f\n", police.loose, police.cap, hero.heat, hero.hp);
    return true;
  }
  if (w == "load") {
    saves.open(Saves::folder());
    if (saves.held.begun()) saves.resume();
    else saves.start(true);
    return true;
  }
  if (w == "store") {
    saves.start(true);
    saves.quit();
    return true;
  }
  if (w == "bolt") {
    gWeather.bolt = 0;
    return true;
  }
  if (w == "strike") {  // lightning n metres ahead; less than nothing: inside the clouds
    gWeather.strike(fabsf(n), mcam.yaw + .12f, n < 0);
    return true;
  }
  if (w == "cop") {  // a police car with its lamps turning, n metres ahead
    const vec3 d = yawDir(hero.yaw), p = hero.p + d * fabsf(n);
    const int i = cars.spawn(VK_POLICE, {p.x, W.ground(p.x, p.z, p.y + 1).y, p.z}, hero.yaw + (n < 0 ? 1.2f : 2.4f));
    if (i >= 0) cars.v[i].siren = cars.v[i].engine = true, cars.v[i].lights |= VL_HEAD;
    printf("  cop car %d\n", i);
    return true;
  }
  if (w == "lock") {  // whom he aims at, and who else there is
    int f[4] = {}, near_ = 0;
    for (int i = 0; i < NPC_ALL; i++)
      if (life.npc[i].on && life.npc[i].rag < 0) f[player.foe(i) + 1]++, near_ += player.foe(i) == 2 && len(life.npc[i].p - hero.p) < 45;
    printf("  lock npc %d car %d heli %d up %.2f foe %d dist %.1f over %d heads %d | down %d street %d police %d foes %d near %d heli %d\n", player.lockNpc, player.lockCar, player.lockHeli, player.lockUp, player.lockNpc >= 0 ? player.foe(player.lockNpc) : -9,
           player.locked() ? len(player.lockAt() - hero.p) : 0, player.overOne, player.heads, f[0], f[1], f[2], f[3], near_, police.heli.on);
    fflush(stdout);
    return true;
  }
  if (w == "aim") {
    Player::aimHelp = (int)n;
    return true;
  }
  if (w == "lens") {
    gfx.v[Gfx::BLUR] = gfx.v[Gfx::LENS] = n > .5f;
    return true;
  }
  if (w == "spell") {  // what the weather does by itself in n hours
    Weather q;
    float t = 0, len_[SKY_N] = {};
    int c[SKY_N] = {}, was = q.now, shorter = 0, longer = 0;
    for (int i = 0; i < 40000 && t < n * 3600; i++) {
      t += q.left + .01f;
      len_[q.now] += q.whole;
      c[q.now]++;
      if (q.now == SKY_RAIN || q.now == SKY_STORM) shorter += q.whole < 90, longer += q.whole > 420;
      q.left = 0;
      const Env keep = gEnv;
      q.bolt = 99;
      q.step(SKY_AUTO, .001f);
      gEnv = keep;
      was = q.now;
    }
    (void)was;
    printf("  weather in %.0f h: sun %d x %.0f s, rain %d x %.0f s, fog %d x %.0f s, storm %d x %.0f s, snow %d x %.0f s | wet spells under 90 s %d, over 7 min %d\n", n, c[1], len_[1] / std::max(1, c[1]), c[2], len_[2] / std::max(1, c[2]), c[3], len_[3] / std::max(1, c[3]), c[4], len_[4] / std::max(1, c[4]), c[5], len_[5] / std::max(1, c[5]), shorter, longer);
    fflush(stdout);
    return true;
  }
  if (w == "gps") {
    if (n >= 0) chart.find((int)n);
    printf("  gps on %d turn %d in %.0f m of %.0f onto %s | pin %d %.0f %.0f\n", chart.gps.on, chart.gps.turn, chart.gps.next, chart.gps.total, chart.gps.road.c_str(), gDash.pinOn, gDash.pin.x, gDash.pin.z);
    return true;
  }
  if (w == "hill") {  // at the top of a run, looking down it
    vec3 d, p = runHill((int)n).at(5, &d);
    player.toFoot(p, atan2f(d.z, d.x));
    mcam.yaw = hero.yaw;
    printf("  hill %d top %.1f m, road %.0f m, he stands at %.1f\n", (int)n, runHill((int)n).top, runHill((int)n).L, hero.p.y);
    return true;
  }
  if (w == "run") {
    printf("  run %d t %.1f s %.0f p %.0f %.1f %.0f v %.1f mode %d best %.1f\n", downhill.at, downhill.t, downhill.s, hero.p.x, hero.p.y, hero.p.z, len(hero.v), hero.mode, downhill.best[0]);
    return true;
  }
  if (w == "stations") {
    for (auto &q : Kit::stations()) printf("  station %d %s ladder %.0f %.0f roof %.1f pad %.0f %.0f yaw %.2f\n", q.n, q.name, q.foot.x, q.foot.z, q.roof, q.pad.x, q.pad.z, q.yaw());
    return true;
  }
  if (w == "ladder" || w == "pad" || w == "station") {  // at the foot of the ladder of station n, beside its helicopter, or across the street
    const auto &q = Kit::stations()[(int)n % Kit::stations().size()];
    W.stream(q.pad, {0, 0, 0}, true);
    const float py = Choppers::padYaw(q);
    vec3 p = w == "ladder" ? q.foot + q.out * 1.2f : w == "station" ? q.foot + q.out * 11.f - q.r * 4.f : q.pad + vec3{-sinf(py), 0, cosf(py)} * 2.2f;
    player.toFoot(p, w == "pad" ? py - PI * .5f : q.yaw());
    mcam.yaw = hero.yaw;
    return true;
  }
  if (w == "fly") {
    printf("  heli on %d hp %.2f spin %.2f p %.0f %.0f %.0f v %.1f left %d mode %d | police heli %d hp %.2f %.0f m | stars %d hero hp %.2f\n", choppers.m.on, choppers.m.hp, choppers.m.spin, choppers.m.p.x, choppers.m.p.y,
           choppers.m.p.z, len(choppers.m.v), choppers.m.left, hero.mode, police.heli.on, police.heli.hp, len(police.heli.p - hero.p), hero.stars(), hero.hp);
    return true;
  }
  if (w == "seat") {
    if (shops.at < 0) return true;
    const auto &q = shops.v[shops.at];
    const auto &k = q.seat[(int)n];
    player.toFoot(q.q->at(k.p.x, .03f, k.p.z), k.yaw);
    mcam.yaw = k.yaw + 2.3f;
    return true;
  }
  if (w == "mission") {  // begins story job n on the spot
    missions.begin((int)n, true);
    return true;
  }
  if (w == "thugs") {  // n of them ahead of him, spread out, who do not like him
    static Rng q(5);
    for (int i = 0; i < (int)n; i++) {
      const vec3 d = yawDir(hero.yaw), p = hero.p + d * (9.f + 2.2f * (i % 3)) + vec3{-d.z, 0, d.x} * ((i % 2 ? 1.f : -1.f) * (1.2f + 1.3f * i));
      police.thug({p.x, W.ground(p.x, p.z, p.y + 1).y, p.z}, wrapPi(hero.yaw + PI), i % 2 ? WP_BAT : WP_PISTOL, bootLook(q), true, .5f);
    }
    return true;
  }
  if (w == "chase") {  // n police cars behind him, after him
    for (int i = 0; i < (int)n; i++) {
      const float y = hero.veh >= 0 ? cars.v[hero.veh].yaw() : hero.yaw;
      const vec3 d = yawDir(y), p = hero.p - d * (8.5f + 7.5f * i) + vec3{-d.z, 0, d.x} * (i % 2 ? -2.2f : 1.2f);
      const int c = police.unit(VK_POLICE, {p.x, W.ground(p.x, p.z, p.y + 1).y, p.z}, y, 2, Squad::CHASE);
      if (c >= 0 && hero.veh >= 0) cars.v[police.u[c].car].v = cars.v[hero.veh].v;
      printf("  police car %d\n", c);
    }
    return true;
  }
  if (w == "fare") {  // the passenger of the taxi shift stands at the kerb n metres ahead
    const vec3 d = yawDir(cars.v[hero.veh >= 0 ? hero.veh : 0].yaw()), p = hero.p + d * n + vec3{-d.z, 0, d.x} * 3.4f;
    missions.act[0].put(C_FARE, {p.x, W.ground(p.x, p.z, p.y + 1).y, p.z}, atan2f(d.z, d.x) - PI / 2, 5);
    return true;
  }
  if (w == "folk") {  // the people of the shop he is in: where, on the way or not, how deep in the furniture
    if (shops.at < 0) return true;
    const auto &s = shops.v[shops.at];
    for (auto &p : s.folk) {
      if (p.slot < 0) {
        printf("  gone\n");
        continue;
      }
      const vec3 q = s.q->local(life.npc[p.slot].p);
      float in = 9;
      for (auto &k : s.stands) in = std::min(in, len(vec2{std::max(fabsf(q.x - k.x) - k.z, 0.f), std::max(fabsf(q.z - k.y) - k.w, 0.f)}));
      printf("  %s %.2f %.2f y %.2f spots %d on %d walks %d stay %.1f nearest thing %.2f say %s\n", p.clerk ? "clerk" : "guest", q.x, q.z, q.y, (int)p.spot.size(), p.on, p.walks, p.stay, in,
             life.npc[p.slot].say ? life.npc[p.slot].say : "");
    }
    return true;
  }
  if (w == "shop") {
    if (shops.at < 0) printf("  not in a shop\n");
    else {
      const auto &q = shops.v[shops.at];
      int f = 0;
      for (auto &p : q.folk) f += p.slot >= 0;
      printf("  in %s folk %d broken %d anger %.2f till %ld took %ld fought %d menu %d jam %d notes %d bank %ld cash %ld heat %.2f\n", q.q->name, f, q.broken, q.anger, q.till, q.took, q.fought, shops.menu.on, shops.jam.on, shops.jam.notes, shops.bank, hero.cash, hero.heat);
    }
    return true;
  }
  if (w == "floor") {  // knocks out everybody within n metres
    for (int i = 0; i < NPC_N; i++)
      if (life.npc[i].on && len(life.npc[i].p - hero.p) < n) life.hit(i, life.npc[i].p + vec3{0, 1, 0}, f * 4.f, 2), mayhem.wound(i, life.npc[i].p + vec3{0, 1.2f, 0}, f, .8f, true);
    return true;
  }
  if (w == "status") {
    int down = 0, on = 0;
    for (int i = 0; i < NPC_N; i++) on += life.npc[i].on, down += Mayhem::out(i);
    fprintf(stderr, "  people %d down %d patients %d saved %d wounds %d beasts %d shots %d fires %d", on, down, (int)mayhem.pats.size(), mayhem.saved, (int)mayhem.wounds.size(),
            (int)mayhem.beasts.size(), (int)mayhem.shots.size(), (int)mayhem.fires.size());
    for (auto &c : mayhem.amb)
      if (c.st) fprintf(stderr, " | ambulance st %d %.0f m off v %.1f t %.1f", c.st, len(cars.v[c.car].p - hero.p), len(cars.v[c.car].v), c.t);
    fprintf(stderr, "\n");
    return true;
  }
  if (w == "seek") {  // looks at the ambulance
    for (auto &c : mayhem.amb)
      if (c.st) mcam.yaw = cam.yaw = Life::toYaw(cars.v[c.car].p - hero.p);
    return true;
  }
  return false;
}
#endif
