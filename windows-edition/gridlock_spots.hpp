// Skating as a sport: ramps and rails he puts down himself, crews that hold a spot until somebody scores more there, a game of letters against a rival,
// and marks for falling badly. Everything is stepped by Extras.
#pragma once

// ---- things to skate that he carries along ----
struct Ramps {
  enum Kind { KICKER, LAUNCH, QUARTER, LEDGE, RAIL, PAD, KINDS };
  static const char *name(int k) {
    static const char *n[] = {"KICKER", "BIG LAUNCH", "QUARTER PIPE", "LEDGE", "FLAT RAIL", "MANUAL PAD"};
    return n[k];
  }
  struct One {
    int kind;
    vec3 p;
    float yaw;
    int sol = -1, nsol = 0, rail = -1, nrail = 0;
  };
  static const int MOST = 24;
  std::vector<One> all;
  bool on = false;
  int kind = 0;
  float turn = 0, dist = 3.4f, badT = 0;
  bool fits = false;
  One ghost{0, {0, 0, 0}, 0};
  static float half(int k) { return k == KICKER ? .9f : k == LAUNCH ? 1.7f : k == QUARTER ? 1.5f : k == PAD ? 1.6f : 2.2f; }
  static float wide(int k) { return k == KICKER ? .8f : k == LAUNCH ? 1.2f : k == QUARTER ? 2.0f : k == LEDGE ? .28f : k == RAIL ? .1f : 1.1f; }
  static float high(int k) { return k == KICKER ? .48f : k == LAUNCH ? 1.05f : k == QUARTER ? 1.5f : k == LEDGE ? .42f : k == RAIL ? .46f : .16f; }
  static constexpr float DECK = .6f;

  static void cells(const Solid &s, std::vector<int> &c) {
    const vec2 q = s.reach();
    for (int b = World::cz(s.cz - q.y - 1.3f); b <= World::cz(s.cz + q.y + 1.3f); b++)
      for (int a = World::cx(s.cx - q.x - 1.3f); a <= World::cx(s.cx + q.x + 1.3f); a++) c.push_back(b * World::GX + a);
  }
  static void railCells(const Rail &r, std::vector<int> &c) {
    vec3 a = r.p[0], b = r.p.back();
    for (int z = World::cz(std::min(a.z, b.z) - 1.3f); z <= World::cz(std::max(a.z, b.z) + 1.3f); z++)
      for (int x = World::cx(std::min(a.x, b.x) - 1.3f); x <= World::cx(std::max(a.x, b.x) + 1.3f); x++) c.push_back(z * World::GX + x);
  }
  static void enter(One &o) {
    Kit k;
    const float L = half(o.kind), w = wide(o.kind), h = high(o.kind), y = o.p.y;
    const vec3 f = yawDir(o.yaw), s{-f.z, 0, f.x};
    auto edge = [&](vec3 a, vec3 b, int surf, const char *n) {
      Rail r;
      r.p = {a, b};
      r.surf = surf;
      r.name = n;
      r.finish();
      k.rails.push_back(r);
    };
    if (o.kind == KICKER || o.kind == LAUNCH)
      k.solid(SOL_WEDGE, {o.p.x, 0, o.p.z}, {L, 0, w}, o.yaw, y, y, y + h, SF_WOOD, true);
    else if (o.kind == QUARTER) {  // the platform has to be the solid after the curve
      k.solid(SOL_QUARTER, {o.p.x, 0, o.p.z}, {L, 0, w}, o.yaw, y, y, y + h, SF_WOOD);
      const vec3 d = o.p + f * (L + DECK);
      k.solid(SOL_BOX, {d.x, 0, d.z}, {DECK, 0, w}, o.yaw, y, y + h, y + h, SF_WOOD);
      const vec3 q = o.p + f * L + vec3{0, h + .02f, 0};
      edge(q - s * w, q + s * w, SF_METAL, "Your Coping");
    } else {
      if (o.kind != RAIL)
        k.solid(SOL_BOX, {o.p.x, 0, o.p.z}, {L, 0, w}, o.yaw, y, y + h, y + h, o.kind == PAD ? SF_WOOD : SF_CONCRETE, true);
      const vec3 q = o.p + vec3{0, h, 0};
      if (o.kind == RAIL)
        edge(q - f * L, q + f * L, SF_METAL, "Your Rail");
      else if (o.kind == LEDGE)
        for (float e : {-1.f, 1.f}) edge(q - f * L + s * (e * w), q + f * L + s * (e * w), SF_METAL, "Your Ledge");
    }
    o.nsol = (int)k.sol.size();
    if (o.nsol) {
      o.sol = W.sSol.take(o.nsol);
      if (W.sSol.top > (int)W.sol.size()) W.sol.resize(W.sSol.top);
      W.mark.resize(W.sol.size(), 0);
    }
    for (int i = 0; i < o.nsol; i++) {
      W.sol[o.sol + i] = k.sol[i];
      std::vector<int> c;
      cells(k.sol[i], c);
      for (int q : c) W.cell[q].push_back(o.sol + i);
    }
    o.nrail = (int)k.rails.size();
    if (o.nrail) {
      o.rail = W.sRail.take(o.nrail);
      if (W.sRail.top > (int)W.rails.size()) W.rails.resize(W.sRail.top);
    }
    for (int i = 0; i < o.nrail; i++) {
      W.rails[o.rail + i] = k.rails[i];
      std::vector<int> c;
      railCells(k.rails[i], c);
      for (int q : c) W.rcell[q].push_back(o.rail + i);
    }
  }
  static void leave(One &o) {
    for (int i = 0; i < o.nsol; i++) {
      std::vector<int> c;
      cells(W.sol[o.sol + i], c);
      for (int q : c) {
        auto &v = W.cell[q];
        v.erase(std::remove(v.begin(), v.end(), o.sol + i), v.end());
      }
    }
    for (int i = 0; i < o.nrail; i++) {
      std::vector<int> c;
      railCells(W.rails[o.rail + i], c);
      for (int q : c) {
        auto &v = W.rcell[q];
        v.erase(std::remove(v.begin(), v.end(), o.rail + i), v.end());
      }
      W.rails[o.rail + i] = Rail();
    }
    W.sSol.give(o.sol, o.nsol);
    W.sRail.give(o.rail, o.nrail);
    o.nsol = o.nrail = 0;
  }
  void put(int k, vec3 p, float yaw) {
    One o{k, p, yaw};
    enter(o);
    all.push_back(o);
  }
  void clear() {
    for (auto &o : all) leave(o);
    all.clear();
  }
  bool look(One &o) const {  // is there level room for it?
    const float L = half(o.kind) + (o.kind == QUARTER ? DECK : 0), w = wide(o.kind);
    const vec3 f = yawDir(o.yaw), s{-f.z, 0, f.x}, c = o.p + f * (o.kind == QUARTER ? DECK : 0);
    const float y = W.ground(c.x, c.z, hero.p.y + .5f).y;
    o.p.y = y;
    if (y < waterY(c.x, c.z) + .05f) return false;
    for (float a : {-1.f, 0.f, 1.f})
      for (float b : {-1.f, 1.f}) {
        const vec3 q = c + f * (a * L) + s * (b * w);
        if (fabsf(W.ground(q.x, q.z, y + .5f).y - y) > .07f) return false;
        vec3 t{q.x, y, q.z}, n;
        if (W.collide(t, .12f, .1f, 1.2f, n)) return false;
      }
    for (auto &v : cars.v)
      if (v.on && len(flat(v.p - c)) < L + v.s().half.x) return false;
    for (auto &q : all) {  // not inside another piece; end to end is fine
      const vec3 g = yawDir(q.yaw), t{-g.z, 0, g.x}, e = q.p + g * (q.kind == QUARTER ? DECK : 0);
      const float l = half(q.kind) + (q.kind == QUARTER ? DECK : 0), m = wide(q.kind);
      const vec3 d = flat(e - c);
      bool apart = false;
      for (const vec3 &x : {f, s, g, t})
        apart = apart || fabsf(dot(d, x)) > L * fabsf(dot(f, x)) + w * fabsf(dot(s, x)) + l * fabsf(dot(g, x)) + m * fabsf(dot(t, x)) - .06f;
      if (!apart && fabsf(q.p.y - y) < 2) return false;
    }
    return len(flat(hero.p - c)) > .6f + (fabsf(dot(hero.p - c, s)) < w + .4f && fabsf(dot(hero.p - c, f)) < L + .4f ? 9.f : 0.f);
  }
  bool keys(const Input &in) {
    if (!on && in.hit[K_BUILD]) {
      if (hero.mode != PM_FOOT || hero.dead || hero.busted) {
        gDash.hint("Get on your feet first, then put ramps down", 3);
        return false;
      }
      on = true;
      snd.play(SX_CLICK, .5f);
      return true;
    }
    if (!on) return false;
    if (in.hit[K_BUILD] || in.hit[K_PAUSE] || in.hit[K_ENTER] || hero.mode != PM_FOOT) {
      on = false;
      snd.play(SX_CLICK, .5f, 0, .8f);
      return true;
    }
    if (in.hit[K_KICK]) kind = (kind + KINDS - 1) % KINDS, snd.play(SX_CLICK, .4f);
    if (in.hit[K_SHOVE]) kind = (kind + 1) % KINDS, snd.play(SX_CLICK, .4f);
    for (int k = 0; k < 5; k++)
      if (in.hit[K_1 + k]) kind = k;
    if (in.down[K_Q]) turn -= DT * 1.6f;
    if (in.down[K_T]) turn += DT * 1.6f;
    if (in.hit[K_ACT] || in.hit[K_FIRE] || in.hit[K_OK]) {
      if ((int)all.size() >= MOST)
        gDash.hint("That is all you can carry. X picks one up again", 3), badT = .4f;
      else if (!fits)
        badT = .4f, snd.play(SX_CLICK, .6f, 0, .6f);
      else {
        put(ghost.kind, ghost.p, ghost.yaw);
        snd.play(SX_CLANK, .6f, 0, .8f);
      }
    }
    if (in.hit[K_X]) {
      int b = -1;
      float bd = 5;
      for (int i = 0; i < (int)all.size(); i++)
        if (const float d = len(flat(all[i].p - hero.p)); d < bd) bd = d, b = i;
      if (b >= 0) {
        leave(all[b]);
        all.erase(all.begin() + b);
        snd.play(SX_CATCH, .6f);
      }
    }
    return false;  // he can walk about meanwhile; the keys above are taken out below
  }
  static void strip(Input &in) {
    for (int k : {K_KICK, K_HEEL, K_SHOVE, K_Q, K_T, K_ACT, K_FIRE, K_AIM, K_X, K_1, K_2, K_3, K_4, K_5, K_ENTER, K_BOARD}) in.hit[k] = in.down[k] = false;
  }
  void step(float dt) {
    if (!on) return;
    badT -= dt;
    if (hero.mode != PM_FOOT || hero.dead || hero.busted) {
      on = false;
      return;
    }
    const vec3 f = yawDir(mcam.yaw);
    const float d = dist + half(kind) * .6f;
    ghost.kind = kind;
    ghost.yaw = wrapPi(mcam.yaw + turn);
    ghost.p = hero.p + f * d;
    fits = look(ghost);
  }
  static void shape(MB &b, const One &o, int ok) {  // ok: 1 fits, 0 does not, -1 a real one
    const float L = half(o.kind), w = wide(o.kind), h = high(o.kind);
    const mat4 X0 = b.X;
    b.X = mAt(o.p, o.yaw);
    auto st = [&](unsigned c, Mat m, float r = .55f, float met = 0) { b.st = ok < 0 ? S(c, m, r, 0, met) : S(ok ? 0x3ad06a : 0xe03a2a, M_PLAIN, .6f, .7f); };
    if (o.kind == KICKER || o.kind == LAUNCH) {
      st(0xd9b27a, M_PLY);
      b.quad({-L, .006f, w}, {L, h, w}, {L, h, -w}, {-L, .006f, -w});
      st(0x2f6f8f, M_WOOD, .8f);
      for (float s : {-1.f, 1.f}) {
        const vec3 a{-L, 0, w * s}, c{L, 0, w * s}, e{L, h, w * s};
        const uint32_t i = b.vert(a, {0, 0, s}, {0, 0});
        b.vert(c, {0, 0, s}, {2 * L, 0});
        b.vert(e, {0, 0, s}, {2 * L, h});
        if (s > 0) b.tri(i, i + 1, i + 2);
        else b.tri(i, i + 2, i + 1);
      }
      b.quad({L, 0, w}, {L, 0, -w}, {L, h, -w}, {L, h, w});
      st(0xb8bcc0, M_METAL, .35f, .9f);
      b.quad({-L - .12f, .004f, w}, {-L + .2f, .013f + h * .2f / (2 * L), w}, {-L + .2f, .013f + h * .2f / (2 * L), -w}, {-L - .12f, .004f, -w});
    } else if (o.kind == QUARTER) {
      const float R = (4 * L * L + h * h) / (2 * h);
      st(0xd9b27a, M_PLY);
      const int N = 12;
      vec2 a{-L, 0};
      for (int i = 1; i <= N; i++) {
        const float s = 2 * L * i / N;
        const vec2 e{-L + s, R - sqrtf(std::max(0.f, R * R - s * s))};
        b.quad({a.x, a.y + .005f, w}, {e.x, e.y + .005f, w}, {e.x, e.y + .005f, -w}, {a.x, a.y + .005f, -w});
        a = e;
      }
      b.bbox({L, 0, -w}, {L + 2 * DECK, h, w});
      st(0x2f6f8f, M_WOOD, .8f);
      a = {-L, 0};
      for (int i = 1; i <= N; i++) {
        const float s = 2 * L * i / N;
        const vec2 e{-L + s, R - sqrtf(std::max(0.f, R * R - s * s))};
        b.quad({a.x, 0, w}, {e.x, 0, w}, {e.x, e.y, w}, {a.x, a.y, w});
        b.quad({e.x, 0, -w}, {a.x, 0, -w}, {a.x, a.y, -w}, {e.x, e.y, -w});
        a = e;
      }
      st(0xc8ccd0, M_METAL, .25f, 1);
      b.cyl({L, h, -w}, {L, h, w}, .03f, .03f, 8);
    } else if (o.kind == RAIL) {
      st(0xe0b020, M_METAL, .35f, .7f);
      b.cyl({-L, h - .03f, 0}, {L, h - .03f, 0}, .03f, .03f, 8);
      for (float x : {-L + .2f, 0.f, L - .2f}) {
        b.cyl({x, 0, 0}, {x, h - .04f, 0}, .025f, .025f, 6, false);
        b.box({x, .012f, 0}, {.05f, .012f, .26f});
      }
    } else {
      st(o.kind == PAD ? 0xd9b27a : 0x8f949a, o.kind == PAD ? M_PLY : M_STONE, .7f);
      b.bbox({-L, 0, -w}, {L, h, w});
      if (o.kind == LEDGE) {
        st(0xc8ccd0, M_METAL, .3f, .9f);
        for (float s : {-1.f, 1.f}) b.box({0, h - .02f, s * w}, {L, .024f, .024f});
      }
    }
    b.X = X0;
  }
  void draw(MB &b, const View &v) const {
    for (auto &o : all)
      if (len(o.p - v.eye) < 140) shape(b, o, -1);
    if (on) {
      One g = ghost;
      g.p.y += .02f;
      shape(b, g, fits && badT <= 0);
    }
  }
  void paint() const {
    if (!on) return;
    const float w = 620, x = (ink.W - w) * .5f, y = 56, h = 92;
    ink.box(x, y, w, h, 12, Ink::C(0x101016, .88f), {0, 0, 0, -1}, 2, Ink::C(0x62d884, .6f));
    ink.text(FN_CAPS, 20, x + 20, y + 26, Ink::C(0x62d884), name(kind), -1);
    ink.text(FN_CAPS, 14, x + w - 20, y + 26, Ink::C(fits ? 0xf4f0e6 : 0xff6a5a), fits ? fmt("%d OF %d PLACED", (int)all.size(), MOST) : "NO ROOM HERE", 1);
    float px = x + 20;
    auto tip = [&](const char *k, const char *pk, const char *t) {
      px += (gPadUI ? ink.pads(px, y + 64, pk, 13) : ink.keys(px, y + 64, k, 13)) + 6;
      px += ink.text(FN_CAPS, 13, px, y + 64, Ink::C(0xf4f0e6), t, -1) + 15;
    };
    tip("J L", "LB RB", "Piece");
    tip("Q T", "LT RT", "Turn");
    tip("E", "A", "Put down");
    tip("X", "X", "Pick up");
    tip("6", "B", "Done");
  }
};
static Ramps ramps;

// ---- spots, rivals, letters, slams ----
struct Spots {
  struct Spot {
    const char *name, *crew;
    vec3 p;
    long goal[3];
  };
  static const std::vector<Spot> &list() {
    static const std::vector<Spot> s = {{"THE SKATE BLOCK", "Stoop Kids", {-33, 0, -1}, {1500, 5000, 14000}},
                                        {"LIBRARY STEPS", "Paper Cuts", {781, 0, 458}, {2500, 8000, 20000}},
                                        {"POST OFFICE", "Return to Sender", {250.5f, 0, 1028}, {2500, 8000, 20000}},
                                        {"ANGEL TERRACE", "Pigeon Union", {544, 0, -1203}, {2000, 7000, 18000}},
                                        {"CHURCH STEPS", "Sunday Best", {803, 0, -266}, {2500, 8000, 22000}},
                                        {"ARENA STEPS", "Nosebleed Seats", {385, 0, 1007}, {2000, 6500, 16000}}};
    return s;
  }
  int tier[8] = {};  // how many of the three marks he has beaten at each
  int at = -1, near_ = -1;
  float t = 0;
  long from = 0, high = 0;
  uint32_t seen = 0;
  Rng r{777};
  long payT = 0;

  // The letter game: a rival calls a trick, he lands it or takes a letter; then he calls one himself.
  struct Call {
    const char *n;
    float hard;
  };
  static constexpr const char *WORD = "GRIND";
  struct Game {
    bool on = false;
    int mine = 0, his = 0, turn = 0, kind = 0;  // turn: 0 the rival has called, 1 it is his call
    float t = 0, wait = 0;
    std::string call, told;
    float hard = .5f;
    int who = -1, won = 0;
  } g;
  // Slams
  struct {
    bool on = false;
    float t = 0, drop = 0, y0 = 0, spin = 0, hit = 0;
    vec3 v, p0;
    int bones = 0;
  } slam;
  long slamBest = 0;
  bool ouch = false;  // the last of them came for a slam
  int fans = 0;  // set aside for the phone: people who began to follow him because of this

  static vec3 spotAt(const Spot &s) { return {s.p.x, W.ground(s.p.x, s.p.z, 40).y, s.p.z}; }
  bool busy() const { return at >= 0 || g.on; }
  const char *call() {
    static const Call c[] = {{"Ollie", .1f}, {"Kickflip", .3f}, {"Heelflip", .3f}, {"Pop Shove-It", .3f}, {"Nollie", .3f}, {"Manual", .2f}, {"Frontside 180", .3f}, {"Backside 180", .3f},
                             {"Varial Kickflip", .55f}, {"Hardflip", .6f}, {"360 Flip", .65f}, {"Impossible", .6f}, {"360 Shove-It", .5f}, {"Laser Flip", .8f}, {"Nose Manual", .4f}, {"Nollie Kickflip", .6f}};
    const int n = (int)(sizeof c / sizeof *c);
    for (int k = 0; k < 40; k++) {
      const Call &q = c[r.i(n)];
      if (g.call == q.n || q.hard > g.hard + .25f) continue;
      g.kind = (int)(&q - c);
      return q.n;
    }
    return c[0].n;
  }
  static float hardOf(const std::string &s) {  // how likely the rival is to miss it
    static const std::pair<const char *, float> h[] = {{"Triple", .92f}, {"Double", .8f}, {"720", .9f}, {"540", .75f}, {"360 Flip", .6f}, {"Laser", .7f}, {"Nightmare", .8f}, {"Nollie", .5f},
                                                       {"Hardflip", .5f}, {"Impossible", .5f}, {"Varial", .42f}, {"360", .5f}, {"Blunt", .7f}, {"Smith", .55f}, {"flip", .3f}, {"180", .25f}, {"Grind", .3f}, {"slide", .35f}};
    float b = .12f;
    for (auto &q : h)
      if (s.find(q.first) != std::string::npos) b = std::max(b, q.second);
    return b;
  }
  void begin(int i) {
    at = i;
    t = 60;
    from = sk8.score;
    high = 0;
    gDash.say(list()[i].name, fmt("%s hold it. Score %s in 60 seconds", list()[i].crew, commas(list()[i].goal[std::min(2, tier[i])]).c_str()), 0x62d884, 3);
    snd.play(SX_CHECKPOINT, .7f);
  }
  void duel() {
    g = Game();
    g.on = true;
    g.hard = .25f + .13f * std::min(4, wins);
    vec3 p = sk8.pos + yawDir(sk8.yaw) * 3.f + vec3{-sinf(sk8.yaw), 0, cosf(sk8.yaw)} * 2.6f, n;
    W.collide(p, .4f, .3f, 1.6f, n);
    p.y = W.ground(p.x, p.z, sk8.pos.y + .6f).y;
    Rng q(900 + wins);
    Look l = randomLook(q);
    l.hatT = 2;
    g.who = life.hire(l, p, sk8.yaw + PI);
    g.wait = 1.6f;
    gDash.talk(rival(), "Letters. Miss a trick, take one. Spell GRIND and you're done.");
  }
  int wins = 0;
  const char *rival() const {
    static const char *n[] = {"PIPSQUEAK", "MARGO", "TWO-TONE", "DUTCH", "GRANDMA ICE"};
    return n[std::min(4, wins)];
  }
  void endDuel(bool won) {
    if (g.who >= 0 && life.npc[g.who].on) life.release(g.who);
    g.on = false;
    if (won) {
      wins++;
      const long pay = 100 + 75 * wins;
      places.pay(pay);
      fans += 60 + 40 * wins;
      gDash.say("YOU WIN", fmt("$%ld off %s", pay, "the loser"), 0x62d884, 3.4f);
      snd.play(SX_PASSED, .8f);
    } else {
      gDash.say("G-R-I-N-D", "You are out. Come back when it stings less", 0xff5a4a, 3.4f);
      snd.play(SX_FAILED, .7f);
    }
  }
  static bool did(const std::vector<std::string> &v, const std::string &want) {
    for (auto &q : v)
      if (q == want || (want == "Ollie" && (q == "Big Ollie")) || (want == "Nollie" && q == "Big Nollie")) return true;
    return false;
  }
  std::vector<std::string> run;  // what this jump or this line had in it
  float quiet = 0;
  void letters(float dt) {
    if (hero.mode != PM_BOARD) {
      gDash.hint("You stepped off. The letters go to the other side", 3);
      endDuel(false);
      return;
    }
    if (g.who >= 0 && life.npc[g.who].on) {
      auto &n = life.npc[g.who];
      n.yaw = lerpAng(n.yaw, atan2f(sk8.pos.z - n.p.z, sk8.pos.x - n.p.x), 1 - expf(-5 * dt));
      n.pose = PK_NONE;
      if (n.rag >= 0) n.puppet = false;
    }
    if (g.wait > 0) {
      if ((g.wait -= dt) <= 0) {
        if (g.turn == 0) {
          g.call = call();
          g.t = 14;
          gDash.talk(rival(), fmt("%s. Your go.", g.call.c_str()));
        } else {
          g.call.clear();
          g.t = 16;
        }
        run.clear();
        gTricks.clear();
      }
      return;
    }
    g.t -= dt;
    const bool down = sk8.st == SK_GROUND && !sk8.manual;
    quiet = down ? quiet + dt : 0;
    const bool fell = sk8.st == SK_BAIL;
    if (g.turn == 0) {
      const bool got = did(run, g.call) && (sk8.st == SK_GROUND) && !fell;
      if (got || fell || g.t <= 0) {
        if (got) {
          gDash.say("LANDED", g.call, 0x62d884, 1.6f);
          g.turn = 1;
        } else {
          g.mine++;
          gDash.say(std::string(WORD).substr(0, g.mine), fell ? "Down you went. That is a letter" : "Too slow. That is a letter", 0xff8a3a, 2.2f);
          g.turn = 1;
        }
        snd.play(got ? SX_BANK : SX_FAILED, .5f);
        g.wait = fell ? 3.4f : 1.8f;
      }
    } else {
      const bool set = !run.empty() && quiet > .15f && !fell;
      if (set) {
        std::string best = run[0];
        for (auto &q : run)
          if (hardOf(q) > hardOf(best)) best = q;
        const bool miss = r.f() < clampf(hardOf(best) * (1.15f - .11f * std::min(4, wins)), .08f, .95f);
        if (miss) {
          g.his++;
          gDash.say(std::string(WORD).substr(0, g.his), fmt("%s cannot match your %s", rival(), best.c_str()), 0x62d884, 2.4f);
        } else
          gDash.say("MATCHED", fmt("%s lands the %s too", rival(), best.c_str()), 0xffc020, 2);
        g.turn = 0;
        g.wait = 2.2f;
      } else if (fell || g.t <= 0) {
        gDash.hint(fell ? "You fell on your own call. It passes" : "No trick called. It passes", 2.5f);
        g.turn = 0;
        g.wait = fell ? 3.2f : 1.4f;
      }
    }
    if (g.mine >= 5) endDuel(false);
    else if (g.his >= 5) endDuel(true);
  }
  void slams(float dt) {
    const bool down = hero.mode == PM_BOARD && sk8.st == SK_BAIL;
    if (down && !slam.on) {
      slam = {};
      slam.on = true;
      slam.p0 = sk8.pos;
      slam.y0 = sk8.pos.y;
      slam.v = sk8.sk.j[J_PELVIS];
    }
    if (!slam.on) return;
    if (down && sk8.bailT < 1.9f) {
      slam.t += dt;
      const vec3 v = (sk8.rp[J_PELVIS] - sk8.rq[J_PELVIS]) * (1 / DT), h = (sk8.rp[J_HEAD] - sk8.rq[J_HEAD]) * (1 / DT);
      static vec3 v0, h0;
      if (slam.t < .05f) v0 = v, h0 = h;
      const float k = std::max(len(v - v0), len(h - h0) * .9f);
      if (k > 2.2f) {
        slam.hit += k * k * 8;
        if (k > 3.4f && slam.bones < 24) slam.bones += 1 + (int)((k - 3.4f) * .6f);
      }
      v0 = v;
      h0 = h;
      slam.drop = std::max(slam.drop, slam.y0 - sk8.pos.y);
      return;
    }
    slam.on = false;
    const long pts = (long)(slam.hit + slam.drop * slam.drop * 90 + len(flat(sk8.pos - slam.p0)) * 55) / 10 * 10;
    if (pts < 600) return;
    const bool rec = pts > slamBest;
    const long pay = std::min(400L, pts / 60);
    if (rec) slamBest = pts;
    places.pay(pay);
    fans += (int)std::min(300L, pts / 40);
    ouch = true;
    gDash.say(fmt("SLAM %s", commas(pts).c_str()), fmt("%s%d broken bone%s. Somebody filmed it: $%ld", rec ? "Your worst yet! " : "", slam.bones, slam.bones == 1 ? "" : "s", pay), 0xff8a3a, 3);
  }
  void step(const Input &in, float dt) {
    if (!gTricks.empty()) {
      run.insert(run.end(), gTricks.begin(), gTricks.end());
      gTricks.clear();
    }
    slams(dt);
    if (sk8.st == SK_BAIL || (!g.on && run.size() > 24)) run.clear();
    const auto &L = list();
    for (int i = 0; i < (int)L.size(); i++) gDash.blip(L[i].p, tier[i] >= 3 ? 0x62d884 : 0xffb030, BI_SKATE, false, tier[i] >= 3 ? "Your spot" : "Spot battle");
    near_ = -1;
    if (g.on) {
      letters(dt);
      if (g.turn == 0 && sk8.st == SK_GROUND && g.wait > 0) run.clear();
      return;
    }
    if (at >= 0) {
      const Spot &s = L[at];
      t -= dt;
      const long goal = s.goal[std::min(2, tier[at])], now_ = sk8.score - from;
      const bool out = hero.mode != PM_BOARD || len(flat(hero.p - s.p)) > 95;
      const bool live = sk8.cb.on || sk8.st == SK_AIR || sk8.st == SK_GRIND;
      if (now_ >= goal) {
        const long pay = 150 * (tier[at] + 1);
        tier[at] = std::min(3, tier[at] + 1);
        places.pay(pay);
        fans += 120 * tier[at];
        gDash.say(tier[at] >= 3 ? "THIS SPOT IS YOURS" : "NEW TOP SCORE", fmt("%s points at %s. $%ld", commas(now_).c_str(), s.name, pay), 0x62d884, 4);
        snd.play(SX_PASSED, .8f);
        life.cheer(hero.p, .9f);
        at = -1;
      } else if (out || (t <= 0 && !live) || t < -20) {
        gDash.say("NOT TODAY", out ? "You left the spot" : fmt("%s of %s points", commas(now_).c_str(), commas(goal).c_str()), 0xff5a4a, 3);
        snd.play(SX_FAILED, .6f);
        at = -1;
      }
      return;
    }
    if (hero.mode != PM_BOARD || sk8.st != SK_GROUND || missions.cur >= 0 || len(hero.v) > 4 || sk8.towCan >= 0 || sk8.tow >= 0) return;
    for (int i = 0; i < (int)L.size(); i++)
      if (len(flat(hero.p - L[i].p)) < 7) near_ = i;
    if (near_ < 0) return;
    gDash.hint(tier[near_] >= 3 ? "[E] Play letters against a rival" : "[E] Spot battle     [T] Play letters", .2f);
    if (in.hit[K_ACT] && tier[near_] < 3) begin(near_);
    else if (in.hit[K_T] || in.hit[K_ACT]) duel();
  }
  void draw(MB &b, const View &v) const {
    if (busy()) return;
    for (int i = 0; i < (int)list().size(); i++) {
      const vec3 p = spotAt(list()[i]);
      if (len(p - v.eye) > 90) continue;
      const vec3 c = tier[i] >= 3 ? rgb(0x62d884) : rgb(0xffb030);
      b.st = S(c, M_PLAIN, .6f, 1.4f);
      const int N = 28;
      for (int k = 0; k < N; k += 2) {
        const float a = TAU * k / N + gTime * .3f, e = a + TAU / N;
        b.quad(p + vec3{cosf(a) * 2.2f, .03f, sinf(a) * 2.2f}, p + vec3{cosf(a) * 2.5f, .03f, sinf(a) * 2.5f}, p + vec3{cosf(e) * 2.5f, .03f, sinf(e) * 2.5f},
               p + vec3{cosf(e) * 2.2f, .03f, sinf(e) * 2.2f});
      }
    }
  }
  void paint() const {
    if (at >= 0) {
      const long goal = list()[at].goal[std::min(2, tier[at])], n = sk8.score - from + (sk8.cb.on ? (long)sk8.cb.base * std::max(1, sk8.cb.mult) : 0);
      const float x = ink.W * .5f, y = 112;
      ink.box(x - 170, y, 340, 66, 10, Ink::C(0x101016, .82f), {0, 0, 0, -1}, 2, Ink::C(0x62d884, .6f));
      ink.text(FN_CAPS, 24, x - 152, y + 24, Ink::C(t < 10 ? 0xff6a5a : 0xf4f0e6), fmt("%d", std::max(0, (int)ceilf(t))), -1);
      ink.text(FN_CAPS, 18, x + 152, y + 24, Ink::C(0xf4f0e6), commas(n) + " / " + commas(goal), 1);
      ink.box(x - 152, y + 44, 304, 10, 4, Ink::C(0x2a2a34));
      const float k = sat((float)n / goal);
      if (k > .03f) ink.box(x - 152, y + 44, 304 * k, 10, 4, Ink::C(k >= 1 ? 0x62d884 : 0xffb030));
    }
    if (g.on) {
      const float x = ink.W * .5f, y = 108, w = 460;
      ink.box(x - w / 2, y, w, 84, 10, Ink::C(0x101016, .84f), {0, 0, 0, -1}, 2, Ink::C(0xffb030, .6f));
      for (int s = 0; s < 2; s++) {
        const float X = s ? x + w / 2 - 20 : x - w / 2 + 20;
        ink.text(FN_CAPS, 13, X, y + 20, Ink::C(0xf4f0e6, .75f), s ? rival() : "YOU", s ? 1 : -1);
        for (int k = 0; k < 5; k++) {
          const bool got = k < (s ? g.his : g.mine);
          ink.text(FN_CAPS, 24, s ? X - (4 - k) * 21.f : X + k * 21.f, y + 48, Ink::C(got ? 0xff5a4a : 0x55555f), std::string(1, WORD[k]), s ? 1 : -1);
        }
      }
      ink.text(FN_CAPS, 15, x, y + 26, Ink::C(0xffc020), g.wait > 0 ? "" : g.turn == 0 ? "LAND THIS" : "YOUR CALL", 0);
      ink.text(FN_CAPS, 17, x, y + 50, Ink::C(0xffffff), g.wait > 0 ? "..." : g.turn == 0 ? g.call : "ANY TRICK", 0);
      if (g.wait <= 0) ink.text(FN_CAPS, 14, x, y + 71, Ink::C(g.t < 4 ? 0xff6a5a : 0xf4f0e6, .85f), fmt("%d", std::max(0, (int)ceilf(g.t))), 0);
    }
  }
};
static Spots spots;
