  // ---- police stations: a guarded front, a ladder up the wall and a helicopter pad on the roof ----
  // Included inside struct Kit, before gridlock_rooms.hpp. Each precinct takes over a low building near the place where the busted come out.
  struct Station {
    int block = -1, seed = 0, edge = 0, n = 0, art = 0;
    vec2 p0;
    vec3 foot, r, out, pad;  // foot: where the ladder meets the wall, at the sidewalk. pad: middle of the landing circle
    float roof = 0;          // height of the roof in the world
    const char *name = "";
    float yaw() const { return atan2f(-out.z, -out.x); }  // facing the wall
  };
  static const int MD_STATION = 91;
  static constexpr float LADDER_Z = .74f;  // the rungs stand this far off the wall
  static std::vector<Station> chooseStations() {
    static const struct {
      vec2 at;
      const char *name;
    } want[] = {{{176, -541.4f}, "18TH PRECINCT"}, {{176, 902.6f}, "14TH PRECINCT"}, {{1408, -313.4f}, "17TH PRECINCT"}};
    std::vector<Station> out;
    for (auto &w : want) {
      Station best;
      float bs = 1e9f;
      for (const Block &b : gMap.block) {
        if (b.special != BK_CITY) continue;
        const vec2 m{(b.x0 + b.x1) * .5f, (b.z0 + b.z1) * .5f};
        if (len(m - w.at) > 360) continue;
        for (const Lot &l : plan(b)) {
          if (l.tier.size() != 1 || l.floors < 1 || l.H < 9 || l.H > 32 || l.use == US_GARAGE || l.use == US_THEATRE || l.use == US_TENEMENT || l.use == US_BROWNSTONE) continue;
          if (l.tier[0].p.size() != l.p.size() || fabsf(polyArea(l.tier[0].p)) < fabsf(polyArea(l.p)) * .98f) continue;
          vec2 c{0, 0};
          for (vec2 q : l.p) c = c + q * (1.f / l.p.size());
          bool room = true;
          for (int i = 0; i < 12 && room; i++) room = inside(l.p, c + vec2{cosf(i * PI / 6), sinf(i * PI / 6)} * 6.4f);
          if (!room) continue;
          for (size_t e = 0; e < l.p.size(); e++) {
            if (l.face[e] < FC_STREET) continue;
            vec2 A = l.p[e], B = l.p[(e + 1) % l.p.size()], d = norm(B - A), nn{-d.y, d.x};
            const float W = len(B - A), s = len(c - w.at) + l.H * 2.2f;
            if (W < 11 || s > bs) continue;
            bs = s;
            best.block = b.id;
            best.seed = l.seed;
            best.edge = (int)e;
            best.p0 = l.tier[0].p[0];
            best.r = {d.x, 0, d.y};
            best.out = {nn.x, 0, nn.y};
            best.foot = vec3{A.x, CURB, A.y} + best.r * (W - 1.5f);
            best.roof = CURB + l.tier[0].y1;
            best.pad = {c.x, best.roof, c.y};
            best.name = w.name;
          }
        }
      }
      if (best.block < 0) continue;
      best.art = (int)(&w - want);
      best.n = (int)out.size();
      out.push_back(best);
    }
    return out;
  }
  static const std::vector<Station> &stations() {
    static const std::vector<Station> v = chooseStations();
    return v;
  }
  static const Station *stationOf(const Lot &l) {
    for (auto &q : stations())
      if (q.seed == l.seed && !l.tier.empty() && !l.tier[0].p.empty() && len(l.tier[0].p[0] - q.p0) < .05f) return &q;
    return nullptr;
  }
  inline static vec4 tPrecinct[3];
  void stationFront(MB &m, const Lot &l, const Module &q) {
    const Station &s = stations()[q.art & 15];
    const bool main = q.art & 16;
    const float w = q.w, G = l.G, c = w * .5f, sg = 2.95f, sh = .92f, sw = std::min(w - 1, sh * 8);
    m.st = S(0xb9b2a2, M_STONE, .8f, 0, .5f);
    flatWall(m, 0, w, 0, G);
    m.st = S(0x18264a, M_PLAIN, .5f);
    m.bbox({c - sw * .5f - .1f, sg - .05f, 0}, {c + sw * .5f + .1f, sg + sh + .05f, .14f}, 16);
    m.st = S({.95f, .95f, .95f}, M_SIGN, .5f, .2f, 1);
    m.quadUV({c - sw * .5f, sg, .15f}, {c + sw * .5f, sg, .15f}, {c + sw * .5f, sg + sh, .15f}, {c - sw * .5f, sg + sh, .15f}, tPrecinct[s.art]);
    if (farView) return;
    m.st = S(0x8e887a, M_STONE, .8f, 0, .5f);
    m.bbox({0, 0, 0}, {w, .55f, .10f}, 16 | 4);
    m.st = S(0x20242c, M_METAL, .5f, 0, .4f);
    m.bbox({c - 1.35f, 0, 0}, {c + 1.35f, 2.75f, .14f}, 16 | 4);
    m.st = S(0x6f8c98, M_PLAIN, .08f);
    for (float x : {-.62f, .62f}) m.quad({c + x - .52f, .25f, .145f}, {c + x + .52f, .25f, .145f}, {c + x + .52f, 2.5f, .145f}, {c + x - .52f, 2.5f, .145f});
    m.st = S(0xc8ccd0, M_METAL, .3f, 0, .8f);
    for (float x : {-.12f, .12f}) m.bbox({c + x - .02f, .95f, .15f}, {c + x + .02f, 1.5f, .21f});
    for (float x : {c - 1.75f, c + 1.75f}) {  // the two blue lamps
      m.st = S(0x20242c, M_METAL, .5f, 0, .4f);
      m.bbox({x - .05f, 1.9f, .0f}, {x + .05f, 2.0f, .3f}, 16);
      m.st = S(0x3f74ff, M_GLOW, .4f, .9f);
      m.ball({x, 2.2f, .3f}, {.17f, .21f, .17f}, 12, 9);
    }
    for (float x = 1.2f; x < w - 1.0f; x += 1.9f) {  // barred windows
      if (fabsf(x - c) < 2.6f || (main && x > w - 2.9f)) continue;
      m.st = S(0x2a3238, M_PLAIN, .1f);
      m.quad({x - .55f, 1.1f, .012f}, {x + .55f, 1.1f, .012f}, {x + .55f, 2.5f, .012f}, {x - .55f, 2.5f, .012f});
      m.st = S(0x3a3e44, M_METAL, .5f, 0, .5f);
      for (int i = 0; i < 6; i++) m.bbox({x - .5f + i * .2f - .012f, 1.05f, .03f}, {x - .5f + i * .2f + .012f, 2.55f, .055f}, 16);
      m.bbox({x - .6f, 1.0f, 0}, {x + .6f, 1.1f, .12f}, 16);
    }
    if (!main) return;
    const float x = w - 1.5f, top = s.roof - CURB + 1.15f;  // the ladder
    m.st = S(0xd8a81c, M_METAL, .5f, 0, .3f);
    for (float d : {-.25f, .25f}) {
      m.bbox({x + d - .025f, .25f, LADDER_Z - .025f}, {x + d + .025f, top, LADDER_Z + .025f});
      for (float y = 1.4f; y < s.roof - 1; y += 2.7f) m.bbox({x + d - .02f, y, 0}, {x + d + .02f, y + .04f, LADDER_Z}, 16);
      m.bbox({x + d - .025f, top - .05f, -.55f}, {x + d + .025f, top, LADDER_Z + .025f});
      m.bbox({x + d - .025f, s.roof - CURB, -.60f}, {x + d + .025f, top, -.55f});
    }
    for (float y = .45f; y < s.roof - CURB + .2f; y += .3f) m.cyl({x - .25f, y, LADDER_Z}, {x + .25f, y, LADDER_Z}, .016f, .016f, 6, false);
    m.st = S(0xffffff, M_SIGN, .6f, 0, 1);
    decal(m, {x - .75f, 1.55f, .02f}, {.40f, 0, 0}, {0, .26f, 0}, tRoofSign);
  }
  inline static vec4 tRoofSign;
  void helipad(const Station &s) {
    MB m = mb();
    const float y = s.roof + .02f;
    const vec3 c{s.pad.x, y, s.pad.z}, r = s.r, o = s.out * -1.f;
    auto P = [&](float a, float b, float h = 0) { return c + r * a + o * b + vec3{0, h, 0}; };
    m.st = S(0x35373b, M_STONE, .9f);
    m.quad(P(-5.8f, -5.8f), P(5.8f, -5.8f), P(5.8f, 5.8f), P(-5.8f, 5.8f));
    m.quad(P(-5.8f, 5.8f), P(5.8f, 5.8f), P(5.8f, -5.8f), P(-5.8f, -5.8f));
    auto band = [&](float r0, float r1, unsigned col, int n) {
      m.st = S(col, M_PLAIN, .8f);
      for (int i = 0; i < n; i++) {
        const float a = TAU * i / n, b = TAU * (i + 1) / n;
        const vec3 q[4] = {P(cosf(a) * r0, sinf(a) * r0, .012f), P(cosf(a) * r1, sinf(a) * r1, .012f), P(cosf(b) * r1, sinf(b) * r1, .012f), P(cosf(b) * r0, sinf(b) * r0, .012f)};
        m.quad(q[0], q[1], q[2], q[3]);
        m.quad(q[3], q[2], q[1], q[0]);
      }
    };
    band(4.5f, 4.85f, 0xf0c020, 40);
    m.st = S(0xf2f2ec, M_PLAIN, .8f);
    auto slab = [&](float x0, float x1, float z0, float z1) {
      m.quad(P(x0, z0, .014f), P(x1, z0, .014f), P(x1, z1, .014f), P(x0, z1, .014f));
      m.quad(P(x0, z1, .014f), P(x1, z1, .014f), P(x1, z0, .014f), P(x0, z0, .014f));
    };
    slab(-1.5f, -.95f, -1.9f, 1.9f);
    slab(.95f, 1.5f, -1.9f, 1.9f);
    slab(-.95f, .95f, -.28f, .28f);
    if (farView) return;
    for (int i = 0; i < 8; i++) {
      const float a = TAU * (i + .5f) / 8;
      m.st = S(0x2a2c30, M_METAL, .5f);
      m.cyl(P(cosf(a) * 5.6f, sinf(a) * 5.6f), P(cosf(a) * 5.6f, sinf(a) * 5.6f, .10f), .10f, .09f, 8);
      m.st = S(i & 1 ? 0x4aff7a : 0xff4a3a, M_GLOW, .5f, .9f);
      m.ball(P(cosf(a) * 5.6f, sinf(a) * 5.6f, .12f), {.06f, .05f, .06f}, 8, 5);
    }
  }
