// The shops that are open: people behind the counter and in front of it, things to buy, things to play, things to break. The rooms are Kit::rooms().
#pragma once
#include "gridlock_shopkit.hpp"

struct Shops {
  typedef Kit::Room Room;
  struct Item {
    int kind, v;
    vec3 p;
    float yaw;
    vec3 h;
    float hp;
    bool broken = false;
  };  // p: middle of its foot (or of the thing itself when it hangs), in the room; h: half its size; hp: 0 cannot be broken, below 0 only by a blast
  struct Seat {
    int inst;
    vec3 p;
    float yaw;
  };
  enum Inst { IN_ELECTRIC, IN_ACOUSTIC, IN_BASS, IN_KEYS, IN_DRUMS };
  struct Spot {  // where somebody likes to stand, in the room, and which way he looks there
    vec3 p;
    float dx, dz;
  };
  struct Person {
    bool clerk = false, gone = false, down = false, run = false, walks = false;
    std::vector<Spot> spot;  // those he goes round between
    int on = 0;              // the one he is at or on his way to
    float stay = 4;
    vec3 home;
    float yaw = 0, t = 0, ph = 0;
    int slot = -1, id = 0, hold = HD_NONE, leg = 0;
    Look look;
  };
  struct State {
    const Room *q = nullptr;
    std::vector<Item> item;
    std::vector<Seat> seat;
    std::vector<Person> folk;
    std::vector<vec3> service;
    std::vector<vec4> stands;  // what stands on the floor: middle and half its size. How high: tops
    std::vector<float> tops;
    GpuMesh mesh, glass;
    bool dirty = true, live = false, pane[2] = {true, true}, fought = false, greeted = false;
    int sol[2] = {-1, -1}, broken = 0, stage = 0;
    float anger = 0, rob = 0, robbed = -1e9f, away = 0, alarm = 0, grudge = 0;
    long till = 0, took = 0;
  };
  std::vector<State> v;
  Rng r{4242};
  long bank = 0;
  int smashed = 0;
  int at = -1;  // the shop he is in
  float mused = -9;

  // ---- what stands where ----
  static int addSolid(vec3 c, vec3 h, float yaw, bool thin) {
    Kit k;
    k.solid(SOL_BOX, c, h, yaw, c.y - h.y, c.y + h.y, c.y + h.y, SF_WOOD, thin);
    int i = W.sSol.take(1);
    if (W.sSol.top > (int)W.sol.size()) W.sol.resize(W.sSol.top);
    W.mark.resize(W.sol.size(), 0);
    W.sol[i] = k.sol[0];
    vec2 q = k.sol[0].reach();
    for (int b = World::cz(c.z - q.y - 1.3f); b <= World::cz(c.z + q.y + 1.3f); b++)
      for (int a = World::cx(c.x - q.x - 1.3f); a <= World::cx(c.x + q.x + 1.3f); a++) W.cell[b * World::GX + a].push_back(i);
    return i;
  }
  static float wallYaw(const Room &q) { return atan2f(q.r.z, q.r.x); }
  // Everything that is not needed to do business.
  template <class Put, class Who, class Roams>
  void dress(State &s, const Put &put, const Who &who, const Roams &roams) {
    const Room &q = *s.q;
    const float w = q.w, D = q.D, H = q.H, c = w * .5f, back = -D + .06f, cz = -D + 2.3f, half = std::min(w * .5f - 1.5f, 3.2f), LT = PI / 2, RT = -PI / 2, xl = .18f, xr = w - .18f;
    auto shopper = [&] { return randomLook(r); };
    put(IT_EXIT, 0, {q.door, 2.98f, -.33f}, PI, {.21f, .09f, .03f}, .1f);
    put(IT_CAMERA, 0, {w - .5f, H, -.75f}, RT, {.09f, .06f, .09f}, 0);
    for (int i = 0; i < 2; i++) put(IT_VENT, 0, {c + (i ? 2.4f : -2.4f), H, -D * .35f}, 0, {.30f, .02f, .30f}, 0);
    switch (q.kind) {
      case Kit::RM_GUNS: {
        put(IT_RUG, 3, {q.door, .02f, -.95f}, 0, {.95f, .01f, .45f}, 0);
        put(IT_RUG, 0, {c, .02f, cz + 1.0f}, 0, {half * .85f, .01f, .42f}, 0);
        put(IT_GUNRACK, 0, {.44f, 0, -2.6f}, LT, {.95f, .62f, .24f}, .6f, true);
        put(IT_NEON, 0, {xl, 2.45f, -2.6f}, LT, {.80f, .32f, .05f}, .15f);
        put(IT_MANNEQUIN, 0, {1.1f, 0, -.95f}, 0, {.20f, .87f, .16f}, .3f, true);
        put(IT_MANNEQUIN, 1, {w - 1.1f, 0, -.95f}, 0, {.20f, .87f, .16f}, .3f, true);
        for (float d : {-2.2f, 2.2f}) put(IT_GONDOLA, 0, {c + d, 0, -3.7f}, PI / 2, {1.0f, .60f, .30f}, .6f, true);
        put(IT_SAFE, 0, {.62f, 0, -D + .5f}, 0, {.36f, .52f, .34f}, 0, true);
        put(IT_BACKBAR, 0, {c, 0, back + .25f}, 0, {half, .42f, .24f}, .6f, true);
        put(IT_TROPHY, 0, {xr, 2.75f, -4.1f}, RT, {.28f, .35f, .28f}, .2f);
        put(IT_WARN, 0, {xr, 1.95f, -1.55f}, RT, {.46f, .23f, .02f}, .1f);
        put(IT_FRAME, FR_RANGE, {xr, 1.85f, -D + 1.1f}, RT, {.40f, .28f, .02f}, .1f);
        put(IT_FRAME, FR_DEER, {xl, 2.0f, -D + 1.7f}, LT, {.46f, .32f, .02f}, .1f);
        for (float d : {-half * .62f, 0.f, half * .62f}) put(IT_PENDANT, 0, {c + d, H, cz}, 0, {.20f, 1.0f, .20f}, .15f);
        put(IT_FAN, 0, {c, H, -4.0f}, 0, {.75f, .2f, .75f}, 0);
        roams({{{1.55f, .02f, -2.6f}, -1, 0}, {{1.55f, .02f, -5.3f}, -1, 0}, {{c + 1.1f, .02f, -3.4f}, 1, 0}, {{w - 1.35f, .02f, -4.9f}, 1, 0}});
        who(false, 1.6f, -4.6f, -1, 0, HD_NONE, shopper());
        roams({{{c - 1.1f, .02f, -3.9f}, -1, 0}, {{c - 1.7f, .02f, cz + 1.0f}, 0, -1}, {{1.55f, .02f, -2.4f}, -1, 0}});
      } break;
      case Kit::RM_PIZZA: {
        put(IT_RUG, 3, {q.door, .02f, -.95f}, 0, {.95f, .01f, .45f}, 0);
        put(IT_FRIDGE, 1, {w - .52f, 0, -5.85f}, RT, {.52f, 1.0f, .34f}, .6f, true);
        put(IT_BIN, 0, {w - .42f, 0, -4.95f}, RT, {.22f, .46f, .20f}, .4f, true);
        put(IT_ARCADE, 0, {.54f, 0, -5.25f}, LT, {.34f, .87f, .37f}, .5f, true);
        put(IT_JUKE, 0, {.48f, 0, -6.3f}, LT, {.42f, .71f, .28f}, .5f, true);
        put(IT_SODA, 0, {c + half - 1.45f, 1.0f, cz - .05f}, 0, {.33f, .24f, .14f}, .3f);
        put(IT_HOOD, 0, {c - 1.0f, 1.85f, back + .42f}, 0, {.95f, H - 2.6f, .42f}, 0);
        put(IT_PREP, 0, {c + 1.15f, .92f, back + .3f}, 0, {.68f, .2f, .2f}, 0);
        if (c - 1.95f > 2.0f) put(IT_CANS, 0, {(c - 1.95f + .2f) * .5f, 1.35f, back}, 0, {(c - 1.95f) * .5f - .25f, .33f, .13f}, .2f);
        put(IT_FRAME, FR_NONNA, {xl, 2.0f, -1.45f}, LT, {.40f, .28f, .02f}, .1f);
        put(IT_FRAME, FR_SKYLINE + 100, {xl, 2.05f, -2.55f}, LT, {.46f, .32f, .02f}, .1f);
        put(IT_FRAME, FR_PIE, {xl, 2.0f, -3.6f}, LT, {.40f, .28f, .02f}, .1f);
        put(IT_FRAME, FR_BRIDGE + 100, {xr, 2.0f, -1.45f}, RT, {.40f, .28f, .02f}, .1f);
        put(IT_WARN, 1, {xr, 2.0f, -2.55f}, RT, {.46f, .23f, .02f}, .1f);
        put(IT_FRAME, FR_FIELD, {xr, 2.0f, -3.6f}, RT, {.40f, .28f, .02f}, .1f);
        put(IT_NEON, 1, {xl, 2.62f, -5.75f}, LT, {.90f, .36f, .05f}, .15f);
        for (float z : {-2.55f, -5.0f}) put(IT_BUNTING, 0, {c, H - .18f, z}, 0, {w * .5f - .18f, .30f, .02f}, 0);
        for (float d : {-half * .6f, 0.f, half * .6f}) put(IT_PENDANT, 0, {c + d, H, cz + .1f}, 0, {.20f, 1.0f, .20f}, .15f);
        roams({{{1.45f, .02f, -5.25f}, -1, 0}, {{w - 1.35f, .02f, -5.85f}, 1, 0}, {{c + .3f, .02f, -5.2f}, 0, -1}});
        who(false, w - 1.4f, -5.75f, 1, 0, HD_NONE, shopper());
        roams({{{c + 1.5f, .02f, cz + 1.05f}, 0, -1}, {{c - .3f, .02f, -4.4f}, 0, -1}});
      } break;
      case Kit::RM_DONUT: {
        put(IT_RUG, 3, {q.door, .02f, -.95f}, 0, {.95f, .01f, .45f}, 0);
        put(IT_RUG, 4, {c, .02f, -3.3f}, 0, {1.15f, .01f, 1.15f}, 0);
        put(IT_COUNTER, 2, {std::min(c + 2.75f, w - .95f), 0, back + .3f}, 0, {.72f, .46f, .28f}, 0, true);
        put(IT_COFFEE, 0, {std::min(c + 2.65f, w - 1.05f), .92f, back + .3f}, 0, {.5f, .22f, .22f}, .3f);
        put(IT_BAR, 1, {w - .36f, 0, -3.95f}, RT, {1.05f, .53f, .19f}, 0, true);
        for (float z : {-3.25f, -3.95f, -4.65f}) put(IT_TALL, 1, {w - .86f, 0, z}, 0, {.18f, .39f, .18f}, .4f);
        put(IT_FRIDGE, 2, {.52f, 0, -3.25f}, LT, {.50f, 1.0f, .34f}, .6f, true);
        put(IT_GUMBALL, 0, {.48f, 0, -4.15f}, LT, {.17f, .62f, .17f}, .2f, true);
        put(IT_NEON, 2, {xr, 2.35f, -3.95f}, RT, {1.0f, .36f, .05f}, .15f);
        put(IT_FRAME, FR_RING, {xr, 1.95f, -1.6f}, RT, {.40f, .28f, .02f}, .1f);
        put(IT_FRAME, FR_COP + 100, {xl, 1.95f, -1.6f}, LT, {.46f, .32f, .02f}, .1f);
        put(IT_WARN, 2, {xr, 1.9f, -6.6f}, RT, {.46f, .23f, .02f}, .1f);
        put(IT_FRAME, FR_SKYLINE, {xl, 2.0f, -D + 1.5f}, LT, {.40f, .28f, .02f}, .1f);
        for (float d : {-half * .7f, -.1f, half * .55f}) put(IT_PENDANT, 1, {c + d, H, cz}, 0, {.13f, .95f, .13f}, .15f);
        put(IT_BIN, 1, {w - .42f, 0, -.72f}, RT, {.22f, .46f, .20f}, .4f, true);
        roams({{{c - .9f, .02f, cz + 1.05f}, 0, -1}});
        s.folk.back().spot.clear();
        who(false, c - 1.6f, cz + 1.05f, 0, -1, HD_NONE, shopper());
        roams({{{1.45f, .02f, -3.3f}, -1, 0}, {{c - .2f, .02f, -5.4f}, 0, -1}, {{c + .7f, .02f, cz + 1.05f}, 0, -1}});
      } break;
      case Kit::RM_GUITAR: {
        put(IT_RUG, 3, {q.door, .02f, -.95f}, 0, {.95f, .01f, .45f}, 0);
        put(IT_RUG, 1, {1.55f, .02f, -3.8f}, PI / 2, {1.25f, .01f, .80f}, 0);
        put(IT_RUG, 1, {c + 2.6f, .02f, -1.35f}, 0, {1.15f, .01f, .90f}, 0);
        put(IT_BINREC, 0, {c - 1.95f, 0, -4.75f}, 0, {.74f, .43f, .34f}, .5f, true);
        put(IT_GONDOLA, 1, {c + 2.5f, 0, -4.55f}, PI / 2, {.90f, .60f, .28f}, .5f, true);
        put(IT_BACKBAR, 1, {c + .8f, 0, back + .25f}, 0, {half - 1.1f, .42f, .24f}, .6f, true);
        for (int i = 0; i < 3; i++) put(IT_GOLDREC, i, {xr, 1.75f, -2.25f - i * .66f}, RT, {.25f, .31f, .02f}, .1f);
        put(IT_NEON, 3, {xl, 2.72f, -2.75f}, LT, {.82f, .36f, .05f}, .15f);
        for (int i = 0; i < 4; i++) put(IT_GUITAR, (const int[]){4, 5, 3, 0}[i], {.24f, 2.36f, -D * .40f - i * .62f}, LT, {.17f, .5f, .06f}, .3f);
        put(IT_WARN, 3, {xr, 1.95f, -D + 1.3f}, RT, {.46f, .23f, .02f}, .1f);
        put(IT_FRAME, FR_SKYLINE + 100, {xl, 1.95f, -D + 1.2f}, LT, {.46f, .32f, .02f}, .1f);
        put(IT_AMP, 1, {.55f, 0, -D + 1.1f}, LT, {.34f, .36f, .20f}, .6f, true);
        put(IT_MANNEQUIN, 2, {w - 1.55f, 0, -.80f}, 0, {.20f, .87f, .16f}, .3f, true);
        put(IT_SPOTS, 2, {c, H, -2.3f}, 0, {w * .36f, .2f, .1f}, 0);
        put(IT_SPOTS, 1, {c, H, -D + 1.9f}, 0, {w * .40f, .2f, .1f}, 0);
        put(IT_DUCT, 0, {c, H - .24f, -4.6f}, 0, {w * .5f - .2f, .17f, .17f}, 0);
        roams({{{c - 1.9f, .02f, -5.6f}, 0, 1}, {{c + 1.75f, .02f, -4.6f}, 1, 0}});
        s.folk[1].spot = {{q.local(s.folk[1].home), 1, 0}, {{w - 1.6f, .02f, -2.9f}, 1, 0}, {{w - 1.7f, .02f, -6.4f}, 1, 0}};
      } break;
      case Kit::RM_BANK: {
        put(IT_RUG, 2, {c, .02f, -3.7f}, 0, {1.15f, .01f, 2.9f}, 0);
        for (float x : {.52f, w - .52f})
          for (float z : {-2.95f, -5.55f}) put(IT_COLUMN, 0, {x, 0, z}, 0, {.25f, H * .5f, .25f}, 0, true);
        for (float z : {-3.75f, -4.70f}) put(IT_ATM, 0, {.42f, 0, z}, LT, {.36f, .98f, .24f}, .8f, true);
        put(IT_CHANDELIER, 0, {c, H, -4.2f}, 0, {.6f, .4f, .6f}, .5f);
        put(IT_SOFA, 1, {w - .62f, 0, -4.25f}, RT, {.82f, .45f, .38f}, .7f, true);
        put(IT_LOW, 0, {w - 1.55f, 0, -4.25f}, RT, {.45f, .20f, .26f}, .4f, true);
        put(IT_CLOCKS, 0, {xr, 2.55f, -6.75f}, RT, {.88f, .30f, .05f}, .2f);
        put(IT_FRAME, FR_FOUNDER + 200, {xl, 2.15f, -1.75f}, LT, {.56f, .40f, .03f}, .2f);
        put(IT_FRAME, FR_BRIDGE + 200, {xr, 2.15f, -1.75f}, RT, {.56f, .40f, .03f}, .2f);
        for (float d : {-1.f, 1.f}) put(IT_BOXES, 0, {c + d * (1.45f + (c - 1.7f) * .5f), 1.45f, back}, 0, {(c - 1.7f) * .5f, 1.12f, .03f}, 0);
        put(IT_CASH, 0, {c + 1.95f, 0, back + .62f}, 0, {.40f, .42f, .22f}, .3f, true);
        put(IT_PODIUM, 0, {2.2f, 0, -5.55f}, 0, {.24f, .52f, .24f}, .4f, true);
        put(IT_WARN, 4, {xl, 2.05f, -6.45f}, LT, {.52f, .26f, .02f}, .1f);
        put(IT_CHAIR, 1, {2.42f, 0, -1.9f}, RT, {.21f, .46f, .20f}, .4f, true);
        put(IT_CAMERA, 0, {.5f, H, -6.8f}, LT, {.09f, .06f, .09f}, 0);
        who(false, .62f, -1.9f, 1, 0, HD_NONE, roleLook(RL_CLERK, r));
        who(false, 1.3f, -3.75f, -1, 0, HD_NONE, shopper());
        roams({{{2.2f, .02f, -4.75f}, 0, -1}, {{w - 2.3f, .02f, -2.8f}, 1, -.3f}, {{1.3f, .02f, -4.7f}, -1, 0}});
      } break;
    }
  }
  float look(vec3 o, vec3 d, float L) const {
    if (at < 0) return L;
    const State &s = v[at];
    const vec3 a = s.q->local(o), e{dot(d, s.q->r), d.y, dot(d, s.q->out)};
    float best = L;
    for (size_t i = 0; i < s.stands.size(); i++) {
      const vec4 &k = s.stands[i];
      if (s.tops[i] < 1.25f) continue;
      const float lo[3] = {k.x - k.z - .26f, 0, k.y - k.w - .10f}, hi[3] = {k.x + k.z + .26f, s.tops[i] + .1f, k.y + k.w + .10f}, p[3] = {a.x, a.y, a.z}, q[3] = {e.x, e.y, e.z};
      float t0 = 0, t1 = best + .3f;
      for (int j = 0; j < 3; j++) {
        const float g = fabsf(q[j]) < 1e-5f ? 1e-5f : q[j], x = (lo[j] - p[j]) / g, y = (hi[j] - p[j]) / g;
        t0 = std::max(t0, std::min(x, y)), t1 = std::min(t1, std::max(x, y));
      }
      if (t0 < t1 && t0 > 0) best = std::min(best, t0 - .25f);
    }
    return best;
  }
  // Can one walk straight from a to b, both in the room, without bumping into the furniture?
  static bool way(const State &s, vec3 a, vec3 b) {
    for (auto &k : s.stands) {
      float t0 = 0, t1 = 1;
      const float o[2] = {a.x - k.x, a.z - k.y}, d[2] = {b.x - a.x, b.z - a.z}, h[2] = {k.z + .26f, k.w + .26f};
      for (int i = 0; i < 2; i++) {
        if (fabsf(d[i]) < 1e-4f) {
          if (fabsf(o[i]) > h[i]) t0 = 2;
          continue;
        }
        float p = (-h[i] - o[i]) / d[i], q = (h[i] - o[i]) / d[i];
        if (p > q) std::swap(p, q);
        t0 = std::max(t0, p), t1 = std::min(t1, q);
      }
      if (t0 < t1) return false;
    }
    return true;
  }
  void furnish(State &s) {
    const Room &q = *s.q;
    const float w = q.w, D = q.D, c = w * .5f, back = -D + .06f;
    auto put = [&](int k, int v_, vec3 p, float yaw, vec3 h, float hp, bool solid = false) {
      s.item.push_back({k, v_, p, yaw, h, hp});
      if (solid) {
        const bool turned = fabsf(sinf(yaw)) > .7f;
        addSolid(q.at(p.x, p.y + h.y, p.z), turned ? vec3{h.z, h.y, h.x} : h, wallYaw(q), true);
      }
      if (p.y < .1f && k != IT_RUG && (solid || k == IT_STOOL || k == IT_STAND || k == IT_TALL || k == IT_ROPE)) {
        const bool turned = fabsf(sinf(yaw)) > .7f;
        s.stands.push_back({p.x, p.z, turned ? h.z : h.x, turned ? h.x : h.z});
        s.tops.push_back(h.y * 2);
      }
    };
    auto who = [&](bool clerk, float x, float z, float dx, float dz, int hold, const Look &k) {
      Person p;
      p.clerk = clerk;
      p.home = q.at(x, .02f, z);
      p.yaw = q.yaw(dx, dz);
      p.hold = hold;
      p.look = k;
      p.ph = r.r(0, 9);
      s.folk.push_back(p);
    };
    auto roams = [&](std::initializer_list<Spot> l) {  // the person just put in goes round between these and where he stands now
      Person &p = s.folk.back();
      const vec3 h = q.local(p.home);
      p.spot = {{{h.x, .02f, h.z}, cosf(p.yaw) * q.r.x + sinf(p.yaw) * q.r.z, cosf(p.yaw) * q.out.x + sinf(p.yaw) * q.out.z}};
      p.spot.insert(p.spot.end(), l.begin(), l.end());
      p.stay = r.r(3, 12);
    };
    const float cz = -D + 2.3f, half = std::min(w * .5f - 1.5f, 3.2f);
    auto shopper = [&] { return randomLook(r); };
    switch (q.kind) {
      case Kit::RM_GUNS: {
        put(IT_CASE, 0, {c, 0, cz}, 0, {half, .5f, .30f}, .5f, true);
        put(IT_TILL, 0, {c + half - .5f, 1.02f, cz}, PI, {.2f, .2f, .2f}, .4f);
        put(IT_PEGS, 0, {c, 2.05f, back}, 0, {half + .6f, .95f, .02f}, 0);
        static const int wall[] = {WP_RIFLE, WP_SHOTGUN, WP_SNIPER, WP_SMG, WP_ROCKET, WP_MINIGUN, WP_REVOLVER, WP_PISTOL, WP_KNIFE, WP_CROWBAR, WP_BAT};
        for (int i = 0; i < 6; i++) put(IT_GUN, wall[i], {c + (i % 2 ? .25f : -half + .1f) + .15f, 2.68f - (i / 2) * .5f, back + .09f}, 0, {.5f, .1f, .05f}, 0);
        for (int i = 6; i < 11; i++) put(IT_GUN, wall[i], {.26f, 2.4f - (i - 6) * .36f, -D * .55f}, PI / 2, {.3f, .1f, .05f}, 0);
        put(IT_PEGS, 0, {.18f, 1.75f, -D * .55f}, PI / 2, {1.0f, 1.0f, .02f}, 0);
        for (float z : {-D * .32f, -D * .5f}) put(IT_AMMO, (int)(z * -9), {w - .55f, 0, z}, -PI / 2, {.55f, .3f, .2f}, .6f, true);
        for (int i = 0; i < 2; i++) put(IT_TARGET, 0, {w - .18f, 1.75f, -D * (.32f + .18f * i)}, -PI / 2, {.38f, .57f, .02f}, .1f);
        put(IT_MENU, ShopArt::RM_G, {c + half + .1f, 1.9f, back + .05f}, 0, {.0f, .0f, .02f}, 0);
        s.item.pop_back();
        put(IT_MENU, ShopArt::RM_G, {w - .2f, 1.85f, -D * .76f}, -PI / 2, {.8f, .42f, .03f}, .4f);
        s.service.push_back({c, 0, cz + .95f});
        Look k = roleLook(RL_WORKER, r);
        k.hatT = 2;
        k.top = rgb(0x4a5a34);
        who(true, c, cz - .75f, 0, 1, HD_NONE, k);
        who(false, w - 1.6f, -D * .42f, 1, 0, HD_NONE, shopper());
        s.till = 420;
      } break;
      case Kit::RM_PIZZA: {
        put(IT_COUNTER, 1, {c + .9f, 0, cz}, 0, {half - .9f, .5f, .32f}, 0, true);
        put(IT_CASE, 1, {c - half + .85f, 0, cz}, 0, {.85f, .62f, .32f}, .5f, true);
        put(IT_TILL, 0, {c + half - .5f, 1.02f, cz}, PI, {.2f, .2f, .2f}, .4f);
        put(IT_OVEN, 0, {c - 1.0f, 0, back + .42f}, 0, {.95f, .85f, .42f}, 0, true);
        put(IT_COUNTER, 1, {c + 1.5f, 0, back + .3f}, 0, {1.3f, .46f, .28f}, 0, true);
        put(IT_PIES, 0, {c + 2.2f, .94f, back + .3f}, 0, {.22f, .25f, .22f}, .2f);
        put(IT_MENU, ShopArt::RM_P, {c + 1.3f, 2.55f, back + .04f}, 0, {1.15f, .58f, .03f}, .4f);
        for (int i = 0; i < 4; i++) {
          const float x = i % 2 ? w - 1.25f : 1.25f, z = -1.5f - (i / 2) * 2.1f;
          if (z < cz + 1.4f) continue;
          put(IT_TABLE, 0, {x, 0, z}, 0, {.40f, .38f, .40f}, .6f, true);
          for (float d : {-.68f, .68f}) put(IT_STOOL, 0, {x, 0, z + d}, 0, {.17f, .26f, .17f}, .4f);
          put(IT_LAMP, 0, {x, q.H - .75f, z}, 0, {.2f, .2f, .2f}, .2f);
        }
        put(IT_PLANT, 0, {w - .5f, 0, -.7f}, 0, {.2f, .5f, .2f}, .3f, true);
        s.service.push_back({c + .5f, 0, cz + .95f});
        who(true, c + .8f, cz - .65f, 0, 1, HD_NONE, roleLook(RL_COOK, r));
        who(true, c - 1.0f, back + 1.35f, 0, -1, HD_NONE, roleLook(RL_COOK, r));
        who(false, 1.25f, -1.5f - .95f, 0, 1, HD_EAT, shopper());
        who(false, w - 1.25f, -1.5f + .95f, 0, -1, HD_EAT, shopper());
        who(false, c - 1.3f, cz + 1.0f, 0, -1, HD_NONE, shopper());
        s.till = 260;
      } break;
      case Kit::RM_DONUT: {
        put(IT_CASE, 2, {c - .5f, 0, cz}, 0, {half - .5f, .62f, .32f}, .5f, true);
        put(IT_COUNTER, 2, {c + half - .5f, 0, cz}, 0, {.5f, .5f, .32f}, 0, true);
        put(IT_TILL, 0, {c + half - .5f, 1.02f, cz}, PI, {.2f, .2f, .2f}, .4f);
        for (int i = 0; i < 2; i++) put(IT_RACK, i, {c - 1.6f + i * 2.4f, 0, back + .24f}, 0, {1.1f, 1.15f, .2f}, .5f, true);
        put(IT_MENU, ShopArt::RM_D, {.2f, 2.0f, -D * .5f}, PI / 2, {1.1f, .55f, .03f}, .4f);
        put(IT_GIANT, 0, {c, q.H - 1.05f, -D * .42f}, 0, {.9f, .9f, .3f}, .5f);
        for (int i = 0; i < 2; i++) {
          const float x = i % 2 ? w - 1.25f : 1.25f;
          put(IT_TABLE, 1, {x, 0, -1.6f}, 0, {.40f, .38f, .40f}, .6f, true);
          for (float d : {-.68f, .68f}) put(IT_STOOL, 1, {x, 0, -1.6f + d}, 0, {.17f, .26f, .17f}, .4f);
        }
        put(IT_PLANT, 1, {w - .5f, 0, -D * .55f}, 0, {.2f, .5f, .2f}, .3f, true);
        s.service.push_back({c + half - .9f, 0, cz + .95f});
        Look k = roleLook(RL_COOK, r);
        k.top = rgb(0xf27aae);
        who(true, c + half - .9f, cz - .7f, 0, 1, HD_NONE, k);
        who(false, 1.25f, -1.6f - .95f, 0, 1, HD_EAT, roleLook(RL_COP, r));
        who(false, w - 1.25f, -1.6f + .95f, 0, -1, HD_EAT, shopper());
        s.till = 220;
      } break;
      case Kit::RM_GUITAR: {
        put(IT_CASE, 3, {c + .8f, 0, cz}, 0, {half - 1.1f, .5f, .30f}, .5f, true);
        put(IT_TILL, 0, {c + half - .8f, 1.02f, cz}, PI, {.2f, .2f, .2f}, .4f);
        for (int i = 0; i < 8; i++) {  // the wall of guitars
          static const int kind[] = {0, 3, 4, 5, 3, 2, 0, 4};
          put(IT_GUITAR, kind[i], {.9f + i * (w - 1.8f) / 7, 1.55f, back + .06f}, 0, {.17f, .5f, .06f}, .3f);
        }
        for (int i = 0; i < 4; i++) put(IT_GUITAR, 1, {.24f, 1.25f, -D * .40f - i * .62f}, PI / 2, {.17f, .5f, .06f}, .3f);
        put(IT_BANNER, 0, {c, 2.98f, back + .05f}, 0, {2.6f, .40f, .02f}, .2f);
        for (int i = 0; i < 4; i++) put(IT_SHIRT, i, {w - .24f, 2.35f, -D * .40f - i * .72f}, -PI / 2, {.3f, .35f, .05f}, .2f);
        put(IT_SHELF, 0, {w - .38f, 0, -D * .40f - 1.1f}, -PI / 2, {1.3f, .55f, .2f}, .5f, true);
        put(IT_POSTER, 0, {.18f, 2.55f, -1.3f}, PI / 2, {.42f, .59f, .01f}, .1f);
        put(IT_POSTER, 1, {w - .18f, 2.3f, -1.3f}, -PI / 2, {.42f, .59f, .01f}, .1f);
        put(IT_POSTER, 2, {w - .18f, 1.4f, -1.3f}, -PI / 2, {.45f, .22f, .01f}, .1f);
        // the corner where things may be played: along the left wall and by the window
        put(IT_AMP, 0, {.55f, 0, -1.0f}, PI / 2, {.38f, .55f, .20f}, .7f, true);
        put(IT_AMP, 1, {.50f, 0, -2.0f}, PI / 2, {.30f, .32f, .18f}, .6f, true);
        put(IT_AMP, 0, {w - .55f, 0, -.95f}, -PI / 2, {.34f, .62f, .20f}, .7f, true);
        put(IT_DRUMS, 0, {c + 2.6f, 0, -1.55f}, PI, {.85f, .55f, .45f}, .6f, true);
        put(IT_KEYS, 0, {c - 2.4f, 0, -1.05f}, PI, {.6f, .48f, .17f}, .5f, true);
        put(IT_STAND, 0, {1.15f, 0, -3.1f}, PI / 2, {.2f, .55f, .2f}, .3f);
        put(IT_STAND, 1, {1.15f, 0, -3.8f}, PI / 2, {.2f, .55f, .2f}, .3f);
        put(IT_STAND, 2, {1.15f, 0, -4.5f}, PI / 2, {.2f, .55f, .2f}, .3f);
        s.seat = {{IN_ELECTRIC, {1.95f, 0, -3.1f}, 0}, {IN_ACOUSTIC, {1.95f, 0, -3.8f}, 0}, {IN_BASS, {1.95f, 0, -4.5f}, 0},
                  {IN_KEYS, {c - 2.4f, 0, -.52f}, 0}, {IN_DRUMS, {c + 2.6f, 0, -.72f}, 0}};
        for (int i = 0; i < 3; i++) s.seat[i].yaw = q.yaw(1, 0);
        for (int i = 3; i < 5; i++) s.seat[i].yaw = q.yaw(0, -1);
        s.service.push_back({c + .8f, 0, cz + .95f});
        Look k = randomLook(r);
        k.hairT = 1;
        k.hatT = 0;
        k.topT = 0;
        k.top = rgb(0x18181c);
        who(true, c + .8f, cz - .7f, 0, 1, HD_NONE, k);
        who(false, w - 1.7f, -D * .52f, 1, 0, HD_NONE, shopper());
        who(false, c - .7f, -D * .50f, -1, -1, HD_NONE, thugLook(r, 1));
        who(false, 3.3f, -D + 1.5f, -.3f, -1, HD_NONE, shopper());
        who(false, c + 1.2f, -D * .36f, 0, -1, HD_NONE, shopper());
        s.till = 340;
      } break;
      case Kit::RM_BANK: {
        const int n = w > 11 ? 3 : 2;
        for (int i = 0; i < n; i++) {
          const float x = c + (i - (n - 1) * .5f) * 2.3f;
          put(IT_TELLER, i, {x, 0, cz + .2f}, 0, {1.12f, .55f, .28f}, 0, true);
          s.service.push_back({x, 0, cz + 1.15f});
          who(true, x, cz - .6f, 0, 1, HD_NONE, roleLook(RL_CLERK, r));
        }
        for (float sd : {-1.f, 1.f}) {  // the way round the tellers is shut
          const float a = c + sd * (n * 1.15f + .02f), e = sd < 0 ? .16f : w - .16f;
          if (fabsf(e - a) > .3f) put(IT_COUNTER, 4, {(a + e) * .5f, 0, cz + .2f}, 0, {fabsf(e - a) * .5f, .62f, .1f}, 0, true);
        }
        put(IT_VAULT, 0, {c, .05f, back + .1f}, 0, {1.35f, 1.35f, .2f}, -1);
        put(IT_MENU, ShopArt::RM_B, {w - .2f, 1.9f, -D * .42f}, -PI / 2, {1.0f, .5f, .03f}, .4f);
        for (int i = 0; i < 2; i++) put(IT_ROPE, 0, {c + (i ? 1.5f : -1.5f), 0, -D * .42f}, PI / 2, {.9f, .48f, .1f}, .4f);
        put(IT_DESK, 0, {1.5f, 0, -1.9f}, PI / 2, {.8f, .38f, .4f}, .7f, true);
        for (float x : {.6f, w - .6f}) put(IT_PALM, (int)x, {x, 0, -.8f}, 0, {.24f, .85f, .24f}, .4f, true);
        who(false, c - .4f, cz + 2.3f, 0, -1, HD_NONE, shopper());
        who(false, c + .3f, cz + 3.4f, 0, -1, HD_PAPER, shopper());
        Look g = roleLook(RL_DOORMAN, r);
        who(false, w - 1.0f, -1.3f, -1, 0, HD_NONE, g);
        s.till = 6200;
      } break;
    }
    dress(s, put, who, roams);
    for (int k = 0; k < 2; k++) {  // the window panes
      const float a = k ? q.door + Kit::DOOR_W * .5f : .3f, e = k ? w - .3f : q.door - Kit::DOOR_W * .5f;
      s.sol[k] = addSolid(q.at((a + e) * .5f, (Kit::SILL + Kit::HEAD) * .5f, -.1f), {(e - a) * .5f, (Kit::HEAD - Kit::SILL) * .5f, .03f}, wallYaw(q), true);
    }
  }
  void init() {
    for (auto &q : Kit::rooms()) {
      v.emplace_back();
      v.back().q = &q;
    }
    for (auto &s : v) furnish(s);
  }
  void shut(State &s, int k, bool on) {  // puts a pane in or takes it out
    s.pane[k] = on;
    Solid &q = W.sol[s.sol[k]];
    const float mid = CURB + (Kit::SILL + Kit::HEAD) * .5f, h = (Kit::HEAD - Kit::SILL) * .5f;
    q.y0 = on ? mid - h : -50;
    q.ya = q.yb = on ? mid + h : -51;
    s.dirty = true;
  }

  // ---- breaking things ----
  State *near_(vec3 p, float grow = 0) {
    for (auto &s : v)
      if (s.live && s.q->holds(p, grow)) return &s;
    return nullptr;
  }
  static vec3 centre(const Item &i) {
    const bool hangs = i.kind == IT_PEGS || i.kind == IT_MENU || i.kind == IT_TARGET || i.kind == IT_POSTER || i.kind == IT_BANNER || i.kind == IT_GUN ||
                       i.kind == IT_LAMP || i.kind == IT_GIANT || Decor::hangs(i.kind);
    if (i.kind == IT_PENDANT || i.kind == IT_CHANDELIER) return i.p - vec3{0, i.h.y, 0};
    return i.p + vec3{0, hangs ? 0.f : i.kind == IT_SHIRT ? -.3f : i.h.y, 0};
  }
  void smash(State &s, Item &i, vec3 dir, bool his) {
    i.broken = true;
    s.dirty = true;
    const vec3 at_ = s.q->at(centre(i).x, centre(i).y, centre(i).z), c = ShopArt::dust(i.kind);
    fx.burst(at_, dir * 1.6f + vec3{0, 1.3f, 0}, 16, 2.2f, c, 1, .035f, Fx::LEAF, 6.5f, 1.3f);
    fx.burst(at_, dir * .8f, 5, .8f, c * .6f + vec3{.2f, .2f, .2f}, .35f, .22f, Fx::VAPOUR, -.1f, .9f);
    switch (i.kind) {
      case IT_GUITAR: case IT_STAND:
        noiseAt(SX_JOINT, at_, .9f, r.r(.8f, 1.2f));
        noiseAt(i.v == 1 ? SX_AGTR : SX_EGTR, at_, .8f, r.r(.45f, .8f));
        break;
      case IT_AMP: case IT_KEYS:
        fx.sparks(at_, dir * 2 + vec3{0, 2, 0}, 22);
        noiseAt(SX_CRASH, at_, .5f, 1.5f);
        noiseAt(i.kind == IT_KEYS ? SX_KEYS : SX_EGTR, at_, .8f, .5f);
        break;
      case IT_DRUMS:
        noiseAt(SX_CYMBAL, at_, 1, .8f);
        noiseAt(SX_TOM, at_, 1, .7f);
        noiseAt(SX_CRASH, at_, .5f, 1.3f);
        break;
      case IT_CASE: case IT_LAMP: case IT_MENU:
        fx.shards(at_, dir * 1.5f + vec3{0, 1.5f, 0}, 26);
        noiseAt(SX_GLASS, at_, 1);
        break;
      case IT_TILL: {
        noiseAt(SX_BELL, at_, .8f, 1.3f);
        const long amt = std::min(s.till, 60 + (long)r.i(90));
        s.till -= amt;
        for (int k = 0; k < 5; k++) places.coins.push_back({at_, dir * r.r(.5f, 1.5f) + s.q->out * r.r(.6f, 1.6f) + vec3{0, 2, 0}, std::max(1L, amt / 5), 0});
      } break;
      case IT_VAULT: {
        noiseAt(SX_CRASH, at_, 1, .6f);
        for (int k = 0; k < 14; k++) places.coins.push_back({at_ + s.q->out * .4f, s.q->out * r.r(1.5f, 4.5f) + s.q->r * r.r(-2, 2) + vec3{0, r.r(1.5f, 3), 0}, 900 + (long)r.i(300), 0});
        gDash.say("VAULT OPEN", "GRAB THE CASH", 0x7af08a, 3);
        if (his) police.crime(3, 4, hero.p, true);
      } break;
      case IT_CASH:
        noiseAt(SX_CASH, at_, 1);
        for (int k = 0; k < 8; k++) places.coins.push_back({at_, dir * r.r(.5f, 1.5f) + s.q->out * r.r(-.4f, .8f) + s.q->r * r.r(-1, 1) + vec3{0, 2, 0}, 60 + (long)r.i(60), 0});
        if (his) police.crime(1.5f, 2, hero.p, true);
        break;
      default:
        if (Decor::rings(i.kind)) {
          fx.shards(at_, dir * 1.5f + vec3{0, 1.5f, 0}, 22);
          noiseAt(SX_GLASS, at_, 1, r.r(.9f, 1.15f));
          if (i.kind == IT_NEON || i.kind == IT_ARCADE || i.kind == IT_JUKE || i.kind == IT_ATM || i.kind == IT_FRIDGE) fx.sparks(at_, dir * 2 + vec3{0, 2, 0}, 20);
        } else
          noiseAt(SX_DEBRIS, at_, .8f, r.r(.9f, 1.3f));
    }
    s.broken++;
    if (!his) return;
    smashed++;
    int all = 0;
    for (auto &q : s.item) all += q.hp > 0;
    gDash.hint(fmt("SMASHED %d OF %d", std::min(s.broken, all), all), 2.2f);
    if (s.broken == 1) tell(s, "Hey! HEY! You're paying for that!", 2.4f);
    if (s.broken == 4) tell(s, "That's IT. I'm calling the cops!", 2.4f), police.crime(1, 1, hero.p, true);
    if (s.broken == 12) police.crime(1, 2, hero.p, true);
    if (s.broken >= 3) scare(s, hero.p);
    if (s.q->kind == Kit::RM_GUITAR && s.broken == 3) riot(s);
  }
  void crack(State &s, int k, vec3 dir) {
    if (!s.pane[k]) return;
    shut(s, k, false);
    const Room &q = *s.q;
    const float a = k ? q.door + Kit::DOOR_W * .5f : .3f, e = k ? q.w - .3f : q.door - Kit::DOOR_W * .5f;
    for (int i = 0; i < 5; i++) fx.shards(q.at(lerp(a, e, (i + .5f) / 5), r.r(.8f, 2.4f), -.1f), dir * 2.2f + vec3{0, .8f, 0}, 16);
    fx.litter(q.at((a + e) * .5f, .03f, dot(dir, q.out) > 0 ? .5f : -.7f), 1.5f, .8f, {.7f, .8f, .8f});
    noiseAt(SX_GLASS, q.at((a + e) * .5f, 1.4f, 0), 1.2f, .8f);
    noiseAt(SX_GLASS, q.at((a + e) * .5f, .4f, 0), .8f, 1.1f);
  }
  void hurt(State &s, Item &i, vec3 dir, float dmg, bool his) {
    if (i.broken || i.hp <= 0) return;
    i.hp -= dmg;
    if (i.hp <= .001f) {
      i.hp = .01f;
      smash(s, i, dir, his);
    }
  }
  void shot(vec3 o, vec3 d, float t, float dmg, int by) {  // a bullet on its way through
    for (auto &s : v) {
      if (!s.live || len(s.q->mid() - o) > t + 14) continue;
      const vec3 a = s.q->local(o), e{dot(d, s.q->r), d.y, dot(d, s.q->out)};
      if (fabsf(e.z) > 1e-4f) {
        const float k = (-.1f - a.z) / e.z;
        const vec3 q = a + e * k;
        if (k > 0 && k < t + .3f && q.y > Kit::SILL && q.y < Kit::HEAD && q.x > .3f && q.x < s.q->w - .3f)
          if (fabsf(q.x - s.q->door) > Kit::DOOR_W * .5f) crack(s, q.x > s.q->door, d);
      }
      Item *hit = nullptr;
      float bt = t + .35f;
      for (auto &i : s.item) {
        if (i.broken || i.hp <= 0) continue;
        const bool turned = fabsf(sinf(i.yaw)) > .7f;
        const vec3 c = centre(i), h{turned ? i.h.z : i.h.x, i.h.y, turned ? i.h.x : i.h.z};
        float t0 = 0, t1 = bt;
        for (int k = 0; k < 3; k++) {
          const float o_ = (&a.x)[k] - (&c.x)[k], v_ = (&e.x)[k], hh = (&h.x)[k] + .02f;
          if (fabsf(v_) < 1e-5f) {
            if (fabsf(o_) > hh) t0 = 1e9f;
            continue;
          }
          float p = (-hh - o_) / v_, q = (hh - o_) / v_;
          if (p > q) std::swap(p, q);
          t0 = std::max(t0, p);
          t1 = std::min(t1, q);
        }
        if (t0 < t1) bt = t0, hit = &i;
      }
      if (hit) hurt(s, *hit, d, std::max(.12f, dmg), by == 0);
      if (s.q->holds(o, 1) || s.q->holds(o + d * t, 1)) scare(s, o);
    }
  }
  bool bash(vec3 p, vec3 dir, float reach, float dmg) {  // a boot, a fist or a bat
    State *s = near_(p, 1.2f);
    if (!s) return false;
    Item *hit = nullptr;
    float bd = 1e9f;
    for (auto &i : s->item) {
      if (i.broken || i.hp <= 0) continue;
      const vec3 c = centre(i), l = s->q->local(p);
      const bool turned = fabsf(sinf(i.yaw)) > .7f;
      const float hx = turned ? i.h.z : i.h.x, hz = turned ? i.h.x : i.h.z;
      const vec3 q{clampf(l.x, c.x - hx, c.x + hx), 0, clampf(l.z, c.z - hz, c.z + hz)};
      if (c.y - i.h.y > 2.3f) continue;
      const vec3 w = s->q->r * (q.x - l.x) + s->q->out * (q.z - l.z);
      const float d = len(w);
      if (d > reach + .25f || (d > .15f && dot(w / d, dir) < .25f)) continue;
      if (d + (c.y > 1.6f ? .2f : 0) < bd) bd = d + (c.y > 1.6f ? .2f : 0), hit = &i;
    }
    if (hit) {
      hurt(*s, *hit, dir, dmg, true);
      if (!hit->broken) noiseAt(SX_THUD, p + dir, .6f, 1.2f);
      return true;
    }
    const vec3 l = s->q->local(p + dir * reach);
    if (fabsf(l.z) < .55f && fabsf(l.x - s->q->door) > Kit::DOOR_W * .5f && l.x > .2f && l.x < s->q->w - .2f && s->pane[l.x > s->q->door]) {
      crack(*s, l.x > s->q->door, dir);
      police.crime(.6f, 1, p);
      return true;
    }
    return false;
  }
  void blast(vec3 p, float R, bool his) {
    for (auto &s : v) {
      if (!s.live || !s.q->holds(p, R + 2)) continue;
      for (int k = 0; k < 2; k++)
        if (len(s.q->at(s.q->w * (k ? .8f : .2f), 1.5f, 0) - p) < R * 1.5f) crack(s, k, norm(s.q->mid() - p));
      for (auto &i : s.item) {
        if (i.broken || i.hp == 0) continue;
        const vec3 c = s.q->at(centre(i).x, centre(i).y, centre(i).z);
        const float d = len(c - p);
        if (d < (i.hp < 0 ? 4.2f : R)) smash(s, i, norm(c - p), his);
      }
      scare(s, p);
    }
  }

  // ---- the people ----
  void tell(State &s, const char *w, float t, bool clerk = true) {
    for (auto &p : s.folk)
      if (p.clerk == clerk && p.slot >= 0 && !p.run && life.npc[p.slot].rag < 0 && life.npc[p.slot].hp > 0) {
        life.npc[p.slot].say = w;
        life.npc[p.slot].sayT = t;
        return;
      }
  }
  void scare(State &s, vec3 from) {
    for (auto &p : s.folk)
      if (!p.clerk && p.slot >= 0 && !p.run) p.run = true, p.leg = 0, p.t = r.r(0, .5f);
    for (auto &p : s.folk)
      if (p.clerk) p.t = 9;
    (void)from;
  }
  void riot(State &s) {  // the other customers have had enough
    if (s.fought) return;
    s.fought = true;
    int n = 0;
    for (auto &p : s.folk) {
      if (p.clerk || p.slot < 0 || p.gone || n >= 4) continue;
      auto &q = life.npc[p.slot];
      if (q.rag >= 0 || q.hp <= 0) continue;
      static const char *const cry[] = {"THAT'S IT! Come here!", "Turn it DOWN!", "I'll wrap it round your neck!", "Encore THIS!"};
      const vec3 at_ = q.p;
      const float yaw = q.yaw;
      life.release(p.slot);
      life.drop(p.slot);
      p.slot = -1;
      p.gone = true;
      int k = police.thug(at_, yaw, n == 1 ? WP_GUITAR : WP_FISTS, p.look, true, .55f);
      if (k >= 0) police.rouse(k, cry[n]);
      if (k >= NPC_N && k < NPC_ALL) {
        police.a[k - NPC_N].say = cry[n];
        police.a[k - NPC_N].sayT = 2.6f;
      }
      n++;
    }
    if (n) {
      gDash.say("BRAWL!", "THE CUSTOMERS HAVE HAD ENOUGH", 0xff5a3a, 2.6f);
      tell(s, "Not in my STORE!", 2.4f);
      noiseAt(SX_SHOUT, hero.p, 1, .9f);
    }
  }
  void people(State &s, float dt) {
    const Room &q = *s.q;
    const bool here = len(hero.p - q.mid()) < 46;
    const vec3 ha = q.local(hero.p);
    for (auto &p : s.folk) {
      if (p.slot >= 0 && (!life.npc[p.slot].on || life.npc[p.slot].id != p.id)) p.slot = -1, p.gone = true;
      if (p.gone) continue;
      if (p.slot < 0) {
        if (!here) continue;
        p.slot = life.hire(p.look, p.home, p.yaw);
        if (p.slot < 0) continue;
        p.id = life.npc[p.slot].id;
        life.npc[p.slot].hold = p.hold;
        continue;
      }
      auto &n = life.npc[p.slot];
      if (n.rag >= 0 || n.hp <= 0) {
        if (!p.down && p.clerk && at >= 0) police.crime(.8f, 1, hero.p);
        p.down = true;
        continue;
      }
      if (p.down) p.down = false, p.run = true, p.leg = 0;
      n.puppet = true;
      p.t = std::max(0.f, p.t - dt);
      if (p.run) {  // out through the door
        if (p.t > 0 && p.leg == 0) {
          n.pose = PK_COWER;
          n.v = {0, 0, 0};
          continue;
        }
        const vec3 way[3] = {q.at(clampf(q.local(n.p).x, 1.9f, q.w - 1.9f), .02f, std::max(-q.D + 3.6f, q.local(n.p).z)), q.at(q.door, .02f, -1.2f), q.at(q.door, 0, 3.4f)};
        const vec3 to = flat(way[p.leg] - n.p);
        const float l = len(to);
        if (p.clerk && q.local(n.p).z < -q.D + 2.4f && p.leg == 0) {  // stays behind the counter
          p.run = false;
          p.t = 14;
          continue;
        }
        if (l < .3f) {
          if (++p.leg > 2) {
            life.release(p.slot);
            life.flee(p.slot, q.mid(), 9);
            p.slot = -1;
            p.gone = true;
          }
          continue;
        }
        n.pose = PK_RUN;
        n.hold = HD_NONE;
        n.v = to / l * 4.4f;
        n.p += n.v * dt;
        n.p.y = damp(n.p.y, W.ground(n.p.x, n.p.z, n.p.y + .4f).y, 12, dt);
        n.yaw = lerpAng(n.yaw, atan2f(to.z, to.x), 1 - expf(-10 * dt));
        continue;
      }
      const float d = len(flat(hero.p - n.p));
      const bool see = at >= 0 && &v[at] == &s;
      if (p.spot.size() > 1 && !(see && jam.on) && s.anger < .3f && s.broken < 2 && s.rob <= 0) {  // looks round: a while here, a while there
        const vec3 me = q.local(n.p);
        if (!p.walks && (p.stay -= dt) < 0) {
          const int k = r.i((int)p.spot.size());
          bool taken = k == p.on || !way(s, me, p.spot[k].p);
          for (auto &o : s.folk) taken |= &o != &p && len(flat(o.home - q.at(p.spot[k].p.x, 0, p.spot[k].p.z))) < .8f;
          p.stay = .3f;
          if (!taken) p.walks = true, p.on = k, p.home = q.at(p.spot[k].p.x, .02f, p.spot[k].p.z), p.yaw = q.yaw(p.spot[k].dx, p.spot[k].dz);
        }
        if (p.walks) {
          const vec3 to = flat(p.home - n.p);
          const float l = len(to), left = std::min(l, d);
          bool wait = d < .85f && dot(to, flat(hero.p - n.p)) > 0;
          for (auto &o : s.folk)
            if (&o != &p && o.slot >= 0) {
              const vec3 e = flat(life.npc[o.slot].p - n.p);
              wait |= len(e) < .62f && dot(e, to) > 0 && l > .7f && (o.walks ? &o < &p : false);
            }
          (void)left;
          if (l < .12f) {
            p.walks = false;
            p.stay = r.r(5, 18);
            if (see && gTime - mused > 7 && n.sayT <= 0 && d < 9 && r.chance(.6f)) {
              static const char *const L[Kit::RM_KINDS][5] = {
                  {"Do they gift-wrap these?", "My wife says one more and she's leaving.", "It's for squirrels. Big squirrels.", "Is this the one from the movie?", "That deer keeps looking at me."},
                  {"I can smell the garlic from here.", "Two slices. No, three. I had a day.", "Who puts a video game next to an oven?", "My cousin says the other place is better. My cousin is wrong.", "Is that jukebox ever going to play something from this century?"},
                  {"I'm only here for the coffee. And six donuts.", "My doctor said no. My doctor isn't here.", "Is the pink one a fruit? I'm counting it as fruit.", "They glaze these like car doors.", "I told myself just one. That was Monday."},
                  {"I used to be in a band. Everybody used to be in a band.", "How much? For six strings?", "If somebody plays that one song again, I swear.", "This one has my name on it. Not my money, though.", "Is that a real gold record?"},
                  {"Three tellers, one line, zero hurry.", "Two percent? I've had mattresses pay better.", "I just want to see my money. Say hello to it.", "Does the pen on the chain ever work?", "Zero days. That's not a great number for a bank."}};
              n.say = L[q.kind][r.i(5)];
              n.sayT = 3;
              mused = gTime;
            }
          } else {
            n.v = wait ? vec3{0, 0, 0} : to / l * std::min(1.15f, .3f + l * 1.6f);
            n.p += n.v * dt;
            n.p.y = p.home.y;
            n.yaw = lerpAng(n.yaw, atan2f(to.z, to.x), 1 - expf(-7 * dt));
            n.pose = PK_NONE;
            n.hold = p.hold;
            continue;
          }
        }
      }
      n.v = {0, 0, 0};
      n.p = damp(n.p, p.home, 6, dt);
      p.ph += dt;
      float yaw = p.yaw + .22f * sinf(p.ph * .31f);
      if (see && (p.clerk ? d < 7 : jam.on || d < 1.7f)) yaw = atan2f(hero.p.z - n.p.z, hero.p.x - n.p.x);
      n.yaw = lerpAng(n.yaw, yaw, 1 - expf(-4 * dt));
      n.pose = s.rob > 0 && p.clerk ? PK_HANDSUP : p.t > 0 && p.clerk && (s.broken > 3 || s.alarm > 0) ? PK_COWER : PK_NONE;
      if (n.pose != PK_NONE) n.a = 1;
      n.hold = n.pose != PK_NONE ? HD_NONE : see && jam.on && !p.clerk ? (s.anger < .35f ? HD_NOD : HD_NONE) : p.hold;
    }
    (void)ha;
  }

  // ---- robbing the place ----
  void robbery(State &s, float dt) {
    s.alarm = std::max(0.f, s.alarm - dt);
    if (s.alarm > 0 && fmodf(s.alarm, .42f) < dt) noiseAt(SX_ALARM, s.q->at(s.q->door, 3, 0), 1.1f);
    if (at < 0 || &v[at] != &s || jam.on || menu.on || s.till <= 0 || !player.aiming || !player.gunOut()) {
      if (s.rob > 0 && s.took > 0) {
        gDash.say("$" + commas(s.took), std::string("ROBBED ") + s.q->name, 0x7af08a, 3);
        s.took = 0;
      }
      s.rob = std::max(0.f, s.rob - dt * 4);
      return;
    }
    const Person *mark = nullptr;
    for (auto &p : s.folk) {
      if (!p.clerk || p.slot < 0) continue;
      auto &n = life.npc[p.slot];
      const vec3 d = n.p - hero.p;
      if (n.rag >= 0 || n.hp <= 0 || len(d) > 8 || dot(norm(flat(d)), norm(flat(player.aimDir))) < .93f) continue;
      mark = &p;
    }
    if (!mark) return;
    const bool bank_ = s.q->kind == Kit::RM_BANK;
    if (s.rob <= 0) {
      auto &n = life.npc[mark->slot];
      n.say = bank_ ? "Okay! Okay! Take it! No dye packs, I swear!" : "Take it! Just don't shoot!";
      n.sayT = 2.6f;
      s.rob = .01f;
      if (gTime - s.robbed > 30) {
        s.robbed = gTime;
        s.alarm = bank_ ? 40 : 14;
        police.crime(bank_ ? 2.4f : 1.2f, bank_ ? 3 : 2, hero.p, true);
      }
      scare(s, hero.p);
    }
    const float was = s.rob;
    s.rob += dt;
    if ((int)(was / .55f) != (int)(s.rob / .55f)) {
      const long part = std::min(s.till, bank_ ? 380 + (long)r.i(240) : 25 + (long)r.i(30));
      s.till -= part;
      s.took += part;
      hero.cash += part;
      places.earned += part;
      snd.play(SX_CASH, .5f);
      gDash.hint(fmt("KEEP THE GUN ON THEM   +$%s", commas(s.took).c_str()), .8f);
      if (s.till <= 0) {
        gDash.say("$" + commas(s.took), std::string("CLEANED OUT ") + s.q->name, 0x7af08a, 3);
        s.took = 0;
        s.rob = 0;
      }
    }
  }

  // ---- buying ----
  struct Row {
    int icon;
    std::string name, note;
    long price;  // below 0: nothing to pay
    bool ok;
    int what, n;
  };
  enum Deal { DL_GUN, DL_AMMO, DL_ARMOR, DL_FOOD, DL_DRINK, DL_BRIBE, DL_TEE, DL_HAT, DL_PUT, DL_GET, DL_NONE };
  struct Menu {
    bool on = false;
    int shop = -1, sel = 0;
    float t = 0, said = 0;
  } menu;
  std::vector<Row> rows() const {
    std::vector<Row> o;
    if (menu.shop < 0) return o;
    switch (v[menu.shop].q->kind) {
      case Kit::RM_GUNS:
        o.push_back({IC_SHIELD, "BODY ARMOR", hero.armor > .99f ? "Already on" : "Stops most of it, once", 250, hero.armor < .99f, DL_ARMOR, 0});
        for (int w : {WP_KNIFE, WP_BAT, WP_CROWBAR, WP_PISTOL, WP_REVOLVER, WP_SMG, WP_SHOTGUN, WP_RIFLE, WP_SNIPER, WP_GRENADE, WP_MOLOTOV, WP_ROCKET, WP_MINIGUN}) {
          const WeaponInfo &q = WPN[w];
          if (!hero.has[w])
            o.push_back({weaponIcon(w), q.name, q.gun ? fmt("With %d %s", q.pack, isThrown(w) || w == WP_ROCKET ? "to start" : "rounds") : "Never needs loading", q.price, true, DL_GUN, w});
          else if (q.gun) {
            const bool full = hero.ammo[w] >= q.cap;
            o.push_back({weaponIcon(w), std::string(q.name) + (isThrown(w) || w == WP_ROCKET ? " x" : " AMMO x") + std::to_string(q.pack),
                         full ? "You can't carry more" : fmt("You have %d of %d", hero.ammo[w], q.cap), q.refill, !full, DL_AMMO, w});
          } else
            o.push_back({weaponIcon(w), q.name, "You own one", -1, false, DL_NONE, w});
        }
        break;
      case Kit::RM_PIZZA:
        o.push_back({IC_PIZZA, "CHEESE SLICE", "+25 health", 2, true, DL_FOOD, 25});
        o.push_back({IC_PIZZA, "PEPPERONI SLICE", "+40 health", 3, true, DL_FOOD, 40});
        o.push_back({IC_PIZZA, "WHOLE PIE", "Full health, eaten standing", 14, true, DL_FOOD, 100});
        o.push_back({IC_HEART, "SODA", "Full stamina", 1, true, DL_DRINK, 0});
        break;
      case Kit::RM_DONUT:
        o.push_back({IC_DONUT, "GLAZED DONUT", "+15 health", 1, true, DL_FOOD, 15});
        o.push_back({IC_DONUT, "JELLY DONUT", "+25 health", 2, true, DL_FOOD, 25});
        o.push_back({IC_HEART, "COFFEE", "Full stamina", 1, true, DL_DRINK, 0});
        o.push_back({IC_COP, "DOZEN FOR THE PRECINCT", hero.heat > 0 ? "One star less" : "Nobody is after you", 150, hero.heat > 0, DL_BRIBE, 0});
        break;
      case Kit::RM_GUITAR:
        o.push_back({IC_SMILE, "BIJAN TOUR TEE, BLACK", gShirt == 1 ? "You have it on" : "Live * Loud * NYC", 25, gShirt != 1, DL_TEE, 1});
        o.push_back({IC_SMILE, "BIJAN TOUR TEE, WHITE", gShirt == 2 ? "You have it on" : "Shows the pizza", 25, gShirt != 2, DL_TEE, 2});
        o.push_back({IC_SMILE, "BIJAN TOUR TEE, RED", gShirt == 3 ? "You have it on" : "Fans only", 25, gShirt != 3, DL_TEE, 3});
        o.push_back({IC_SMILE, "BIJAN BEANIE, GOLD", "Warm. Loud.", 15, true, DL_HAT, 0});
        o.push_back({IC_GUITAR, "BIJAN SIGNATURE GUITAR", hero.has[WP_GUITAR] ? "You own one" : "Plays well. Swings better", 1200, !hero.has[WP_GUITAR], DL_GUN, WP_GUITAR});
        if (gShirt) o.push_back({IC_SMILE, "YOUR OLD SHIRT", "Behind the counter", -1, true, DL_TEE, 0});
        break;
      case Kit::RM_BANK:
        for (long n : {100L, 1000L}) o.push_back({IC_BANK, "PUT IN $" + commas(n), "", -1, hero.cash >= n, DL_PUT, (int)n});
        o.push_back({IC_BANK, "PUT IN EVERYTHING", "", -1, hero.cash > 0, DL_PUT, 0});
        for (long n : {100L, 1000L}) o.push_back({IC_CASH, "TAKE OUT $" + commas(n), "", -1, bank >= n, DL_GET, (int)n});
        o.push_back({IC_CASH, "TAKE OUT EVERYTHING", "", -1, bank > 0, DL_GET, 0});
        break;
    }
    return o;
  }
  static void wear() {
    static const unsigned c[] = {0x155663, 0x18181c, 0xf0ece2, 0xb02a1c};
    player.look.top = rgb(c[gShirt & 3]);
    if (gBeanie) player.look.hat = rgb(0xe0a92c);
  }
  void open(int i) {
    menu.on = true;
    menu.shop = i;
    menu.sel = 0;
    menu.t = 0;
    snd.play(SX_CLICK, .5f);
  }
  void deal(const Row &q) {
    if (!q.ok) {
      snd.play(SX_CLICK, .6f, 0, .7f);
      return;
    }
    if (q.price > 0 && !places.spend(q.price)) return;
    State &s = v[menu.shop];
    if (q.price > 0) s.till += q.price / 4;
    switch (q.what) {
      case DL_GUN:
        hero.has[q.n] = true;
        hero.ammo[q.n] = std::min(WPN[q.n].cap, hero.ammo[q.n] + WPN[q.n].pack);
        player.draw_(q.n);
        tell(s, q.n == WP_GUITAR ? "Treat her right." : "Have a nice day. Elsewhere.", 2);
        break;
      case DL_AMMO: hero.ammo[q.n] = std::min(WPN[q.n].cap, hero.ammo[q.n] + WPN[q.n].pack); snd.play(SX_RELOAD, .8f); break;
      case DL_ARMOR: hero.armor = 1; snd.play(SX_RELOAD, .6f, 0, .7f); break;
      case DL_FOOD: hero.hp = std::min(1.f, hero.hp + q.n * .01f); break;
      case DL_DRINK: hero.stamina = 1; break;
      case DL_BRIBE: police.bribe(); tell(s, "I'll send them right over.", 2); break;
      case DL_TEE: gShirt = q.n; wear(); break;
      case DL_HAT: gBeanie = true; wear(); break;
      case DL_PUT: {
        const long n = q.n ? q.n : hero.cash;
        hero.cash -= n;
        bank += n;
        snd.play(SX_CASH, .6f);
      } break;
      case DL_GET: {
        const long n = q.n ? q.n : bank;
        bank -= n;
        hero.cash += n;
        snd.play(SX_CASH, .6f);
      } break;
    }
  }

  // ---- playing ----
  struct Jam {
    bool on = false;
    int shop = -1, seat = 0, step = 0, notes = 0, tips = 0, last = 0;
    float vol = .55f, t = 0, riff = 0, hit = 0, strum = 1, yaw = 0;
    vec3 p;
  } jam;
  static constexpr int NOTES = 11;
  void note(State &s, int k, bool high) {
    static const int scale[NOTES] = {0, 3, 5, 7, 10, 12, 15, 17, 19, 22, 24};
    const Seat &q = s.seat[jam.seat];
    const float vol = .25f + .85f * jam.vol, pitch = powf(2.f, (scale[k] + (high ? 12 : 0)) / 12.f);
    if (q.inst == IN_DRUMS) {
      static const int d[NOTES] = {SX_KICKDRUM, SX_SNARE, SX_HIHAT, SX_TOM, SX_CYMBAL, SX_KICKDRUM, SX_SNARE, SX_HIHAT, SX_TOM, SX_TOM, SX_CYMBAL};
      static const float p[NOTES] = {1, 1, 1, 1.25f, 1, 1.12f, 1.2f, 1.3f, 1, .74f, 1.3f};
      snd.play(d[k], vol, 0, p[k]);
    } else
      snd.play(q.inst == IN_ELECTRIC ? SX_EGTR : q.inst == IN_ACOUSTIC ? SX_AGTR : q.inst == IN_BASS ? SX_BGTR : SX_KEYS, vol, 0, pitch);
    jam.hit = 1;
    jam.strum = -jam.strum;
    jam.last = k;
    jam.notes++;
    if (fightless(s)) s.anger += .0045f + .030f * jam.vol * jam.vol * (q.inst == IN_ACOUSTIC ? .6f : 1.f);
    if (jam.vol < .62f && s.anger < .4f && jam.notes % 24 == 0 && jam.tips < 12) {
      const long tip = 1 + r.i(5);
      jam.tips++;
      hero.cash += tip;
      places.earned += tip;
      static const char *const nice[] = {"Nice!", "Not bad, kid.", "Play it again!", "Yeah!", "That's the stuff."};
      tell(s, nice[r.i(5)], 1.6f, false);
      gDash.hint(fmt("TIP +$%ld", tip), 1.6f);
      snd.play(SX_CASH, .35f, 0, 1.3f);
    }
  }
  static bool fightless(const State &s) { return !s.fought; }
  void sit(int i, int k) {
    jam = Jam();
    jam.on = true;
    jam.shop = i;
    jam.seat = k;
    const Seat &q = v[i].seat[k];
    jam.p = v[i].q->at(q.p.x, .02f, q.p.z);
    jam.yaw = q.yaw;
    if (hero.weapon != WP_FISTS) player.draw_(WP_FISTS);
    v[i].anger = std::max(v[i].anger, v[i].grudge);
  }
  void leave() {
    if (!jam.on) return;
    v[jam.shop].grudge = v[jam.shop].anger * .8f;
    jam.on = false;
    player.jam = false;
  }
  void play(const Input &in, float dt) {
    State &s = v[jam.shop];
    const Seat &q = s.seat[jam.seat];
    if (hero.mode != PM_FOOT || hero.dead || hero.busted || len(flat(hero.p - jam.p)) > .9f || s.fought || item(s, q.inst).broken) {
      leave();
      return;
    }
    hero.p = damp(hero.p, vec3{jam.p.x, hero.p.y, jam.p.z}, 10, dt);
    hero.yaw = lerpAng(hero.yaw, jam.yaw, 1 - expf(-10 * dt));
    jam.t += dt;
    jam.hit = std::max(0.f, jam.hit - dt * 7);
    static const Key key[NOTES] = {K_1, K_2, K_3, K_4, K_5, K_KICK, K_HEEL, K_SHOVE, K_TRE, K_HARD, K_IMP};
    const bool high = in.down[K_RIGHT];
    for (int k = 0; k < NOTES; k++)
      if (in.hit[key[k]]) note(s, k, high);
    if (in.down[K_UP]) jam.vol = std::min(1.f, jam.vol + dt * .6f);
    if (in.down[K_DOWN]) jam.vol = std::max(.05f, jam.vol - dt * .6f);
    if (in.down[K_OLLIE] || in.down[K_FIRE]) {  // he knows one tune, on everything
      static const int tune[5][32] = {{0, -1, 0, 1, -1, 0, 2, -1, 3, -1, 2, 1, -1, 0, -1, -1, 0, -1, 0, 1, -1, 0, 4, -1, 5, -1, 4, 3, 2, 1, 0, -1},
                                      {0, 3, 5, 6, 5, 3, 0, 3, 1, 3, 5, 7, 5, 3, 1, 3, 0, 3, 5, 6, 8, 6, 5, 3, 4, 5, 7, 5, 4, 3, 1, -1},
                                      {0, -1, -1, 0, -1, 0, 1, -1, 2, -1, -1, 2, -1, 3, 2, -1, 0, -1, -1, 0, -1, 0, 4, -1, 3, -1, 2, -1, 1, -1, 0, 1},
                                      {0, 5, 3, 5, 0, 5, 3, 5, 1, 6, 3, 6, 1, 6, 3, 6, 2, 7, 4, 7, 2, 7, 4, 7, 3, 8, 5, 8, 4, 7, 5, 3},
                                      {0, 2, 7, 2, 1, 2, 0, 2, 0, 2, 0, 2, 1, 2, 7, 2, 0, 2, 7, 2, 1, 2, 0, 0, 0, 2, 0, 3, 3, 8, 9, 4}};
      jam.riff -= dt;
      if (jam.riff <= 0) {
        jam.riff += .128f;
        const int k = tune[q.inst][jam.step++ & 31];
        if (k >= 0) note(s, k, high);
      }
    } else {
      jam.riff = 0;
      jam.step = 0;
    }
    static const struct {
      float at;
      const char *say[2];
    } mood[] = {{.38f, {"Little loud, no?", "Some of us are shopping."}}, {.62f, {"Turn it DOWN, man!", "Is he getting paid for this?"}}, {.84f, {"LAST WARNING!", "I will END you."}}};
    if (s.stage < 3 && s.anger > mood[s.stage].at) {
      tell(s, mood[s.stage].say[r.i(2)], 2.4f, false);
      s.stage++;
    }
    if (s.anger >= 1) {
      leave();
      riot(s);
    }
  }
  Item &item(State &s, int inst) {
    static Item none{};
    for (auto &i : s.item)
      if (inst == IN_DRUMS ? i.kind == IT_DRUMS : inst == IN_KEYS ? i.kind == IT_KEYS : i.kind == IT_STAND && i.v == inst) return i;
    return none;
  }
  vec3 neck{0, 0, 0}, body{0, 0, 0}, face{0, 0, 0};
  vec3 stick[2];
  void hands() {  // where they are while he plays
    player.jam = jam.on;
    if (!jam.on) return;
    const vec3 F = yawDir(hero.yaw), U{0, 1, 0}, R_ = cross(F, U);
    const int inst = v[jam.shop].seat[jam.seat].inst;
    const float beat = sinf(jam.hit * PI);
    if (inst <= IN_BASS) {
      neck = norm(R_ * -.90f + U * .36f + F * .16f);
      face = norm(projPlane(F + U * .12f, neck));
      body = hero.p + U * 1.02f + F * .215f + R_ * .13f;
      const float fret = .50f - .020f * jam.last;
      player.jamL = body + neck * fret + face * .055f - U * .045f;
      player.jamR = body - neck * .02f + face * .075f + cross(neck, face) * (.055f * beat * jam.strum);
    } else if (inst == IN_KEYS) {
      const vec3 o = hero.p + F * .44f + U * 1.0f;
      const float x = (jam.last - 5) * .035f;
      player.jamL = o + R_ * (-.20f + (jam.last < 5 ? x * .6f : 0)) + U * (.02f - (jam.last < 5 ? .035f * beat : 0));
      player.jamR = o + R_ * (.20f + (jam.last >= 5 ? x * .6f : 0)) + U * (.02f - (jam.last >= 5 ? .035f * beat : 0));
    } else {
      const bool left = jam.notes & 1;
      const vec3 o = hero.p + F * .40f + U * 1.06f;
      player.jamL = o - R_ * .20f - U * (left ? .14f * beat : 0) + F * (left ? .10f * beat : 0);
      player.jamR = o + R_ * .20f - U * (left ? 0 : .14f * beat) + F * (left ? 0 : .10f * beat);
      stick[0] = norm(F * .9f - U * .25f + R_ * .25f);
      stick[1] = norm(F * .9f - U * .25f - R_ * .25f);
    }
  }

  // ---- every tick ----
  bool ui() const { return menu.on || jam.on; }
  bool keys(const Input &in) {  // true: they are not for the player this tick
    if (hero.dead || hero.busted || hero.mode != PM_FOOT) {
      menu.on = false;
      leave();
      return false;
    }
    if (menu.on) {
      auto q = rows();
      const int n = (int)q.size();
      if (in.hit[K_UP]) menu.sel = (menu.sel + n - 1) % n, snd.play(SX_CLICK, .3f);
      if (in.hit[K_DOWN]) menu.sel = (menu.sel + 1) % n, snd.play(SX_CLICK, .3f);
      menu.sel = std::min(menu.sel, n - 1);
      if (menu.t > .15f && (in.hit[K_ACT] || in.hit[K_OK] || in.hit[K_FIRE] || in.hit[K_OLLIE])) deal(q[menu.sel]);
      if (menu.t > .15f && (in.hit[K_ENTER] || in.hit[K_PAUSE] || in.hit[K_AIM])) menu.on = false;
      menu.t += DT;
      gKeys = Keys();
      return true;
    }
    if (jam.on) {
      if (jam.t > .25f && (in.hit[K_ACT] || in.hit[K_ENTER] || in.hit[K_PAUSE])) leave();
      gKeys = Keys();
      return true;
    }
    return false;
  }
  void step(const Input &raw, float dt) {
    at = -1;
    for (size_t i = 0; i < v.size(); i++) {
      State &s = v[i];
      const float d = len(hero.p - s.q->mid());
      const bool near__ = d < 95;
      if (near__ != s.live) s.live = near__;
      if (d > 130) {
        s.away += dt;
        if (s.away > 45 && (s.broken || s.till < 1 || s.fought || !s.pane[0] || !s.pane[1])) {  // by the time he is back somebody has swept up
          for (auto &q : s.item)
            if (q.broken || q.hp < .5f) q.broken = false, q.hp = q.hp < 0 ? q.hp : q.hp == 0 ? 0 : .5f;
          for (int k = 0; k < 2; k++) shut(s, k, true);
          s.broken = s.stage = 0;
          s.fought = false;
          s.anger = s.grudge = 0;
          if (gTime - s.robbed > 400) s.till = std::max(s.till, s.q->kind == Kit::RM_BANK ? 6200L : 300L);
          s.dirty = true;
        }
        if (s.away > 30)
          for (auto &p : s.folk)
            if (p.slot < 0) p.gone = p.run = p.down = false, p.leg = 0;
      } else
        s.away = 0;
      if (d > 62) {
        for (auto &p : s.folk)
          if (p.slot >= 0) {
            if (life.npc[p.slot].on && life.npc[p.slot].id == p.id && life.npc[p.slot].rag < 0) life.release(p.slot), life.drop(p.slot);
            p.slot = -1;
          }
        continue;
      }
      if (s.q->holds(hero.p) && hero.mode == PM_FOOT) at = (int)i;
      people(s, dt);
      if (!(jam.on && jam.shop == (int)i)) s.anger = std::max(0.f, s.anger - dt * .02f);
      else if (jam.vol < .3f) s.anger = std::max(0.f, s.anger - dt * .02f);
      if (s.anger < .2f && s.stage) s.stage = 0;
      for (auto &e : gEvents.last)
        if (e.type == EV_EXPLODE && s.q->holds(e.p, 9)) blast(e.p, 6.5f * clampf(e.mag, .7f, 1.4f), e.by == 0);
      if (d < 16)
        for (auto &c : cars.v) {
          if (!c.on || len(flat(c.v)) < 2.5f) continue;
          const vec3 l = s.q->local(c.p + norm(flat(c.v)) * (c.s().half.x * .9f));
          if (l.z < .5f && l.z > -2 && l.x > .2f && l.x < s.q->w - .2f && fabsf(l.x - s.q->door) > Kit::DOOR_W * .3f) crack(s, l.x > s.q->door, norm(flat(c.v)));
        }
      robbery(s, dt);
    }
    if (jam.on) play(raw, dt);
    hands();
    if (at < 0) {
      menu.on = false;
      return;
    }
    State &s = v[at];
    if (!s.greeted) {
      s.greeted = true;
      static const char *const hi[] = {"Look, don't lick the merchandise.", "Hot slice! What'll it be?", "Fresh out of the fryer, hon!", "Welcome to Bijan's. Try anything. Quietly.", "Good day. Wipe your feet."};
      tell(s, hi[s.q->kind], 2.6f);
    }
    if (ui() || player.aiming) return;
    const vec3 l = s.q->local(hero.p);
    bool clerk = false;
    for (auto &p : s.folk) clerk |= p.clerk && p.slot >= 0 && !p.down && !p.run && life.npc[p.slot].pose == PK_NONE;
    for (auto &q : s.service)
      if (len(flat(q - l)) < 1.25f) {
        static const char *const what[] = {"[E] Buy guns and bullets", "[E] Order pizza", "[E] Order donuts", "[E] Buy Bijan merch and guitars", "[E] Use the bank"};
        if (!clerk) {
          gDash.hint("Nobody is serving", .25f);
          return;
        }
        gDash.hint(what[s.q->kind], .25f);
        if (gKeys.act) {
          gKeys.act = false;
          open(at);
        }
        return;
      }
    for (size_t k = 0; k < s.seat.size(); k++)
      if (len(flat(s.seat[k].p - l)) < .85f && !item(s, s.seat[k].inst).broken) {
        static const char *const what[] = {"[E] Play the electric guitar", "[E] Play the acoustic guitar", "[E] Play the bass", "[E] Play the keyboard", "[E] Play the drums"};
        gDash.hint(what[s.seat[k].inst], .25f);
        if (gKeys.act) {
          gKeys.act = false;
          sit(at, (int)k);
        }
        return;
      }
  }

  // ---- the picture ----
  GpuMesh held[3], stickMesh;
  // Panels, tiles and lamps: what the four walls and the ceiling are covered with.
  static void lining(MB &b, const Room &q) {
    const float w = q.w, D = q.D, H = q.H, x0 = .16f, x1 = w - .16f;
    // runs along the left, the back and the right wall: f(length, half depth) is drawn with x along the wall and z into the room
    auto walls = [&](auto f) {
      const mat4 X = b.X;
      b.X = X * mTrans({x0, 0, -D * .5f - .15f}) * mQuat(qaxis({0, 1, 0}, PI / 2));
      f(D * .5f - .15f, 0);
      b.X = X * mTrans({w * .5f, 0, -D}) * mQuat(qaxis({0, 1, 0}, 0));
      f(w * .5f - .16f, 1);
      b.X = X * mTrans({x1, 0, -D * .5f - .15f}) * mQuat(qaxis({0, 1, 0}, -PI / 2));
      f(D * .5f - .15f, 2);
      b.X = X;
    };
    auto rail = [&](float hl, float y, float h, float d) { b.box({0, y, d * .5f}, {hl, h, d * .5f}, 16); };
    switch (q.kind) {
      case Kit::RM_GUNS:
        walls([&](float hl, int) {  // boards up to the hip, a rail on top
          b.st = S(0x5e4a30, M_WOOD, .55f);
          b.box({0, .60f, .012f}, {hl, .46f, .012f}, 16);
          b.st = S(0x2e2216, M_WOOD, .6f);
          for (int i = 0; i < (int)(hl * 2 / .22f); i++) b.box({-hl + .11f + i * .22f, .60f, .0245f}, {.006f, .46f, .001f}, 16);
          b.st = S(0x3c2c1c, M_WOOD, .4f);
          rail(hl, 1.08f, .035f, .05f);
        });
        b.st = S(0x4a3826, M_WOOD, .6f);
        for (int i = 0; i < 4; i++) b.box({lerp(x0, x1, (i + .5f) / 4), H - .09f, -D * .5f - .15f}, {.075f, .09f, D * .5f - .15f}, 8);
        break;
      case Kit::RM_PIZZA:
        walls([&](float hl, int side) {  // white tiles, a checkered course on top
          const float top = side == 1 ? 1.94f : 1.02f, tw = .20f, th = .10f;
          b.st = S(0xf4f1e8, M_PLAIN, .16f);
          b.box({0, .16f + (top - .16f) * .5f, .008f}, {hl, (top - .16f) * .5f, .008f}, 16);
          b.st = S(0xb8b2a4, M_PLAIN, .9f);
          const int ny = (int)((top - .16f) / th), nx = (int)(hl * 2 / tw);
          for (int k = 0; k <= ny; k++) b.quad({-hl, .16f + k * th - .003f, .0168f}, {hl, .16f + k * th - .003f, .0168f}, {hl, .16f + k * th + .003f, .0168f}, {-hl, .16f + k * th + .003f, .0168f});
          for (int k = 0; k < ny; k++)
            for (int i = 0; i <= nx; i++) {
              const float x = -hl + (i + (k & 1) * .5f) * tw, y = .16f + k * th;
              if (x < hl) b.quad({x - .003f, y, .0168f}, {x + .003f, y, .0168f}, {x + .003f, y + th, .0168f}, {x - .003f, y + th, .0168f});
            }
          for (int i = 0; i < (int)(hl * 2 / .09f); i++)
            for (int k = 0; k < 2; k++) {
              b.st = S((i + k) & 1 ? 0xb01a22 : 0xf6f2e6, M_PLAIN, .2f);
              b.box({-hl + .045f + i * .09f, top + .045f + k * .09f, .009f}, {.045f, .045f, .009f}, 16);
            }
          b.st = S(0x2f7a3c, M_PLAIN, .35f);
          rail(hl, top + .20f, .018f, .035f);
        });
        break;
      case Kit::RM_DONUT:
        walls([&](float hl, int) {  // stripes, a white dado, and icing that runs down from the ceiling
          b.st = S(0xf7b9d0, M_PLAIN, .85f);
          for (int i = 0; i < (int)(hl * 2 / .56f); i++) b.quad({-hl + .14f + i * .56f, .9f, .003f}, {-hl + .42f + i * .56f, .9f, .003f}, {-hl + .42f + i * .56f, H, .003f}, {-hl + .14f + i * .56f, H, .003f});
          b.st = S(0xfffaf4, M_PLAIN, .4f);
          b.box({0, .52f, .012f}, {hl, .36f, .012f}, 16);
          for (int i = 0; i < (int)(hl * 2 / .7f); i++) {
            const float x = -hl + .35f + i * .7f;
            for (float s : {-1.f, 1.f}) b.box({x + s * .27f, .52f, .028f}, {.012f, .27f, .005f}, 16), b.box({x, .52f + s * .26f, .028f}, {.27f, .012f, .005f}, 16);
          }
          b.st = S(0xe0549a, M_PLAIN, .3f);
          rail(hl, .90f, .022f, .045f);
          Rng g(7);
          b.st = S(0x7a3a1c, M_PLAIN, .12f);
          for (int i = 0; i < (int)(hl * 2 / .26f); i++) {
            const float x = -hl + .13f + i * .26f, l = g.r(.16f, .48f);
            b.box({x, H - l * .5f, .020f}, {.1305f, l * .5f, .020f}, 16);
            b.cyl({x, H - l, 0}, {x, H - l, .040f}, .1305f, .1305f, 16);
          }
          static const unsigned c4[] = {0xffffff, 0x4ac0f0, 0xffd23a, 0x7ad05a, 0xff6aa8};
          for (int i = 0; i < (int)(hl * 26); i++) {
            const float a = g.r(0, PI), x = g.r(-hl + .1f, hl - .1f), y = H - g.r(.03f, .24f);
            b.st = S(c4[i % 5], M_PLAIN, .4f);
            const mat4 X = b.X;
            b.X = X * mTrans({x, y, .043f}) * mQuat(qaxis({0, 0, 1}, a));
            b.box({0, 0, 0}, {.026f, .007f, .005f});
            b.X = X;
          }
        });
        break;
      case Kit::RM_GUITAR:
        walls([&](float hl, int) {  // black boards below, a gold line, picture rails
          b.st = S(0x17171c, M_WOOD, .45f);
          b.box({0, .60f, .012f}, {hl, .46f, .012f}, 16);
          b.st = S(0x0a0a0c, M_PLAIN, .7f);
          for (int i = 0; i < (int)(hl * 2 / .16f); i++) b.box({-hl + .08f + i * .16f, .60f, .0245f}, {.007f, .46f, .001f}, 16);
          b.st = S(0xd8a030, M_METAL, .3f, 0, .8f);
          rail(hl, 1.075f, .014f, .035f);
        });
        b.st = S(0x202026, M_METAL, .6f, 0, .1f);
        for (int i = 0; i < 5; i++) b.box({w * .5f, H - .07f, -D * (.1f + .2f * i)}, {w * .5f - .16f, .07f, .05f}, 8);
        break;
      case Kit::RM_BANK:
        walls([&](float hl, int side) {  // marble slabs in frames, a gilt line, a heavy cornice
          const int n = std::max(3, (int)roundf(hl * 2 / 1.25f));
          for (int i = 0; i < n; i++) {
            const float x = lerp(-hl, hl, (i + .5f) / n), hw = hl / n;
            b.st = S(i & 1 ? 0x2c4a42 : 0x34544a, M_STONE, .18f, 0, .3f);
            b.box({x, .66f, .010f}, {hw - .05f, .44f, .010f}, 16);
            b.st = S(0xefe8d6, M_PLAIN, .5f);
            if (side != 1)
              for (float s : {-1.f, 1.f}) b.box({x + s * (hw - .10f), 2.15f, .010f}, {.016f, .80f, .010f}, 16), b.box({x, 2.15f + s * .79f, .010f}, {hw - .10f, .016f, .010f}, 16);
          }
          b.st = S(0xc8a050, M_METAL, .25f, 0, .9f);
          rail(hl, 1.16f, .022f, .045f);
          rail(hl, H - .28f, .012f, .05f);
          b.st = S(0xefe8d6, M_PLAIN, .6f);
          rail(hl, H - .06f, .06f, .16f);
          rail(hl, H - .17f, .05f, .09f);
        });
        b.st = S(0xefe8d6, M_PLAIN, .7f);
        for (int i = 1; i < 5; i++) b.box({lerp(x0, x1, i / 5.f), H - .06f, -D * .5f - .15f}, {.09f, .06f, D * .5f - .15f}, 8);
        for (int i = 1; i < 5; i++) b.box({w * .5f, H - .06f, -D * i / 5.f}, {w * .5f - .16f, .06f, .09f}, 8);
        break;
    }
    for (int k = 0; k < 3; k++) {  // the lamps in the ceiling, long ones across the room
      const float z = -D * (.2f + .3f * k), L = w * .32f, y = q.kind == Kit::RM_GUNS ? H - .20f : q.kind == Kit::RM_GUITAR ? H - .16f : q.kind == Kit::RM_BANK ? H - .13f : H;
      b.st = q.kind == Kit::RM_GUITAR ? S(0x18181c, M_METAL, .5f, 0, .1f) : q.kind == Kit::RM_BANK ? S(0xc8a050, M_METAL, .3f, 0, .9f) : S(0xe4e4de, M_METAL, .5f, 0, .1f);
      b.box({w * .5f, y - .025f, z}, {L + .03f, .025f, .13f}, 8);
      b.st = S(q.kind == Kit::RM_GUITAR ? 0xffd8a0 : 0xfff6e4, M_GLOW, .5f, .85f);
      if (q.kind == Kit::RM_GUNS)
        for (float s : {-1.f, 1.f}) b.cyl({w * .5f - L, y - .065f, z + s * .06f}, {w * .5f + L, y - .065f, z + s * .06f}, .018f, .018f, 8);
      else
        b.box({w * .5f, y - .055f, z}, {L, .008f, .10f});
    }
  }
  void build(State &s) {
    static Mesh m, g;
    m.clear();
    g.clear();
    MB b(&m), gl(&g);
    const mat4 X = s.q->frame();
    int n = 0;
    for (auto &i : s.item) {
      n++;
      if (i.kind == IT_GUN) continue;
      if (i.broken) {
        b.X = X * mTrans({i.p.x, .02f, i.p.z});
        ShopArt::rubble(b, i.kind, n, i.h);
      } else {
        b.X = X * mTrans(i.p) * mQuat(qaxis({0, 1, 0}, i.yaw));
        ShopArt::draw(b, i.kind, i.v, i.h);
      }
    }
    b.X = X;
    lining(b, *s.q);
    const Room &q = *s.q;
    gl.X = X;
    gl.st = S(0xb0c4c4, M_PANE, .05f);
    for (int k = 0; k < 2; k++) {
      const float a = k ? q.door + Kit::DOOR_W * .5f : .3f, e = k ? q.w - .3f : q.door - Kit::DOOR_W * .5f;
      if (s.pane[k]) {
        gl.quad({a, Kit::SILL, -.09f}, {e, Kit::SILL, -.09f}, {e, Kit::HEAD, -.09f}, {a, Kit::HEAD, -.09f});
        gl.quad({e, Kit::SILL, -.11f}, {a, Kit::SILL, -.11f}, {a, Kit::HEAD, -.11f}, {e, Kit::HEAD, -.11f});
      } else {  // what is left in the frame
        Rng g_(k + 5);
        for (float x = a; x < e - .1f;) {
          const float w = g_.r(.12f, .4f), x1 = std::min(x + w, e), h = g_.r(.08f, .45f);
          gl.quad({x, Kit::SILL, -.1f}, {x1, Kit::SILL, -.1f}, {lerp(x, x1, .6f), Kit::SILL + h, -.1f}, {lerp(x, x1, .4f), Kit::SILL + h, -.1f});
          gl.quad({x, Kit::HEAD - h * .7f, -.1f}, {lerp(x, x1, .5f), Kit::HEAD - h * .7f, -.1f}, {x1, Kit::HEAD, -.1f}, {x, Kit::HEAD, -.1f});
          x = x1;
        }
      }
    }
    s.mesh.upload(m);
    if (!g.i.empty()) s.glass.upload(g);
    s.dirty = false;
  }
  // The nearest shop is lit by the scene shader itself (see RoomLight): its lamps, daylight from its window, shadows under the furniture and reflections in the floor.
  void bestRoom(vec3 eye) {
    const State *b = nullptr;
    float bd = 52;
    for (auto &s : v)
      if (const float d = len(s.q->mid() - eye); d < bd) bd = d, b = &s;
    RoomLight &l = R.room;
    l.q = b ? b->q : nullptr;
    l.n = 0;
    if (!b) return;
    static const vec3 col[] = {{1, .87f, .66f}, {1, .87f, .66f}, {1, .87f, .86f}, {1, .76f, .52f}, {1, .91f, .76f}};
    static const float k[] = {2.5f, 2.9f, 2.9f, 2.3f, 2.7f};
    const Room &q = *b->q;
    const auto &st = Kit::roomStyle(q.kind);
    l.o = q.o, l.r = q.r, l.out = q.out;
    l.w = q.w, l.D = q.D, l.H = q.H;
    auto lin = [](vec3 c) { return vec3{powf(c.x, 2.2f), powf(c.y, 2.2f), powf(c.z, 2.2f)}; };
    l.wall = lin(rgb(st.wall));
    l.floor_ = lin(rgb(st.floor_)) * (st.floorMat == M_PLAIN ? .6f : .8f);
    l.light = col[q.kind] * (k[q.kind] * (1 - .30f * gEnv.night()));
    l.ceil = q.kind == Kit::RM_GUITAR ? .12f : .75f;
    l.open = (b->pane[0] ? 0 : 1) + (b->pane[1] ? 0 : 1);
    auto put = [&](vec4 c, float top) {
      if (l.n < RoomLight::MAX) l.box[l.n] = c, l.top[l.n++] = top;
    };
    for (auto &p : b->folk)
      if (p.slot >= 0 && !p.down) {
        const vec3 c = q.local(life.npc[p.slot].p);
        put({c.x, c.z, .13f, .13f}, 1.5f);
      }
    if (hero.mode == PM_FOOT && q.holds(hero.p)) {
      const vec3 c = q.local(hero.p);
      put({c.x, c.z, .13f, .13f}, 1.5f);
    }
    for (size_t i = 0; i < b->stands.size(); i++) put(b->stands[i], b->tops[i]);
  }
  // Small lights of the things that glow.
  void lit(const State &s, float d) {
    const Room &q = *s.q;
    const float k = smooth(46, 30, d);
    if (k <= 0) return;
    for (auto &i : s.item) {
      if (i.broken) continue;
      const vec3 f = q.r * sinf(i.yaw) + q.out * cosf(i.yaw), p = q.at(i.p.x, i.p.y, i.p.z);
      if (i.kind == IT_NEON) {
        static const vec3 c[] = {{1, .38f, .10f}, {1, .22f, .14f}, {1, .26f, .62f}, {1, .20f, .34f}, {.2f, 1, .6f}};
        const float n = 1 + (fmodf(gTime * 1.7f + i.p.z, 11.f) < .09f ? -.4f : 0.f);
        R.light(p + f * .35f, c[i.v % 5] * (1.5f * k * n), 3.4f);
      } else if (i.kind == IT_JUKE)
        R.light(p + f * .55f + vec3{0, 1.0f, 0}, vec3{1, .50f, .16f} * (.9f * k), 2.4f);
      else if (i.kind == IT_ARCADE)
        R.light(p + f * .55f + vec3{0, 1.3f, 0}, vec3{.35f, .45f, 1} * (.8f * k * (.85f + .15f * sinf(gTime * 9))), 2.2f);
      else if (i.kind == IT_FRIDGE)
        R.light(p + f * .65f + vec3{0, 1.1f, 0}, vec3{.75f, .9f, 1} * (.7f * k), 2.2f);
      else if (i.kind == IT_ATM)
        R.light(p + f * .55f + vec3{0, 1.3f, 0}, vec3{.3f, .65f, 1} * (.6f * k), 1.8f);
      else if (i.kind == IT_CHANDELIER)
        R.light(p - vec3{0, .95f, 0}, vec3{1, .82f, .52f} * (1.5f * k), 6);
      else if (i.kind == IT_PENDANT)
        R.light(p - vec3{0, i.h.y + .10f, 0}, (i.v == 1 ? vec3{1, .72f, .80f} : vec3{1, .80f, .52f}) * (1.1f * k), 3.2f);
      else if (i.kind == IT_OVEN)
        R.light(p + f * .75f + vec3{0, .9f, 0}, vec3{1, .45f, .12f} * (.9f * k * (.9f + .1f * sinf(gTime * 13) * sinf(gTime * 7.3f))), 2.4f);
      else if (i.kind == IT_SPOTS && i.v == 2)
        for (int j = 0; j < 3; j++) R.light(q.at(i.p.x + (j - 1) * i.h.x * .66f, i.p.y - .45f, i.p.z + .1f), (const vec3[]){{1, .3f, .36f}, {.36f, .7f, 1}, {1, .8f, .4f}}[j] * (2.4f * k), 5, norm(vec3{0, -1, 0} + q.out * .3f), .62f);
    }
  }
  void moving(MB &b, const State &s) {  // the ceiling fan and the hands of the clocks
    const mat4 K = b.X, X = s.q->frame();
    for (auto &i : s.item) {
      if (i.broken || (i.kind != IT_FAN && i.kind != IT_CLOCKS)) continue;
      const mat4 Y = X * mTrans(i.p) * mQuat(qaxis({0, 1, 0}, i.yaw));
      if (i.kind == IT_FAN) {
        b.X = Y;
        b.st = S(0x6a4a2a, M_METAL, .35f, 0, .6f);
        b.cyl({0, 0, 0}, {0, -.32f, 0}, .014f, .014f, 8);
        b.cyl({0, -.32f, 0}, {0, -.44f, 0}, .09f, .11f, 16);
        for (int k = 0; k < 4; k++) {
          b.X = Y * mQuat(qaxis({0, 1, 0}, gTime * 3.4f + k * PI / 2)) * mTrans({.42f, -.40f, 0}) * mQuat(qaxis({1, 0, 0}, .20f));
          b.st = S(0x5a3a20, M_WOOD, .45f);
          b.box({0, 0, 0}, {.30f, .006f, .065f});
        }
        b.X = Y;
        b.st = S(0xffe6bc, M_GLOW, .5f, .8f);
        b.ball({0, -.47f, 0}, {.075f, .055f, .075f}, 12, 7);
      } else
        for (int k = 0; k < 3; k++) {
          const float h = fmodf(gEnv.hour + (k == 1 ? 5 : k == 2 ? 14 : 0) + 48, 12.f), m = h - floorf(h), x = (k - 1) * .62f;
          for (int j = 0; j < 2; j++) {
            b.X = Y * mTrans({x, 0, .056f + j * .003f}) * mQuat(qaxis({0, 0, 1}, -TAU * (j ? m : h / 12)));
            b.st = S(0x16161a, M_PLAIN, .4f);
            b.box({0, j ? .060f : .042f, 0}, {j ? .005f : .007f, j ? .075f : .052f, .001f});
          }
        }
    }
    b.X = K;
  }
  void draw(MB &b, const Snap &sn, const View &vw) {
    bestRoom(vw.eye);
    for (auto &s : v) {
      const float d = len(s.q->mid() - vw.eye);
      if (d > 95) continue;
      if (s.dirty) build(s);
      R.inst(&s.mesh, mat4());
      R.glassy.push_back(&s.glass);
      const Room &q = *s.q;
      if (d < 60) lit(s, d);
      if (d < 38) moving(b, s);
      if (d < 60 && R.room.q != &q) {
        static const vec3 col[] = {{1, .86f, .62f}, {1, .84f, .60f}, {1, .84f, .86f}, {1, .74f, .50f}, {1, .90f, .74f}};
        const float k = 2.6f * smooth(60, 42, d);
        for (int i = 0; i < 2; i++) R.light(q.at(q.w * (i ? .73f : .27f), q.H - .55f, -q.D * .38f), col[q.kind] * k, 8.5f);
        R.light(q.at(q.w * .5f, q.H - .55f, -q.D * .74f), col[q.kind] * k, 8);
      }
      if (q.kind == Kit::RM_GUNS && d < 50) {
        if (!player.gun[WP_BAT].n) player.makeGuns();
        for (auto &i : s.item)
          if (i.kind == IT_GUN) {
            const mat4 X = q.frame() * mTrans(i.p) * mQuat(qaxis({0, 1, 0}, i.yaw));
            mat4 f;
            const float z = 1.18f;
            f.m[0] = z, f.m[1] = f.m[2] = 0;
            f.m[4] = f.m[5] = 0, f.m[6] = -z;
            f.m[8] = 0, f.m[9] = z, f.m[10] = 0;
            R.inst(&player.gun[i.v], X * f);
          }
      }
    }
    (void)b;
    if (jam.on && (sn.mode == PM_FOOT)) {
      const int inst = v[jam.shop].seat[jam.seat].inst;
      if (inst <= IN_BASS) {
        if (!held[inst].n) {
          Mesh m;
          MB q(&m);
          ShopArt::guitar(q, inst);
          held[inst].upload(m);
        }
        mat4 X;
        const vec3 x = cross(neck, face), o = body - neck * .24f;
        X.m[0] = x.x, X.m[1] = x.y, X.m[2] = x.z;
        X.m[4] = neck.x, X.m[5] = neck.y, X.m[6] = neck.z;
        X.m[8] = face.x, X.m[9] = face.y, X.m[10] = face.z;
        X.m[12] = o.x, X.m[13] = o.y, X.m[14] = o.z;
        R.inst(&held[inst], X);
      } else if (inst == IN_DRUMS)
        for (int k = 0; k < 2; k++) {
          const vec3 h = sn.sk.j[k ? J_HAR : J_HAL], d = stick[k];
          b.X = mat4();
          b.st = S(0xd8b27a, M_WOOD, .5f);
          b.cyl(h - d * .05f, h + d * .34f, .008f, .005f, 6);
        }
    }
  }
  void paint(GLuint fb, int pw, int ph) {
    if (!ui()) return;
    ink.begin(fb, pw, ph);
    auto C = [](unsigned c, float a = 1) { return Ink::C(c, a); };
    if (menu.on) {
      const auto q = rows();
      const State &s = v[menu.shop];
      const int show = 9, n = (int)q.size(), from = clampf((float)menu.sel - show / 2, 0, (float)std::max(0, n - show));
      const float w = 430, x = ink.W - w - 34, y = 118, rh = 44, h = 92 + rh * std::min(n, show) + 46;
      ink.box(x, y, w, h, 12, C(0x101016, .90f), {0, 0, 0, -1}, 2, C(0xffc020, .55f));
      ink.text(FN_CAPS, 24, x + 20, y + 30, C(0xffc020), s.q->name, -1);
      ink.text(FN_CAPS, 15, x + 20, y + 58, C(0xf4f0e6, .85f), s.q->kind == Kit::RM_BANK ? "IN THE BANK $" + commas(bank) : "YOUR CASH $" + commas(hero.cash), -1);
      if (s.q->kind == Kit::RM_BANK) ink.text(FN_CAPS, 15, x + w - 20, y + 58, C(0xf4f0e6, .85f), "ON YOU $" + commas(hero.cash), 1);
      for (int i = 0; i < std::min(n, show); i++) {
        const Row &o = q[from + i];
        const bool sel = from + i == menu.sel, poor = o.price > hero.cash;
        const float yy = y + 80 + i * rh;
        if (sel) ink.box(x + 10, yy, w - 20, rh - 4, 7, C(0xffc020, .95f));
        const vec4 c = sel ? C(0x14141a) : C(0xf4f0e6, o.ok ? 1 : .4f);
        ink.icon(o.icon, x + 36, yy + 20, 28, c);
        ink.text(FN_CAPS, 16, x + 62, yy + (o.note.empty() ? 20 : 14), c, o.name, -1);
        if (!o.note.empty()) ink.text(FN_BODY, 12, x + 62, yy + 30, sel ? C(0x14141a, .8f) : C(0xf4f0e6, .55f), o.note, -1);
        if (o.price > 0) ink.text(FN_CAPS, 17, x + w - 24, yy + 20, poor && o.ok ? C(sel ? 0x9a1410 : 0xff5a4a) : c, "$" + commas(o.price), 1);
      }
      if (from + show < n) ink.text(FN_CAPS, 12, x + w * .5f, y + h - 40, C(0xffc020), "MORE BELOW", 0);
      float px = x + 20;
      auto tip = [&](const char *k, const char *t) {
        px += ink.prompt(px, y + h - 20, k, 13) + 6;
        px += ink.text(FN_CAPS, 13, px, y + h - 20, C(0xf4f0e6), t, -1) + 18;
      };
      if (gPadUI) {
        px += ink.pads(px, y + h - 20, "DU DD", 13) + 6;
        px += ink.text(FN_CAPS, 13, px, y + h - 20, C(0xf4f0e6), "Choose", -1) + 18;
        px += ink.pads(px, y + h - 20, "A", 13) + 6;
        px += ink.text(FN_CAPS, 13, px, y + h - 20, C(0xf4f0e6), "Take it", -1) + 18;
        px += ink.pads(px, y + h - 20, "B", 13) + 6;
        ink.text(FN_CAPS, 13, px, y + h - 20, C(0xf4f0e6), "Leave", -1);
      } else {
        tip("W S", "Choose");
        tip("E", "Take it");
        tip("F", "Leave");
      }
    } else {
      const State &s = v[jam.shop];
      const float w = 620, x = (ink.W - w) * .5f, y = ink.H - 196, h = 118;
      ink.box(x, y, w, h, 12, C(0x101016, .88f), {0, 0, 0, -1}, 2, C(0xffc020, .55f));
      static const char *const name[] = {"ELECTRIC GUITAR", "ACOUSTIC GUITAR", "BASS", "KEYBOARD", "DRUMS"};
      ink.text(FN_CAPS, 18, x + 18, y + 22, C(0xffc020), name[s.seat[jam.seat].inst], -1);
      auto bar = [&](float bx, const char *t, float k, unsigned c) {
        ink.text(FN_CAPS, 13, bx, y + 22, C(0xf4f0e6, .9f), t, -1);
        ink.box(bx + 74, y + 15, 120, 13, 4, C(0x2a2a34));
        if (k > .03f) ink.box(bx + 74, y + 15, 120 * sat(k), 13, 4, C(c));
      };
      bar(x + 206, "VOLUME", jam.vol, 0x4ac0f0);
      bar(x + 412, "TEMPERS", s.anger, s.anger > .62f ? 0xff3b2a : s.anger > .35f ? 0xf0a02a : 0x62d884);
      static const char *const kb[] = {"1", "2", "3", "4", "5", "J", "K", "L", "U", "I", "O"};
      static const char *const pd[] = {"A", "B", "X", "Y", "RB"};
      const int n = gPadUI ? 5 : NOTES;
      for (int i = 0; i < n; i++) {
        const float bx = x + 18 + i * (w - 36) / n, bw = (w - 36) / n - 6;
        const bool lit = jam.hit > .2f && (jam.last == i || (gPadUI && jam.last % 5 == i));
        ink.box(bx, y + 40, bw, 34, 5, lit ? C(0xffc020) : C(0x2c2c38));
        ink.text(FN_CAPS, 16, bx + bw * .5f, y + 57, lit ? C(0x14141a) : C(0xf4f0e6), gPadUI ? pd[i] : kb[i], 0);
      }
      float px = x + 18;
      auto tip = [&](const char *k, const char *pk, const char *t) {
        px += (gPadUI ? ink.pads(px, y + h - 20, pk, 13) : ink.keys(px, y + h - 20, k, 13)) + 6;
        px += ink.text(FN_CAPS, 13, px, y + h - 20, C(0xf4f0e6), t, -1) + 16;
      };
      tip("SPACE", "RT", "Hold to jam");
      tip("W S", "LS", "Volume");
      tip("D", "LB", "High notes");
      tip("E", "DR", "Stop");
    }
    ink.flush();
  }
};
static Shops shops;
