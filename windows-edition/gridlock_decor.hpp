// What makes the shops look lived in: fridges, neon, arcade machines, trophies, sofas, framed pictures. Drawn like the rest of the furniture, see ShopArt::draw().
// Included by gridlock_shopkit.hpp after the list of things.
#pragma once

static vec4 tFrame[10], tCola, tArcadeA, tArcadeB, tJuke, tExitSign, tWarn[5], tClockName[3], tVinyl[4], tAtm, tFlour;
enum { FR_SKYLINE, FR_BRIDGE, FR_PIE, FR_NONNA, FR_RING, FR_COP, FR_DEER, FR_RANGE, FR_FOUNDER, FR_FIELD };

static void paintDecor() {
  auto photo = [](auto f) {
    return gAtlas.add(300, 210, [=](Paint &p) {
      f(p);
      p.frame(0xf4efe2, 0, 9);
    });
  };
  tFrame[FR_SKYLINE] = photo([](Paint &p) {
    for (int i = 0; i < 21; i++) p.fill(0x000000, 0, 0, 0, 0), p.col(lerp(rgb(0xf0a860), rgb(0x2a3a6a), i / 20.f)), p.fill(i < 7 ? 0xe89a5a : i < 13 ? 0xb8788a : 0x4a5a8a, 0, i * 10.f, 300, 10);
    p.disc(0xffe0a0, 214, 78, 22);
    static const int h[] = {60, 92, 74, 120, 84, 150, 98, 70, 128, 104, 82, 66, 112, 90, 58};
    for (int i = 0; i < 15; i++) {
      p.fill(0x1c2030, i * 20.f, 0, 19, (float)h[i]);
      for (int k = 0; k < h[i] / 14; k++)
        if ((i * 7 + k * 5) % 3) p.fill(0xf0c86a, i * 20.f + 4 + (k & 1) * 8, 6 + k * 13.f, 4, 6);
    }
    p.fill(0x1c2030, 108, 140, 3, 40);
  });
  tFrame[FR_BRIDGE] = photo([](Paint &p) {
    p.all(0xb8c4c6);
    p.fill(0x5a7078, 0, 0, 300, 62);
    p.fill(0x4a4440, 0, 74, 300, 9);
    for (float x : {82.f, 210.f}) p.fill(0x5a5048, x, 40, 20, 132), p.fill(0xb8c4c6, x + 7, 100, 6, 42);
    for (int i = 0; i < 18; i++) {
      const float t = i / 17.f, x = 92 + t * 128, y = 90 + 76 * (2 * t - 1) * (2 * t - 1);
      p.line(0x3a3632, x, 80, x, y, 1.6f);
      if (i) {
        const float u = (i - 1) / 17.f;
        p.line(0x3a3632, 92 + u * 128, 90 + 76 * (2 * u - 1) * (2 * u - 1), x, y, 3);
      }
    }
    p.line(0x3a3632, 92, 166, 0, 84, 3);
    p.line(0x3a3632, 220, 166, 300, 90, 3);
  });
  tFrame[FR_PIE] = photo([](Paint &p) {
    p.all(0x3a2a22);
    p.disc(0xc98a44, 150, 104, 92);
    p.disc(0xf2c24e, 150, 104, 80);
    for (int i = 0; i < 11; i++) p.disc(0xb02a1c, 150 + cosf(i * 2.4f) * 62 * sqrtf((i + .5f) / 11), 104 + sinf(i * 2.4f) * 62 * sqrtf((i + .5f) / 11), 11);
    for (int i = 0; i < 4; i++) p.line(0xa86a30, 150 - cosf(i * PI / 4) * 90, 104 - sinf(i * PI / 4) * 90, 150 + cosf(i * PI / 4) * 90, 104 + sinf(i * PI / 4) * 90, 2);
  });
  tFrame[FR_NONNA] = photo([](Paint &p) {
    p.all(0xb89a72);
    p.fill(0x8a6a4a, 0, 0, 300, 60);
    for (int i = 0; i < 4; i++) {
      const float x = 48 + i * 66.f, y = 92 + (i % 2) * 14.f;
      p.disc(0x3a2a20, x, y - 46, 30, 44);
      p.fill(0xeee4d0, x - 16, 26, 32, y - 52);
      p.disc(0xe0b896, x, y + 14, 15, 18);
      p.disc(i % 2 ? 0xd8d0c4 : 0x2a1c14, x, y + 28, 17, 10);
      p.disc(0x5a3426, x, y + 6, 8, 3);
    }
    p.text("OPENING DAY 1961", F_FUTURA, 20, 150, 190, 0x3a2418, 280);
  });
  tFrame[FR_RING] = photo([](Paint &p) {
    p.all(0xf9c6d8);
    for (int i = 0; i < 7; i++) p.fill(0xf6aecb, i * 46.f, 0, 23, 210);
    p.disc(0xd9a05a, 150, 104, 82, 76);
    p.disc(0x7a3a1c, 150, 110, 78, 70);
    p.disc(0xf9c6d8, 150, 108, 26, 23);
    static const unsigned c[] = {0xffffff, 0x4ac0f0, 0xffd23a, 0x7ad05a};
    for (int i = 0; i < 26; i++) p.disc(c[i & 3], 150 + cosf(i * 2.4f) * (36 + i % 5 * 8), 109 + sinf(i * 2.4f) * (32 + i % 5 * 7), 4);
  });
  tFrame[FR_COP] = photo([](Paint &p) {
    p.all(0x8ab0c8);
    p.fill(0x6a6a70, 0, 0, 300, 40);
    for (int i = 0; i < 3; i++) {
      const float x = 70 + i * 80.f;
      p.disc(0x18264a, x, 66, 32, 56);
      p.disc(0xd8a884, x, 134, 17, 20);
      p.fill(0x18264a, x - 20, 146, 40, 12);
      p.disc(0x18264a, x, 160, 23, 10);
      p.disc(0xf0c84a, x, 154, 5);
      p.disc(0xf27aae, x + 26, 100, 13);
      p.disc(0x8ab0c8, x + 26, 100, 5);
    }
    p.text("OUR BEST CUSTOMERS", F_FUTURA, 22, 150, 18, 0xffffff, 280);
  });
  tFrame[FR_DEER] = photo([](Paint &p) {
    p.all(0xc8b88a);
    p.fill(0x5a6a3a, 0, 0, 300, 70);
    for (int i = 0; i < 9; i++) p.poly(i & 1 ? 0x3a5030 : 0x4a6038, {{i * 36.f - 14, 60}, {i * 36.f + 34, 60}, {i * 36.f + 10, 150.f + (i % 3) * 16}});
    p.disc(0x7a5230, 150, 74, 38, 20);
    for (float x : {122.f, 134.f, 164.f, 176.f}) p.fill(0x6a4628, x, 22, 6, 46);
    p.poly(0x7a5230, {{176, 80}, {190, 74}, {204, 120}, {190, 122}});
    p.disc(0x7a5230, 204, 122, 15, 9);
    for (float s : {-1.f, 1.f}) p.line(0x3a2818, 198, 130, 198 + s * 18, 166, 3), p.line(0x3a2818, 198 + s * 10, 150, 198 + s * 2, 166, 3);
  });
  tFrame[FR_RANGE] = photo([](Paint &p) {
    p.all(0x9ab4c0);
    p.fill(0xa8925c, 0, 0, 300, 86);
    for (int i = 0; i < 4; i++) {
      const float x = 48 + i * 68.f;
      p.disc(i % 2 ? 0x4a5a34 : 0x7a3a2a, x, 60, 24, 44);
      p.disc(0xd8a884, x, 118, 14, 17);
      p.disc(0xd86a20, x, 130, 17, 9);
      p.line(0x26262a, x + 10, 74, x + 34, 128, 4);
    }
    p.text("COMPANY PICNIC. NOBODY HURT (MUCH)", F_FUTURA, 17, 150, 16, 0x26262a, 284);
  });
  tFrame[FR_FOUNDER] = photo([](Paint &p) {
    p.all(0x2a1e16);
    p.disc(0x3e2c1e, 150, 110, 130, 96);
    p.disc(0x141418, 150, 24, 82, 66);
    p.poly(0xf0ece0, {{128, 72}, {172, 72}, {150, 20}});
    p.poly(0x7a1420, {{142, 70}, {158, 70}, {150, 14}});
    p.disc(0xdab092, 150, 118, 33, 40);
    p.disc(0xd8d4c8, 150, 150, 36, 16);
    p.disc(0xdab092, 150, 138, 27, 14);
    p.disc(0xd8d4c8, 150, 96, 24, 8);
    for (float x : {137.f, 163.f}) p.disc(0x1c1410, x, 122, 3.5f), p.ring(0xc8a850, x, 122, 9, 2);
  });
  tFrame[FR_FIELD] = photo([](Paint &p) {
    p.all(0xd8c89a);
    p.fill(0xa8b86a, 0, 0, 300, 96);
    for (int i = 0; i < 12; i++) p.line(0x8a9a4a, 150, 98, i * 34.f - 40, 0, 4);
    p.disc(0xf6eecb, 226, 160, 20);
    p.poly(0x7a6a5a, {{0, 96}, {90, 96}, {44, 142}});
    p.poly(0x8a7a68, {{60, 96}, {190, 96}, {126, 156}});
  });
  tCola = gAtlas.add(400, 100, [](Paint &p) {
    p.all(0xb01a22);
    p.text("ICE COLD SODA", F_BRUSH, 62, 200, 52, 0xffffff, 380);
  });
  tArcadeA = gAtlas.add(200, 160, [](Paint &p) {
    p.all(0x08081a);
    for (int i = 0; i < 5; i++)
      for (int k = 0; k < 3; k++) p.fill((const unsigned[]){0xff4a6a, 0x4affa0, 0x4ac0ff}[k], 26 + i * 31.f, 96 + k * 18.f, 18, 9);
    p.fill(0xffe04a, 88, 14, 26, 8);
    p.fill(0xffe04a, 97, 20, 8, 8);
    p.fill(0xffffff, 100, 40, 3, 12);
    p.fill(0xffffff, 66, 62, 3, 12);
    for (int i = 0; i < 4; i++) p.fill(0x4aff6a, 22 + i * 44.f, 32, 24, 10);
    p.text("HI 90210", F_HELV, 15, 50, 151, 0xffffff, 96);
  });
  tArcadeB = gAtlas.add(400, 100, [](Paint &p) {
    p.all(0x2a1060);
    p.text("TAXI INVADERS", F_IMPACT, 68, 200, 50, 0xffe04a, 380, 0, 0xff4a8a, 6);
  });
  tJuke = gAtlas.add(300, 120, [](Paint &p) {
    p.all(0xfff2c8);
    for (int i = 0; i < 4; i++)
      for (int k = 0; k < 4; k++) p.fill(i & 1 ? 0xb02a1c : 0x2a4a8a, 10 + k * 72.f, 12 + i * 26.f, 62, 5), p.fill(0x8a8272, 16 + k * 72.f, 22 + i * 26.f, 48, 4);
  });
  tExitSign = gAtlas.add(200, 80, [](Paint &p) {
    p.all(0xf4f0e6);
    p.text("EXIT", F_HELV, 66, 100, 41, 0xd8241c, 180);
  });
  auto warn = [](unsigned bg, unsigned fg, const char *a, const char *b, const char *c) {
    return gAtlas.add(400, 200, [=](Paint &p) {
      p.all(bg);
      p.frame(fg, 8, 7);
      p.text(a, F_IMPACT, 54, 200, 144, fg, 364);
      p.text(b, F_FUTURA, 33, 200, 90, fg, 364);
      p.text(c, F_HELV, 25, 200, 46, fg, 364);
    });
  };
  tWarn[0] = warn(0xf4ecd0, 0x7a1c14, "YOU BREAK IT, YOU BUY IT", "YOU SHOOT IT, SAME DEAL", "no refunds on bullets");
  tWarn[1] = warn(0xf4f0e2, 0x2a6a34, "NO PINEAPPLE", "DON'T EVEN ASK", "the management and his mother");
  tWarn[2] = warn(0xfff4f8, 0xd0407a, "HOT DONUTS NOW", "WHEN THE LIGHT IS ON", "the light is always on");
  tWarn[3] = warn(0x18181c, 0xf0b83a, "NO STAIRWAY", "WE HAVE HEARD IT", "every single day since 1974");
  tWarn[4] = warn(0x14302c, 0xe8d08a, "DAYS WITHOUT A ROBBERY", "0", "please stand behind the rope");
  static const char *const city[] = {"NEW YORK", "LONDON", "TOKYO"};
  for (int i = 0; i < 3; i++)
    tClockName[i] = gAtlas.add(200, 40, [=](Paint &p) {
      p.all(0x14302c);
      p.text(city[i], F_FUTURA, 28, 100, 20, 0xe8d08a, 190);
    });
  static const unsigned vb[] = {0xd8a030, 0x2a4a8a, 0x3a1450, 0xb02a1c};
  static const char *const vn[] = {"LOUD", "DEEP CUTS", "BIJAN LIVE", "RIOT"};
  for (int i = 0; i < 4; i++)
    tVinyl[i] = gAtlas.add(200, 200, [=](Paint &p) {
      p.all(vb[i]);
      if (i == 0) for (int k = 0; k < 9; k++) p.poly(k & 1 ? 0xb02a1c : 0xf4ecd0, {{100, 80}, {100 + cosf(k * .7f) * 200, 80 + sinf(k * .7f) * 200}, {100 + cosf(k * .7f + .35f) * 200, 80 + sinf(k * .7f + .35f) * 200}});
      if (i == 1) for (int k = 5; k > 0; k--) p.disc(k & 1 ? 0x2a4a8a : 0x8ac8e8, 100, 84, k * 14.f);
      if (i == 2) p.disc(0xf0b83a, 100, 92, 40, 46), p.disc(0x3a1450, 100, 92, 16);
      if (i == 3) for (int k = 0; k < 6; k++) p.fill(0x14141c, 14 + k * 30.f, 30, 16, 40 + (k * 37 % 60));
      p.text(vn[i], F_IMPACT, 44, 100, 172, 0xffffff, 184, 0, 0x101014, 5);
    });
  tAtm = gAtlas.add(200, 150, [](Paint &p) {
    p.all(0x0c3a5a);
    p.text("WELCOME", F_FUTURA, 34, 100, 122, 0xffffff, 180);
    static const char *const t[] = {"CASH", "BALANCE", "REGRETS"};
    for (int i = 0; i < 3; i++) p.fill(0x2a7aaa, 20, 14 + i * 28.f, 160, 22), p.text(t[2 - i], F_HELV, 17, 100, 25 + i * 28.f, 0xffffff, 150);
  });
  tFlour = gAtlas.add(120, 160, [](Paint &p) {
    p.all(0xf0e6cf);
    p.fill(0x2a5a9a, 0, 104, 120, 26);
    p.text("FLOUR", F_IMPACT, 40, 60, 74, 0xb02a1c, 110);
    p.text("TIPO 00", F_FUTURA, 20, 60, 117, 0xffffff, 110);
  });
}

struct Decor {
  static Finish steel() { return S(0xb4b8ba, M_METAL, .3f, 0, .8f); }
  static Finish dark() { return S(0x1e1e22, M_PLAIN, .5f); }
  static Finish gold() { return S(0xc8a050, M_METAL, .25f, 0, .9f); }
  static Finish walnut() { return S(0x5a3a20, M_WOOD, .4f); }
  static void sign(MB &b, vec3 c, float w, float h, vec4 uv, float em = .05f) {
    b.st = S(0xffffff, M_SIGN, .5f, em, 1);
    b.quadUV(c + vec3{-w * .5f, -h * .5f, 0}, c + vec3{w * .5f, -h * .5f, 0}, c + vec3{w * .5f, h * .5f, 0}, c + vec3{-w * .5f, h * .5f, 0}, uv);
  }
  static void framed(MB &b, vec3 c, float w, float h, vec4 uv, unsigned frame, float fw = .035f) {
    b.st = S(frame, M_WOOD, .35f);
    b.box({c.x, c.y + h * .5f + fw * .5f, c.z + .012f}, {w * .5f + fw, fw * .5f, .018f});
    b.box({c.x, c.y - h * .5f - fw * .5f, c.z + .012f}, {w * .5f + fw, fw * .5f, .018f});
    for (float s : {-1.f, 1.f}) b.box({c.x + s * (w * .5f + fw * .5f), c.y, c.z + .012f}, {fw * .5f, h * .5f, .018f});
    sign(b, c + vec3{0, 0, .006f}, w, h, uv, .03f);
  }
  // ---- neon: bent glass tubes that write a word ----
  static float glyph(char ch, std::vector<std::vector<vec2>> &o) {  // strokes on a grid 4 wide and 6 high; returns the width
    auto arc = [](float cx, float cy, float rx, float ry, float a, float e) {
      std::vector<vec2> v;
      for (int i = 0; i <= 10; i++) v.push_back({cx + cosf(lerp(a, e, i / 10.f)) * rx, cy + sinf(lerp(a, e, i / 10.f)) * ry});
      return v;
    };
    switch (ch) {
      case 'P': o = {{{0, 0}, {0, 6}, {2, 6}}, arc(2, 4.5f, 1.6f, 1.5f, PI / 2, -PI / 2), {{2, 3}, {0, 3}}}; return 3.6f;
      case 'R': o = {{{0, 0}, {0, 6}, {2, 6}}, arc(2, 4.5f, 1.6f, 1.5f, PI / 2, -PI / 2), {{2, 3}, {0, 3}}, {{1.6f, 3}, {3.6f, 0}}}; return 3.6f;
      case 'I': o = {{{0, 0}, {0, 6}}}; return 0;
      case 'Z': o = {{{0, 6}, {3.6f, 6}, {0, 0}, {3.6f, 0}}}; return 3.6f;
      case 'A': o = {{{0, 0}, {1.9f, 6}, {3.8f, 0}}, {{.7f, 2.1f}, {3.1f, 2.1f}}}; return 3.8f;
      case 'D': o = {{{1.4f, 0}, {0, 0}, {0, 6}, {1.4f, 6}}, arc(1.4f, 3, 2.3f, 3, PI / 2, -PI / 2)}; return 3.7f;
      case 'O': o = {arc(2, 3, 2, 3, 0, TAU)}; return 4;
      case 'N': o = {{{0, 0}, {0, 6}, {3.4f, 0}, {3.4f, 6}}}; return 3.4f;
      case 'U': o = {{{0, 6}, {0, 1.8f}}, arc(1.7f, 1.8f, 1.7f, 1.8f, PI, TAU), {{3.4f, 1.8f}, {3.4f, 6}}}; return 3.4f;
      case 'T': o = {{{0, 6}, {3.6f, 6}}, {{1.8f, 6}, {1.8f, 0}}}; return 3.6f;
      case 'S': o = {arc(1.7f, 4.5f, 1.6f, 1.5f, .5f, PI * 1.5f), arc(1.7f, 1.5f, 1.6f, 1.5f, PI / 2, -PI + .5f)}; return 3.3f;
      case 'G': o = {arc(2, 3, 2, 3, .8f, TAU - .1f), {{4, 2.7f}, {2.4f, 2.7f}}}; return 4;
      case 'C': o = {arc(2, 3, 2, 3, .8f, TAU - .8f)}; return 3.6f;
      case 'K': o = {{{0, 0}, {0, 6}}, {{3.2f, 6}, {0, 2.6f}}, {{1.1f, 3.7f}, {3.4f, 0}}}; return 3.4f;
      case 'E': o = {{{3, 6}, {0, 6}, {0, 0}, {3, 0}}, {{0, 3}, {2.5f, 3}}}; return 3;
      case 'M': o = {{{0, 0}, {0, 6}, {2.1f, 2}, {4.2f, 6}, {4.2f, 0}}}; return 4.2f;
      case 'H': o = {{{0, 0}, {0, 6}}, {{3.4f, 0}, {3.4f, 6}}, {{0, 3}, {3.4f, 3}}}; return 3.4f;
    }
    o.clear();
    return 1.5f;
  }
  static void neon(MB &b, const char *t, vec3 c, float h, unsigned col, float r = .012f) {  // c: its middle
    std::vector<std::vector<vec2>> g;
    float w = -1.1f;
    for (const char *p = t; *p; p++) w += glyph(*p, g) + 1.1f;
    const float k = h / 6;
    float x = -w * .5f;
    for (const char *p = t; *p; p++) {
      const float gw = glyph(*p, g);
      b.st = S(col, M_GLOW, .5f, 1);
      for (auto &s : g)
        for (size_t i = 0; i + 1 < s.size(); i++) {
          const vec3 A = c + vec3{(x + s[i].x) * k, (s[i].y - 3) * k, .045f}, B = c + vec3{(x + s[i + 1].x) * k, (s[i + 1].y - 3) * k, .045f};
          b.cyl(A, B, r, r, 7);
        }
      b.st = dark();
      for (auto &s : g)
        for (size_t i : {(size_t)0, s.size() - 1}) b.cyl(c + vec3{(x + s[i].x) * k, (s[i].y - 3) * k, .045f}, c + vec3{(x + s[i].x) * k, (s[i].y - 3) * k, 0}, r * 1.2f, r * 1.2f, 6);
      x += gw + 1.1f;
    }
  }
  static void ringTube(MB &b, vec3 c, float R, float r, unsigned col, float ry = 1) {
    b.st = S(col, M_GLOW, .5f, 1);
    for (int i = 0; i < 22; i++) {
      const float a = TAU * i / 22, e = TAU * (i + 1) / 22;
      b.cyl(c + vec3{cosf(a) * R, sinf(a) * R * ry, 0}, c + vec3{cosf(e) * R, sinf(e) * R * ry, 0}, r, r, 6);
    }
  }
  static void bottle(MB &b, vec3 p, float h, unsigned c, unsigned label) {
    b.st = S(c, M_CARPAINT, .15f);
    b.cyl(p, p + vec3{0, h * .62f, 0}, h * .14f, h * .14f, 9);
    b.cyl(p + vec3{0, h * .62f, 0}, p + vec3{0, h * .82f, 0}, h * .14f, h * .05f, 9, false);
    b.cyl(p + vec3{0, h * .82f, 0}, p + vec3{0, h, 0}, h * .05f, h * .055f, 8);
    b.st = S(label, M_PLAIN, .5f);
    b.cyl(p + vec3{0, h * .20f, 0}, p + vec3{0, h * .46f, 0}, h * .144f, h * .144f, 9, false);
  }
  static void box(MB &b, vec3 foot, vec3 h, unsigned c, unsigned stripe, float turn = 0) {  // a carton with a coloured label
    const mat4 X = b.X;
    b.X = X * mTrans(foot) * mQuat(qaxis({0, 1, 0}, turn));
    b.st = S(c, M_PLAIN, .65f);
    b.box({0, h.y, 0}, h);
    b.st = S(stripe, M_PLAIN, .5f);
    b.box({0, h.y * 1.05f, h.z + .001f}, {h.x * .94f, h.y * .36f, .0015f});
    b.st = S(0xf4efe0, M_PLAIN, .6f);
    b.box({0, h.y * 1.05f, h.z + .003f}, {h.x * .55f, h.y * .16f, .001f});
    b.X = X;
  }
  static void leafy(MB &b, vec3 o, float R, float H, int n, int seed) {
    Rng g(seed);
    for (int i = 0; i < n; i++) {
      const float a = g.r(0, TAU), l = g.r(.45f, 1.f) * H, q = R * g.r(.5f, 1.f), w = .05f * g.r(.7f, 1.3f);
      const vec3 s{-sinf(a) * w, 0, cosf(a) * w}, m = o + vec3{cosf(a) * q * .45f, l * .75f, sinf(a) * q * .45f}, e = o + vec3{cosf(a) * q, l * .72f, sinf(a) * q};
      b.st = S(rgb(0x3a7a34) * g.r(.6f, 1.25f), M_PLAIN, .55f);
      b.quad(o - s * .4f, o + s * .4f, m + s, m - s);
      b.quad(o + s * .4f, o - s * .4f, m - s, m + s);
      b.quad(m - s, m + s, e + s * .1f, e - s * .1f);
      b.quad(m + s, m - s, e - s * .1f, e + s * .1f);
    }
  }
  static void cushion(MB &b, vec3 c, vec3 h, unsigned col, Mat m = M_CLOTH) {
    b.st = S(col, m, m == M_CLOTH ? .9f : .35f);
    b.roundBox(c, h, std::min(h.y, std::min(h.x, h.z)) * .55f);
  }

  // origin: the middle of the foot, or of the back for what hangs on a wall. +z looks into the room
  static bool draw(MB &b, int kind, int v, vec3 h) {
    switch (kind) {
      case IT_RUG: {  // 0 rubber mat, 1 persian, 2 bank runner, 3 door mat, 4 round pink
        static const unsigned c[] = {0x2a2c2a, 0x7a1c24, 0x1c4a40, 0x3a3630, 0xf08ab8};
        if (v == 4) {
          b.st = S(c[4], M_CLOTH, .95f);
          b.cyl({0, .004f, 0}, {0, .016f, 0}, h.x, h.x, 30);
          b.st = S(0xfff0f6, M_CLOTH, .95f);
          b.cyl({0, .016f, 0}, {0, .018f, 0}, h.x * .84f, h.x * .84f, 30);
          b.st = S(c[4], M_CLOTH, .95f);
          b.cyl({0, .018f, 0}, {0, .020f, 0}, h.x * .74f, h.x * .74f, 30);
          break;
        }
        b.st = S(c[v & 3], v == 0 || v == 3 ? M_RUBBER : M_CLOTH, .95f);
        b.box({0, .010f, 0}, {h.x, .007f, h.z});
        if (v == 1 || v == 2) {
          const unsigned a = v == 1 ? 0xd8a850 : 0xc8a850;
          b.st = S(a, M_CLOTH, .95f);
          for (float s : {-1.f, 1.f}) {
            b.box({s * h.x * .90f, .0185f, 0}, {.022f, .001f, h.z * .94f});
            b.box({0, .0185f, s * h.z * .94f}, {h.x * .90f, .001f, .022f});
          }
          if (v == 1) {
            for (int k = 0; k < 3; k++) {
              b.st = S(k == 1 ? 0x1c2a4a : k ? 0x7a1c24 : 0xd8a850, M_CLOTH, .95f);
              const float q = .62f - k * .17f, y = .0185f + k * .0012f;
              b.quad({-h.x * q, y, 0}, {0, y, h.z * q}, {h.x * q, y, 0}, {0, y, -h.z * q});
            }
            b.st = S(0xe8dcc0, M_CLOTH, .95f);
            for (int i = 0; i < (int)(h.z * 2 / .06f); i++)
              for (float s : {-1.f, 1.f}) b.box({s * (h.x + .03f), .008f, -h.z + .03f + i * .06f}, {.032f, .003f, .008f});
          }
        }
      } break;
      case IT_FRIDGE: {  // a lit glass-door cooler
        b.st = S(0xb01a22, M_CARPAINT, .3f);
        b.box({0, h.y, -h.z * .1f}, {h.x, h.y, h.z * .9f}, 32);
        for (float s : {-1.f, 1.f}) b.box({s * (h.x - .03f), h.y, h.z * .84f}, {.03f, h.y, .04f});
        b.box({0, .07f, h.z * .84f}, {h.x, .07f, .04f});
        sign(b, {0, h.y * 2 - .14f, h.z * .84f + .043f}, h.x * 1.92f, .24f, tCola, .55f);
        b.box({0, h.y * 2 - .14f, h.z * .84f}, {h.x, .14f, .04f});
        b.st = S(0xeaf4ff, M_GLOW, .5f, .35f);
        b.quad({-h.x + .05f, .15f, -h.z * .8f}, {h.x - .05f, .15f, -h.z * .8f}, {h.x - .05f, h.y * 2 - .3f, -h.z * .8f}, {-h.x + .05f, h.y * 2 - .3f, -h.z * .8f});
        Rng g(v * 13 + 5);
        for (int s = 0; s < 5; s++) {
          const float y = .20f + s * (h.y * 2 - .55f) / 5;
          b.st = steel();
          b.box({0, y, .02f}, {h.x - .06f, .006f, h.z * .7f});
          for (int i = 0; i < (int)((h.x * 2 - .16f) / .088f); i++) {
            static const unsigned c[] = {0x3a1c10, 0x2a8a3a, 0xe88a1c, 0x1c4a9a, 0xf0e8d0};
            const int q = (s + i / 4 + v) % 5;
            bottle(b, {-h.x + .11f + i * .088f, y + .006f, h.z * .42f}, .235f, c[q], (const unsigned[]){0xd8241c, 0xffffff, 0xffe04a, 0xffffff, 0x2a6ac8}[q]);
          }
        }
        b.st = steel();
        b.box({h.x - .09f, h.y, h.z * .84f + .06f}, {.012f, .22f, .012f});
      } break;
      case IT_GONDOLA: {  // a free-standing rack of shelves with goods on both sides. v: 0 ammunition and cleaning kits, 1 pedals and strings, 2 sweets
        b.st = S(v == 0 ? 0x3a3e34 : v == 1 ? 0x1e1e24 : 0xf4d0e0, M_METAL, .5f, 0, .1f);
        b.box({0, h.y, 0}, {h.x, h.y, .025f});
        b.box({0, .05f, 0}, {h.x, .05f, h.z});
        Rng g(v * 7 + 2 + (int)(h.x * 20));
        for (float sd : {-1.f, 1.f}) {
          const mat4 X = b.X;
          b.X = X * mQuat(qaxis({0, 1, 0}, sd < 0 ? PI : 0.f));
          for (int s = 0; s < 3; s++) {
            const float y = .10f + s * (h.y * 2 - .16f) / 3, dz = h.z * (1 - .16f * s);
            b.st = S(v == 0 ? 0x4a5042 : v == 1 ? 0x2a2a32 : 0xffeef5, M_METAL, .5f, 0, .1f);
            if (s) b.box({0, y - .008f, dz * .5f}, {h.x, .010f, dz * .5f});
            b.st = S(0xf4e8a0, M_PLAIN, .5f);
            b.box({0, y - .008f, dz + .004f}, {h.x, .017f, .003f});
            for (float x = -h.x + .10f; x < h.x - .06f;) {
              static const unsigned A[] = {0xc22a20, 0x2a6a3a, 0xd89a2a, 0x2a4a8a}, P[] = {0xd8301f, 0x2f8fa8, 0xf5b81c, 0x3a9a4a, 0x8a4ac0};
              const float w = v == 1 ? g.r(.055f, .085f) : g.r(.06f, .10f), t = g.r(.05f, .13f);
              if (g.chance(.93f)) {
                const unsigned c = v == 1 ? P[g.i(5)] : A[g.i(4)];
                const int n = v == 0 ? 1 + g.i(3) : 1;
                for (int k = 0; k < n; k++) box(b, {x + w, y + k * t * (n > 1 ? .8f : 2), dz * .52f}, {w * .9f, n > 1 ? t * .4f : t, dz * .36f}, v == 0 ? (g.chance(.5f) ? 0xe8dcc0 : 0x4a5a34) : c, v == 0 ? c : 0x18181c, g.r(-.05f, .05f));
              }
              x += w * 2 + .015f;
            }
          }
          b.X = X;
        }
        b.st = S(v == 0 ? 0xe8c04a : v == 1 ? 0xb02a1c : 0xe0549a, M_PLAIN, .5f);
        b.box({0, h.y * 2 + .05f, 0}, {h.x * .98f, .055f, .02f});
      } break;
      case IT_BACKBAR: {  // low cupboards behind the counter. v: 0 rounds, 1 guitar things
        b.st = v ? S(0x2a1c14, M_WOOD, .4f) : S(0x5a4a34, M_WOOD, .5f);
        b.box({0, h.y, 0}, {h.x, h.y, h.z});
        b.st = S(0x1c140e, M_WOOD, .3f);
        b.box({0, h.y * 2 + .015f, .01f}, {h.x + .02f, .018f, h.z + .02f});
        const int n = std::max(2, (int)(h.x * 2 / .62f));
        for (int i = 0; i < n; i++) {
          const float x = lerp(-h.x, h.x, (i + .5f) / n), w = h.x / n;
          b.st = v ? S(0x3a281c, M_WOOD, .35f) : S(0x6a5840, M_WOOD, .45f);
          b.box({x, h.y, h.z + .008f}, {w * .90f, h.y * .84f, .008f});
          b.st = gold();
          b.box({x + w * .62f, h.y * 1.2f, h.z + .026f}, {.008f, .05f, .010f});
        }
        Rng g(v + 9);
        for (float x = -h.x + .2f; x < h.x - .2f; x += g.r(.24f, .44f))
          if (v)
            box(b, {x, h.y * 2 + .033f, 0}, {.08f, .035f, .07f}, (const unsigned[]){0xd8301f, 0x2f8fa8, 0xf5b81c}[g.i(3)], 0x18181c, g.r(-.4f, .4f));
          else
            for (int k = 0; k < 1 + g.i(3); k++) box(b, {x, h.y * 2 + .033f + k * .07f, 0}, {.085f, .034f, .06f}, 0xe8dcc0, (const unsigned[]){0xc22a20, 0x2a6a3a, 0xd89a2a}[g.i(3)], g.r(-.12f, .12f));
      } break;
      case IT_GUNRACK: {  // long guns standing in a row, chained
        b.st = walnut();
        b.box({0, .06f, 0}, {h.x, .06f, h.z});
        b.box({0, .92f, -h.z * .55f}, {h.x, .045f, .05f});
        for (float s : {-1.f, 1.f}) b.box({s * (h.x - .03f), .55f, -h.z * .5f}, {.03f, .55f, h.z * .4f});
        b.box({0, .55f, -h.z + .015f}, {h.x, .5f, .012f});
        const int n = (int)(h.x * 2 / .17f) - 1;
        for (int i = 0; i < n; i++) {
          const float x = -h.x + .17f + i * .17f;
          const mat4 X = b.X;
          b.X = X * mTrans({x, .12f, h.z * .25f}) * mQuat(qaxis({1, 0, 0}, -.20f));
          b.st = S(i % 3 == 2 ? 0x26262a : 0x6a3e1e, M_WOOD, .35f);
          b.box({0, .15f, 0}, {.018f, .15f, .055f});
          b.box({0, .36f, .012f}, {.016f, .09f, .026f});
          b.box({0, .60f, .010f}, {.017f, .13f, .022f});
          b.st = S(0x26282c, M_METAL, .35f, 0, .6f);
          b.box({0, .44f, .020f}, {.015f, .08f, .026f});
          b.cyl({0, .48f, .028f}, {0, i % 3 == 2 ? .98f : 1.14f, .028f}, .009f, .008f, 8);
          if (i % 2) b.cyl({0, .46f, .066f}, {0, .66f, .066f}, .016f, .018f, 9);
          b.X = X;
        }
        b.st = steel();
        for (int i = 0; i < (int)(h.x * 2 / .05f); i++) b.box({-h.x + .03f + i * .05f, .70f + .012f * sinf(i * .37f), h.z * .15f + .06f}, {i & 1 ? .020f : .028f, i & 1 ? .010f : .004f, i & 1 ? .004f : .010f});
      } break;
      case IT_TROPHY: {  // a stag that has seen better days
        b.st = walnut();
        b.cyl({0, 0, 0}, {0, 0, .03f}, .24f, .22f, 20);
        b.st = S(0x7a5230, M_CLOTH, .95f);
        b.cyl({0, -.10f, .02f}, {0, .14f, .26f}, .16f, .10f, 14);
        b.ball({0, .20f, .30f}, {.10f, .11f, .12f}, 14, 9);
        b.cyl({0, .18f, .34f}, {0, .11f, .52f}, .085f, .055f, 12);
        b.st = S(0x1c140e, M_PLAIN, .3f);
        b.ball({0, .115f, .53f}, {.045f, .035f, .025f}, 10, 6);
        for (float s : {-1.f, 1.f}) {
          b.st = S(0x0a0a0a, M_PLAIN, .08f);
          b.ball({s * .078f, .225f, .37f}, {.017f, .019f, .016f}, 8, 6);
          b.st = S(0x7a5230, M_CLOTH, .95f);
          b.cyl({s * .09f, .25f, .25f}, {s * .24f, .30f, .23f}, .035f, .008f, 8);
          b.st = S(0xd8c8a0, M_PLAIN, .6f);
          vec3 a{s * .05f, .30f, .27f};
          const vec3 way[] = {{s * .16f, .44f, .24f}, {s * .30f, .56f, .28f}, {s * .33f, .74f, .36f}};
          for (int i = 0; i < 3; i++) {
            b.cyl(a, way[i], .016f - i * .003f, .013f - i * .003f, 7);
            b.cyl(way[i], way[i] + vec3{s * -.03f, .15f - i * .03f, .06f}, .010f, .004f, 6);
            a = way[i];
          }
        }
      } break;
      case IT_SAFE:
        b.st = S(0x2a342e, M_METAL, .5f, 0, .2f);
        b.roundBox({0, h.y, 0}, h, .025f);
        b.st = S(0x36443c, M_METAL, .45f, 0, .2f);
        b.box({0, h.y, h.z + .006f}, {h.x * .84f, h.y * .86f, .008f});
        b.st = gold();
        b.cyl({-.05f, h.y * 1.15f, h.z + .01f}, {-.05f, h.y * 1.15f, h.z + .05f}, .055f, .045f, 16);
        for (int i = 0; i < 3; i++) {
          const float a = TAU * i / 3;
          b.cyl({.14f, h.y * 1.15f, h.z + .05f}, {.14f + cosf(a) * .09f, h.y * 1.15f + sinf(a) * .09f, h.z + .05f}, .010f, .010f, 7);
        }
        for (float y : {.5f, 1.5f}) b.cyl({-h.x * .9f, h.y * y - .07f, h.z + .01f}, {-h.x * .9f, h.y * y + .07f, h.z + .01f}, .018f, .018f, 8);
        break;
      case IT_NEON: {
        static const char *const t[] = {"GUNS", "PIZZA", "DONUTS", "ROCK", "OPEN"};
        static const unsigned c[] = {0xff5a1c, 0xff2a1c, 0xff4aa0, 0xff2a5a, 0x3affa0}, c2[] = {0xffb030, 0x3aff6a, 0x5ad0ff, 0xffa020, 0xff3a2a};
        b.st = S(v == 4 ? 0x14141a : 0x101014, M_PLAIN, .4f);
        b.roundBox({0, 0, -.004f}, {h.x, h.y, .014f}, .010f);
        neon(b, t[v], {0, v == 4 ? 0.f : .03f, .01f}, h.y * (v == 4 ? 1.05f : 1.15f), c[v], .014f);
        b.st = S(c2[v], M_GLOW, .5f, 1);
        if (v == 4) {
          for (float s : {-1.f, 1.f}) b.box({0, s * h.y * .84f, .05f}, {h.x * .92f, .009f, .009f}), b.box({s * h.x * .92f, 0, .05f}, {.009f, h.y * .84f, .009f});
        } else {
          for (int i = 0; i < 12; i++) {
            auto p = [&](int k) { const float q = k / 12.f; return vec3{lerp(-h.x * .86f, h.x * .86f, q), -h.y * .74f + sinf(q * PI) * -.05f, .05f}; };
            b.cyl(p(i), p(i + 1), .010f, .010f, 6);
          }
          if (v == 2) ringTube(b, {h.x * .0f, h.y * .82f, .05f}, .05f, .010f, c2[2]);
        }
      } break;
      case IT_BOOTH: {  // a padded bench, its back to -z
        static const unsigned c[] = {0xa8261c, 0xe86aa0, 0x1c4a40};
        b.st = S(v == 2 ? 0x3a2416 : 0xe8e0d0, M_WOOD, .45f);
        b.box({0, .16f, .02f}, {h.x, .16f, h.z * .85f});
        const int n = std::max(1, (int)(h.x * 2 / .62f));
        for (int i = 0; i < n; i++) {
          const float x = lerp(-h.x, h.x, (i + .5f) / n), w = h.x / n * .97f;
          cushion(b, {x, .39f, .05f}, {w, .075f, h.z * .86f}, c[v % 3], M_PLAIN);
          cushion(b, {x, .74f, -h.z * .72f}, {w, .26f, .075f}, c[v % 3], M_PLAIN);
        }
        b.st = v == 2 ? gold() : S(0xf4efe2, M_PLAIN, .4f);
        b.box({0, 1.02f, -h.z * .74f}, {h.x, .018f, .085f});
      } break;
      case IT_FRAME: {  // v: which picture, + 100 a black frame, + 200 gilt and big
        const int k = v % 100;
        framed(b, {0, 0, 0}, h.x * 2, h.y * 2, tFrame[k % 10], v >= 200 ? 0xc89a3a : v >= 100 ? 0x18181a : 0x5a3a20, v >= 200 ? .085f : .032f);
        if (v >= 200) {
          b.st = gold();
          b.cyl({-h.x * .5f, h.y + .16f, .10f}, {h.x * .5f, h.y + .16f, .10f}, .018f, .018f, 8);
          b.st = S(0xffe8b8, M_GLOW, .5f, .8f);
          b.box({0, h.y + .144f, .10f}, {h.x * .45f, .004f, .010f});
        }
      } break;
      case IT_WARN: framed(b, {0, 0, 0}, h.x * 2, h.y * 2, tWarn[v % 5], 0x26262a, .018f); break;
      case IT_COFFEE: {  // an espresso machine and its cups
        b.st = steel();
        b.roundBox({0, .24f, 0}, {.34f, .15f, .20f}, .03f);
        b.box({0, .035f, .04f}, {.34f, .035f, .20f});
        b.st = S(0xb01a22, M_CARPAINT, .2f);
        b.box({0, .30f, .202f}, {.30f, .045f, .004f});
        for (float x : {-.16f, .16f}) {
          b.st = dark();
          b.cyl({x, .16f, .22f}, {x, .12f, .22f}, .035f, .030f, 10);
          b.box({x, .135f, .30f}, {.012f, .010f, .07f});
          b.st = S(0xf4f0e6, M_PLAIN, .2f);
          b.cyl({x, .07f, .20f}, {x, .115f, .20f}, .026f, .034f, 10);
        }
        b.st = S(0xf4f0e6, M_PLAIN, .2f);
        for (int i = 0; i < 12; i++) b.cyl({-.27f + (i % 6) * .11f, .39f, -.06f + (i / 6) * .12f}, {-.27f + (i % 6) * .11f, .44f, -.06f + (i / 6) * .12f}, .028f, .036f, 9);
        b.st = S(0x6aff8a, M_GLOW, .5f, .6f);
        b.ball({.27f, .30f, .21f}, {.010f, .010f, .008f}, 6, 5);
        b.st = S(0x3a2418, M_PLAIN, .15f);
        b.cyl({.46f, 0, 0}, {.46f, .16f, 0}, .07f, .075f, 12);
        b.st = dark();
        b.cyl({.46f, .16f, 0}, {.46f, .20f, 0}, .06f, .05f, 12);
      } break;
      case IT_SODA: {  // taps and a stack of paper cups
        b.st = steel();
        b.box({0, .24f, -.05f}, {h.x, .24f, .12f});
        b.box({0, .015f, .08f}, {h.x, .015f, .14f});
        const int n = (int)(h.x * 2 / .13f);
        for (int i = 0; i < n; i++) {
          const float x = lerp(-h.x, h.x, (i + .5f) / n);
          b.st = S((const unsigned[]){0xd8241c, 0x2a8a3a, 0xe88a1c, 0x2a5ac8, 0x5a2a8a}[i % 5], M_GLOW, .4f, .25f);
          b.box({x, .37f, .075f}, {.05f, .07f, .006f});
          b.st = dark();
          b.cyl({x, .25f, .10f}, {x, .20f, .10f}, .016f, .012f, 8);
        }
        for (int i = 0; i < 2; i++) {
          b.st = S(0xf4f0e6, M_PLAIN, .6f);
          b.cyl({h.x + .10f + i * .10f, 0, 0}, {h.x + .10f + i * .10f, .26f + i * .06f, 0}, .034f, .044f, 10);
          b.st = S(0xd8241c, M_PLAIN, .6f);
          b.cyl({h.x + .10f + i * .10f, .10f, 0}, {h.x + .10f + i * .10f, .15f, 0}, .0395f, .042f, 10, false);
        }
      } break;
      case IT_ARCADE: {
        b.st = S(0x2a1060, M_PLAIN, .35f);
        for (float s : {-1.f, 1.f}) {
          b.box({s * (h.x - .02f), .46f, 0}, {.02f, .46f, h.z});
          b.box({s * (h.x - .02f), 1.32f, -h.z * .25f}, {.02f, .42f, h.z * .75f});
          b.st = S(0xffe04a, M_PLAIN, .4f);
          b.box({s * (h.x + .001f), .60f, 0}, {.002f, .05f, h.z * .98f});
          b.box({s * (h.x + .001f), 1.0f, -h.z * .25f}, {.002f, .04f, h.z * .73f});
          b.st = S(0x2a1060, M_PLAIN, .35f);
        }
        b.box({0, .42f, h.z * .55f}, {h.x - .04f, .42f, .02f});
        b.box({0, .87f, -h.z}, {h.x, .87f, .015f});
        b.box({0, 1.73f, -h.z * .25f}, {h.x, .015f, h.z * .75f});
        b.st = dark();
        b.quad({-h.x + .04f, .88f, h.z * .95f}, {h.x - .04f, .88f, h.z * .95f}, {h.x - .04f, .99f, h.z * .25f}, {-h.x + .04f, .99f, h.z * .25f});
        b.quad({-h.x + .04f, .80f, h.z * .55f}, {h.x - .04f, .80f, h.z * .55f}, {h.x - .04f, .88f, h.z * .95f}, {-h.x + .04f, .88f, h.z * .95f});
        b.quad({-h.x + .04f, .97f, h.z * .28f}, {h.x - .04f, .97f, h.z * .28f}, {h.x - .04f, 1.48f, -h.z * .02f}, {-h.x + .04f, 1.48f, -h.z * .02f});
        b.st = S(0xffffff, M_SIGN, .1f, .85f, 1);
        b.quadUV({-h.x * .74f, 1.03f, h.z * .27f}, {h.x * .74f, 1.03f, h.z * .27f}, {h.x * .74f, 1.42f, h.z * .04f}, {-h.x * .74f, 1.42f, h.z * .04f}, tArcadeA);
        b.quadUV({-h.x + .04f, 1.52f, h.z * .42f}, {h.x - .04f, 1.52f, h.z * .42f}, {h.x - .04f, 1.70f, h.z * .46f}, {-h.x + .04f, 1.70f, h.z * .46f}, tArcadeB);
        b.st = S(0x101014, M_PLAIN, .3f);
        b.cyl({-.12f, .92f, h.z * .66f}, {-.12f, 1.0f, h.z * .68f}, .006f, .006f, 7);
        b.st = S(0xd8241c, M_PLAIN, .2f);
        b.ball({-.12f, 1.01f, h.z * .68f}, {.022f, .022f, .022f}, 10, 7);
        for (int i = 0; i < 3; i++) {
          b.st = S((const unsigned[]){0xffe04a, 0x4ac0ff, 0xd8241c}[i], M_GLOW, .3f, .3f);
          b.cyl({.02f + i * .06f, .915f, h.z * .68f}, {.02f + i * .06f, .938f, h.z * .69f}, .017f, .015f, 9);
        }
        b.st = steel();
        b.box({0, .42f, h.z * .55f + .022f}, {.08f, .10f, .004f});
      } break;
      case IT_JUKE: {  // a round-topped jukebox
        b.st = S(0x6a2a14, M_WOOD, .25f);
        b.box({0, .50f, 0}, {h.x, .50f, h.z});
        for (int i = 0; i < 12; i++) {
          const float a = PI * i / 12, e = PI * (i + 1) / 12;
          const vec3 A{cosf(a) * h.x, 1.0f + sinf(a) * h.x, 0}, B{cosf(e) * h.x, 1.0f + sinf(e) * h.x, 0}, o{0, 1.0f, 0}, z{0, 0, h.z};
          b.st = S(0x6a2a14, M_WOOD, .25f);
          b.quad(A + z, B + z, B - z, A - z);
          b.quad(o + z, A + z, B + z, o + z);
          b.st = S(i % 4 < 2 ? 0xff7a1c : 0xffd040, M_GLOW, .4f, .85f);
          b.cyl(A * 1.f + vec3{-cosf(a) * .05f, -sinf(a) * .05f, h.z + .01f}, B + vec3{-cosf(e) * .05f, -sinf(e) * .05f, h.z + .01f}, .026f, .026f, 8);
        }
        for (float s : {-1.f, 1.f}) {
          b.st = S(0xff5aa0, M_GLOW, .4f, .8f);
          b.cyl({s * (h.x - .05f), .12f, h.z + .01f}, {s * (h.x - .05f), 1.0f, h.z + .01f}, .026f, .026f, 8);
        }
        sign(b, {0, .98f, h.z + .012f}, h.x * 1.5f, h.x * .62f, tJuke, .5f);
        b.st = S(0x18181a, M_PLAIN, .2f);
        b.cyl({0, 1.25f, h.z + .004f}, {0, 1.25f, h.z + .010f}, h.x * .42f, h.x * .42f, 22);
        b.st = S(0xd8a030, M_PLAIN, .4f);
        b.cyl({0, 1.25f, h.z + .010f}, {0, 1.25f, h.z + .012f}, h.x * .15f, h.x * .15f, 14);
        b.st = S(0xc8a050, M_METAL, .3f, 0, .9f);
        for (int i = -4; i <= 4; i++) b.box({i * h.x * .15f, .40f, h.z + .012f}, {.010f, .27f, .010f});
        b.st = steel();
        for (int i = 0; i < 10; i++) b.box({-.18f + i * .04f, .74f, h.z + .02f}, {.014f, .010f, .010f});
      } break;
      case IT_HOOD:  // the steel hood over the oven
        b.st = steel();
        b.box({0, .16f, 0}, {h.x, .05f, h.z});
        b.quad({-h.x, .21f, h.z}, {h.x, .21f, h.z}, {h.x * .4f, .75f, h.z * .1f}, {-h.x * .4f, .75f, h.z * .1f});
        b.quad({-h.x, .21f, -h.z}, {-h.x, .21f, h.z}, {-h.x * .4f, .75f, h.z * .1f}, {-h.x * .4f, .75f, -h.z});
        b.quad({h.x, .21f, h.z}, {h.x, .21f, -h.z}, {h.x * .4f, .75f, -h.z}, {h.x * .4f, .75f, h.z * .1f});
        b.box({0, .75f + h.y * .5f, -h.z * .45f}, {h.x * .4f, h.y * .5f, h.z * .55f});
        b.st = S(0xffdca0, M_GLOW, .5f, .7f);
        b.box({0, .108f, 0}, {h.x * .6f, .004f, h.z * .3f});
        break;
      case IT_PREP: {  // the pizza maker's bench: flour, dough, tomatoes, a board
        b.st = S(0xc9a064, M_WOOD, .7f);
        b.box({0, .012f, .04f}, {.34f, .012f, .18f});
        b.st = S(0xf4e6c8, M_PLAIN, .8f);
        b.cyl({-.08f, .024f, .05f}, {-.08f, .036f, .05f}, .13f, .125f, 18);
        for (int i = 0; i < 4; i++) b.ball({.16f + (i % 2) * .09f, .05f, -.02f + (i / 2) * .10f}, {.042f, .034f, .042f}, 10, 6);
        b.st = S(0xb8844a, M_WOOD, .5f);
        b.cyl({-.30f, .05f, .16f}, {.08f, .05f, .20f}, .024f, .024f, 10);
        sign(b, {-.58f, .20f, .082f}, .24f, .36f, tFlour, .02f);
        b.st = S(0xf0e6cf, M_CLOTH, .9f);
        b.roundBox({-.58f, .20f, 0}, {.12f, .20f, .08f}, .03f);
        for (int i = 0; i < 6; i++) {
          b.st = S(0xc8281c, M_PLAIN, .2f);
          b.ball({.52f + (i % 3) * .075f, .06f + (i > 2 ? .055f : 0), -.02f + (i % 2) * .06f}, {.040f, .036f, .040f}, 9, 6);
          b.st = S(0x3a7a34, M_PLAIN, .6f);
          b.box({.52f + (i % 3) * .075f, .098f + (i > 2 ? .055f : 0), -.02f + (i % 2) * .06f}, {.012f, .004f, .012f});
        }
      } break;
      case IT_CANS: {  // a wall shelf of tins and jars
        for (int s = 0; s < 2; s++) {
          b.st = S(0x7a5230, M_WOOD, .5f);
          b.box({0, s * .42f, h.z}, {h.x, .014f, h.z});
          for (float x : {-h.x * .8f, h.x * .8f}) b.box({x, s * .42f - .06f, h.z * .5f}, {.012f, .05f, h.z * .5f});
          const int n = (int)(h.x * 2 / .15f);
          for (int i = 0; i < n; i++) {
            const float x = lerp(-h.x, h.x, (i + .5f) / n), y = s * .42f + .014f;
            if (s == 0) {
              b.st = S(0xc22a20, M_PLAIN, .35f);
              b.cyl({x, y, h.z}, {x, y + .19f, h.z}, .062f, .062f, 14);
              b.st = S(0xf4ecd0, M_PLAIN, .5f);
              b.cyl({x, y + .06f, h.z}, {x, y + .13f, h.z}, .0632f, .0632f, 14, false);
              b.st = steel();
              b.cyl({x, y + .188f, h.z}, {x, y + .196f, h.z}, .064f, .064f, 14);
            } else {
              b.st = S(i % 3 == 0 ? 0x5a7a2a : i % 3 == 1 ? 0xb8862a : 0x3a1c14, M_CARPAINT, .12f);
              b.cyl({x, y, h.z}, {x, y + .17f, h.z}, .045f, .045f, 12);
              b.st = gold();
              b.cyl({x, y + .17f, h.z}, {x, y + .195f, h.z}, .044f, .044f, 12);
            }
          }
        }
      } break;
      case IT_BUNTING: {  // little flags on a string from wall to wall. v: 0 green, white, red; 1 pinks
        static const unsigned c[2][3] = {{0x2f7a3c, 0xf4f0e2, 0xc22a20}, {0xf27aae, 0xfff4f8, 0x7a3a1c}};
        const int n = (int)(h.x * 2 / .26f);
        auto at = [&](float t) { return vec3{lerp(-h.x, h.x, t), -h.y * 4 * t * (1 - t), 0}; };
        for (int i = 0; i < n; i++) {
          const vec3 A = at((float)i / n), B = at((i + 1.f) / n), m = (A + B) * .5f - vec3{0, .19f, 0};
          b.st = S(c[v & 1][i % 3], M_CLOTH, .9f);
          b.quad(m, m, B - (B - A) * .06f, A + (B - A) * .06f);
          b.quad(A + (B - A) * .06f, B - (B - A) * .06f, m, m);
          b.st = S(0xe8e0d0, M_CLOTH, .9f);
          b.cyl(A, B, .004f, .004f, 4, false);
        }
      } break;
      case IT_BIN:
        b.st = S(v ? 0xf4d0e0 : 0x3a3a40, M_METAL, .5f, 0, .15f);
        b.box({0, .42f, 0}, {.22f, .42f, .20f});
        b.st = steel();
        b.box({0, .86f, 0}, {.225f, .025f, .205f});
        b.st = S(0x0c0c0e, M_PLAIN, .8f);
        b.box({0, .70f, .201f}, {.13f, .06f, .003f});
        b.st = S(0xb8322a, M_PLAIN, .5f);
        b.box({0, .92f, 0}, {.17f, .012f, .13f});
        break;
      case IT_SHAKERS:
        for (int i = 0; i < 3; i++) {
          b.st = S((const unsigned[]){0xf4ecc8, 0xb03a20, 0xd8241c}[i], M_CARPAINT, .15f);
          b.cyl({-.05f + i * .05f, 0, .015f * (i & 1)}, {-.05f + i * .05f, i == 2 ? .13f : .09f, .015f * (i & 1)}, .019f, i == 2 ? .014f : .019f, 9);
          b.st = steel();
          b.cyl({-.05f + i * .05f, i == 2 ? .13f : .09f, .015f * (i & 1)}, {-.05f + i * .05f, i == 2 ? .16f : .11f, .015f * (i & 1)}, .014f, i == 2 ? .004f : .014f, 9);
        }
        b.st = steel();
        b.box({.02f, .05f, -.08f}, {.055f, .05f, .035f});
        b.st = S(0xffffff, M_PLAIN, .9f);
        b.box({.02f, .055f, -.08f}, {.045f, .040f, .037f});
        break;
      case IT_GUMBALL: {
        b.st = S(0xd8241c, M_CARPAINT, .2f);
        b.cyl({0, 0, 0}, {0, .04f, 0}, .17f, .15f, 16);
        b.cyl({0, .04f, 0}, {0, .62f, 0}, .035f, .035f, 10);
        b.cyl({0, .62f, 0}, {0, .84f, 0}, .11f, .095f, 14);
        b.cyl({0, 1.18f, 0}, {0, 1.24f, 0}, .08f, .05f, 14);
        b.st = steel();
        b.box({0, .72f, .10f}, {.035f, .035f, .015f});
        Rng g(6);
        static const unsigned c[] = {0xff4a6a, 0x4ac0f0, 0xffd23a, 0x7ad05a, 0xf4f0e6, 0xff8a2a};
        for (int i = 0; i < 90; i++) {
          const float a = i * 2.39996f, y = 1 - 2 * (i + .5f) / 90, q = sqrtf(1 - y * y);
          if (y > .62f) continue;
          b.st = S(c[g.i(6)], M_CARPAINT, .15f);
          b.ball(vec3{0, 1.02f, 0} + vec3{cosf(a) * q, y, sinf(a) * q} * .155f, {.027f, .027f, .027f}, 7, 5);
        }
      } break;
      case IT_BAR: {  // a narrow shelf along the wall to eat at
        b.st = S(v ? 0xfff4f8 : 0x2a2018, v ? M_PLAIN : M_WOOD, .25f);
        b.roundBox({0, 1.04f, 0}, {h.x, .025f, h.z}, .012f);
        b.st = steel();
        for (float x : {-h.x * .8f, 0.f, h.x * .8f}) b.box({x, .94f, -h.z * .4f}, {.014f, .09f, h.z * .5f});
      } break;
      case IT_TALL:  // a tall stool
        b.st = steel();
        b.cyl({0, 0, 0}, {0, .72f, 0}, .022f, .022f, 8);
        b.cyl({0, 0, 0}, {0, .025f, 0}, .19f, .17f, 16);
        ring(b, {0, .26f, 0}, .15f, .010f);
        cushion(b, {0, .755f, 0}, {.17f, .040f, .17f}, v ? 0xe86aa0 : 0x26262a, M_PLAIN);
        break;
      case IT_BINREC: {  // a crate on legs with records in it
        b.st = S(0x3a2a1c, M_WOOD, .5f);
        for (float x : {-1.f, 1.f})
          for (float z : {-1.f, 1.f}) b.box({x * (h.x - .03f), .32f, z * (h.z - .03f)}, {.025f, .32f, .025f});
        b.box({0, .62f, 0}, {h.x, .015f, h.z});
        for (float z : {-1.f, 1.f}) b.box({0, .74f, z * h.z}, {h.x, .12f, .012f});
        for (float x : {-1.f, 1.f}) b.box({x * h.x, .74f, 0}, {.012f, .12f, h.z});
        const int n = std::max(1, (int)(h.x * 2 / .36f));
        Rng g(v + 3);
        for (int i = 0; i < n; i++) {
          const float x = lerp(-h.x, h.x, (i + .5f) / n);
          for (int k = 0; k < 9; k++) {
            const mat4 X = b.X;
            b.X = X * mTrans({x + g.r(-.01f, .01f), .635f, -h.z * .8f + k * h.z * .18f}) * mQuat(qaxis({1, 0, 0}, -.22f));
            b.st = S((const unsigned[]){0xf0ece2, 0xd8a030, 0x2a4a8a, 0x26262a, 0xb02a1c}[g.i(5)], M_PLAIN, .6f);
            b.box({0, .15f, 0}, {.150f, .15f, .003f});
            if (k == 8) sign(b, {0, .15f, .0045f}, .30f, .30f, tVinyl[(i + v) & 3], .02f);
            b.X = X;
          }
        }
      } break;
      case IT_GOLDREC:  // a gold record under glass
        framed(b, {0, 0, 0}, h.x * 2, h.y * 2, tVinyl[v & 3], 0x18181a, .03f);
        b.st = S(0x101014, M_CLOTH, .9f);
        b.box({0, 0, .008f}, {h.x, h.y, .002f});
        b.st = S(0xe8b040, M_METAL, .16f, 0, 1);
        b.cyl({0, h.y * .18f, .010f}, {0, h.y * .18f, .014f}, h.x * .72f, h.x * .72f, 30);
        b.st = S(0xb02a1c, M_PLAIN, .4f);
        b.cyl({0, h.y * .18f, .014f}, {0, h.y * .18f, .016f}, h.x * .22f, h.x * .22f, 18);
        b.st = gold();
        b.box({0, -h.y * .78f, .011f}, {h.x * .42f, h.y * .10f, .002f});
        break;
      case IT_SPOTS: {  // stage lamps on a bar under the ceiling
        b.st = dark();
        b.cyl({-h.x, -.16f, 0}, {h.x, -.16f, 0}, .018f, .018f, 8);
        for (float s : {-.8f, .8f}) b.cyl({s * h.x, -.16f, 0}, {s * h.x, 0, 0}, .010f, .010f, 6);
        const int n = std::max(2, (int)(h.x * 2 / .8f));
        for (int i = 0; i < n; i++) {
          const float x = lerp(-h.x, h.x, (i + .5f) / n), sx = (i % 2 ? .10f : -.10f);
          const vec3 A{x, -.24f, 0}, B{x + sx, -.42f, (v ? -.12f : .12f)};
          b.st = dark();
          b.cyl(A, B, .055f, .075f, 12);
          b.cyl({x, -.16f, 0}, A, .008f, .008f, 5);
          b.st = S(v == 2 ? (i % 3 == 0 ? 0xff5a6a : i % 3 == 1 ? 0x6ac0ff : 0xffd070) : 0xffe2b0, M_GLOW, .5f, 1);
          b.cyl(B, B + norm(B - A) * .004f, .062f, .062f, 12);
        }
      } break;
      case IT_COLUMN: {
        b.st = S(0xe6dfce, M_STONE, .25f, 0, .3f);
        b.cyl({0, .26f, 0}, {0, h.y * 2 - .30f, 0}, h.x * .74f, h.x * .66f, 26, false);
        b.st = S(0xb8ae9a, M_STONE, .4f);
        b.box({0, .10f, 0}, {h.x, .10f, h.x});
        b.cyl({0, .20f, 0}, {0, .27f, 0}, h.x * .92f, h.x * .78f, 26, false);
        b.st = gold();
        b.cyl({0, h.y * 2 - .34f, 0}, {0, h.y * 2 - .28f, 0}, h.x * .72f, h.x * .72f, 26, false);
        b.st = S(0xe6dfce, M_STONE, .4f);
        b.cyl({0, h.y * 2 - .28f, 0}, {0, h.y * 2 - .10f, 0}, h.x * .68f, h.x * .98f, 26, false);
        b.box({0, h.y * 2 - .05f, 0}, {h.x, .05f, h.x});
      } break;
      case IT_CHANDELIER: {
        b.st = gold();
        b.cyl({0, 0, 0}, {0, -.55f, 0}, .012f, .012f, 8);
        b.cyl({0, 0, 0}, {0, -.05f, 0}, .10f, .07f, 14);
        b.ball({0, -.62f, 0}, {.075f, .10f, .075f}, 12, 8);
        for (int k = 0; k < 2; k++) {
          const int n = k ? 5 : 10;
          const float R = k ? .32f : .62f, y = k ? -.44f : -.66f;
          b.st = gold();
          for (int i = 0; i < 24; i++) b.cyl({cosf(TAU * i / 24) * R, y, sinf(TAU * i / 24) * R}, {cosf(TAU * (i + 1) / 24) * R, y, sinf(TAU * (i + 1) / 24) * R}, .010f, .010f, 6, false);
          for (int i = 0; i < n; i++) {
            const float a = TAU * i / n;
            const vec3 e{cosf(a) * R, y, sinf(a) * R};
            b.st = gold();
            b.cyl({0, -.60f, 0}, e, .007f, .007f, 6, false);
            b.cyl(e, e + vec3{0, .05f, 0}, .028f, .020f, 9);
            b.st = S(0xf4efe0, M_PLAIN, .5f);
            b.cyl(e + vec3{0, .05f, 0}, e + vec3{0, .13f, 0}, .011f, .011f, 7);
            b.st = S(0xffe0a8, M_GLOW, .5f, 1);
            b.ball(e + vec3{0, .165f, 0}, {.020f, .036f, .020f}, 8, 7);
            b.st = S(0xe8f0f4, M_METAL, .08f, 0, .4f);
            b.ball(e - vec3{0, .05f, 0}, {.013f, .026f, .013f}, 7, 6);
          }
        }
      } break;
      case IT_SOFA: {
        static const unsigned c[] = {0x5a2a20, 0x1c4a40};
        b.st = walnut();
        for (float x : {-1.f, 1.f})
          for (float z : {-1.f, 1.f}) b.box({x * (h.x - .06f), .05f, z * (h.z - .06f)}, {.03f, .05f, .03f});
        cushion(b, {0, .22f, 0}, {h.x, .12f, h.z}, c[v & 1], M_PLAIN);
        const int n = std::max(1, (int)(h.x * 2 / .65f));
        for (int i = 0; i < n; i++) {
          const float x = lerp(-h.x + .10f, h.x - .10f, (i + .5f) / n), w = (h.x - .10f) / n * .98f;
          cushion(b, {x, .40f, .06f}, {w, .085f, h.z * .82f}, c[v & 1], M_PLAIN);
          cushion(b, {x, .66f, -h.z * .62f}, {w, .24f, .10f}, c[v & 1], M_PLAIN);
          b.st = gold();
          for (int k = 0; k < 3; k++) b.ball({x + (k - 1) * w * .5f, .70f, -h.z * .62f + .10f}, {.010f, .010f, .006f}, 6, 5);
        }
        for (float s : {-1.f, 1.f}) cushion(b, {s * (h.x - .06f), .42f, 0}, {.085f, .20f, h.z}, c[v & 1], M_PLAIN);
      } break;
      case IT_LOW: {  // a low table with magazines
        b.st = walnut();
        b.roundBox({0, .38f, 0}, {h.x, .025f, h.z}, .012f);
        for (float x : {-1.f, 1.f})
          for (float z : {-1.f, 1.f}) b.box({x * (h.x - .06f), .18f, z * (h.z - .06f)}, {.022f, .18f, .022f});
        for (int i = 0; i < 4; i++) box(b, {-.14f + i * .10f, .405f + i * .006f, .02f * (i & 1)}, {.09f, .003f, .12f}, (const unsigned[]){0xd8a030, 0x2a4a8a, 0xb02a1c, 0xe8e4d8}[i], 0xffffff, i * .4f);
      } break;
      case IT_CLOCKS:  // the time here and far away. The hands are drawn by Shops::draw()
        for (int i = 0; i < 3; i++) {
          const float x = (i - 1) * .62f;
          b.st = gold();
          b.cyl({x, 0, 0}, {x, 0, .05f}, .215f, .20f, 28);
          b.st = S(0xf6f2e6, M_PLAIN, .4f, .10f);
          b.cyl({x, 0, .05f}, {x, 0, .052f}, .18f, .18f, 28);
          b.st = dark();
          for (int k = 0; k < 12; k++) {
            const float a = TAU * k / 12;
            b.box({x + cosf(a) * .155f, sinf(a) * .155f, .053f}, {k % 3 ? .005f : .010f, k % 3 ? .005f : .010f, .001f});
          }
          sign(b, {x, -.30f, .012f}, .42f, .084f, tClockName[i], .05f);
        }
        break;
      case IT_ATM:
        b.st = S(0x1c3a34, M_METAL, .4f, 0, .2f);
        b.roundBox({0, h.y, 0}, h, .025f);
        b.st = S(0xc8ccce, M_METAL, .35f, 0, .5f);
        b.box({0, 1.12f, h.z + .004f}, {h.x * .84f, .34f, .006f});
        sign(b, {-.04f, 1.24f, h.z + .012f}, .36f, .26f, tAtm, .8f);
        b.st = dark();
        b.box({0, .93f, h.z + .06f}, {h.x * .8f, .012f, .06f});
        for (int i = 0; i < 12; i++) {
          b.st = S(i == 11 ? 0x3ac05a : i == 9 ? 0xd8241c : 0xf0f0ee, M_PLAIN, .4f);
          b.box({-.06f + (i % 4) * .04f, .948f, h.z + .03f + (i / 4) * .03f}, {.014f, .005f, .010f});
        }
        b.box({.20f, 1.25f, h.z + .012f}, {.05f, .007f, .004f});
        b.box({0, .78f, h.z + .008f}, {.14f, .016f, .006f});
        sign(b, {0, h.y * 2 - .16f, h.z + .008f}, h.x * 1.6f, .15f, tTellerSign, .5f);
        break;
      case IT_BOXES: {  // the wall of deposit boxes
        const int nx = (int)(h.x * 2 / .24f), ny = (int)(h.y * 2 / .16f);
        b.st = S(0x5a5e60, M_METAL, .5f, 0, .5f);
        b.box({0, 0, 0}, {h.x, h.y, .015f});
        for (int i = 0; i < nx; i++)
          for (int k = 0; k < ny; k++) {
            const float x = lerp(-h.x, h.x, (i + .5f) / nx), y = lerp(-h.y, h.y, (k + .5f) / ny);
            b.st = S((i * 5 + k * 3) % 7 ? 0xb8a468 : 0xa8945a, M_METAL, .3f, 0, .85f);
            b.box({x, y, .02f}, {h.x / nx * .92f, h.y / ny * .90f, .010f});
            b.st = dark();
            b.cyl({x + h.x / nx * .55f, y, .03f}, {x + h.x / nx * .55f, y, .034f}, .012f, .012f, 7);
          }
      } break;
      case IT_CASH: {  // a trolley with the takings
        b.st = steel();
        for (float y : {.16f, .62f}) b.box({0, y, 0}, {h.x, .012f, h.z});
        for (float x : {-1.f, 1.f})
          for (float z : {-1.f, 1.f}) b.box({x * h.x, .46f, z * h.z}, {.012f, .40f, .012f});
        Rng g(3);
        for (int i = 0; i < 26; i++) {
          const float x = -h.x + .10f + (i % 5) * h.x * .40f, z = (i / 5 % 2 ? .09f : -.09f), y = .635f + (i / 10) * .035f;
          b.st = S(rgb(0x7a9a6a) * g.r(.85f, 1.15f), M_PLAIN, .8f);
          b.box({x + g.r(-.008f, .008f), y + .016f, z}, {.070f, .016f, .034f});
          b.st = S(0xf0ead6, M_PLAIN, .7f);
          b.box({x, y + .016f, z}, {.014f, .0165f, .0345f});
        }
        for (int i = 0; i < 12; i++) {
          b.st = S(0xe8b040, M_METAL, .2f, 0, 1);
          b.box({-h.x + .13f + (i % 4) * .15f, .20f + (i / 8) * .055f, (i / 4 % 2) * .13f - .06f}, {.062f, .025f, .034f});
        }
      } break;
      case IT_PODIUM:  // forms and a pen on a chain
        b.st = walnut();
        b.box({0, .50f, 0}, {.05f, .50f, .05f});
        b.cyl({0, 0, 0}, {0, .04f, 0}, .22f, .20f, 18);
        b.st = S(0xd9d2c0, M_STONE, .2f, 0, .3f);
        b.cyl({0, 1.0f, 0}, {0, 1.03f, 0}, .34f, .34f, 26);
        for (int i = 0; i < 3; i++) {
          const float a = i * TAU / 3;
          box(b, {cosf(a) * .19f, 1.03f, sinf(a) * .19f}, {.06f, .008f, .08f}, 0xf6f2e6, 0x9ab8d0, a);
        }
        b.st = gold();
        b.cyl({0, 1.03f, 0}, {.03f, 1.16f, .01f}, .006f, .004f, 7);
        b.cyl({0, 1.03f, 0}, {0, 1.05f, 0}, .04f, .035f, 12);
        break;
      case IT_CHAIR:
        b.st = walnut();
        for (float x : {-1.f, 1.f})
          for (float z : {-1.f, 1.f}) b.box({x * .19f, z < 0 ? .46f : .21f, z * .18f}, {.018f, z < 0 ? .46f : .21f, .018f});
        cushion(b, {0, .45f, 0}, {.21f, .035f, .20f}, v ? 0x1c4a40 : 0x5a2a20, M_PLAIN);
        cushion(b, {0, .78f, -.18f}, {.19f, .13f, .025f}, v ? 0x1c4a40 : 0x5a2a20, M_PLAIN);
        break;
      case IT_PALM: {  // a big plant. v: seed
        b.st = v & 1 ? S(0xe6dfce, M_STONE, .4f) : S(0x26262a, M_PLAIN, .3f);
        b.cyl({0, 0, 0}, {0, .44f, 0}, .19f, .25f, 20);
        b.st = S(0x2a1c12, M_PLAIN, .95f);
        b.cyl({0, .42f, 0}, {0, .425f, 0}, .23f, .23f, 20);
        leafy(b, {0, .42f, 0}, .62f, 1.35f, 26, v + 11);
      } break;
      case IT_MANNEQUIN: {  // v: 0 a hunting vest and cap, 1 body armour, 2 a tour shirt
        b.st = steel();
        b.cyl({0, 0, 0}, {0, .03f, 0}, .20f, .18f, 18);
        b.cyl({0, .03f, 0}, {0, .86f, 0}, .018f, .018f, 8);
        const unsigned c = v == 0 ? 0xe86a1c : v == 1 ? 0x2a2e2a : 0x18181c;
        b.st = S(c, M_CLOTH, .9f);
        static const float t[6][3] = {{.84f, .15f, .10f}, {.98f, .145f, .10f}, {1.18f, .175f, .12f}, {1.34f, .19f, .115f}, {1.42f, .12f, .08f}, {1.46f, .06f, .055f}};
        for (int i = 0; i < 5; i++)
          for (int k = 0; k < 18; k++) {
            auto p = [&](int r_, int q) { return vec3{cosf(TAU * q / 18) * t[r_][1], t[r_][0], -sinf(TAU * q / 18) * t[r_][2]}; };
            b.quad(p(i, k), p(i, k + 1), p(i + 1, k + 1), p(i + 1, k));
          }
        b.st = S(0xe8dccb, M_PLAIN, .45f);
        b.cyl({0, 1.45f, 0}, {0, 1.54f, 0}, .05f, .05f, 12);
        b.ball({0, 1.65f, .01f}, {.085f, .115f, .10f}, 16, 11);
        if (v < 2) {
          b.st = S(v ? 0x1c1e1c : 0x4a5a34, M_CLOTH, .9f);
          b.ball({0, 1.71f, 0}, {.096f, .075f, .112f}, 16, 8);
          if (!v) b.box({0, 1.69f, .13f}, {.07f, .006f, .06f});
          for (int i = 0; i < 4; i++) {
            b.st = S(v ? 0x3a4038 : 0xc8541a, M_CLOTH, .9f);
            b.roundBox({(i % 2 ? .075f : -.075f), i < 2 ? .98f : 1.18f, .115f}, {.055f, .055f, .02f}, .01f);
          }
          b.st = S(v ? 0xf0ece0 : 0xf4e04a, M_PLAIN, .5f);
          b.box({0, 1.30f, .112f}, {.10f, .018f, .003f});
        } else
          sign(b, {0, 1.16f, .124f}, .26f, .13f, tBijanTee, .02f);
      } break;
      case IT_EXIT:
        b.st = dark();
        b.box({0, 0, .02f}, {.21f, .09f, .02f});
        sign(b, {0, 0, .042f}, .38f, .15f, tExitSign, .12f);
        break;
      case IT_CAMERA:  // the eye in the corner
        b.st = S(0xd8d8d4, M_PLAIN, .4f);
        b.cyl({0, 0, 0}, {0, -.04f, 0}, .09f, .09f, 16);
        b.st = S(0x101014, M_PLAIN, .06f);
        b.ball({0, -.04f, 0}, {.075f, .07f, .075f}, 14, 9);
        b.st = S(0xff2a1c, M_GLOW, .5f, 1);
        b.ball({.03f, -.07f, .055f}, {.006f, .006f, .006f}, 6, 5);
        break;
      case IT_VENT:
        b.st = S(0xd8d4c8, M_METAL, .5f, 0, .1f);
        b.box({0, -.012f, 0}, {h.x, .012f, h.z});
        b.st = S(0x2a2a2c, M_PLAIN, .9f);
        for (int i = 0; i < 7; i++) b.box({0, -.0255f, lerp(-h.z, h.z, (i + 1) / 8.f)}, {h.x * .88f, .0015f, h.z * .055f});
        break;
      case IT_DUCT:  // a round air duct along the ceiling
        b.st = S(0xa8acae, M_METAL, .4f, 0, .6f);
        b.cyl({-h.x, 0, 0}, {h.x, 0, 0}, h.y, h.y, 20);
        for (int i = 0; i <= (int)(h.x * 2 / 1.1f); i++) b.cyl({-h.x + i * 1.1f, 0, 0}, {-h.x + i * 1.1f + .05f, 0, 0}, h.y * 1.05f, h.y * 1.05f, 20);
        for (int i = 0; i < 3; i++) {
          b.st = S(0x7a7e80, M_METAL, .5f, 0, .5f);
          b.box({lerp(-h.x, h.x, (i + .5f) / 3), -h.y * .98f, 0}, {.22f, .03f, .09f});
        }
        break;
      case IT_PENDANT: {  // hangs from the ceiling, h.y long. v: 0 green enamel, 1 pink globe, 2 bare bulb, 3 black dome
        b.st = dark();
        b.box({0, -h.y * .5f, 0}, {.005f, h.y * .5f, .005f});
        b.cyl({0, 0, 0}, {0, -.03f, 0}, .05f, .04f, 10);
        const vec3 o{0, -h.y, 0};
        if (v == 1) {
          b.st = S(0xffc0d8, M_GLOW, .4f, .75f);
          b.ball(o, {.13f, .13f, .13f}, 16, 11);
        } else {
          if (v != 2) {
            b.st = S(v ? 0x18181c : 0x1c5a34, M_CARPAINT, .25f);
            b.cyl(o + vec3{0, -.05f, 0}, o + vec3{0, .10f, 0}, .20f, .045f, 20, false);
            b.st = S(0xf6f0e0, M_PLAIN, .5f, .35f);
            b.cyl(o + vec3{0, .095f, 0}, o + vec3{0, -.049f, 0}, .043f, .196f, 20, false);
          }
          b.st = S(0xffe2b0, M_GLOW, .5f, 1);
          b.ball(o + vec3{0, -.02f, 0}, {.05f, .06f, .05f}, 12, 8);
        }
      } break;
      default: return false;
    }
    return true;
  }
  static void ring(MB &b, vec3 c, float R, float r) {
    for (int i = 0; i < 16; i++) b.cyl(c + vec3{cosf(TAU * i / 16) * R, 0, sinf(TAU * i / 16) * R}, c + vec3{cosf(TAU * (i + 1) / 16) * R, 0, sinf(TAU * (i + 1) / 16) * R}, r, r, 6, false);
  }
  static vec3 dust(int kind) {
    switch (kind) {
      case IT_FRIDGE: case IT_SODA: case IT_JUKE: return {.6f, .10f, .10f};
      case IT_ARCADE: return {.18f, .08f, .40f};
      case IT_PALM: return {.18f, .40f, .16f};
      case IT_CASH: return {.42f, .55f, .36f};
      case IT_BOOTH: case IT_SOFA: case IT_CHAIR: case IT_TALL: return {.45f, .12f, .10f};
      case IT_GUNRACK: case IT_BACKBAR: case IT_LOW: case IT_PODIUM: case IT_BINREC: case IT_CANS: case IT_FRAME: return {.42f, .24f, .12f};
      case IT_GUMBALL: return {.85f, .5f, .3f};
    }
    return {.6f, .58f, .52f};
  }
  static bool hangs(int k) {
    return k == IT_TROPHY || k == IT_NEON || k == IT_FRAME || k == IT_WARN || k == IT_GOLDREC || k == IT_CLOCKS || k == IT_BOXES || k == IT_EXIT;
  }
  static bool rings(int k) {  // breaks like glass
    return k == IT_FRIDGE || k == IT_NEON || k == IT_FRAME || k == IT_GOLDREC || k == IT_CLOCKS || k == IT_JUKE || k == IT_ARCADE || k == IT_GUMBALL || k == IT_CANS || k == IT_ATM || k == IT_PENDANT ||
           k == IT_CHANDELIER || k == IT_SODA || k == IT_COFFEE;
  }
};
