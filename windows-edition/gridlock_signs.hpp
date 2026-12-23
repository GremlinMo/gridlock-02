// Painted signs of the places that open for business (see gridlock_shops.hpp) and of the ambulances. Painted into the atlas at start-up, before the city is built.
#pragma once
static vec4 tAmbulance;
static vec4 tBijanSmall, tBijanTee, tBijanTeeW, tBijanPoster, tBijanTour, tBijanBanner, tNoStairs;
static vec4 tMenuPizza, tMenuDonut, tMenuBank, tMenuGuns, tMenuGuitar, tTarget, tTellerSign, tHeliSign;
static int gShirt = 0;  // what he has on: 0 his own, 1 the black Bijan tee, 2 the white one, 3 the red one
static bool gBeanie = false;
static void paintDecor();
static void paintExtras() {
  paintDecor();
  tAmbulance = gAtlas.add(640, 110, [](Paint &p) {
    p.disc(0x1c3a8a, 55, 55, 50, 50);
    p.disc(0xffffff, 55, 55, 44, 44);
    for (int i = 0; i < 3; i++) {
      float a = PI / 3 * i + PI / 2, c = cosf(a), s = sinf(a);
      p.line(0x1c3a8a, 55 - c * 36, 55 - s * 36, 55 + c * 36, 55 + s * 36, 17);
    }
    p.line(0xffffff, 55, 26, 55, 84, 4);
    p.text("AMBULANCE", F_FUTURA, 92, 374, 55, 0xd8341c, 510);
  });
  // the open shops. 8 to 1 each
  auto fascia = [](unsigned bg, unsigned fg, const char *t, const char *font, float size, unsigned oc, float ow, unsigned line, int badge) {
    return gAtlas.add(1040, 130, [=](Paint &p) {
      p.all(bg);
      p.frame(line, 7, 5);
      p.text(t, font, size, 520, 65, fg, 800, 0, oc, ow);
      for (float x : {66.f, 974.f}) {
        if (badge == 1) {  // a slice
          p.poly(0xf0c04a, {{x - 34, 98}, {x + 34, 98}, {x, 20}});
          p.fill(0xc98a44, x - 38, 94, 76, 14);
          for (vec2 q : {vec2{x - 10, 80}, vec2{x + 13, 74}, vec2{x, 50}}) p.disc(0xb02a1c, q.x, q.y, 8);
        } else if (badge == 2) {
          p.disc(0xffffff, x, 65, 42);
          p.disc(0xe0549a, x, 65, 37);
          p.disc(bg, x, 65, 14);
        } else if (badge == 0) {
          for (float r : {42.f, 28.f, 14.f}) p.disc(r == 28 ? bg : fg, x, 65, r);
        } else if (badge == 3) {
          p.disc(fg, x, 38, 19, 24);
          p.disc(fg, x, 62, 15, 18);
          p.fill(fg, x - 4, 60, 8, 54);
          p.disc(bg, x, 50, 6);
        } else if (badge == 4) {
          p.poly(fg, {{x - 40, 82}, {x + 40, 82}, {x, 108}});
          for (int i = 0; i < 4; i++) p.fill(fg, x - 33 + i * 19, 38, 9, 42);
          p.fill(fg, x - 40, 24, 80, 11);
        }
      }
    });
  };
  Kit::tRoom[Kit::RM_GUNS] = fascia(0x20281c, 0xe8c860, "IRON & BRASS GUNS", F_ROCK, 74, 0x0c100a, 6, 0xe8c860, 0);
  Kit::tRoom[Kit::RM_PIZZA] = fascia(0xa8261c, 0xfff4dc, "HOT SLICE PIZZA", F_IMPACT, 82, 0x2f7a3c, 9, 0xfff4dc, 1);
  Kit::tRoom[Kit::RM_DONUT] = fascia(0xf27aae, 0xfffaf0, "HOLY GLAZE DONUTS", F_FUTURA, 76, 0x7a3a1c, 9, 0xfffaf0, 2);
  Kit::tRoom[Kit::RM_GUITAR] = fascia(0x14141c, 0xf0b83a, "BIJAN'S GUITARS", F_ROCK, 80, 0xb02a1c, 5, 0xd8a030, 3);
  Kit::tRoom[Kit::RM_BANK] = fascia(0x1c3a34, 0xe8d08a, "GRIDLOCK SAVINGS BANK", F_COPPER, 62, 0x0c1a18, 4, 0xe8d08a, 4);
  static const char *const house[] = {"18TH PRECINCT", "14TH PRECINCT", "17TH PRECINCT"};
  for (int i = 0; i < 3; i++) Kit::tPrecinct[i] = fascia(0x18264a, 0xf4f0e2, house[i], F_FUTURA, 88, 0x0a1024, 5, 0xc8a850, 4);
  auto banner = [](const char *t, unsigned bg) {
    return gAtlas.add(620, 90, [=](Paint &p) {
      p.all(bg);
      for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
          if ((i + j) & 1) p.fill(0xffffff, i * 22.5f, j * 22.5f, 22.5f, 22.5f), p.fill(0xffffff, 530 + i * 22.5f, j * 22.5f, 22.5f, 22.5f);
      p.text(t, F_IMPACT, 62, 310, 46, 0xffffff, 420);
    });
  };
  Kit::tDownhill = banner("DOWNHILL RUN", 0xd8341c);
  Kit::tFinish = banner("FINISH", 0x14141c);
  Kit::tRoofSign = gAtlas.add(400, 260, [](Paint &p) {
    p.all(0xf4f0e2);
    p.frame(0x18264a, 8, 7);
    p.text("ROOF ACCESS", F_IMPACT, 66, 200, 185, 0x18264a, 360);
    p.text("HELICOPTER CREW", F_FUTURA, 36, 200, 112, 0xb02a1c, 360);
    p.text("AUTHORIZED ONLY", F_FUTURA, 30, 200, 60, 0x18264a, 360);
  });
  tBijanSmall = gAtlas.add(320, 100, [](Paint &p) { p.text("Bijan", F_BRUSH, 96, 160, 50, 0xf6e2a0, 310, 0, 0x14141c, 5); });
  auto tee = [](unsigned bg, unsigned fg) {
    return gAtlas.add(400, 200, [=](Paint &p) {
      p.all(bg);
      p.text("BIJAN", F_IMPACT, 124, 200, 122, fg, 380, 0, 0xb02a1c, 7);
      p.text("LIVE * LOUD * NYC", F_FUTURA, 34, 200, 34, fg, 370);
    });
  };
  tBijanTee = tee(0x18181c, 0xf0b83a);
  tBijanTeeW = tee(0xf0ece2, 0x18181c);
  tBijanBanner = gAtlas.add(1000, 200, [](Paint &p) {
    p.all(0xb02a1c);
    p.frame(0xf0b83a, 10, 6);
    p.text("BIJAN SIGNATURE SERIES", F_IMPACT, 88, 500, 124, 0xfff4dc, 900, 0, 0x14141c, 8);
    p.text("GUITARS * SHIRTS * AMPS * PLAY BEFORE YOU PAY", F_FUTURA, 40, 500, 48, 0xf0b83a, 900);
  });
  auto poster = [](unsigned bg, const char *a, const char *b_, const char *c, unsigned fg) {
    return gAtlas.add(300, 420, [=](Paint &p) {
      p.all(bg);
      p.disc(fg, 150, 190, 92, 92, .25f);
      p.disc(fg, 150, 130, 50, 58);
      p.disc(fg, 150, 196, 38, 42);
      p.fill(fg, 143, 200, 14, 130);
      p.fill(fg, 134, 318, 32, 34);
      p.disc(bg, 150, 176, 14);
      p.text(a, F_IMPACT, 72, 150, 375, 0xffffff, 280, 0, 0x101014, 6);
      p.text(b_, F_FUTURA, 34, 150, 56, 0xffffff, 280);
      p.text(c, F_FUTURA, 24, 150, 24, fg, 280);
    });
  };
  tBijanPoster = poster(0x3a1450, "BIJAN", "SIX STRINGS", "ONE NIGHT ONLY", 0xf0b83a);
  tBijanTour = poster(0x103a4a, "BIJAN", "WORLD TOUR 2002", "SOLD OUT * SOLD OUT", 0xf05a3a);
  tNoStairs = gAtlas.add(400, 200, [](Paint &p) {
    p.all(0xf6f0dc);
    p.frame(0xb02a1c, 8, 8);
    p.text("PLEASE KEEP IT DOWN", F_FUTURA, 44, 200, 146, 0xb02a1c, 370);
    p.text("OTHER PEOPLE SHOP HERE", F_HELV, 26, 200, 98, 0x202024, 370);
    p.text("THEY ALSO PUNCH", F_HELV, 26, 200, 58, 0x202024, 370);
  });
  auto menu = [](unsigned bg, unsigned fg, const char *t, std::vector<std::pair<const char *, const char *>> v) {
    return gAtlas.add(600, 300, [=](Paint &p) {
      p.all(bg);
      p.text(t, F_FUTURA, 54, 300, 262, fg, 560);
      p.fill(fg, 30, 226, 540, 4);
      float y = 190;
      for (auto &q : v) {
        p.text(q.first, F_HELV, 34, 36, y, 0xf6f2e6, 400, -1);
        p.text(q.second, F_HELV, 34, 564, y, fg, 150, 1);
        y -= 46;
      }
    });
  };
  tMenuPizza = menu(0x1c2a1e, 0xffc84a, "BY THE SLICE", {{"Cheese slice", "$2"}, {"Pepperoni slice", "$3"}, {"Whole pie", "$14"}, {"Soda", "$1"}});
  tMenuDonut = menu(0x7a2a4e, 0xffd8e6, "FRESH ALL DAY", {{"Glazed", "$1"}, {"Jelly", "$2"}, {"Coffee", "$1"}, {"Dozen for the precinct", "$150"}});
  tMenuBank = menu(0x14302c, 0xe8d08a, "TODAY AT THE BANK", {{"Savings", "2% a day"}, {"Your cash in here", "is safe"}, {"Vault tours", "NO"}, {"Smile", "you're on TV"}});
  tMenuGuns = menu(0x20241a, 0xe8c860, "NEW + USED", {{"Blades and bats", "from $40"}, {"Handguns", "from $220"}, {"Long guns", "from $900"}, {"Big trouble", "ask"}});
  tMenuGuitar = menu(0x18181c, 0xf0b83a, "BIJAN MERCH", {{"Tour tee, black", "$25"}, {"Tour tee, white", "$25"}, {"Beanie", "$15"}, {"Signature guitar", "$1200"}});
  tTarget = gAtlas.add(200, 300, [](Paint &p) {
    p.all(0xf2ead2);
    p.disc(0x18181c, 100, 236, 34, 42);
    p.poly(0x18181c, {{36, 30}, {164, 30}, {172, 178}, {28, 178}});
    for (float r : {52.f, 36.f, 20.f}) p.disc(r == 36 ? 0x18181c : 0xf2ead2, 100, 116, r);
    for (vec2 q : {vec2{92, 120}, vec2{112, 104}, vec2{88, 238}, vec2{140, 150}}) p.disc(0xb02a1c, q.x, q.y, 5);
  });
  tTellerSign = gAtlas.add(400, 80, [](Paint &p) {
    p.all(0x14302c);
    p.text("NEXT TELLER PLEASE", F_HELV, 34, 200, 40, 0xe8d08a, 380);
  });
  tHeliSign = gAtlas.add(420, 90, [](Paint &p) { p.text("POLICE", F_FUTURA, 88, 210, 45, 0xffffff, 410); });
}
