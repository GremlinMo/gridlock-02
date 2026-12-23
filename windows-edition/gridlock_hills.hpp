// Two hills with a paved downhill run each: one city block beside the skate block, and the big one in Central Park. The land follows the road: level across
// it, falling away at both sides. Heights are worked out once on a half-metre grid.
#pragma once
static const float HILL_X0 = -250, HILL_X1 = -101, HILL_Z0 = -64, HILL_Z1 = -12;  // the green inside the sidewalks of block 11 Av / 47 St
static inline bool onHill(float x, float z) { return x > HILL_X0 && x < HILL_X1 && z > HILL_Z0 && z < HILL_Z1; }
static float parkBase(float x, float z);
struct RunHill {
  const char *name;
  std::vector<vec2> p;   // the road, from the top down
  std::vector<float> d, y;
  float L = 0, top, half, x0, z0, wide;  // half: half the width of the paving. wide: half the width of the summit
  int nx, nz;
  std::vector<float> h;
  bool city;
  static std::vector<vec2> curve(const std::vector<vec2> &c) {  // the same curve the park draws its drives with
    std::vector<vec2> q;
    const int n = (int)c.size();
    for (int i = 0; i + 1 < n; i++) {
      const vec2 a = c[std::max(0, i - 1)], b = c[i], d = c[i + 1], e = c[std::min(n - 1, i + 2)];
      const int m = std::max(1, (int)(len(d - b) / 2.8f));
      for (int j = 0; j < m; j++) {
        const float t = (float)j / m, t2 = t * t, t3 = t2 * t;
        q.push_back((b * 2 + (d - a) * t + (a * 2 - b * 5 + d * 4 - e) * t2 + (b * 3 - a - d * 3 + e) * t3) * .5f);
      }
    }
    q.push_back(c.back());
    return q;
  }
  float ground(float x, float z) const { return city ? CURB : parkBase(x, z); }
  static float fall(float x) { return x <= 0 ? 0 : x < 3 ? .62f * x * x / 6 : .62f * (x - 1.5f); }
  // Nearest point of the road: distance to it, and how far along it lies.
  float near_(vec2 q, float *s = nullptr) const {
    float bd = 1e9f;
    for (size_t i = 0; i + 1 < p.size(); i++) {
      const vec2 e = p[i + 1] - p[i];
      const float t = sat(dot(q - p[i], e) / std::max(1e-5f, dot(e, e))), D = len(q - p[i] - e * t);
      if (D < bd) {
        bd = D;
        if (s) *s = lerp(d[i], d[i + 1], t);
      }
    }
    return bd;
  }
  float level(float s) const {
    size_t i = 0;
    while (i + 2 < d.size() && d[i + 1] < s) i++;
    return lerp(y[i], y[i + 1], sat((s - d[i]) / std::max(1e-4f, d[i + 1] - d[i])));
  }
  vec3 at(float s, vec3 *dir = nullptr) const {
    size_t i = 0;
    while (i + 2 < d.size() && d[i + 1] < s) i++;
    const vec2 q = p[i] + (p[i + 1] - p[i]) * sat((s - d[i]) / std::max(1e-4f, d[i + 1] - d[i])), e = norm(p[i + 1] - p[i]);
    if (dir) *dir = {e.x, 0, e.y};
    return {q.x, level(s), q.y};
  }
  RunHill(const char *n, std::vector<vec2> road, float H, float half_, float wide_, bool city_, float ax, float bx, float az, float bz)
      : name(n), top(H), half(half_), x0(ax), z0(az), wide(wide_), city(city_) {
    p = curve(road);
    d.assign(p.size(), 0);
    for (size_t i = 1; i < p.size(); i++) d[i] = d[i - 1] + len(p[i] - p[i - 1]);
    L = d.back();
    const float end = ground(p.back().x, p.back().y);
    for (float s : d) {
      const float t = sat((L - 4 - s) / (L - 14));  // level for ten metres at the top, runs out level
      y.push_back(end + (H - end) * lerp(t, t * t * (3 - 2 * t), .42f));
    }
    nx = (int)((bx - ax) * 2) + 1;
    nz = (int)((bz - az) * 2) + 1;
    h.resize((size_t)nx * nz);
    for (int j = 0; j < nz; j++)
      for (int i = 0; i < nx; i++) {
        const float x = ax + i * .5f, z = az + j * .5f, base = ground(x, z);
        float m = -1e9f, bd = 1e9f, by = 0;
        for (size_t k = 0; k + 1 < p.size(); k++) {
          const vec2 e = p[k + 1] - p[k], q{x, z};
          const float t = sat(dot(q - p[k], e) / std::max(1e-5f, dot(e, e))), D = len(q - p[k] - e * t), Y = lerp(y[k], y[k + 1], t),
                      w = lerp(wide, half + 1.2f, smooth(6, 24, lerp(d[k], d[k + 1], t)));
          m = std::max(m, Y - fall(D - w));
          if (D - w < bd) bd = D - w, by = Y;
        }
        const float a = m - base, all = base + (a > 2 ? a : a < -2 ? 0 : (a + 2) * (a + 2) / 8);
        float v = lerp(by, all, smooth(0, 4, bd));
        if (city) {  // it has to come down to the sidewalk all round; the west side carries the stairs
          const float ez = std::min(z - HILL_Z0, HILL_Z1 - z), lim = std::min({ez * 1.12f, (x - HILL_X0) * .74f, (HILL_X1 - x) * 1.2f});
          v = std::max(CURB, std::min(v, CURB + lim));
        } else  // no step where the grid ends
          v = lerp(base, v, smooth(0, 6, std::min({x - ax, bx - x, z - az, bz - z})));
        h[(size_t)j * nx + i] = v;
      }
  }
  bool holds(float x, float z) const { return x > x0 && z > z0 && x < x0 + (nx - 1) * .5f && z < z0 + (nz - 1) * .5f; }
  float height(float x, float z) const {
    const float u = clampf((x - x0) * 2, 0, nx - 1.001f), v = clampf((z - z0) * 2, 0, nz - 1.001f);
    const int i = (int)u, j = (int)v;
    const float *a = &h[(size_t)j * nx + i];
    return lerp(lerp(a[0], a[1], u - i), lerp(a[nx], a[nx + 1], u - i), v - j);
  }
};
static const std::vector<vec2> &parkRunRoad() {
  static const std::vector<vec2> v = {{392, -1112}, {420, -1115}, {448, -1114}, {464, -1108}, {468, -1099}, {460, -1091}, {440, -1089}, {412, -1090}, {384, -1088},
                                      {360, -1085}, {348, -1077}, {350, -1067}, {364, -1062}, {390, -1064}, {420, -1066}, {446, -1063}, {458, -1055}, {464, -1045}};
  return v;
}
static const RunHill &runHill(int i) {
  static const RunHill city("DEAD MAN'S HILL", {{-227, -38}, {-214, -39}, {-200, -45}, {-186, -46}, {-172, -39}, {-158, -31}, {-144, -30}, {-130, -36}, {-117, -42}, {-104, -40}}, 13.2f, 3.1f, 6.5f, true,
                            HILL_X0, HILL_X1, HILL_Z0, HILL_Z1);
  static const RunHill park("GREAT HILL RUN", parkRunRoad(), 27, 3.2f, 7, false, 322, 506, -1172, -1024);
  return i ? park : city;
}
static float hillY(float x, float z) { return runHill(0).height(x, z); }
