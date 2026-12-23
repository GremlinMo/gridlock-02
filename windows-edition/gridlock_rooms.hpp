  // ---- shops that can be walked into ----
  // Included inside struct Kit, after frontage(). A handful of ordinary shop fronts are picked from the plan of the city at start-up, always the same ones, and
  // each becomes one open room: the shell is built here with the tile, what stands inside it comes from gridlock_shops.hpp.
  enum RoomKind { RM_GUNS, RM_PIZZA, RM_DONUT, RM_GUITAR, RM_BANK, RM_KINDS };
  struct Room {
    int kind = 0, n = 0, block = -1, seed = 0, edge = 0;
    float x = 0, w = 10, D = 9, H = 3.4f, door = 0;  // x, w: where along the wall. door: middle of the doorway, from the left end of the room
    vec3 o, r, out;                                   // the left end of the room's front at floor level, along the front, out into the street
    const char *name = "";
    vec3 at(float lx, float y, float lz) const { return o + r * lx + vec3{0, y, 0} + out * lz; }  // lz is negative inside
    vec3 local(vec3 p) const {
      vec3 q = p - o;
      return {dot(q, r), q.y, dot(q, out)};
    }
    bool holds(vec3 p, float grow = 0) const {
      vec3 q = local(p);
      return q.x > -grow && q.x < w + grow && q.z < grow && q.z > -D - grow && q.y > -1 && q.y < H + 1;
    }
    float yaw(float lx, float lz) const {
      vec3 d = r * lx + out * lz;
      return atan2f(d.z, d.x);
    }
    vec3 mid() const { return at(w * .5f, 0, -D * .5f); }
    mat4 frame() const {
      mat4 m;
      m.m[0] = r.x, m.m[1] = r.y, m.m[2] = r.z;
      m.m[4] = 0, m.m[5] = 1, m.m[6] = 0;
      m.m[8] = out.x, m.m[9] = out.y, m.m[10] = out.z;
      m.m[12] = o.x, m.m[13] = o.y, m.m[14] = o.z;
      return m;
    }
  };
  static const int MD_ROOM = 90;
  static constexpr float DOOR_W = 2.1f, SILL = .5f, HEAD = 2.75f;
  static std::vector<Room> chooseRooms() {
    struct Want {
      int kind;
      vec2 near_;
      const char *name;
    };
    static const Want want[] = {
        {RM_GUITAR, {-60, 150}, "BIJAN'S GUITARS"},      {RM_GUNS, {-150, 60}, "IRON & BRASS GUNS"},    {RM_PIZZA, {90, 150}, "HOT SLICE PIZZA"},
        {RM_DONUT, {-80, -130}, "HOLY GLAZE DONUTS"},    {RM_BANK, {150, -90}, "GRIDLOCK SAVINGS BANK"}, {RM_PIZZA, {700, 200}, "HOT SLICE PIZZA"},
        {RM_GUITAR, {620, -10}, "BIJAN'S GUITARS"},      {RM_GUNS, {560, 560}, "IRON & BRASS GUNS"},    {RM_BANK, {880, 90}, "GRIDLOCK SAVINGS BANK"},
        {RM_DONUT, {480, -260}, "HOLY GLAZE DONUTS"},    {RM_DONUT, {1000, 480}, "HOLY GLAZE DONUTS"},  {RM_GUNS, {1380, 180}, "IRON & BRASS GUNS"},
        {RM_PIZZA, {1400, -240}, "HOT SLICE PIZZA"},     {RM_BANK, {1320, 640}, "GRIDLOCK SAVINGS BANK"}, {RM_PIZZA, {60, 800}, "HOT SLICE PIZZA"},
        {RM_GUNS, {60, -700}, "IRON & BRASS GUNS"},      {RM_BANK, {420, 860}, "GRIDLOCK SAVINGS BANK"}};
    std::vector<Room> all, out;
    for (const Block &b : gMap.block) {
      if (b.special != BK_CITY) continue;
      for (const Lot &l : plan(b)) {
        if (l.tier.size() < 1 || l.floors < 1 || l.G < 3.7f || stationOf(l) || l.use == US_GARAGE || l.use == US_THEATRE || l.use == US_FIRE || l.use == US_HOTEL) continue;
        if (l.tier[0].p.size() != l.p.size() || fabsf(polyArea(l.tier[0].p)) < fabsf(polyArea(l.p)) * .98f) continue;
        const size_t n = l.p.size();
        for (size_t e = 0; e < n; e++) {
          if (l.face[e] < FC_STREET) continue;
          vec2 A = l.p[e], B = l.p[(e + 1) % n], d = norm(B - A), nn{-d.y, d.x};
          const float W = len(B - A);
          if (W < 9) continue;
          auto mods = frontage(l, e, b.id);
          for (size_t i = 0; i < mods.size(); i++) {
            size_t j = i;
            float w = 0;
            while (j < mods.size() && (mods[j].kind == MD_SHOP || mods[j].kind == MD_OLD) && w < 9.4f) w += mods[j++].w;
            if (w < 9.4f || w > 15.5f) continue;
            const float x0 = mods[i].x, x1 = x0 + w;
            if ((x0 < 1.2f && l.face[(e + n - 1) % n] >= FC_STREET) || (x1 > W - 1.2f && l.face[(e + 1) % n] >= FC_STREET)) continue;
            float D = 0;
            for (float t : {10.f, 9.f, 8.f, 7.2f})
              if (inside(l.p, A + d * (x0 + .16f) - nn * (t + .3f)) && inside(l.p, A + d * (x1 - .16f) - nn * (t + .3f))) {
                D = t;
                break;
              }
            if (D <= 0) continue;
            Room q;
            q.block = b.id;
            q.seed = l.seed;
            q.edge = (int)e;
            q.x = x0;
            q.w = w;
            q.D = D;
            q.H = std::min(l.G - .3f, 3.7f);
            q.door = w * .5f;
            q.r = {d.x, 0, d.y};
            q.out = {nn.x, 0, nn.y};
            q.o = vec3{A.x, CURB, A.y} + q.r * x0;
            all.push_back(q);
            i = j - 1;
          }
        }
      }
    }
    std::vector<bool> used(all.size());
    for (const Want &t : want) {
      int best = -1;
      float bd = 420;
      for (size_t i = 0; i < all.size(); i++) {
        if (used[i]) continue;
        vec3 m = all[i].mid();
        float d = len(vec2{m.x, m.z} - t.near_) - all[i].D * 5;
        bool crowd = false;
        for (auto &q : out) crowd |= len(q.mid() - m) < 45 || (q.block == all[i].block && q.seed == all[i].seed);
        if (!crowd && d < bd) bd = d, best = (int)i;
      }
      if (best < 0) continue;
      used[best] = true;
      Room q = all[best];
      q.kind = t.kind;
      q.name = t.name;
      q.n = (int)out.size();
      out.push_back(q);
    }
    return out;
  }
  static const std::vector<Room> &rooms() {
    static const std::vector<Room> v = chooseRooms();
    return v;
  }
  static const Room *roomAt(const Lot &l, size_t e, int salt) {
    for (auto &q : rooms())
      if (q.block == salt && q.seed == l.seed && q.edge == (int)e) return &q;
    return nullptr;
  }
  static std::vector<Module> modules(const Lot &l, size_t e, int salt) {
    auto o = frontage(l, e, salt);
    if (salt >= 900) return o;
    if (const Station *s = stationOf(l)) return {{MD_STATION, 0, len(l.p[(e + 1) % l.p.size()] - l.p[e]), s->n | (s->edge == (int)e ? 16 : 0)}};
    if (const Room *q = roomAt(l, e, salt)) {
      std::vector<Module> v;
      bool in = false;
      for (auto &m : o)
        if (m.x > q->x - .01f && m.x < q->x + q->w - .01f) {
          if (!in) v.push_back({MD_ROOM, q->x, q->w, q->n});
          in = true;
        } else
          v.push_back(m);
      return v;
    }
    return o;
  }
  struct RoomStyle {
    unsigned front, sign, wall, trim, floor_, awnA, awnB;
    Mat floorMat;
  };
  static const RoomStyle &roomStyle(int kind) {
    static const RoomStyle s[RM_KINDS] = {{0x2c3a2c, 0x20281c, 0x8b8266, 0x3a3a34, 0x6a5236, 0x3a4a30, 0x2a3522, M_WOOD},
                                          {0xa8261c, 0xa8261c, 0xf0e2c0, 0x2f7a3c, 0xc9b49a, 0xc22a20, 0xf4ecdc, M_PLAIN},
                                          {0xe86aa0, 0xf27aae, 0xfbd3e2, 0x8a4a2a, 0xe9e2d8, 0xf27aae, 0xfff4ec, M_PLAIN},
                                          {0x1c1c26, 0x14141c, 0x6a3a2c, 0xd8a030, 0x5a3c24, 0x14141c, 0xd8a030, M_WOOD},
                                          {0x8a8272, 0x1c3a34, 0xd9d0b8, 0x5a3a20, 0xb8ae9c, 0x1c3a34, 0xc8a850, M_STONE}};
    return s[kind];
  }
  void roomFront(MB &m, const Lot &l, const Module &q) {  // the front of an open shop, and its four walls
    const Room &rm = rooms()[q.art];
    const RoomStyle &st = roomStyle(rm.kind);
    const float a = q.x, b = q.x + q.w, G = l.G, D = rm.D, H = rm.H, c = a + rm.door, d0 = c - DOOR_W * .5f, d1 = c + DOOR_W * .5f, sg = 2.95f, sh = .92f,
                sw = std::min(q.w - .8f, sh * 8);
    if (farView) {
      m.st = S(0xffffff, M_SHOPWIN, .1f);
      m.quadUV({a + .3f, 0, -.04f}, {b - .3f, 0, -.04f}, {b - .3f, sg, -.04f}, {a + .3f, sg, -.04f}, {2.7f, 0, 2.7f + q.w, sg});
      m.st = S(st.sign, M_PLAIN, .5f);
      m.quad({a, sg, .1f}, {b, sg, .1f}, {b, sg + sh, .1f}, {a, sg + sh, .1f});
      m.st = S({.9f, .9f, .9f}, M_SIGN, .5f, .12f, 1);
      m.quadUV({c - sw * .5f, sg, .12f}, {c + sw * .5f, sg, .12f}, {c + sw * .5f, sg + sh, .12f}, {c - sw * .5f, sg + sh, .12f}, tRoom[rm.kind]);
      return;
    }
    const Finish front = S(st.front, M_PLAIN, .5f), trim = S(l.trim, M_STONE, .8f, 0, .5f), wall = S(st.wall, M_PLAIN, .85f), base = S(st.trim, M_WOOD, .5f),
                 met = S(rm.kind == RM_BANK ? 0xa88a44 : 0x9a9ea0, M_METAL, .35f, 0, .8f);
    // street side: piers, dado, lintel, sign, the wall above it
    m.st = trim;
    for (float x : {a, b - .3f}) m.bbox({x, 0, -.3f}, {x + .3f, G, .08f}, 16 | 4 | 8);
    m.st = front;
    m.bbox({a + .3f, 0, -.22f}, {d0, SILL, 0}, 4);
    m.bbox({d1, 0, -.22f}, {b - .3f, SILL, 0}, 4);
    m.bbox({a + .3f, HEAD, -.3f}, {b - .3f, sg + sh, .14f}, 16 | 3);
    m.st = trim;
    flatWall(m, a + .3f, b - .3f, sg + sh, G, .02f);
    m.st = S({.92f, .92f, .92f}, M_SIGN, .5f, .16f, 1);
    m.quadUV({c - sw * .5f, sg, .147f}, {c + sw * .5f, sg, .147f}, {c + sw * .5f, sg + sh, .147f}, {c - sw * .5f, sg + sh, .147f}, tRoom[rm.kind]);
    m.st = met;
    for (float x : {d0, d1}) m.bbox({x - .04f, 0, -.2f}, {x + .04f, HEAD, -.04f}, 12);
    auto bars = [&](float p, float e) {
      int n = std::max(1, (int)roundf((e - p) / 1.8f));
      for (int i = 0; i <= n; i++) {
        float x = lerp(p, e, (float)i / n);
        m.bbox({x - .025f, SILL, -.14f}, {x + .025f, HEAD, -.06f}, 12);
      }
      m.bbox({p, SILL, -.16f}, {e, SILL + .05f, -.04f}, 3);
    };
    bars(a + .3f, d0);
    bars(d1, b - .3f);
    if (rm.kind != RM_BANK && rm.kind != RM_GUNS) {  // an awning over the windows, not over the sign
      const int n = std::max(6, (int)(q.w / .6f));
      for (int i = 0; i < n; i++) {
        float p = lerp(a + .3f, b - .3f, (float)i / n), e = lerp(a + .3f, b - .3f, (i + 1.f) / n), y = 2.46f, z = 1.15f;
        m.st = S(i & 1 ? st.awnA : st.awnB, M_CLOTH, .9f);
        m.quad({p, y, z}, {e, y, z}, {e, sg - .02f, .14f}, {p, sg - .02f, .14f});
        m.quad({p, sg - .03f, .14f}, {e, sg - .03f, .14f}, {e, y - .01f, z}, {p, y - .01f, z});
        m.quad({p, y - .17f, z}, {e, y - .17f, z}, {e, y, z}, {p, y, z});
      }
    } else
      for (float x : {a + .15f, b - .15f}) {
        m.st = met;
        m.bbox({x - .09f, 2.0f, .08f}, {x + .09f, 2.4f, .2f}, 16);
        m.st = S(0xffe2b0, M_GLOW, .5f, .6f);
        m.ball({x, 2.5f, .15f}, {.11f, .13f, .11f}, 10, 7);
      }
    // inside
    const float x0 = a + .16f, x1 = b - .16f, z1 = -.22f;
    m.st = S(st.floor_, st.floorMat, st.floorMat == M_WOOD ? .45f : .3f, 0, .3f);
    m.quad({x0, .02f, z1 + .24f}, {x1, .02f, z1 + .24f}, {x1, .02f, -D}, {x0, .02f, -D});
    if (st.floorMat == M_PLAIN) {  // checkered tiles
      m.st = S(rgb(st.floor_) * .52f, M_PLAIN, .3f);
      const float g = .6f;
      for (int i = 0; i * g < x1 - x0; i++)
        for (int k = i & 1; k * g < D + z1; k += 2) {
          float p = x0 + i * g, z = z1 - k * g;
          m.quad({p, .024f, z}, {std::min(p + g, x1), .024f, z}, {std::min(p + g, x1), .024f, std::max(z - g, -D)}, {p, .024f, std::max(z - g, -D)});
        }
    }
    m.st = S(rm.kind == RM_GUITAR ? 0x2a2a30 : 0xe8e4da, M_PLAIN, .9f);
    m.quad({x0, H, -D}, {x1, H, -D}, {x1, H, z1}, {x0, H, z1});
    m.st = wall;
    m.quad({x0, 0, -D}, {x1, 0, -D}, {x1, H, -D}, {x0, H, -D});
    m.quad({x0, 0, 0}, {x0, 0, -D}, {x0, H, -D}, {x0, H, 0});
    m.quad({x1, 0, -D}, {x1, 0, 0}, {x1, H, 0}, {x1, H, -D});
    m.quad({x1, HEAD, -.302f}, {x0, HEAD, -.302f}, {x0, H, -.302f}, {x1, H, -.302f});
    m.st = base;
    m.bbox({x0, 0, -D}, {x1, .16f, -D + .04f}, 16 | 4 | 3);
    m.bbox({x0, 0, -D}, {x0 + .04f, .16f, -.3f}, 1 | 4);
    m.bbox({x1 - .04f, 0, -D}, {x1, .16f, -.3f}, 2 | 4);
    m.bbox({x0, H - .12f, -D}, {x1, H, -D + .05f}, 16 | 8 | 3);
    m.bbox({x0, H - .12f, -D}, {x0 + .05f, H, -.3f}, 1 | 8);
    m.bbox({x1 - .05f, H - .12f, -D}, {x1, H, -.3f}, 2 | 8);
    hold(m, {a, 0, -.22f}, {d0, SILL, 0}, SF_BRICK);
    hold(m, {d1, 0, -.22f}, {b, SILL, 0}, SF_BRICK);
  }
  // The solids of a building with shops cut into it: everything but the rooms. One edge can hold one room.
  void carveRooms(const Poly &p, const std::vector<const Room *> &v, float top) {
    const Room &q = *v[0];
    vec2 A{q.o.x, q.o.z}, r{q.r.x, q.r.z}, n{q.out.x, q.out.z}, l = r * -1.f, D = A - n * q.D;
    auto put = [&](const Poly &g, float y0) {
      if (g.size() > 2 && fabsf(polyArea(g)) > .02f) solidPoly(g, y0, top, SF_BRICK);
    };
    Poly strip = clipPoly(p, D, n), mid = clipPoly(clipPoly(strip, A + r * .16f, r), A + r * (q.w - .16f), l);
    put(clipPoly(p, D, n * -1.f), 0);
    put(clipPoly(strip, A + r * .16f, l), 0);
    put(clipPoly(strip, A + r * (q.w - .16f), r), 0);
    put(mid, CURB + q.H);
    put(clipPoly(mid, A - n * .3f, n), CURB + HEAD);
    if (mid.size() > 2) solidPoly(mid, 0, CURB + .02f, SF_WOOD);
  }
