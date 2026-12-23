// What stands in the shops that are open: the furniture and the goods, drawn in the room's own frame (x along the front, y up, z out into the street).
#pragma once

enum ShopThing {
  IT_COUNTER, IT_CASE, IT_TABLE, IT_STOOL, IT_OVEN, IT_MENU, IT_PIES, IT_RACK, IT_GIANT, IT_PEGS, IT_GUN, IT_AMMO, IT_TARGET, IT_GUITAR, IT_AMP, IT_DRUMS,
  IT_KEYS, IT_SHIRT, IT_SHELF, IT_POSTER, IT_TELLER, IT_VAULT, IT_PLANT, IT_ROPE, IT_TILL, IT_DESK, IT_BANNER, IT_STAND, IT_LAMP,
  // what makes them look lived in, see gridlock_decor.hpp
  IT_RUG, IT_FRIDGE, IT_GONDOLA, IT_BACKBAR, IT_GUNRACK, IT_TROPHY, IT_SAFE, IT_NEON, IT_BOOTH, IT_FRAME, IT_WARN, IT_COFFEE, IT_SODA, IT_ARCADE, IT_JUKE, IT_HOOD,
  IT_PREP, IT_CANS, IT_BUNTING, IT_BIN, IT_SHAKERS, IT_GUMBALL, IT_BAR, IT_TALL, IT_BINREC, IT_GOLDREC, IT_SPOTS, IT_COLUMN, IT_CHANDELIER, IT_SOFA, IT_LOW,
  IT_CLOCKS, IT_ATM, IT_BOXES, IT_CASH, IT_PODIUM, IT_CHAIR, IT_PALM, IT_MANNEQUIN, IT_EXIT, IT_CAMERA, IT_VENT, IT_DUCT, IT_PENDANT, IT_FAN, IT_N
};
#include "gridlock_decor.hpp"
struct ShopArt {
  // A guitar standing upright on y = 0 with its face to +z. v: 0 electric, 1 acoustic, 2 bass, 3 the signature model, 4 a black one, 5 a blue one
  static void guitar(MB &b, int v) {
    static const unsigned body[] = {0xc21f26, 0xc98a44, 0x24508a, 0xe0a92c, 0x17171b, 0x2f8fa8};
    const bool ac = v == 1, bass = v == 2, sig = v == 3;
    const float t = ac ? .048f : .021f, L = bass ? 1.12f : 1;
    b.st = S(body[v], M_CARPAINT, .16f);
    b.cyl({0, .165f, -t}, {0, .165f, t}, .165f, .165f, 24);
    b.cyl({0, .385f, -t}, {0, .385f, t}, .122f, .122f, 20);
    b.box({0, .28f, 0}, {.104f, .10f, t});
    if (!ac)
      for (float s : {-1.f, 1.f}) b.cyl({s * .092f, .470f, -t}, {s * .092f, .470f, t}, .040f, .040f, 12);
    b.st = S(ac ? 0x3a2412 : 0x5a3a20, M_WOOD, .4f);
    b.box({0, .66f * L, .012f}, {.022f, .235f * L, .011f});
    b.box({0, .945f * L, .006f}, {.034f, .058f, .009f});
    b.st = S(0x24160c, M_WOOD, .4f);
    b.box({0, .60f * L, t + .004f}, {.021f, .295f * L, .004f});
    b.st = S(0xd8d8d8, M_METAL, .3f, 0, .8f);
    for (int i = 0; i < 9; i++) b.box({0, (.36f + .55f * (1 - powf(.86f, i + 1.f))) * L + .10f, t + .0085f}, {.021f, .0012f, .0008f});
    for (int i = 0; i < 6; i++) b.box({(i & 1 ? .043f : -.043f), (.910f + .030f * (i / 2)) * L, .006f}, {.010f, .006f, .006f});
    b.st = S(0xeeeeee, M_METAL, .25f, 0, .7f);
    for (int i = 0; i < (bass ? 4 : 6); i++) b.box({-.014f + i * (bass ? .0093f : .0056f), .535f * L, t + .010f}, {.0006f, .425f * L, .0006f});
    if (ac) {
      b.st = S(0x120c08, M_PLAIN, .9f);
      b.cyl({0, .345f, t}, {0, .345f, t + .001f}, .047f, .047f, 18);
      b.st = S(0x24160c, M_WOOD, .5f);
      b.box({0, .150f, t + .006f}, {.060f, .010f, .006f});
    } else {
      b.st = S(sig ? 0x17171b : v == 4 ? 0xb02a1c : 0xf2efe6, M_PLAIN, .3f);
      b.box({.040f, .265f, t + .0012f}, {.062f, .115f, .0012f});
      b.st = S(sig ? 0xf2efe6 : 0x18181a, M_PLAIN, .4f);
      for (float y : {.205f, .275f, .345f}) b.box({0, y, t + .005f}, {.034f, .009f, .004f});
      b.st = S(0xd0d0d0, M_METAL, .3f, 0, .8f);
      b.box({0, .135f, t + .006f}, {.040f, .012f, .006f});
      for (int i = 0; i < 3; i++) b.cyl({.095f + i * .018f, .165f - i * .035f, t}, {.095f + i * .018f, .165f - i * .035f, t + .012f}, .010f, .010f, 8);
    }
    b.st = S(0xffffff, M_SIGN, .4f, .02f, 0);
    if (sig) b.quadUV({-.135f, .045f, t + .003f}, {.09f, .045f, t + .003f}, {.09f, .115f, t + .003f}, {-.135f, .115f, t + .003f}, tBijanSmall);
    b.quadUV({-.031f, .925f * L, .0165f}, {.031f, .925f * L, .0165f}, {.031f, .945f * L, .0165f}, {-.031f, .945f * L, .0165f}, tBijanSmall);
  }
  static void donut(MB &b, vec3 c, float R, float r, unsigned glaze, bool upright = false) {
    const int A = R > .3f ? 44 : 9, B_ = R > .3f ? 16 : 5;
    for (int half = 0; half < 2; half++) {
      b.st = S(half ? 0xd9a05a : glaze, M_PLAIN, half ? .8f : .25f);
      for (int i = 0; i < A; i++)
        for (int k = 0; k < B_; k++) {
          if (R > .3f) b.st = S(half && (k < 2 || k > B_ - 3) ? 0xd9a05a : glaze, M_PLAIN, half && (k < 2 || k > B_ - 3) ? .8f : .16f);  // the big one is dipped on both sides
          auto at = [&](int i_, int k_) {
            float a = TAU * i_ / A, q = PI * k_ / B_ + half * PI, x = (R + r * cosf(q)) * cosf(a), z = (R + r * cosf(q)) * sinf(a), y = r * sinf(q);
            return upright ? c + vec3{x, z, y} : c + vec3{x, y, -z};
          };
          b.quad(at(i, k), at(i + 1, k), at(i + 1, k + 1), at(i, k + 1));
        }
    }
    if (R > .3f) {
      Rng g(4);
      static const unsigned c4[] = {0xffffff, 0x4ac0f0, 0xffd23a, 0x7ad05a};
      for (int i = 0; i < 46; i++) {
        float a = g.r(0, TAU), q = g.r(.5f, 2.6f), x = (R + r * cosf(q)) * cosf(a), z = (R + r * cosf(q)) * sinf(a), y = r * sinf(q);
        b.st = S(c4[i & 3], M_PLAIN, .4f);
        vec3 p = c + vec3{x, z, y * (i % 2 ? 1.01f : -1.01f)};
        b.box(p, {i & 1 ? .035f : .010f, i & 1 ? .010f : .035f, .010f});
      }
    }
  }
  static void pizza(MB &b, vec3 c, float r, int v) {
    b.st = S(0xb0b4b6, M_METAL, .3f, 0, .7f);
    b.cyl(c, c + vec3{0, .008f, 0}, r * 1.1f, r * 1.1f, 20);
    b.st = S(0xc98a44, M_PLAIN, .8f);
    b.cyl(c + vec3{0, .008f, 0}, c + vec3{0, .032f, 0}, r, r * .97f, 20);
    b.st = S(0xf0c04a, M_PLAIN, .45f);
    b.cyl(c + vec3{0, .032f, 0}, c + vec3{0, .035f, 0}, r * .88f, r * .88f, 20);
    Rng g(v + 3);
    for (int i = 0; i < 9; i++) {
      float a = i * 2.4f, q = r * .78f * sqrtf((i + .5f) / 9);
      b.st = S(v % 3 == 1 ? 0x3f7a34 : 0xb02a1c, M_PLAIN, .5f);
      vec3 p = c + vec3{cosf(a) * q, .035f, sinf(a) * q};
      b.cyl(p, p + vec3{0, .004f, 0}, r * .13f, r * .13f, 9);
    }
  }
  static void sign(MB &b, vec3 c, float w, float h, vec4 uv, float em = .05f) {
    b.st = S(0xffffff, M_SIGN, .5f, em, 1);
    b.quadUV(c + vec3{-w * .5f, -h * .5f, 0}, c + vec3{w * .5f, -h * .5f, 0}, c + vec3{w * .5f, h * .5f, 0}, c + vec3{-w * .5f, h * .5f, 0}, uv);
  }
  static void shirt(MB &b, int v) {  // a tee on a hanger, its front to +z
    static const unsigned c[] = {0x18181c, 0xf0ece2, 0xb02a1c, 0x2a4a8a};
    b.st = S(c[v & 3], M_CLOTH, .9f);
    b.box({0, -.32f, 0}, {.21f, .30f, .035f});
    for (float s : {-1.f, 1.f}) b.box({s * .27f, -.15f, 0}, {.075f, .11f, .030f});
    b.st = S(0xb0b4b6, M_METAL, .3f, 0, .8f);
    b.box({0, .03f, 0}, {.004f, .05f, .004f});
    sign(b, {0, -.26f, .037f}, .34f, .17f, v == 1 ? tBijanTeeW : tBijanTee, .02f);
  }
  static void draw(MB &b, int kind, int v, vec3 h) {
    const Finish steel = S(0xb4b8ba, M_METAL, .3f, 0, .8f), dark = S(0x222226, M_PLAIN, .5f), wood = S(0x7a5230, M_WOOD, .5f);
    switch (kind) {
      case IT_COUNTER: {
        static const unsigned c[] = {0x4a4a3a, 0xb8322a, 0xf08ab8, 0x2a2226, 0x5a3a20};
        b.st = S(c[v % 5], v == 4 || v == 0 ? M_WOOD : M_PLAIN, .4f);
        b.box({0, h.y - .03f, 0}, {h.x, h.y - .03f, h.z - .04f}, 4);
        b.st = v == 1 || v == 2 ? S(0xf0ece2, M_PLAIN, .2f) : S(0x2a2018, M_WOOD, .3f);
        b.box({0, h.y * 2 - .03f, 0}, {h.x + .04f, .03f, h.z + .02f});
        b.st = steel;
        b.box({0, .07f, h.z - .02f}, {h.x, .05f, .01f});
      } break;
      case IT_CASE: {  // a glass counter with goods in it. v: 0 pistols and rounds, 1 pies, 2 donuts, 3 strings and pedals
        b.st = v == 2 ? S(0xf08ab8, M_PLAIN, .4f) : v == 1 ? S(0xb8322a, M_PLAIN, .4f) : S(0x3a2c20, M_WOOD, .4f);
        b.box({0, .22f, 0}, {h.x, .22f, h.z}, 4);
        b.st = steel;
        for (float x : {-h.x, h.x})
          for (float z : {-h.z, h.z}) b.box({x * .985f, h.y + .22f, z * .96f}, {.012f, h.y - .22f, .012f});
        b.box({0, h.y * 2, 0}, {h.x, .012f, h.z});
        b.st = S(0xf6f0e0, M_PLAIN, .4f, .10f);
        b.box({0, .45f, 0}, {h.x * .97f, .012f, h.z * .94f});
        b.box({0, .76f, 0}, {h.x * .97f, .008f, h.z * .8f});
        Rng g(v * 9 + (int)(h.x * 10));
        const int n = (int)(h.x * 2 / (v == 1 ? .46f : v == 2 ? .17f : .26f));
        for (int s = 0; s < 2; s++)
          for (int i = 0; i < n; i++) {
            float x = lerp(-h.x + .14f, h.x - .14f, n > 1 ? (float)i / (n - 1) : .5f), y = s ? .77f : .465f;
            if (v == 1) pizza(b, {x, y, .02f}, .19f, i + s);
            else if (v == 2)
              for (float z : {-.10f, .09f}) donut(b, {x, y + .03f, z}, .052f, .030f, (const unsigned[]){0xf27aae, 0x5a3018, 0xfff4e0, 0xf5b81c}[g.i(4)]);
            else if (v == 0) {
              b.st = S(g.chance(.5f) ? 0xb08a3a : 0x3a4a2a, M_PLAIN, .5f);
              b.box({x, y + .035f, .05f}, {.055f, .035f, .04f});
              b.st = S(0x26262a, M_METAL, .4f, 0, .5f);
              b.box({x, y + .02f, -.10f}, {.09f, .012f, .015f});
              b.box({x - .06f, y + .015f, -.07f}, {.016f, .010f, .040f});
            } else {
              b.st = S((const unsigned[]){0xd8301f, 0x2f8fa8, 0xf5b81c, 0x3a9a4a}[g.i(4)], M_CARPAINT, .3f);
              b.box({x, y + .025f, 0}, {.045f, .025f, .065f});
              b.st = steel;
              b.cyl({x, y + .05f, .03f}, {x, y + .065f, .03f}, .012f, .012f, 8);
            }
          }
      } break;
      case IT_TABLE:
        b.st = S(0x6a6e70, M_METAL, .4f, 0, .7f);
        b.cyl({0, 0, 0}, {0, .72f, 0}, .035f, .035f, 10);
        b.cyl({0, 0, 0}, {0, .03f, 0}, .24f, .22f, 14);
        b.st = S(v ? 0xf6c6da : 0xf2ead8, M_PLAIN, .4f);
        b.cyl({0, .72f, 0}, {0, .755f, 0}, .40f, .40f, 22);
        if (!v) {
          b.st = S(0xc22a20, M_CLOTH, .8f);
          for (int i = -2; i <= 2; i++)
            for (int k = -2; k <= 2; k++)
              if ((i + k) & 1) b.box({i * .125f, .757f, k * .125f}, {.0625f, .001f, .0625f});
          pizza(b, {.05f, .76f, .02f}, .17f, v + 1);
          const mat4 X = b.X;
          b.X = X * mTrans({-.22f, .757f, -.16f});
          Decor::draw(b, IT_SHAKERS, 0, h);
          b.X = X;
        } else {
          b.st = S(0xf4f0e6, M_PLAIN, .3f);
          b.cyl({.12f, .755f, .1f}, {.12f, .86f, .1f}, .034f, .042f, 10);
          donut(b, {-.08f, .785f, 0}, .055f, .032f, 0xf27aae);
        }
        break;
      case IT_STOOL:
        b.st = steel;
        b.cyl({0, 0, 0}, {0, .46f, 0}, .02f, .02f, 8);
        b.cyl({0, 0, 0}, {0, .02f, 0}, .17f, .16f, 12);
        b.st = S(v ? 0xe86aa0 : 0xa8261c, M_PLAIN, .35f);
        b.cyl({0, .45f, 0}, {0, .52f, 0}, .17f, .165f, 14);
        break;
      case IT_OVEN:
        b.st = steel;
        b.box({0, h.y, 0}, h, 4 | 16);
        for (int i = 0; i < 2; i++) {
          b.st = dark;
          b.box({0, .62f + i * .52f, h.z + .005f}, {h.x * .86f, .16f, .01f});
          b.st = S(0xff8a30, M_GLOW, .5f, .7f);
          b.box({0, .60f + i * .52f, h.z + .012f}, {h.x * .74f, .075f, .005f});
          b.st = steel;
          b.box({0, .82f + i * .52f, h.z + .04f}, {h.x * .7f, .014f, .014f});
        }
        break;
      case IT_MENU:
        b.st = dark;
        b.box({0, 0, 0}, {h.x, h.y, .03f}, 16);
        sign(b, {0, 0, .035f}, h.x * 1.94f, h.y * 1.9f, v == RM_P ? tMenuPizza : v == RM_D ? tMenuDonut : v == RM_B ? tMenuBank : v == RM_G ? tMenuGuns : tMenuGuitar, .22f);
        break;
      case IT_PIES:  // boxes stacked for delivery
        for (int i = 0; i < 9; i++) {
          b.st = S(i & 1 ? 0xe6dcc4 : 0xf4ecdc, M_PLAIN, .8f);
          b.box({(i % 3 - 1) * .012f, .025f + i * .05f, 0}, {.21f, .023f, .21f});
        }
        break;
      case IT_RACK: {
        b.st = S(0xf4e8e0, M_WOOD, .6f);
        for (float x : {-h.x, h.x}) b.box({x, h.y, 0}, {.02f, h.y, h.z});
        for (int s = 0; s < 5; s++) {
          const float y = .55f + s * .36f;
          b.st = S(0xc9b49a, M_WOOD, .6f);
          b.box({0, y, 0}, {h.x, .012f, h.z});
          const int n = (int)(h.x * 2 / .16f);
          for (int i = 0; i < n; i++)
            donut(b, {-h.x + .10f + i * .16f, y + .042f, .02f}, .050f, .030f, (const unsigned[]){0xf27aae, 0x5a3018, 0xfff4e0, 0xf5b81c, 0x7ac0e8}[(s + i / 4) % 5]);
        }
      } break;
      case IT_GIANT:
        donut(b, {0, 0, 0}, .62f, .27f, 0xf27aae, true);
        b.st = steel;
        for (float x : {-.4f, .4f}) b.box({x, 1.0f, 0}, {.006f, .5f, .006f});
        break;
      case IT_PEGS:
        b.st = S(0x9a8258, M_PLY, .8f);
        b.box({0, 0, 0}, {h.x, h.y, .02f}, 16);
        b.st = S(0x3a3226, M_PLAIN, .9f);
        for (int i = 0; i < (int)(h.x * 2 / .3f); i++)
          for (int k = 0; k < (int)(h.y * 2 / .3f); k++) b.box({-h.x + .15f + i * .3f, -h.y + .15f + k * .3f, .021f}, {.008f, .008f, .001f});
        break;
      case IT_AMMO: {
        Rng g(v + 1);
        for (int i = 0; i < 5; i++) {
          b.st = S(i % 2 ? 0x4a5a34 : 0x5a4a2a, M_METAL, .6f, 0, .2f);
          b.box({(i % 3 - 1) * .36f, .12f + (i / 3) * .25f, g.r(-.03f, .03f)}, {.16f, .11f, .12f});
          b.st = S(0xe8c04a, M_PLAIN, .5f);
          b.box({(i % 3 - 1) * .36f, .13f + (i / 3) * .25f, .152f}, {.09f, .03f, .002f});
        }
      } break;
      case IT_TARGET: sign(b, {0, 0, 0}, h.x * 2, h.y * 2, tTarget, .02f); break;
      case IT_GUITAR: guitar(b, v); break;
      case IT_AMP:
        b.st = S(v ? 0x3a2418 : 0x18181b, M_CLOTH, .85f);
        b.roundBox({0, h.y, 0}, h, .02f);
        b.st = S(v ? 0xb89a66 : 0x3a3a40, M_CLOTH, .95f);
        b.box({0, h.y * .84f, h.z + .003f}, {h.x * .90f, h.y * .72f, .004f});
        b.st = S(0xc8a048, M_METAL, .35f, 0, .7f);
        b.box({0, h.y * 1.80f, h.z + .003f}, {h.x * .90f, h.y * .12f, .004f});
        b.st = S(0x111113, M_PLAIN, .4f);
        for (int i = 0; i < 6; i++) b.cyl({-h.x * .7f + i * h.x * .26f, h.y * 1.8f, h.z}, {-h.x * .7f + i * h.x * .26f, h.y * 1.8f, h.z + .025f}, .014f, .012f, 8);
        b.st = S(0xff3a20, M_GLOW, .5f, .9f);
        b.ball({h.x * .8f, h.y * 1.8f, h.z + .008f}, {.010f, .010f, .008f}, 6, 5);
        sign(b, {0, h.y * 1.40f, h.z + .009f}, h.x * 1.1f, h.x * .30f, tBijanSmall, .05f);
        break;
      case IT_DRUMS: {
        const unsigned c = 0xb01f2a;
        auto drum = [&](vec3 p, float r, float d, vec3 ax) {
          b.st = S(c, M_CARPAINT, .2f);
          b.cyl(p - ax * d, p + ax * d, r, r, 20, false);
          b.st = S(0xf2efe6, M_PLAIN, .5f);
          b.cyl(p + ax * (d - .004f), p + ax * d, r * .97f, r * .97f, 20);
          b.cyl(p - ax * d, p - ax * (d - .004f), r * .97f, r * .97f, 20);
          b.st = steel;
          for (float s : {-1.f, 1.f}) b.cyl(p + ax * (d * s * .93f - .010f), p + ax * (d * s * .93f + .010f), r * 1.025f, r * 1.025f, 20, false);
        };
        drum({0, .29f, 0}, .28f, .21f, {0, 0, 1});
        sign(b, {0, .29f, .214f}, .46f, .155f, tBijanSmall, .02f);
        const vec3 up{0, 1, 0};
        drum({-.17f, .74f, .02f}, .14f, .09f, norm(vec3{0, 1, -.35f}));
        drum({.17f, .74f, .02f}, .15f, .10f, norm(vec3{0, 1, -.35f}));
        drum({.48f, .42f, -.30f}, .20f, .18f, up);
        drum({-.45f, .58f, -.30f}, .175f, .07f, up);
        b.st = steel;
        for (float x : {-.45f, .74f, -.78f}) b.cyl({x, 0, x > 0 ? .1f : x < -.6f ? 0.f : -.3f}, {x, x < -.6f ? .86f : x > 0 ? 1.14f : .52f, x > 0 ? .1f : x < -.6f ? 0.f : -.3f}, .012f, .012f, 6);
        b.st = S(0xd8a83a, M_METAL, .28f, 0, .9f);
        b.cyl({-.78f, .86f, 0}, {-.78f, .872f, 0}, .17f, .02f, 20);
        b.cyl({-.78f, .885f, 0}, {-.78f, .897f, 0}, .02f, .17f, 20);
        b.cyl({.74f, 1.12f, .1f}, {.74f, 1.15f, .1f}, .23f, .02f, 22);
        b.st = dark;
        b.cyl({0, 0, -.62f}, {0, .46f, -.62f}, .03f, .03f, 8);
        b.cyl({0, .46f, -.62f}, {0, .53f, -.62f}, .17f, .17f, 14);
      } break;
      case IT_KEYS:
        b.st = dark;
        for (float s : {-1.f, 1.f}) b.box({s * .42f, .43f, 0}, {.02f, .43f, .15f});
        b.roundBox({0, .90f, 0}, {.60f, .045f, .16f}, .012f);
        b.st = S(0xf6f4ee, M_PLAIN, .25f);
        for (int i = 0; i < 28; i++) b.box({-.545f + i * .0404f, .950f, -.06f}, {.0185f, .008f, .075f});
        b.st = S(0x101012, M_PLAIN, .2f);
        for (int i = 0; i < 27; i++)
          if ((0x6d >> (i % 7)) & 1 ? i % 7 != 2 : i % 7 == 1) b.box({-.525f + i * .0404f, .962f, -.035f}, {.010f, .010f, .048f});
        b.st = S(0x30c0ff, M_GLOW, .5f, .5f);
        b.box({0, .948f, .08f}, {.09f, .004f, .022f});
        break;
      case IT_SHIRT: shirt(b, v); break;
      case IT_SHELF:  // folded shirts and records
        b.st = wood;
        for (float x : {-h.x, h.x}) b.box({x, h.y, 0}, {.02f, h.y, h.z});
        for (int s = 0; s < 4; s++) {
          b.st = wood;
          b.box({0, .12f + s * (h.y * 2 - .14f) / 3.4f, 0}, {h.x, .014f, h.z});
          for (int i = 0; i < (int)(h.x * 2 / .34f); i++)
            for (int k = 0; k < 3; k++) {
              static const unsigned c[] = {0x18181c, 0xf0ece2, 0xb02a1c, 0x2a4a8a, 0xd8a030};
              b.st = S(c[(i + s * 2) % 5], M_CLOTH, .9f);
              b.box({-h.x + .20f + i * .34f, .16f + s * (h.y * 2 - .14f) / 3.4f + k * .05f, .01f}, {.145f, .023f, h.z * .8f});
            }
        }
        break;
      case IT_POSTER: sign(b, {0, 0, 0}, h.x * 2, h.y * 2, v == 0 ? tBijanPoster : v == 1 ? tBijanTour : tNoStairs, .03f); break;
      case IT_TELLER:
        b.st = S(0x5a3a20, M_WOOD, .35f);
        b.box({0, .52f, 0}, {h.x, .52f, h.z}, 4);
        b.st = S(0xd9d2c0, M_STONE, .2f, 0, .3f);
        b.box({0, 1.06f, 0}, {h.x + .02f, .03f, h.z + .06f});
        b.st = S(0xc8a050, M_METAL, .3f, 0, .9f);
        for (float x : {-h.x, h.x}) b.box({x, 1.66f, 0}, {.02f, .60f, .02f});
        b.box({0, 2.26f, 0}, {h.x, .02f, .02f});
        b.box({0, 1.36f, 0}, {h.x, .012f, .012f});
        for (int i = 1; i < 10; i++)
          if (i < 4 || i > 6) b.box({-h.x + h.x * .2f * i, 1.80f, 0}, {.007f, .46f, .007f});
        sign(b, {0, 2.42f, .02f}, h.x * 1.5f, h.x * .30f, tTellerSign, .12f);
        break;
      case IT_VAULT: {
        b.st = S(0x7a7e80, M_METAL, .4f, 0, .7f);
        b.box({0, h.y, 0}, {h.x, h.y, .06f}, 16);
        b.st = S(0xb4b8ba, M_METAL, .25f, 0, .9f);
        b.cyl({0, h.y, .06f}, {0, h.y, .20f}, h.y * .82f, h.y * .80f, 34);
        b.st = S(0x8a8e90, M_METAL, .3f, 0, .9f);
        b.cyl({0, h.y, .20f}, {0, h.y, .24f}, h.y * .60f, h.y * .60f, 30);
        b.st = S(0xc8a050, M_METAL, .25f, 0, .9f);
        for (int i = 0; i < 12; i++) {
          float a = TAU * i / 12;
          b.cyl({cosf(a) * h.y * .71f, h.y + sinf(a) * h.y * .71f, .19f}, {cosf(a) * h.y * .71f, h.y + sinf(a) * h.y * .71f, .225f}, .04f, .04f, 10);
        }
        for (int i = 0; i < 4; i++) {
          float a = PI * i / 4;
          vec3 d{cosf(a) * .28f, sinf(a) * .28f, 0};
          b.cyl(vec3{0, h.y, .30f} - d, vec3{0, h.y, .30f} + d, .016f, .016f, 8);
        }
        b.cyl({0, h.y, .22f}, {0, h.y, .32f}, .06f, .05f, 14);
      } break;
      case IT_PLANT: {
        b.st = S(0xa85a34, M_PLAIN, .8f);
        b.cyl({0, 0, 0}, {0, .38f, 0}, .15f, .20f, 14);
        Rng g(v + 2);
        for (int i = 0; i < 16; i++) {
          float a = g.r(0, TAU), l = g.r(.4f, .8f);
          vec3 d{cosf(a) * .38f, l, sinf(a) * .38f}, s{-sinf(a) * .05f, 0, cosf(a) * .05f}, o{0, .36f, 0};
          b.st = S(rgb(0x3a7a34) * g.r(.7f, 1.2f), M_PLAIN, .6f);
          b.quad(o - s, o + s, o + d + s * .3f, o + d - s * .3f);
          b.quad(o + s, o - s, o + d - s * .3f, o + d + s * .3f);
        }
      } break;
      case IT_ROPE:
        b.st = S(0xc8a050, M_METAL, .25f, 0, .9f);
        for (float x : {-h.x, h.x}) {
          b.cyl({x, 0, 0}, {x, .92f, 0}, .018f, .018f, 8);
          b.cyl({x, 0, 0}, {x, .03f, 0}, .13f, .11f, 14);
          b.ball({x, .95f, 0}, {.035f, .035f, .035f}, 10, 7);
        }
        b.st = S(0x8a1a24, M_CLOTH, .9f);
        for (int i = 0; i < 8; i++) {
          auto at = [&](int k) { float t = k / 8.f; return vec3{lerp(-h.x, h.x, t), .86f - .55f * h.x * t * (1 - t), 0}; };
          b.cyl(at(i), at(i + 1), .018f, .018f, 7, false);
        }
        break;
      case IT_TILL:
        b.st = S(0xc8c0ac, M_PLAIN, .45f);
        b.roundBox({0, .065f, 0}, {.20f, .065f, .20f}, .012f);
        b.st = S(0x8a8476, M_PLAIN, .5f);
        b.box({0, .065f, .201f}, {.17f, .040f, .003f});
        b.st = S(0xb8b09c, M_PLAIN, .45f);
        b.roundBox({0, .20f, -.05f}, {.17f, .075f, .11f}, .015f);
        b.st = S(0x2a2a2e, M_PLAIN, .4f);
        b.cyl({.10f, .27f, -.10f}, {.10f, .38f, -.10f}, .012f, .012f, 8);
        b.roundBox({.06f, .41f, -.10f}, {.095f, .038f, .022f}, .008f);
        b.st = S(0x60ff90, M_GLOW, .5f, .16f);
        for (float s : {-1.f, 1.f}) b.box({.06f, .41f, -.10f + s * .0225f}, {.075f, .020f, .001f});
        b.st = S(0xffffff, M_PLAIN, .9f);
        b.quad({-.13f, .275f, -.03f}, {-.07f, .275f, -.03f}, {-.07f, .36f, -.075f}, {-.13f, .36f, -.075f});
        b.quad({-.07f, .275f, -.031f}, {-.13f, .275f, -.031f}, {-.13f, .36f, -.076f}, {-.07f, .36f, -.076f});
        b.st = S(0xd8d8d8, M_PLAIN, .4f);
        for (int i = 0; i < 12; i++) b.box({-.10f + (i % 4) * .065f, .20f + (i / 4) * .035f, .064f}, {.020f, .010f, .008f});
        break;
      case IT_DESK:
        b.st = wood;
        b.box({0, .72f, 0}, {h.x, .03f, h.z});
        for (float x : {-h.x * .8f, h.x * .8f}) b.box({x, .35f, 0}, {.20f, .35f, h.z * .9f}, 4);
        b.st = S(0xd8d4c6, M_PLAIN, .6f);
        b.box({.15f, .93f, -.05f}, {.21f, .17f, .18f});
        b.st = S(0x2a5a8a, M_GLOW, .4f, .3f);
        b.box({.15f, .94f, -.232f}, {.16f, .12f, .003f});
        break;
      case IT_BANNER: sign(b, {0, 0, 0}, h.x * 2, h.y * 2, tBijanBanner, .16f); break;
      case IT_STAND:  // a guitar on the floor, waiting to be played
        b.st = dark;
        for (float s : {-1.f, 1.f}) b.cyl({s * .16f, 0, .12f}, {0, .38f, -.06f}, .010f, .010f, 6);
        b.cyl({0, 0, -.22f}, {0, .72f, -.05f}, .010f, .010f, 6);
        b.box({0, .17f, .02f}, {.12f, .010f, .05f});
        {
          mat4 X = b.X;
          b.X = X * mTrans({0, .18f, .01f}) * mQuat(qaxis({1, 0, 0}, -.14f));
          guitar(b, v);
          b.X = X;
        }
        break;
      case IT_LAMP:
        b.st = dark;
        b.box({0, .35f, 0}, {.006f, .35f, .006f});
        b.cyl({0, -.10f, 0}, {0, .06f, 0}, .20f, .05f, 16, false);
        b.cyl({0, .06f, 0}, {0, -.10f, 0}, .05f, .20f, 16, false);
        b.st = S(0xffe2b0, M_GLOW, .5f, .9f);
        b.ball({0, -.05f, 0}, {.06f, .06f, .06f}, 10, 7);
        break;
      default: Decor::draw(b, kind, v, h);
    }
  }
  enum { RM_G = Kit::RM_GUNS, RM_P = Kit::RM_PIZZA, RM_D = Kit::RM_DONUT, RM_M = Kit::RM_GUITAR, RM_B = Kit::RM_BANK };
  static vec3 dust(int kind) {
    switch (kind) {
      case IT_GUITAR: case IT_STAND: case IT_COUNTER: case IT_SHELF: case IT_DESK: case IT_TELLER: return {.42f, .24f, .12f};
      case IT_AMP: case IT_KEYS: return {.08f, .08f, .09f};
      case IT_DRUMS: return {.55f, .08f, .10f};
      case IT_RACK: case IT_GIANT: return {.9f, .45f, .62f};
      case IT_PIES: case IT_TABLE: return {.85f, .78f, .62f};
      case IT_PLANT: return {.18f, .40f, .16f};
    }
    return kind >= IT_RUG ? Decor::dust(kind) : vec3{.6f, .6f, .58f};
  }
  static void rubble(MB &b, int kind, int seed, vec3 h) {
    Rng g(seed * 7 + kind);
    const vec3 c = dust(kind);
    const float R = clampf(std::max(h.x, h.z) * 1.1f, .25f, 1.1f);
    for (int i = 0; i < 11; i++) {
      b.st = S(c * g.r(.6f, 1.2f), M_PLAIN, .7f);
      float a = g.r(0, TAU), q = R * sqrtf(g.f()), l = g.r(.03f, .16f);
      mat4 X = b.X;
      b.X = X * mTrans({cosf(a) * q, .022f, sinf(a) * q}) * mQuat(qaxis({0, 1, 0}, g.r(0, TAU)));
      b.box({0, 0, 0}, {l, g.r(.006f, .022f), l * g.r(.2f, .6f)});
      b.X = X;
    }
  }
};
