  // ---- the hill between 11th and 10th Avenue: grass, a winding road down to the skate block, stairs up the west side ----
  // Included inside struct Kit. The land itself is in gridlock_hills.hpp; the park draws its own hill with the rest of the park.
  inline static vec4 tDownhill, tFinish;
  static int hillSurf(float x, float z) {
    const RunHill &h = runHill(0);
    if (h.near_({x, z}) < h.half) return SF_ASPHALT;
    if (x < HILL_X0 + 19 && fabsf(z + 38) < 2) return SF_CONCRETE;
    return len(vec2{x, z} - h.p[0]) < 5.5f ? SF_CONCRETE : SF_GRASS;
  }
  void gate(const RunHill &h, float s, vec4 uv, unsigned col, bool nr) {  // an arch over the road
    vec3 d, p = h.at(s, &d), r{-d.z, 0, d.x};
    const float w = h.half + .5f;
    MB m = mb();
    m.st = S(col, M_METAL, .5f, 0, .3f);
    for (float k : {-w, w}) {
      const vec3 q = p + r * k;
      m.cyl({q.x, terrainY(q.x, q.z) - .3f, q.z}, {q.x, p.y + 4.4f, q.z}, .09f, .08f, 8);
      if (nr) solid(SOL_CYL, {q.x, 0, q.z}, {.12f, 0, .12f}, 0, 0, p.y + 4.4f, p.y + 4.4f, SF_METAL, true);
    }
    const vec3 a = p + r * -w + vec3{0, 3.4f, 0}, u{0, 1.05f, 0};
    m.st = S(0xffffff, M_SIGN, .6f, .05f, 1);
    m.quadUV(a - d * .02f, a + r * (2 * w) - d * .02f, a + r * (2 * w) + u - d * .02f, a + u - d * .02f, uv);
    m.quadUV(a + r * (2 * w) + d * .02f, a + d * .02f, a + u + d * .02f, a + r * (2 * w) + u + d * .02f, uv);
  }
  void hillBlock() {
    const RunHill &h = runHill(0);
    MB m = mb();
    const float st = farView ? 4.f : 1.75f, x0 = HILL_X0, x1 = HILL_X1, z0 = HILL_Z0, z1 = HILL_Z1;
    const int nx = (int)ceilf((x1 - x0) / st), nz = (int)ceilf((z1 - z0) / st);
    std::vector<uint32_t> id;
    m.st = S(0x5a6a34, M_GRASS, .95f);
    for (int j = 0; j <= nz; j++)
      for (int i = 0; i <= nx; i++) {
        const float x = lerp(x0, x1, (float)i / nx), z = lerp(z0, z1, (float)j / nz), xs = clampf(x, x0 + .02f, x1 - .02f), zs = clampf(z, z0 + .02f, z1 - .02f);
        const bool low = h.near_({x, z}) < h.half + 1.3f || len(vec2{x, z} - h.p[0]) < 7;
        id.push_back(m.vert({x, terrainY(xs, zs) + (low ? -.05f : .02f), z}, terrainN(xs, zs), {x, z}));
      }
    for (int j = 0; j < nz; j++)
      for (int i = 0; i < nx; i++) {
        const uint32_t a = id[j * (nx + 1) + i], b = a + 1, c = a + nx + 1;
        m.tri(a, c, c + 1);
        m.tri(a, c + 1, b);
      }
    const float ds = farView ? 4.f : 1.4f;
    const int n = (int)ceilf(h.L / ds), k = farView ? 1 : 4;
    auto strip = [&](float a, float b, int cols, float lift, float s0, float s1) {
      const int N = std::max(1, (int)ceilf((s1 - s0) / ds));
      std::vector<uint32_t> v;
      for (int i = 0; i <= N; i++) {
        vec3 d;
        const float s = lerp(s0, s1, (float)i / N);
        const vec3 p = h.at(s, &d), r{-d.z, 0, d.x};
        for (int c = 0; c <= cols; c++) {
          const vec3 q = p + r * lerp(a, b, (float)c / cols);
          v.push_back(m.vert({q.x, p.y + lift, q.z}, terrainN(p.x, p.z), {q.x + lift, q.z + lift}));
        }
      }
      for (int i = 0; i < N; i++)
        for (int c = 0; c < cols; c++) {
          const uint32_t e = v[i * (cols + 1) + c], f = v[(i + 1) * (cols + 1) + c];
          m.tri(e, f + 1, f);
          m.tri(e, e + 1, f + 1);
        }
    };
    (void)n;
    m.st = S(0x45444a, M_ASPHALT, .9f);
    strip(-h.half, h.half, k, farView ? .10f : .02f, 0, h.L);
    m.st = S(0x8a8578, M_STONE, .9f);
    if (!farView) {
      strip(-h.half - .16f, -h.half, 1, .035f, 5, h.L);
      strip(h.half, h.half + .16f, 1, .035f, 5, h.L);
      m.st = S(0xe8c040, M_PAINT, .7f);
      for (float s = 12; s < h.L - 6; s += 7) strip(-.06f, .06f, 1, .032f, s, s + 3);
      m.st = S(0xf4f0e6, M_PAINT, .7f);
      for (int i = 0; i < 6; i++) strip(-h.half + i * 1.04f, -h.half + i * 1.04f + .52f, 1, .033f, 9.6f, 10.2f);
    }
    // the lookout at the top
    const vec3 c{h.p[0].x, h.y[0], h.p[0].y};
    m.st = S(0x9a9288, M_PAVER, .8f);
    for (int i = 0; i < 24; i++) {
      const float a = TAU * i / 24, b = TAU * (i + 1) / 24;
      const uint32_t v = m.vert(c + vec3{0, .012f, 0}, {0, 1, 0}, {c.x, c.z});
      for (float t : {b, a}) m.vert(c + vec3{cosf(t) * 5.6f, .012f, sinf(t) * 5.6f}, {0, 1, 0}, {c.x + cosf(t) * 5.6f, c.z + sinf(t) * 5.6f});
      m.tri(v, v + 1, v + 2);
    }
    gate(h, 10, tDownhill, 0xd8341c, !farView);
    gate(h, h.L - 7, tFinish, 0xd8341c, !farView);
    // stairs
    const float sx0 = HILL_X0 + .1f, rise = h.y[0] - CURB, run = rise / .74f;
    if (farView) {
      m.st = S(0xb0a894, M_STONE, .9f);
      const vec3 a{sx0, CURB + .1f, -40}, b{sx0 + run, h.y[0] + .1f, -40}, w{0, 0, 4};
      m.quad(a + w, b + w, b, a);
      m.quad(a, b, b + w, a + w);
      return;
    }
    const int steps = (int)(rise / .19f);
    m.st = S(0xb0a894, M_STONE, .9f);
    for (int i = 0; i < steps; i++) {
      const float x = sx0 + run * i / steps, y = CURB + rise * (i + 1) / steps;
      m.bbox({x, y - .55f, -40}, {x + run / steps + .02f, y, -36}, 32 | 2 | 8);
    }
    for (float z : {-40.15f, -35.85f}) {
      const vec3 a{sx0 + .4f, CURB + 1.0f, z}, b{sx0 + run + .6f, h.y[0] + .95f, z};
      m.st = S(0x2a3034, M_METAL, .45f, 0, .5f);
      m.cyl(a, b, .035f, .035f, 8);
      for (int i = 0; i <= 8; i++) {
        const vec3 q = lerp(a, b, i / 8.f);
        m.cyl({q.x, q.y - 1.25f, z}, q, .025f, .025f, 6, false);
      }
      rail({b, a}, SF_METAL, "Hill Handrail");
    }
    // what grows and stands on it
    Rng r(4711);
    for (int i = 0, t = 0; i < 160 && t < 26; i++) {
      const float x = r.r(HILL_X0 + 4, HILL_X1 - 5), z = r.r(HILL_Z0 + 2.5f, HILL_Z1 - 2.5f);
      if (h.near_({x, z}) < h.half + 2.6f || len(vec2{x, z} - h.p[0]) < 9 || (x < HILL_X0 + 22 && fabsf(z + 38) < 4.5f)) continue;
      t++;
      prop(PR_TREE_A + r.i(3), {x, terrainY(x, z) - .05f, z}, r.r(0, 6));
    }
    for (float a : {.9f, -.9f, 2.4f, -2.4f}) prop(PR_BENCH, c + vec3{cosf(a) * 4.7f, .01f, sinf(a) * 4.7f}, a + PI);
    for (float s = 14; s < h.L - 8; s += 27) {
      vec3 d;
      const vec3 q = h.at(s, &d), o = q + vec3{-d.z, 0, d.x} * (((int)(s / 27) & 1 ? 1 : -1) * (h.half + .8f));
      prop(PR_LAMP, {o.x, terrainY(o.x, o.z), o.z}, atan2f((q - o).z, (q - o).x));
    }
  }
