// Life in the city between the jobs: a phone with a message board, a moment of slow motion, what the police know about him, giving up, a ball court,
// a punching bag and a fishing rod. Everything is stepped by Extras.
#pragma once
#include <thread>

struct Town {
  Rng r{31337};
  // ---- what is kept ----
  int fans = 12, outfit = 0, hoopBest = 0, fishBest = 0, fishN = 0, shots = 0;  // fishBest: ounces
  float power = 0, focus = .6f;                                                  // power: 0..1, from the bag

  // ---- slow motion ----
  bool slow = false;
  float ease = 1, meterA = 0;
  float pace() const { return ease; }
  void think(const Input &in, float dt) {
    const bool can = !hero.dead && !hero.busted && !phone && !finder;
    if (in.hit[K_FOCUS] && can) {
      if (slow) slow = false;
      else if (focus > .08f) slow = true, snd.play(SX_TAPE, .5f, 0, .7f);
      else gDash.hint("No focus left. Tricks, hoops and fishing bring it back", 2.5f);
    }
    if (!can) slow = false;
    const float real = dt / std::max(.2f, ease);  // it is the player's own time that runs out
    if (slow) {
      focus -= real / (5.5f + 4.5f * power);
      if (focus <= 0) focus = 0, slow = false, snd.play(SX_TAPE, .4f, 0, 1.2f);
    } else
      focus = std::min(1.f, focus + dt * .008f);
    ease = damp(ease, slow ? .32f : 1.f, 9, real);
    if (!slow && ease > .985f) ease = 1;
    meterA = damp(meterA, slow ? 1.f : 0.f, 6, real);
  }
  void calm(float k) { focus = std::min(1.f, focus + k); }

  // ---- the message board ----
  struct Post {
    std::string who, text;
    int likes;
    float t;
  };
  std::deque<Post> feed;
  float toastT = 9, postT = 0;
  void gain(int n) {
    static const std::pair<int, long> M[] = {{100, 100}, {500, 300}, {1000, 600}, {5000, 2000}, {25000, 8000}, {100000, 30000}};
    const int was = fans;
    fans = std::max(0, fans + n);
    for (auto &m : M)
      if (was < m.first && fans >= m.first) {
        places.pay(m.second);
        gDash.say(commas(m.first) + " FOLLOWERS", fmt("A sponsor sends $%s", commas(m.second).c_str()), 0xffc020, 4);
      }
  }
  void post(const std::vector<const char *> &lines, int worth, bool force = false) {
    if (postT > 0 && !force) return;
    static const char *who[] = {"hotdog_hal", "stoopwatch", "nina_on_9th", "pigeon.patrol", "crosstown_cy", "bodega_cat", "late4work", "roof_rita", "uncle_vee", "tollbooth_tina"};
    Post p{who[r.i(10)], lines[(size_t)r.i((int)lines.size())], worth / 2 + r.i(worth + 1) + r.i(9), gTime};
    feed.push_front(p);
    if (feed.size() > 12) feed.pop_back();
    toastT = 0;
    postT = 9;
    gain(worth);
  }
  struct {
    int stars = 0, wreck = 0;
    long best = 0;
    bool dead = false, busted = false, heli = false, told = false;
    float wheel = 0, fast = 0, rob = 0;
    int fans = 0;
  } was;
  void gossip(float dt) {
    postT -= dt;
    toastT += dt;
    const int st = hero.stars();
    if (st > was.stars && st >= 2)
      post({"why are there nine cop cars on my block", "sirens AGAIN. somebody tell that guy to go home", "police scanner is better than cable tonight", "whoever that is they are not slowing down"}, 8 * st * st, st >= 4);
    if (was.stars >= 2 && st == 0 && !hero.busted && !hero.dead) post({"they lost him. they had a HELICOPTER and they lost him", "cops driving off looking at the floor lol", "and just like that, gone"}, 40 * was.stars, true);
    was.stars = st;
    if (hero.dead && !was.dead) post({"ouch. OUCH.", "somebody call that man an ambulance", "i watched the whole thing and i need to sit down"}, 10, true);
    was.dead = hero.dead;
    if (hero.busted && !was.busted) post({"got him. he looked almost relieved", "hands up in the middle of the avenue. what a day"}, 6, true);
    was.busted = hero.busted;
    if (sk8.best > was.best && sk8.best >= 800 && was.told) post({"kid on a skateboard just did something i cannot describe", "that line was longer than my commute", "ten out of ten. the pigeons left", "saw it, rewound it in my head, saw it again"}, (int)std::min<long long>(900, 10 + sk8.best / 25), sk8.best > 5000);
    was.best = std::max<long long>(was.best, sk8.best);
    was.told = true;
    if (hero.mode == PM_BIKE && hero.veh >= 0 && gBikes[hero.veh].man && len(hero.v) > 5) {
      const float w0 = was.wheel;
      was.wheel += dt;
      if (w0 < 4 && was.wheel >= 4) post({"front wheel is just decoration to this guy", "one wheel. the whole avenue. ONE WHEEL.", "my motorcycle does not do that"}, 45), calm(.15f);
    } else
      was.wheel = 0;
    was.fast = hero.mode == PM_CAR && len(hero.v) > 44 ? was.fast + dt : 0;
    if (was.fast > 1.5f && was.fast - dt <= 1.5f) post({"something just went past. it was red. or blue", "speed limit here is 30. he did it four times", "felt the windows move"}, 25);
    if (hero.mode == PM_HELI && !was.heli) post({"is that a police helicopter. is that NOT police in it", "helicopter over the roofs, flown by feel apparently"}, 160, true);
    was.heli = hero.mode == PM_HELI;
    for (auto &e : gEvents.last)
      if (e.type == EV_EXPLODE && e.by == 0) post({"what was THAT", "my car alarm says hello to your car alarm", "smelled it before i heard it"}, 20);
    if (spots.fans) {
      gain(spots.fans);
      calm(.25f);
      if (spots.ouch) post({"i felt that from across the street", "he got up. how did he get UP", "somebody count his teeth", "played it back four times. still hurts"}, spots.fans / 3, true);
      else post({"new name on the wall down there. respect", "the crew went home quiet today", "somebody filmed it. thank you, somebody"}, spots.fans / 3, true);
      spots.fans = 0;
      spots.ouch = false;
    }
    if (sk8.lastBankT < DT * 1.5f && sk8.st == SK_GROUND) calm(.05f);
  }

  // ---- the phone ----
  bool phone = false, finder = false, ask = false;
  int app = 0, sel = 0;  // app: 0 the first page, then BOARD, CALLS, CLOTHES
  float phoneA = 0, flash = 0, openT = 0;
  std::string shotName;
  struct Fit {
    const char *name;
    int topT;
    unsigned top, pants;
  };
  static const std::vector<Fit> &fits() {
    static const std::vector<Fit> f = {{"YOUR SHIRT", 0, 0, 0x2f3a4e}, {"GREY HOODIE", 1, 0x7a7e86, 0x24262c}, {"RED TRACK TOP", 6, 0xa82a22, 0x202227}, {"BLACK JACKET", 2, 0x1c1d22, 0x3a4658}, {"GREEN HOODIE", 1, 0x2f6a3c, 0x54483a}};
    return f;
  }
  struct Dress {
    int topT = 0;
    vec3 pants, top;
    bool have = false;
  } own;
  void wear(int i) {
    Look &l = player.look;
    if (!own.have) own = {l.topT, l.pants, l.top, true};
    outfit = clampf((float)i, 0, (float)fits().size() - 1);
    const Fit &f = fits()[outfit];
    if (!outfit) {
      l.topT = own.topT;
      l.pants = own.pants;
      l.top = own.top;
      if (gShirt || gBeanie) Shops::wear();
    } else {
      l.topT = f.topT;
      l.top = rgb(f.top);
      l.pants = rgb(f.pants);
    }
  }
  std::vector<std::pair<std::string, std::string>> rows() const {
    if (app == 0) return {{"MESSAGE BOARD", commas(fans) + " followers"}, {"CAMERA", "Pictures go on the board"}, {"CALLS", "A car, a lawyer, a doctor"}, {"CLOTHES", fits()[outfit].name}, {"RAMPS", fmt("%d put down", (int)ramps.all.size())}};
    if (app == 2) return {{"MURRAY: A CAR", "$150, left at the kerb"}, {"LAWYER: ONE STAR LESS", "$250, not while they see you"}, {"DOCTOR", "$80, patched up"}};
    if (app == 3) {
      std::vector<std::pair<std::string, std::string>> o;
      for (int i = 0; i < (int)fits().size(); i++) o.push_back({fits()[i].name, i == outfit ? "You have it on" : "In your backpack"});
      return o;
    }
    return {};
  }
  void hang() {
    phone = false;
    snd.play(SX_CLICK, .5f, 0, .8f);
  }
  bool deliver() {
    float s0;
    const int l = gMap.nearest(hero.p, &s0, {0, 0, 0}, false, 190);
    if (l < 0) return false;
    static const int K[] = {VK_SPORT, VK_MUSCLE, VK_SPORTBIKE};
    const int kind = K[r.i(3)];
    for (float ds : {10.f, -10.f, 18.f, -18.f, 28.f, -28.f}) {
      vec3 d, c = gMap.at(l, s0 + ds, &d);
      bool free_ = true;
      for (auto &v : cars.v) free_ = free_ && !(v.on && len(flat(v.p - c)) < 6);
      if (!free_ || len(flat(c - hero.p)) > 210) continue;
      const int i = cars.spawn(kind, onLand(c + vec3{-d.z, 0, d.x} * 1.2f), atan2f(d.z, d.x), VM_PARKED);
      if (i < 0) return false;
      ride = {i, cars.v[i].gen};
      return true;
    }
    return false;
  }
  std::pair<int, uint32_t> ride{-1, 0};
  void pick() {
    auto no = [&](const char *w) {
      gDash.hint(w, 3);
      snd.play(SX_CLICK, .6f, 0, .6f);
    };
    if (app == 0) {
      if (sel == 1) {
        phone = false;
        finder = true;
      } else if (sel == 4) {
        phone = false;
        if (hero.mode == PM_FOOT) ramps.on = true;
        else no("Get on your feet first, then put ramps down");
      } else
        app = sel == 0 ? 1 : sel, sel = 0;
      snd.play(SX_CLICK, .5f);
    } else if (app == 2) {
      if (sel == 0) {
        if (hero.cash < 150) return no("Murray wants $150 first");
        if (!deliver()) return no("Murray finds no kerb near you. Go to a street");
        places.pay(-150);
        gDash.talk("MURRAY", "It's round the corner from you. You didn't get it from me.");
        hang();
      } else if (sel == 1) {
        if (hero.heat <= 0) return no("Nobody is after you");
        if (police.hunted()) return no("Not while they can see you");
        if (hero.cash < 250) return no("Lawyers start at $250");
        places.pay(-250);
        police.bribe();
        gDash.talk("LAWYER", "One charge just got lost in the post. Keep your head down.");
      } else {
        if (hero.hp > .97f) return no("You are fine");
        if (hero.cash < 80) return no("The doctor takes $80, up front");
        places.pay(-80);
        hero.hp = 1;
        gDash.talk("DOCTOR", "Two of these, plenty of water, and stop doing that.");
      }
    } else if (app == 3) {
      if (hero.heat > 0 && police.unseen < 1.2f) return no("Not in front of the police");
      wear(sel);
      snd.play(SX_FLUTTER, .6f);
    }
  }
  bool keys(const Input &in) {  // true: the keys are taken
    if (finder) {
      if (in.hit[K_ENTER] || in.hit[K_PAUSE] || in.hit[K_PHONE] || in.hit[K_ACT]) finder = false, snd.play(SX_CLICK, .5f);
      else if ((in.hit[K_OLLIE] || in.hit[K_FIRE] || in.hit[K_OK]) && !ask && flash <= 0) ask = true;
      return true;
    }
    if (!phone) {
      if (!in.hit[K_PHONE] || hero.dead || hero.busted) return false;
      if (hero.mode != PM_FOOT && len(hero.v) > 2.5f) {
        gDash.hint("Stop first, then take the phone out", 2.5f);
        return false;
      }
      phone = true;
      app = sel = 0;
      openT = 0;
      snd.play(SX_CLICK, .6f, 0, 1.3f);
      return true;
    }
    const int n = std::max(1, (int)rows().size());
    if (in.hit[K_UP]) sel = (sel + n - 1) % n, snd.play(SX_CLICK, .3f, 0, 1.5f);
    if (in.hit[K_DOWN]) sel = (sel + 1) % n, snd.play(SX_CLICK, .3f, 0, 1.5f);
    if (in.hit[K_PHONE]) hang();
    else if (in.hit[K_ENTER] || in.hit[K_PAUSE]) {
      if (app) app = 0, sel = 0, snd.play(SX_CLICK, .4f, 0, .9f);
      else hang();
    } else if ((in.hit[K_ACT] || in.hit[K_OLLIE] || in.hit[K_OK]) && app != 1 && openT > .15f)
      pick();
    return true;
  }
  // The picture is taken before anything is written over it.
  void snap(GLuint fb, int pw, int ph) {
    if (!ask) return;
    ask = false;
    flash = 1;
    snd.play(SX_SHUTTER, .8f);
    std::vector<uint8_t> px((size_t)pw * ph * 4);
    glBindFramebuffer(GL_FRAMEBUFFER, fb);
    glPixelStorei(GL_PACK_ALIGNMENT, 4);
    glReadPixels(0, 0, pw, ph, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
    const std::string dir = Saves::folder() + "/photos";
    shots++;
    std::error_code ec;
    std::string file;
    std::filesystem::create_directories(dir, ec);
    for (int i = shots; i < shots + 5000; i++) {
      file = dir + fmt("/gridlock_%04d.png", i);
      if (!std::filesystem::exists(file, ec)) break;
    }
    const std::wstring to = std::filesystem::path(file).wstring();
    std::thread([px = std::move(px), pw, ph, to]() mutable {
      for (size_t i = 0; i < px.size(); i += 4) std::swap(px[i], px[i + 2]), px[i + 3] = 255;
      gd::Bitmap b(pw, ph, -pw * 4, PixelFormat32bppRGB, px.data() + (size_t)(ph - 1) * pw * 4);
      static const CLSID png = {0x557cf406, 0x1a04, 0x11d3, {0x9a, 0x73, 0x00, 0x00, 0xf8, 0x1e, 0xf3, 0x2e}};
      b.Save(to.c_str(), &png, nullptr);
    }).detach();
    int w = 6;
    if (hero.heat > 0) w += 25 * hero.stars();
    if (hero.p.y > 12) w += 25;
    if (gEnv.hour < 6 || gEnv.hour > 19) w += 10;
    if (gEnv.rain > .4f) w += 10;
    int dogs = 0, near_ = 0;
    for (auto &n : life.npc)
      if (n.on && len(n.p - hero.p) < 18 && dot(norm(flat(n.p - hero.p)), yawDir(mcam.yaw)) > .5f) near_++, dogs += (n.kit & KT_DOG) != 0;
    w += near_ * 2 + dogs * 20;
    postT = 0;
    if (dogs) post({"DOG", "the dog is the real star here", "more of the dog please"}, w, true);
    else if (hero.heat > 0) post({"he is taking PICTURES while they chase him", "good light, bad idea"}, w, true);
    else post({"nice one. where is that", "this city looks good when it holds still", "framing this", "you missed the pigeon, but nice"}, w, true);
    gDash.hint("Picture saved in the photos folder next to your save", 3);
  }

  // ---- what the police know ----
  struct Seen {
    int fit = 0, shirt = 0, kind = -1;
    uint32_t gen = 0;
  } seen;
  size_t callsN = 0;
  struct {
    int slot = -1, id = 0;
    float t = 0;
  } caller;
  float upT = 0, copD = 99, carD = 999;
  bool changed() const { return seen.fit != outfit || seen.shirt != gShirt; }
  void law(const Input &in, float dt) {
    // somebody who saw it is on the phone: stop him and nobody comes
    if (police.calls.size() > callsN && caller.slot < 0) {
      auto &q = police.calls.back();
      int b = -1;
      float bd = 34;
      for (int i = 0; i < NPC_N; i++) {
        auto &n = life.npc[i];
        const float d = len(n.p - q.p);
        if (n.on && n.rag < 0 && !n.puppet && !n.vendor && n.kit == 0 && n.car < 0 && n.hp > .5f && d < bd && d > 3 && !Mayhem::out(i)) bd = d, b = i;
      }
      if (b >= 0) {
        caller.slot = b;
        caller.id = life.npc[b].id;
        q.t = caller.t = r.r(6.5f, 9);
        life.npc[b].hold = HD_CALL;
        life.npc[b].say = "Police? Send somebody, quick!";
        life.npc[b].sayT = 3;
        if (static int told = 0; told < 3) told++, gDash.hint("A witness is calling the police. Scare them off, or knock the phone away", 4);
      }
    }
    if (caller.slot >= 0) {
      auto &n = life.npc[caller.slot];
      caller.t -= dt;
      const bool same = n.on && n.id == caller.id;
      const float d = same ? len(n.p - hero.p) : 99;
      const bool scared = same && (n.rag >= 0 || n.hp <= 0 || Mayhem::out(caller.slot) || (player.aiming && player.gunOut() && d < 12 && dot(norm(n.p + vec3{0, 1.1f, 0} - (hero.p + vec3{0, 1.4f, 0})), hero.look) > .96f));
      if (police.calls.empty() || caller.t <= 0 || !same) {
        if (same && n.hold == HD_CALL) n.hold = HD_NONE;
        caller.slot = -1;
      } else if (scared) {
        police.calls.clear();
        n.hold = HD_NONE;
        n.say = "Never mind! Wrong number!";
        n.sayT = 2;
        gDash.hint("The call was dropped", 2.5f);
        caller.slot = -1;
      } else
        gDash.blip(n.p, 0xffe04a, BI_MISSION, true, "Witness on the phone");
    }
    callsN = police.calls.size();
    // the description
    if (hero.heat <= 0 || police.unseen < .5f) {
      seen.fit = outfit;
      seen.shirt = gShirt;
      seen.kind = hero.riding() && hero.veh >= 0 ? cars.v[hero.veh].kind : -1;
      seen.gen = hero.riding() && hero.veh >= 0 ? cars.v[hero.veh].gen : 0;
    } else if (changed() && police.unseen > 2.2f && !hero.dead && !hero.busted)
      police.evade += dt * .075f;  // they stop the wrong man for a while
    // giving up
    const bool can = hero.mode == PM_FOOT && hero.heat > 0 && !hero.dead && !hero.busted && len(hero.v) < 1.2f;
    upT = can && in.down[K_HORN] ? upT + dt : std::max(0.f, upT - dt * 3);
    gHandsUp = upT > .15f;
    if (gHandsUp) {
      police.unseen = police.evade = 0;  // he wants to be found
      police.last = hero.p;
      float bd = 99;
      for (auto &a : police.a)
        if (a.on && !a.out && a.role != AR_THUG) bd = std::min(bd, len(a.p - hero.p));
      float cd = 999;
      for (auto &c : cars.v)
        if (c.on && c.kind == VK_POLICE && c.driver == DR_COP) cd = std::min(cd, len(flat(c.p - hero.p)));
      copD = bd;
      carD = cd;
      // a patrol car that cannot get any closer will do too, if he waits for it
      if ((bd < 9 && upT > 1.2f) || (cd < 26 && upT > 7) || (cd < 90 && upT > 25)) {
        gGaveUp = true;
        police.bust();
        upT = 0;
      } else
        gDash.hint(std::min(bd, cd) < 70 ? "Hands up. Wait for them" : "Hands up, but nobody is here to see it", .2f);
    }
    if (hero.heat > 0 && police.hunted() && hero.hp < .35f && can)
      if (static float told = -99; gTime - told > 60) told = gTime, gDash.hint("Hold H to give up: you keep your weapons", 4);
  }

  // ---- the yard: a hoop, a bag ----
  struct Yard {
    const char *name;
    vec3 p;
    float yaw;
  };  // p: under the ring; yaw: from the board out into the court
  static const std::vector<Yard> &yards() {
    static const std::vector<Yard> y = {{"THE YARD", {-3, .14f, 97}, PI / 2}, {"PIER COURT", {-490, .14f, -270}, 0}};
    return y;
  }
  static constexpr float RIM = 3.05f, BACK = .55f, BAG_U = 1.2f, BAG_V = 6.2f;
  static vec3 at(const Yard &y, float u, float v, float h) {  // u: out into the court, v: to the right of it
    const vec3 f = yawDir(y.yaw), s{-f.z, 0, f.x};
    return y.p + f * u + s * v + vec3{0, h, 0};
  }
  struct Ball {
    bool on = false, held = false, scored = false, live = false;
    vec3 p, v;
    float t = 0, up = 0, back = 0;
    int yard = 0, pts = 2;
  } ball;
  struct {
    float left = 0;
    int pts = 0, run = 0;
  } match;
  vec3 bagA{0, 0, 0}, bagV{0, 0, 0};  // the bag's swing
  int bagHits = 0, bagRun = 0;
  float bagT = 9, bagCall = 0;
  int bagKey = 0;  // what the bag drill asks for: 0 punch, 1 kick
  void letBall() {
    ball = Ball();
    match = {};
  }
  void shoot(const Yard &y, float up) {
    const vec3 ring = at(y, BACK, 0, RIM), from = hero.p + vec3{0, 2.05f, 0} + yawDir(hero.yaw) * .25f, d = flat(ring - from);
    const float L = len(d), best = clampf(.44f + L * .034f, .45f, .86f), off = up - best, side = wrapPi(mcam.yaw - atan2f(d.z, d.x));
    const vec3 f = d / std::max(.1f, L), s{-f.z, 0, f.x};
    const float w = .055f + .03f * power, e = fabsf(off) < w ? 0 : off - sgn(off) * w, a = fabsf(side) < .06f ? 0 : side - sgn(side) * .06f;
    const vec3 to = ring + f * (e * (2.2f + L * .55f)) + s * (clampf(a, -.6f, .6f) * L * .8f) + s * r.r(-.05f, .05f);
    const float T = .72f + L * .055f;
    ball.v = (to - from) / T + vec3{0, .5f * 9.8f * T, 0};
    ball.p = from;
    ball.held = false;
    ball.live = true;
    ball.scored = false;
    ball.t = 0;
    ball.pts = L > 6.2f ? 3 : 2;
    if (match.left <= 0) match = {45, 0, 0};
    snd.play(SX_WHOOSH, .35f, 0, 1.2f);
  }
  void hoops(const Input &in, float dt) {
    int near_ = -1;
    for (int i = 0; i < (int)yards().size(); i++) {
      gDash.blip(yards()[i].p, 0xff8a3a, BI_HOOP, false, yards()[i].name);
      if (len(flat(hero.p - at(yards()[i], 5, 0, 0))) < 11) near_ = i;
    }
    if (!ball.on) {
      if (near_ >= 0 && hero.mode == PM_FOOT && hero.heat <= 0 && len(flat(hero.p - at(yards()[near_], BAG_U, BAG_V, 0))) > 2.6f) {
        gDash.hint("[E] Take the ball", .2f);
        if (in.hit[K_ACT]) {
          ball.on = ball.held = true;
          ball.yard = near_;
          ball.back = .3f;
          snd.play(SX_CATCH, .6f);
        }
      }
      return;
    }
    const Yard &y = yards()[ball.yard];
    if (hero.mode != PM_FOOT || hero.dead || len(flat(hero.p - y.p)) > 24) {
      if (match.pts > hoopBest) hoopBest = match.pts;
      letBall();
      return;
    }
    if (match.left > 0 && (match.left -= dt) <= 0) {
      const bool rec = match.pts > hoopBest;
      hoopBest = std::max(hoopBest, match.pts);
      if (match.pts > 0) {
        places.pay(match.pts * 3);
        calm(.02f * match.pts);
        gain(match.pts * 2);
      }
      gDash.say(fmt("%d POINTS", match.pts), fmt("%sBest: %d", rec ? "New record! " : "", hoopBest), rec ? 0x62d884 : 0xffc020, 3);
      match = {};
    }
    if (ball.held) {
      ball.back -= dt;
      const vec3 f = yawDir(hero.yaw), s{-f.z, 0, f.x};
      const float still = len(flat(hero.v));
      if (in.down[K_ACT] && ball.back <= 0) {
        ball.up = std::min(1.12f, ball.up + dt * .95f);
        hero.yaw = lerpAng(hero.yaw, mcam.yaw, 1 - expf(-12 * dt));
      } else if (ball.up > 0) {
        if (ball.up > .15f) shoot(y, ball.up);
        ball.up = 0;
        if (!ball.held) return;
      }
      const float k = sat(ball.up * 3);
      vec3 c;
      if (k < .05f) {  // bouncing it at his side
        const float ph = fmodf(gTime * (1.7f + .25f * still), 1.f), h = fabsf(sinf(ph * PI));
        c = hero.p + f * .34f + s * .30f + vec3{0, .14f + .82f * h, 0};
        if (ph < dt * 2) snd.play(SX_THUD, .22f, 0, 1.7f);
        player.jam = true;
        player.jamL = hero.p + vec3{0, .98f, 0} - s * .26f + f * .16f;
        player.jamR = hero.p + f * .34f + s * .30f + vec3{0, 1.04f + .06f * h, 0};
      } else {
        c = hero.p + f * .30f + vec3{0, lerp(1.25f, 1.98f, k), 0};
        player.jam = true;
        player.jamL = c - s * .11f + vec3{0, -.03f, 0};
        player.jamR = c + s * .11f - f * .06f;
      }
      ball.p = c;
      if (static int told = 0; told < 400) told++, gDash.hint("Look at the ring. Hold [E], let go in the green. [F] drops the ball", .2f);
      if (in.hit[K_ENTER] || in.hit[K_BOARD] || in.hit[K_FIRE]) letBall();
      return;
    }
    // on its way
    const vec3 p0 = ball.p, ring = at(y, BACK, 0, RIM), f = yawDir(y.yaw);
    ball.t += dt;
    ball.v.y -= 9.8f * dt;
    ball.p += ball.v * dt;
    if (ball.live && !ball.scored && ball.v.y < 0 && p0.y >= RIM && ball.p.y < RIM) {
      const float d = len(flat(ball.p - ring));
      if (d < .19f) {
        ball.scored = true;
        match.pts += ball.pts + (match.run >= 2 ? 1 : 0);
        match.run++;
        ball.v = ball.v * .25f;
        ball.v.y = -2.2f;
        snd.play(SX_FLUTTER, .8f, 0, 1.4f);
        gDash.say(ball.pts == 3 ? "THREE!" : "IN!", match.run >= 3 ? fmt("%d in a row", match.run) : "", 0x62d884, .9f);
      } else if (d < .42f) {
        ball.v = flat(ball.p - ring) * 3.2f + flat(ball.v) * .3f + vec3{0, 2.1f, 0};
        ball.p.y = RIM + .02f;
        snd.play(SX_CLANK, .5f, 0, 1.1f);
      }
    }
    const float u = dot(ball.p - at(y, 0, 0, 0), f), v = dot(ball.p - y.p, vec3{-f.z, 0, f.x});  // the board
    if (u < .14f && u > -.2f && fabsf(v) < .95f && ball.p.y > 2.8f && ball.p.y < 4.05f && dot(ball.v, f) < 0) {
      ball.v -= f * (dot(ball.v, f) * 1.6f);
      snd.play(SX_CLANK, .4f, 0, .7f);
    }
    const float g = W.ground(ball.p.x, ball.p.z, ball.p.y + .3f).y + .12f;
    if (ball.p.y < g && ball.v.y < 0) {
      ball.p.y = g;
      if (ball.live && !ball.scored) match.run = 0;
      ball.live = false;
      if (ball.v.y < -1) snd.play(SX_THUD, .3f, 0, 1.6f);
      ball.v = flat(ball.v) * .7f + vec3{0, -ball.v.y * .68f, 0};
    }
    if (ball.t > 1.9f || (!ball.live && len(flat(ball.p - hero.p)) < 1)) {  // somebody throws it back
      ball.held = true;
      ball.back = .15f;
      ball.up = 0;
      snd.play(SX_CATCH, .4f);
    }
  }
  bool bash(vec3 p, vec3 dir, float reach, float dmg) {
    (void)dmg;
    for (auto &y : yards()) {
      const vec3 c = at(y, BAG_U, BAG_V, 1.25f);
      if (len(flat(c - p)) > reach + .45f || dot(norm(flat(c - p)), flat(dir)) < .3f) continue;
      const bool leg = gKicked;
      bagV += flat(dir) * (leg ? 3.4f : 2.3f);
      snd.play(leg ? SX_THUD : SX_PUNCH, .7f, 0, r.r(.9f, 1.1f));
      const bool right = bagT < 9 && (bagKey == 1) == leg && bagT > .12f;
      if (bagT < 9 && bagT <= .12f) return true;  // the same blow again
      if (right) {
        bagRun++;
        bagHits++;
        power = std::min(1.f, power + .0022f * std::min(4, 1 + bagRun / 5));
        calm(.012f);
        if (bagRun % 10 == 0) gDash.say(fmt("%d IN A ROW", bagRun), fmt("Strength %d%%", (int)(power * 100)), 0x62d884, 1.6f);
      } else {
        if (bagRun >= 10) gDash.hint(fmt("%d in a row. Strength %d%%", bagRun, (int)(power * 100)), 3);
        bagRun = 0;
      }
      bagKey = r.chance(.38f);
      bagT = 0;
      return true;
    }
    return false;
  }
  void bag(float dt) {
    bagV += (bagA * -26.f - bagV * 1.6f) * dt;
    bagA += bagV * dt;
    if (const float l = len(bagA); l > .75f) bagA *= .75f / l;
    bool by = false;
    for (auto &y : yards()) by |= hero.mode == PM_FOOT && !ball.on && len(flat(hero.p - at(y, BAG_U, BAG_V, 0))) < 2.4f;
    if (!by) {
      bagT = 9;
      bagRun = 0;
    } else {
      bagT = bagT >= 9 ? .5f : bagT + dt;
      if (bagT > 1.5f && bagT < 9 && bagRun) bagRun = 0, bagT = .5f;
      bagT = std::min(bagT, 8.f);
    }
    if (hero.mode == PM_FOOT && power > 0 && !hero.dead) {  // a fit man gets his breath back, and heals a little
      hero.stamina = std::min(1.f, hero.stamina + power * .10f * dt);
      if (hero.hp < .5f) hero.hp = std::min(.5f, hero.hp + power * .012f * dt);
    }
  }

  // ---- fishing ----
  struct Pier {
    const char *name;
    vec3 p;
    float yaw;
  };
  static const std::vector<Pier> &piers() {
    static const std::vector<Pier> p = {{"GREEN PIER FISHING", {-647.6f, 0, 191}, PI}, {"OLD PIER FISHING", {-554.2f, 0, -132}, PI}, {"PARKING PIER FISHING", {-629, 0, 652}, PI}};
    return p;
  }
  struct Fish {
    const char *name;
    float lo, hi, fight, price;
    unsigned col;
  };
  static const std::vector<Fish> &kinds() {
    static const std::vector<Fish> f = {{"OLD BOOT", 1, 2, .1f, 0, 0x3a2c20},      {"FLOUNDER", 1, 5, .35f, 6, 0x8a7a50},      {"BLUEFISH", 3, 12, .7f, 5, 0x4a6a8a}, {"STRIPED BASS", 6, 38, .9f, 7, 0x9aa294},
                                        {"EEL", 1, 5, .6f, 8, 0x3a4030},            {"CATFISH", 4, 22, .6f, 4, 0x5a5048},        {"HUBCAP", 2, 4, .15f, 5, 0xb8bcc0},   {"STURGEON", 45, 160, 1.25f, 5, 0x6a6458}};
    return f;
  }
  struct {
    int st = 0, pier = 0, kind = 0;  // 1 the line is out, 2 a bite, 3 on the hook, 4 look at it
    float t = 0, wait = 0, far_ = 0, pull = 0, slack = 0, lb = 0, ph = 0;
    vec3 bob;
  } rod;
  void fish(const Input &in, float dt) {
    int near_ = -1;
    for (int i = 0; i < (int)piers().size(); i++) {
      gDash.blip(piers()[i].p, 0x6ac0f0, BI_FISH, false, piers()[i].name);
      if (len(flat(hero.p - piers()[i].p)) < 2.6f) near_ = i;
    }
    const auto cast_ = [&] {
      rod.st = 1;
      rod.t = 0;
      rod.wait = r.r(2.5f, 8) * (gEnv.rain > .3f ? .6f : 1.f);
      rod.far_ = r.r(9, 15);
      snd.play(SX_WHOOSH, .5f, 0, 1.4f);
    };
    if (!rod.st) {
      if (near_ >= 0 && hero.mode == PM_FOOT && hero.heat <= 0) {
        gDash.hint("[E] Fish here", .2f);
        if (in.hit[K_ACT]) {
          rod = {};
          rod.pier = near_;
          cast_();
        }
      }
      return;
    }
    const Pier &q = piers()[rod.pier];
    if (hero.mode != PM_FOOT || hero.dead || hero.busted || in.hit[K_ENTER] || len(flat(hero.p - q.p)) > 4) {
      rod.st = 0;
      return;
    }
    const vec3 f = yawDir(q.yaw), s{-f.z, 0, f.x};
    hero.p = damp(hero.p, vec3{q.p.x, hero.p.y, q.p.z}, 8, dt);
    hero.v = {0, 0, 0};
    hero.yaw = lerpAng(hero.yaw, q.yaw, 1 - expf(-9 * dt));
    player.jam = true;
    const float up = rod.st == 3 ? .22f * rod.pull : 0;
    player.jamR = hero.p + f * .34f + s * .10f + vec3{0, 1.06f + up, 0};
    player.jamL = hero.p + f * .56f - s * .04f + vec3{0, 1.24f + up, 0};
    rod.t += dt;
    rod.ph += dt;
    const float wy = waterY(q.p.x + f.x * (4 + rod.far_), q.p.z);
    const float side = rod.st == 3 ? sinf(rod.ph * 1.3f) * 2.2f * rod.pull : 0;
    rod.bob = vec3{q.p.x, wy + (rod.st == 2 ? -.18f - .1f * sinf(rod.t * 22) : .03f * sinf(rod.ph * 2.1f)), q.p.z} + f * (2.5f + rod.far_ * std::min(1.f, rod.st == 1 ? rod.t * 1.6f : 1.f)) + s * side;
    if (rod.st == 1 && rod.t < 1 / 1.6f) rod.bob.y += sinf(rod.t * 1.6f * PI) * 3.4f;
    if (rod.st == 1) {
      if (rod.t > .62f && rod.t - dt <= .62f) fx.splash(rod.bob, .3f), snd.play(SX_CURB, .2f, 0, 1.8f);
      gDash.hint("Wait for the float to go under. [F] stops", .2f);
      if (in.hit[K_ACT] && rod.t > .7f) cast_();
      if (rod.t > rod.wait) {
        rod.st = 2;
        rod.t = 0;
        snd.play(SX_SPLASH, .35f, 0, 1.4f);
        fx.splash(rod.bob, .4f);
      }
    } else if (rod.st == 2) {
      gDash.hint("[E] NOW!", .1f);
      if (in.hit[K_ACT]) {
        static const float odds[] = {.10f, .20f, .18f, .17f, .12f, .14f, .06f, .03f};
        float x = r.f();
        rod.kind = 0;
        while (rod.kind < 7 && x > odds[rod.kind]) x -= odds[rod.kind++];
        const Fish &k = kinds()[rod.kind];
        const float z = r.f();
        rod.lb = lerp(k.lo, k.hi, z * z);
        rod.st = 3;
        rod.t = rod.slack = 0;
        rod.pull = .4f;
        snd.play(SX_CLICK, .7f);
      } else if (rod.t > 1.1f) {
        gDash.hint("It got away with the bait", 2);
        cast_();
      }
    } else if (rod.st == 3) {
      const Fish &k = kinds()[rod.kind];
      const bool reel = in.down[K_ACT] || in.down[K_FIRE];
      const float run = std::max(0.f, sinf(rod.ph * 1.7f) + .6f * sinf(rod.ph * 3.1f + 1)) * k.fight;  // it runs, it rests
      rod.pull += ((reel ? .36f + .50f * run : -.80f + .20f * run)) * dt * (1 - .25f * power);
      rod.far_ += (reel ? -(2.3f - 1.1f * run) : .9f * run) * dt;
      if (reel && fmodf(rod.t, .14f) < dt) snd.play(SX_CLICK, .16f, 0, 2.1f);
      rod.slack = rod.pull <= .02f ? rod.slack + dt : 0;
      rod.pull = clampf(rod.pull, 0, 1.05f);
      if (rod.pull >= 1.02f || rod.slack > 1.6f || rod.far_ > 26) {
        gDash.say("GONE", rod.pull >= 1 ? "The line snapped" : "It shook the hook off", 0xff8a3a, 2);
        snd.play(SX_SWING, .6f, 0, 1.6f);
        cast_();
      } else if (rod.far_ < 1) {
        rod.st = 4;
        rod.t = 0;
        fishN++;
        const int oz = (int)(rod.lb * 16);
        const bool rec = oz > fishBest && rod.kind != 0 && rod.kind != 6;
        if (rec) fishBest = oz;
        const long pay = (long)(rod.lb * k.price);
        if (pay) places.pay(pay);
        calm(.35f);
        fx.splash(rod.bob, .8f);
        snd.play(SX_SPLASH, .6f);
        gDash.say(k.name, rod.kind == 0 ? "One size, one foot, no laces" : fmt("%.1f pounds%s. Sold for $%ld", rod.lb, rec ? ", your biggest" : "", pay), rec ? 0x62d884 : 0xffc020, 3);
        if (rod.lb > 15) post({"he pulled THAT out of the HUDSON", "somebody check that fish for a third eye", "dinner is served. not by me"}, (int)rod.lb * 3, true);
      }
    } else if (rod.t > 2.6f)
      cast_();
  }

  // ---- all of it ----
  void init() {
    for (auto &y : yards()) {
      auto pole = [&](vec3 c, vec3 h) { Places::solid(c, h, y.yaw); };
      pole(at(y, -.75f, 0, 1.6f), {.10f, 1.6f, .10f});
      pole(at(y, BAG_U, BAG_V, 1.25f), {.17f, .60f, .17f});
      pole(at(y, BAG_U - .9f, BAG_V, 1.4f), {.07f, 1.4f, .07f});
    }
    own = {player.look.topT, player.look.pants, player.look.top, true};
  }
  bool ui() const { return phone || finder; }
  void step(const Input &in, float dt) {
    gFinder = finder;
    openT += dt;
    if ((phone || finder) && (hero.dead || hero.busted || (police.hunted() && hero.hp < .3f))) phone = finder = false;
    flash = std::max(0.f, flash - dt * 2.5f);
    phoneA = damp(phoneA, phone ? 1.f : 0.f, 14, dt);
    if (phone && hero.mode == PM_FOOT) {
      const vec3 f = yawDir(hero.yaw), s{-f.z, 0, f.x};
      player.jam = true;
      player.jamL = hero.p + f * .12f - s * .24f + vec3{0, .92f, 0};
      player.jamR = hero.p + f * .30f + s * .08f + vec3{0, 1.28f, 0};
    }
    think(in, dt);
    gossip(dt);
    law(in, dt);
    bag(dt);
    hoops(in, dt);
    if (!ball.on) fish(in, dt);
    if (ride.first >= 0) {
      const auto &c = cars.v[ride.first];
      if (!c.on || c.gen != ride.second || hero.veh == ride.first) ride.first = -1;
      else gDash.blip(c.p, 0x62d884, BI_CAR, true, "From Murray");
    }
  }
  void draw(MB &b, const View &v) const {
    const mat4 X0 = b.X;
    for (auto &y : yards()) {
      if (len(y.p - v.eye) > 130) continue;
      b.X = mAt(y.p, y.yaw);  // x: out into the court
      b.st = S(0x3f5f7a, M_ASPHALT, .9f);
      b.quad({-1.2f, .012f, 7.6f}, {9.4f, .012f, 7.6f}, {9.4f, .012f, -7.6f}, {-1.2f, .012f, -7.6f});
      b.st = S(0xa8482f, M_ASPHALT, .9f);
      b.quad({-.6f, .017f, 2.2f}, {5.2f, .017f, 2.2f}, {5.2f, .017f, -2.2f}, {-.6f, .017f, -2.2f});
      b.st = S(0xf0ece2, M_PAINT, .8f);
      auto line = [&](float x0, float z0, float x1, float z1) {
        const vec2 d = norm(vec2{x1 - x0, z1 - z0}), n{-d.y * .045f, d.x * .045f};
        b.quad({x0 + n.x, .022f, z0 + n.y}, {x1 + n.x, .022f, z1 + n.y}, {x1 - n.x, .022f, z1 - n.y}, {x0 - n.x, .022f, z0 - n.y});
      };
      line(-.6f, 2.2f, 5.2f, 2.2f);
      line(5.2f, 2.2f, 5.2f, -2.2f);
      line(5.2f, -2.2f, -.6f, -2.2f);
      for (int i = 0; i < 20; i++) {
        const float a = -PI / 2 + PI * i / 20, e = a + PI / 20;
        line(BACK + cosf(a) * 6.2f, sinf(a) * 6.2f, BACK + cosf(e) * 6.2f, sinf(e) * 6.2f);
      }
      b.st = S(0x4a5258, M_METAL, .5f, 0, .8f);
      b.cyl({-.75f, 0, 0}, {-.75f, 3.3f, 0}, .09f, .08f, 10);
      b.cyl({-.75f, 3.25f, 0}, {.02f, 3.5f, 0}, .05f, .05f, 8);
      b.st = S(0xf2efe6, M_PLAIN, .5f);
      b.box({.05f, 3.42f, 0}, {.03f, .54f, .90f});
      b.st = S(0x1f7a6a, M_PLAIN, .5f);
      b.box({.085f, 3.32f, 0}, {.006f, .24f, .32f});
      b.st = S(0xf2efe6, M_PLAIN, .5f);
      b.box({.09f, 3.32f, 0}, {.007f, .20f, .28f});
      b.st = S(0xe8641c, M_METAL, .4f, .05f, .5f);
      for (int i = 0; i < 14; i++) {
        const float a = TAU * i / 14, e = TAU * (i + 1) / 14;
        b.cyl({BACK + cosf(a) * .23f, RIM, sinf(a) * .23f}, {BACK + cosf(e) * .23f, RIM, sinf(e) * .23f}, .012f, .012f, 5, false);
      }
      b.box({.2f, RIM, 0}, {.12f, .015f, .06f});
      b.st = S(0xe8e8e4, M_CLOTH, .9f);
      const float swish = ball.on && ball.scored && ball.t < 1.9f ? .06f * sinf(gTime * 30) : 0;
      for (int i = 0; i < 12; i++)
        for (int k = 0; k < 2; k++) {
          const float a = TAU * i / 12, e = TAU * (i + (k ? 1 : -1)) / 12;
          b.cyl({BACK + cosf(a) * .23f, RIM, sinf(a) * .23f}, {BACK + cosf(e) * .13f + swish, RIM - .42f, sinf(e) * .13f}, .004f, .004f, 3, false);
        }
      // the bag on its gallows
      b.st = S(0x3c4046, M_METAL, .5f, 0, .8f);
      const float bu = BAG_U, bv = BAG_V;
      b.cyl({bu - .9f, 0, bv}, {bu - .9f, 2.75f, bv}, .06f, .06f, 8);
      b.cyl({bu - .9f, 2.7f, bv}, {bu + .1f, 2.7f, bv}, .05f, .05f, 8);
      b.cyl({bu - .9f, 2.15f, bv}, {bu - .35f, 2.7f, bv}, .035f, .035f, 6);
      b.box({bu - .9f, .02f, bv}, {.4f, .02f, .4f});
      const vec3 f = yawDir(y.yaw), s{-f.z, 0, f.x}, lo{bu + dot(bagA, f), .72f + .5f * dot(bagA, bagA), bv + dot(bagA, s)}, top{bu, 2.7f, bv}, hi = lerp(top, lo, .32f);
      b.cyl(top, hi, .012f, .012f, 5, false);
      b.st = S(0x7a1f1c, M_CLOTH, .55f);
      b.cyl(hi, lo, .17f, .18f, 14);
      b.st = S(0xe8e2d2, M_CLOTH, .7f);
      b.cyl(lerp(hi, lo, .42f), lerp(hi, lo, .52f), .182f, .183f, 14, false);
      b.X = X0;
    }
    if (ball.on) {
      b.st = S(0xd06a24, M_CLOTH, .75f);
      b.ball(ball.p, {.12f, .12f, .12f}, 14, 9);
      b.st = S(0x1c1410, M_PLAIN, .8f);
      for (int i = 0; i < 16; i++) {
        const float a = TAU * i / 16, e = TAU * (i + 1) / 16, w = gTime * 5;
        const vec3 x{cosf(w), 0, sinf(w)}, z{0, 1, 0};
        b.cyl(ball.p + (x * cosf(a) + z * sinf(a)) * .121f, ball.p + (x * cosf(e) + z * sinf(e)) * .121f, .003f, .003f, 3, false);
      }
    }
    if (rod.st && hero.mode == PM_FOOT) {
      const Pier &q = piers()[rod.pier];
      const vec3 f = yawDir(q.yaw), a = player.jamR, d = norm(player.jamL - player.jamR), bend{0, -.9f * (rod.st == 3 ? rod.pull : .06f), 0};
      vec3 p = a - d * .25f;
      b.st = S(0x2a2420, M_PLAIN, .4f);
      for (int i = 1; i <= 8; i++) {
        const float u = i / 8.f;
        const vec3 e = a - d * .25f + d * (2.7f * u) + bend * (u * u);
        b.cyl(p, e, lerp(.014f, .004f, (i - 1) / 8.f), lerp(.014f, .004f, u), 6, false);
        p = e;
      }
      b.st = S(0xb0b4b8, M_METAL, .3f, 0, .9f);
      b.cyl(a + d * .12f - vec3{0, .07f, .03f}, a + d * .12f - vec3{0, .07f, -.03f}, .035f, .035f, 10);
      if (rod.st < 4) {
        b.st = S(0xe8ecf0, M_PLAIN, .4f, .15f);
        b.cyl(p, rod.bob + vec3{0, .08f, 0}, .0035f, .0035f, 3, false);
        b.st = S(0xe0301f, M_PLAIN, .4f);
        b.ball(rod.bob + vec3{0, .03f, 0}, {.05f, .05f, .05f}, 8, 6);
        b.st = S(0xf4f0e6, M_PLAIN, .4f);
        b.ball(rod.bob - vec3{0, .02f, 0}, {.045f, .045f, .045f}, 8, 6);
      } else {
        const Fish &k = kinds()[rod.kind];
        const float L = clampf(.12f + .065f * powf(rod.lb, .5f), .15f, .75f);
        const vec3 c = p - vec3{0, .25f + L, 0} + f * (.05f * sinf(rod.t * 9));
        b.st = S(0xe8ecf0, M_PLAIN, .4f, .15f);
        b.cyl(p, c + vec3{0, L, 0}, .0035f, .0035f, 3, false);
        b.st = S(k.col, M_METAL, .35f, 0, .25f);
        if (rod.kind == 0) {
          b.box(c + vec3{0, .05f, 0}, {.06f, .13f, .05f});
          b.box(c + vec3{.07f, -.10f, 0}, {.13f, .04f, .05f});
        } else if (rod.kind == 6)
          b.cyl(c - vec3{0, 0, .02f}, c + vec3{0, 0, .02f}, .19f, .17f, 16);
        else {
          b.ball(c, {L * .22f, L, L * .12f}, 12, 9);
          b.quad(c + vec3{0, -L * .85f, 0}, c + vec3{L * .32f, -L * 1.35f, 0}, c + vec3{0, -L * 1.18f, 0}, c + vec3{-L * .32f, -L * 1.35f, 0});
          b.quad(c + vec3{-L * .32f, -L * 1.35f, 0}, c + vec3{0, -L * 1.18f, 0}, c + vec3{L * .32f, -L * 1.35f, 0}, c + vec3{0, -L * .85f, 0});
        }
      }
    }
  }
  void paint(float dt) {
    (void)dt;
    const auto C = [](unsigned c, float a = 1) { return Ink::C(c, a); };
    if (meterA > .02f) {
      for (int i = 0; i < 7; i++) {
        const float k = 26.f * i;
        ink.box(k, k, ink.W - 2 * k, ink.H - 2 * k, 40, {0, 0, 0, 0}, {0, 0, 0, -1}, 27, C(0x1a4a8a, .30f * meterA * (1 - i / 7.f)));
      }
      const float x = ink.W * .5f - 90;
      ink.text(FN_CAPS, 13, ink.W * .5f, 124, C(0xcfe6ff, meterA), "FOCUS", 0);
      ink.box(x, 136, 180, 8, 4, C(0x101016, .7f * meterA));
      ink.box(x, 136, std::max(6.f, 180 * focus), 8, 4, C(0x6ac0ff, meterA));
    }
    if (finder) {
      const float m = 46, L = 44;
      for (float sx : {0.f, 1.f})
        for (float sy : {0.f, 1.f}) {
          const float x = sx ? ink.W - m : m, y = sy ? ink.H - m : m;
          ink.box(sx ? x - L : x, y - 1.5f, L, 3, 1, C(0xffffff, .9f));
          ink.box(x - 1.5f, sy ? y - L : y, 3, L, 1, C(0xffffff, .9f));
        }
      ink.ring(ink.W * .5f, ink.H * .5f, 17, 2, C(0xffffff, .7f));
      const float y = ink.H - 34;
      float x = ink.W * .5f - 130;
      x += (gPadUI ? ink.pads(x, y, "X", 14) : ink.keys(x, y, "SPACE", 14)) + 7;
      x += ink.text(FN_CAPS, 14, x, y, C(0xffffff), "Take the picture", -1) + 20;
      x += (gPadUI ? ink.pads(x, y, "Y", 14) : ink.keys(x, y, "F", 14)) + 7;
      ink.text(FN_CAPS, 14, x, y, C(0xffffff), "Put it away", -1);
    }
    if (flash > 0) ink.box(0, 0, ink.W, ink.H, 0, C(0xffffff, sat(flash * 1.1f)));
    if (phoneA > .02f) handset(C);
    else if (toastT < 5 && !feed.empty() && !finder && !hero.busted && !hero.dead) {
      const float a = sat(toastT * 4) * sat((5 - toastT) * 2), w = 292, x = ink.W - w - 28 + 40 * (1 - sat(toastT * 4)), y = hud.cornerY + 44;
      ink.box(x, y, w, 62, 9, C(0x15171d, .84f * a), {0, 0, 0, -1}, 1.5f, C(0x5ad0b0, .6f * a));
      ink.disc(x + 26, y + 31, 15, C(0x5ad0b0, a));
      ink.icon(IC_PHONE, x + 26, y + 31, 19, C(0x15171d, a));
      ink.text(FN_CAPS, 12, x + 50, y + 16, C(0x5ad0b0, a), feed[0].who + fmt("   %d likes", feed[0].likes), -1);
      wrap(feed[0].text, x + 50, y + 33, w - 60, 12.5f, C(0xf4f0e6, a), 2);
    }
    if (hero.heat > 0 && !phone && !finder && police.unseen > .5f && !hero.dead && !hero.busted) {
      static const char *shirt[] = {"BLUE T-SHIRT", "BLACK BAND SHIRT", "WHITE BAND SHIRT", "RED BAND SHIRT"};
      const std::string w = seen.fit ? fits()[seen.fit].name : shirt[seen.shirt & 3], c = seen.kind >= 0 ? VEH[seen.kind].name : "ON FOOT";
      const std::string t = "POLICE LOOK FOR: " + w + ", " + c;
      const float W_ = ink.width(FN_CAPS, 13, t) + 24, x = ink.W * .5f - W_ * .5f, y = 78;
      const bool fooled = changed() || (seen.gen && !(hero.riding() && hero.veh >= 0 && cars.v[hero.veh].gen == seen.gen));
      ink.box(x, y, W_, 26, 7, C(0x101016, .8f), {0, 0, 0, -1}, 1.5f, C(fooled ? 0x62d884 : 0xff6a5a, .7f));
      ink.text(FN_CAPS, 13, ink.W * .5f, y + 13, C(fooled ? 0x9af0b0 : 0xf4f0e6), t, 0);
    }
    if (ball.on) {
      const float x = ink.W * .5f, y = ink.H - 128;
      if (match.left > 0) {
        ink.box(x - 110, 104, 220, 54, 10, C(0x101016, .82f), {0, 0, 0, -1}, 2, C(0xff8a3a, .6f));
        ink.text(FN_CAPS, 26, x - 92, 131, C(0xf4f0e6), fmt("%d", (int)ceilf(match.left)), -1);
        ink.text(FN_CAPS, 26, x + 92, 131, C(0xffc020), fmt("%d PTS", match.pts), 1);
      }
      if (ball.held && ball.up > 0) {
        const vec3 ring = at(yards()[ball.yard], BACK, 0, RIM);
        const float L = len(flat(ring - hero.p)), best = clampf(.44f + L * .034f, .45f, .86f), w = .055f + .03f * power, k = 240;
        ink.box(x - k / 2 - 3, y - 3, k + 6, 22, 6, C(0x101016, .85f));
        ink.box(x - k / 2 + k * (best - w) / 1.12f, y, k * 2 * w / 1.12f, 16, 2, C(0x3ad06a));
        ink.box(x - k / 2 + k * ball.up / 1.12f - 2.5f, y - 5, 5, 26, 2, C(0xffffff));
      }
    }
    if (rod.st == 3) {
      const float x = ink.W * .5f, y = ink.H - 150, k = 300;
      ink.box(x - k / 2 - 16, y - 34, k + 32, 78, 10, C(0x101016, .86f), {0, 0, 0, -1}, 2, C(0x6ac0f0, .6f));
      ink.text(FN_CAPS, 14, x - k / 2, y - 16, C(0xf4f0e6), "LINE", -1);
      ink.text(FN_CAPS, 14, x + k / 2, y - 16, C(0xf4f0e6), fmt("%d FT", (int)(rod.far_ * 3.28f)), 1);
      ink.box(x - k / 2, y, k, 14, 4, C(0x2a2a34));
      ink.box(x - k / 2, y, std::max(4.f, k * sat(rod.pull)), 14, 4, C(rod.pull > .8f ? 0xff4a3a : rod.pull > .55f ? 0xffb030 : 0x3ad06a));
      ink.text(FN_BODY, 13, x, y + 30, C(0xf4f0e6, .85f), "Hold to reel in. Let go before the line turns red", 0);
    }
    if (bagT < 9 && !ball.on) {
      const float x = ink.W * .5f, y = ink.H - 150;
      ink.box(x - 120, y - 24, 240, 76, 10, C(0x101016, .82f), {0, 0, 0, -1}, 2, C(0xff8a3a, .55f));
      float px = x - 96;
      px += (gPadUI ? ink.pads(px, y, bagKey ? "RB" : "B", 20) : ink.keys(px, y, bagKey ? "K" : "J", 20)) + 12;
      ink.text(FN_CAPS, 22, px, y, C(0xffc020), bagKey ? "KICK" : "PUNCH", -1);
      ink.text(FN_CAPS, 18, x + 100, y, C(0xf4f0e6), fmt("x%d", bagRun), 1);
      ink.box(x - 100, y + 30, 200, 9, 4, C(0x2a2a34));
      ink.box(x - 100, y + 30, std::max(5.f, 200 * power), 9, 4, C(0x62d884));
    }
  }
  static float wrap(const std::string &s, float x, float y, float w, float sz, vec4 c, int most) {
    std::string l, word;
    int n = 0;
    auto put = [&] {
      if (!l.empty() && n < most) ink.text(FN_BODY, sz, x, y, c, l, -1), y += sz * 1.3f, n++;
      l.clear();
    };
    for (size_t i = 0; i <= s.size(); i++) {
      if (i < s.size() && s[i] != ' ') {
        word += s[i];
        continue;
      }
      if (!l.empty() && ink.width(FN_BODY, sz, l + " " + word) > w) put();
      l += (l.empty() ? "" : " ") + word;
      word.clear();
    }
    put();
    return y;
  }
  template <class F>
  void handset(F &&C) const {
    const float w = 268, h = 470, x = ink.W - w - 40, y = ink.H - (h + 26) * phoneA;
    ink.box(x - 13, y - 34, w + 26, h + 90, 30, C(0x23262e), C(0x14161b), 2, C(0x4a4f5a));
    ink.box(x + w * .5f - 26, y - 22, 52, 5, 2.5f, C(0x0c0d10));
    ink.box(x, y, w, h - 34, 6, C(0x0e2a2a), C(0x123a34));
    ink.box(x, y, w, 26, 6, C(0x0a1c1c, .9f));
    ink.text(FN_CAPS, 12, x + 10, y + 13, C(0x9ae8d0), "STOOPLINE", -1);
    ink.text(FN_CAPS, 12, x + w - 10, y + 13, C(0x9ae8d0), fmt("%d:%02d", (int)gEnv.hour, (int)(fmodf(gEnv.hour, 1.f) * 60)), 1);
    static const char *head[] = {"", "MESSAGE BOARD", "CALLS", "CLOTHES"};
    float yy = y + 36;
    if (app) ink.text(FN_CAPS, 17, x + 12, yy + 10, C(0xffc020), head[app], -1), yy += 28;
    if (app == 1) {
      ink.text(FN_CAPS, 13, x + 12, yy + 6, C(0xf4f0e6), commas(fans) + " FOLLOWERS", -1);
      yy += 22;
      if (feed.empty()) wrap("Nothing about you yet. Go and do something.", x + 12, yy + 14, w - 24, 13, C(0xf4f0e6, .8f), 3);
      for (size_t i = 0; i < feed.size() && yy < y + h - 100; i++) {
        ink.box(x + 7, yy, w - 14, 60, 6, C(0x07191a, .75f));
        ink.text(FN_CAPS, 12, x + 15, yy + 13, C(0x5ad0b0), feed[i].who, -1);
        ink.icon(IC_HEART, x + w - 50, yy + 13, 12, C(0xff6a6a));
        ink.text(FN_CAPS, 11, x + w - 14, yy + 13, C(0xf4f0e6, .8f), fmt("%d", feed[i].likes), 1);
        wrap(feed[i].text, x + 15, yy + 30, w - 32, 12.5f, C(0xf4f0e6), 2);
        yy += 65;
      }
    } else {
      const auto q = rows();
      static const int ic[] = {IC_SMILE, IC_TAPE, IC_PHONE, IC_SHIELD, IC_RAMP}, cl[] = {IC_CAR, IC_JOB, IC_CROSS};
      for (int i = 0; i < (int)q.size(); i++) {
        const bool on = i == sel;
        ink.box(x + 7, yy, w - 14, 54, 7, on ? C(0xffc020, .95f) : C(0x07191a, .75f));
        const vec4 c = on ? C(0x14141a) : C(0xf4f0e6);
        ink.icon(app == 0 ? ic[i] : app == 2 ? cl[i] : IC_SMILE, x + 32, yy + 27, 25, c);
        ink.text(FN_CAPS, 14, x + 56, yy + 19, c, q[i].first, -1);
        ink.text(FN_BODY, 12, x + 56, yy + 38, on ? C(0x14141a, .8f) : C(0xf4f0e6, .6f), q[i].second, -1);
        yy += 59;
      }
      if (app == 0) {
        ink.text(FN_CAPS, 12, x + 14, yy + 16, C(0x9ae8d0), "STRENGTH", -1);
        ink.box(x + 90, yy + 11, w - 104, 9, 4, C(0x07191a));
        ink.box(x + 90, yy + 11, std::max(5.f, (w - 104) * power), 9, 4, C(0x62d884));
        ink.text(FN_CAPS, 12, x + 14, yy + 36, C(0x9ae8d0), "FOCUS", -1);
        ink.box(x + 90, yy + 31, w - 104, 9, 4, C(0x07191a));
        ink.box(x + 90, yy + 31, std::max(5.f, (w - 104) * focus), 9, 4, C(0x6ac0ff));
      }
      if (app == 2) ink.text(FN_CAPS, 14, x + 14, yy + 18, C(0x9ae8d0), "YOU HAVE $" + commas(hero.cash), -1);
    }
    float px = x + 6;
    const float py = y + h - 14;
    auto tip = [&](const char *k, const char *pk, const char *t) {
      px += (gPadUI ? ink.pads(px, py, pk, 11.5f) : ink.keys(px, py, k, 11.5f)) + 5;
      px += ink.text(FN_CAPS, 11.5f, px, py, C(0xf4f0e6), t, -1) + 11;
    };
    if (app != 1) tip("W S", "LS", "Choose"), tip("E", "A", "Take");
    tip("F", "B", app ? "Back" : "Away");
  }
};
static Town town;
