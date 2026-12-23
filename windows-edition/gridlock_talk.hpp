// People who talk. Voices gives every line in a speech bubble a real voice, at the place of whoever says it. Talk lets the player chat with them: they make a
// remark or he does, he answers kindly or not, and it ends with a present, a parting word or a fist. Couples can be overheard.
#pragma once
#include "gridlock_lines.hpp"

struct Voices {
  using Persona = gridvoice::Persona;
  struct Line {
    bool on = false, ready = false, sent = false, ragged = false;
    int who = -1, id = 0;  // who: his number in life.npc; YOU and AIR below
    uint32_t job = 0;
    const char *say = nullptr;
    float t = 0, dur = 0, loud = 1;
    std::vector<float> w;
  } line[Mixer::TALKERS];  // place 0 belongs to the player
  enum { YOU = -1, AIR = -2 };
  struct Seen {
    int id = -1;
    const char *say = nullptr;
    float t = 0;
  } seen[NPC_ALL];
  bool want = true;
  bool listening = false;  // the sound is being played or recorded: the audio thread hands the places back
  long said = 0, late = 0;

  static uint32_t mixed(uint32_t x) {
    x ^= x >> 16, x *= 0x7feb352dU, x ^= x >> 15, x *= 0x846ca68bU;
    return x ^ x >> 16;
  }
  // The same person always sounds the same, and hardly two in a street sound alike.
  static Persona persona(const Look &k, int id, bool jog = false) {
    Persona p = gridvoice::someone(mixed((uint32_t)id * 2654435761u + 77), k.fem);
    p.size *= clampf(1 / std::max(.8f, k.scale), .98f, 1.04f);
    const float grey = std::min(k.hair.x, std::min(k.hair.y, k.hair.z));
    if (grey > .5f && k.hair.x - k.hair.z < .12f) p.rate -= 1;  // grey hair takes its time
    if (jog) p.rate += 1;
    return p;
  }
  static Persona you() {
    Persona p;
    p.voice = 1;
    p.pitch = 2;
    p.size = 1.07f;
    p.tape = "you";
    return p;
  }
  // Whose recordings a name in the subtitles stands for.
  static std::string tapeOf(const std::string &who) { return gridTape(who); }
  // The subtitle at the bottom of the screen is spoken as well: the people of the story, passengers, the police radio.
  const void *subtitle = nullptr;
  int subNo = 0, air = -1;
  std::string subText;
  void subtitles() {
    const auto *l = gDash.line.empty() ? nullptr : &gDash.line.front();
    if (l && l->no == subNo) return;
    if (air >= 0 && line[air].on && line[air].who == AIR) cut(air);
    air = -1;
    subNo = l ? l->no : 0;
    if (!l || !live()) return;
    const std::string tape = tapeOf(l->who);
    subText = l->voice.empty() ? l->text : l->voice;
    if (gridvoice::engine.length(tape, subText) <= 0) return;
    Persona p;
    p.tape = tape;
    p.radio = tape == "dispatch" || tape == "radio" || tape == "air 4";
    int k = -1;
    for (int i = 1; i < Mixer::TALKERS && k < 0; i++)
      if (!line[i].on && snd.talker[i].st != 1) k = i;
    if (k < 0) {
      cut(1);
      subNo = -1;  // again with the next picture, when the place is free
      return;
    }
    Line &q = line[k];
    q = Line();
    q.on = true;
    q.who = AIR;
    q.loud = p.radio ? .62f : 1.f;
    q.say = "";
    q.job = gridvoice::engine.ask(subText, p);
    air = k;
    said++;
  }
  static float loudness(const char *s) {
    int up = 0, n = 0;
    for (const char *c = s; *c; c++) n += isalpha((unsigned char)*c) != 0, up += isupper((unsigned char)*c) != 0;
    return n > 3 && up * 2 > n ? 1.5f : strchr(s, '!') ? 1.22f : 1.f;
  }
  bool live() const { return want && gridvoice::engine.state == 1; }
  int busy() const {
    int n = 0;
    for (auto &l : line) n += l.on;
    return n;
  }
  bool speaking(int who) const {
    for (auto &l : line)
      if (l.on && l.who == who) return true;
    return false;
  }
  void cut(int k) {
    line[k].on = false;
    if (snd.talker[k].st == 1) snd.talker[k].cut = true;
  }
  void hush() {
    for (int k = 0; k < Mixer::TALKERS; k++) cut(k);
  }
  bool speak(int who, const char *say, Persona p, float loud = 1) {
    if (!live()) return false;
    int k = who == YOU ? 0 : -1;
    for (int i = 1; i < Mixer::TALKERS && k < 0; i++)
      if (!line[i].on && snd.talker[i].st != 1) k = i;
    if (k < 0) return false;
    if (k == 0) cut(0);
    const float shout = loudness(say);
    if (shout > 1.1f) p.pitch += shout > 1.4f ? 2 : 1, p.rate += shout > 1.4f;
    Line &l = line[k];
    l = Line();
    l.on = true;
    l.who = who;
    l.id = who >= 0 ? life.npc[who].id : 0;
    l.ragged = who >= 0 && life.npc[who].rag >= 0;
    l.say = say;
    l.loud = loud * shout;
    l.job = gridvoice::engine.ask(say, p);
    said++;
    return true;
  }
  void step(float dt) {
    gVoiced = live();
    listening = snd.audioRun || recording;
    uint32_t id;
    std::vector<float> w;
    while (gridvoice::engine.fetch(id, w))
      for (auto &l : line)
        if (l.on && l.job == id && !l.ready) {
          if (w.empty()) {
            l.on = false;
            break;
          }
          l.dur = w.size() / Mixer::SR;
          l.w = std::move(w);
          l.ready = true;
          l.t = 0;
          if (l.who >= 0) {  // the bubble stays as long as the words
            auto &n = life.npc[l.who];
            if (n.id == l.id && n.say == l.say) n.sayT = seen[l.who].t = std::max(n.sayT, l.dur + .25f);
            n.voice = l.dur;
          }
          break;
        }
    for (int k = 0; k < Mixer::TALKERS; k++) {
      Line &l = line[k];
      auto &t = snd.talker[k];
      if (t.st == 2 || (t.st == 1 && !listening && (!l.on || l.t > l.dur))) {
        t.st = 0;
        if (l.on && l.sent) l.on = false;
      }
      if (!l.on) continue;
      l.t += dt;
      if (l.who >= 0) {
        const auto &n = life.npc[l.who];
        if (!n.on || n.id != l.id || n.say != l.say || n.sayT <= 0 || n.hp <= 0 || (n.rag >= 0 && !l.ragged)) {
          cut(k);
          if (n.id == l.id) life.npc[l.who].voice = 0;
          continue;
        }
      }
      if (!l.ready) {
        if (l.t > 1.5f) l.on = false, late++;
        continue;
      }
      if (!l.sent && t.st == 0) {
        t.w = std::move(l.w);
        t.at = 0;
        t.gl = t.gr = 0;
        t.begun = false;
        t.cut = false;
        t.close = l.who < 0;
        l.sent = true;
        l.t = 0;
        place(l, t);
        t.st = 1;
      }
    }
    subtitles();
    if (!gVoiced) return;
    // whatever anybody says in a bubble is heard as well
    for (int i = 0; i < NPC_ALL; i++) {
      const auto &n = life.npc[i];
      Seen &s = seen[i];
      if (!n.on || !n.say || n.sayT <= 0) {
        s.say = nullptr;
        s.t = 0;
        continue;
      }
      const bool fresh = s.id != n.id || s.say != n.say || n.sayT > s.t + .3f;
      s = {n.id, n.say, n.sayT};
      if (!fresh) continue;
      for (int k = 1; k < Mixer::TALKERS; k++)
        if (line[k].on && line[k].who == i) cut(k);
      const float d = len(n.p - hero.p);
      const bool first = i == partner;
      if (!first && (d > 26 || busy() >= (loudness(n.say) > 1.1f ? 5 : 3) || (partner >= 0 && d > 2.5f && loudness(n.say) < 1.1f && busy() > 0))) continue;
      speak(i, n.say, persona(n.look, n.id, i < NPC_N && life.npc[i].jog), 1);
    }
  }
  int partner = -1;  // the one the player is talking with: he is always heard
  bool recording = false;

  // Where it is heard: from the speaker's side, softer with distance. The player's own ears count more than the camera behind him.
  void place(const Line &l, Mixer::Talker &t) const {
    float g = .95f, pn = 0, rev = .05f;
    if (l.who == AIR) g = l.loud, rev = .03f;
    if (l.who >= 0) {
      const vec3 p = life.npc[l.who].p + vec3{0, 1.6f, 0};
      const float d = lerp(len(p - ears.eye), len(p - (hero.p + vec3{0, 1.5f, 0})), .72f);
      g = l.loud * 1.12f / (1 + d * d / (5.2f * 5.2f));
      if (l.who == partner) g = std::max(g, .85f * l.loud);
      if (l.who != partner && ears.hidden(p) > 0) g *= .45f;
      pn = ears.pan(p, 1.5f) * (l.who == partner ? .5f : 1.f);
      rev = clampf(.05f + d * .014f, .05f, .3f);
    }
    t.l = g * (pn > 0 ? 1 - .75f * pn : 1);
    t.r = g * (pn < 0 ? 1 + .75f * pn : 1);
    t.rev = rev;
  }
  void hear(bool still) {  // once a picture
    snd.talkHold = still;
    snd.talkDuck = (partner >= 0 && busy()) || (air >= 0 && line[air].on) ? 1.f : 0.f;
    for (int k = 0; k < Mixer::TALKERS; k++)
      if (line[k].on && line[k].sent) place(line[k], snd.talker[k]);
  }
};
static Voices voices_;
static bool gVoiced_() { return gVoiced; }
static bool gVoicedNear(int i) {
  for (auto &l : voices_.line)
    if (l.on && l.who >= 0 && (l.who == i || (i >= 0 && i < NPC_ALL && len(life.npc[l.who].p - life.npc[i].p) < 2.2f))) return true;
  return false;
}

struct Talk {
  enum Stage { NOBODY, BEGIN, MORE, ROW };                 // what the player can say next
  enum Turn { REST, ANSWER, YOU, THEM };                   // ANSWER: it is up to him
  int who = -1, id = 0, near_ = -1, stage = NOBODY, turn = REST, cur = -1, row = 0, gift = 0;
  bool engaged = false, rude = false, bye = false, fight = false;
  float t = 0, wait = 0, openT = 6, gossipT = 8, showA = 0;
  const char *mine[2] = {}, *reply = nullptr, *words = nullptr;              // his two lines, and what they will answer
  std::string tip;                                         // an answer made up on the spot
  int lately[24] = {}, latelyAt = 0, metAt = 0, met[8] = {};
  Rng r{4711};
  int talks = 0, kind_ = 0, rudes = 0, fights = 0, gifts = 0;
  Talk() {
    for (int &q : lately) q = -1;
  }

  bool on() const { return stage != NOBODY; }
  bool offers() const { return turn == ANSWER || (stage == NOBODY && near_ >= 0); }  // E and T mean something
  static bool canSpeak() {
    return !hero.dead && !hero.busted && (hero.mode == PM_FOOT || (hero.mode == PM_BOARD && sk8.st == SK_GROUND && len(hero.v) < 1.6f)) && !gHandsUp;
  }
  static bool taken() {  // E already has another meaning here
    const std::string &s = gDash.tip;
    return gDash.tipT > 0 && (s.find("[E]") != std::string::npos || s.compare(0, 2, "E:") == 0 || s.compare(0, 2, "T:") == 0 || s.find("[T]") != std::string::npos);
  }
  static bool fine(int i) {
    const auto &n = life.npc[i];
    if (!Life::up(n) || Life::upset(n) || n.puppet || n.vendor || n.hp < .5f || n.stun > 0 || n.car >= 0 || n.dread > 0 || Mayhem::out(i) || i == town.caller.slot) return false;
    return !(n.mode == Life::M_WALK && n.link >= 0 && life.at(n.link).kind == WalkNet::CROSS) && fabsf(n.p.y - hero.p.y) < 1.2f;
  }
  int situation(int i) const {
    const auto &n = life.npc[i];
    const int ds = n.link >= 0 ? life.at(n.link).kind : WalkNet::SIDE;
    int w = 0;
    auto is = [&](bool q, int bit) { w |= q ? bit : 0; };
    is(n.tourist, WN_TOURIST);
    is(n.jog, WN_JOG);
    is(n.kit & KT_DOG, WN_DOG);
    is(n.kit & KT_PRAM, WN_PRAM);
    is(n.mode == Life::M_SIT, WN_SIT);
    is(n.look.topT == 4 || n.look.bag == 3, WN_BIZ);
    is(n.hold == HD_CALL, WN_PHONE);
    is(n.hold == HD_PAPER, WN_PAPER);
    is(n.hold == HD_SMOKE, WN_SMOKE);
    is(n.hold == HD_HAIL, WN_HAIL);
    is(n.act == Life::AC_DANCE, WN_DANCE);
    is(n.look.hold == 2, WN_COFFEE);
    is(n.fan, WN_FAN);
    is(n.mate >= 0 || (n.mode == Life::M_SIT && n.pal >= 0), WN_PAIR);
    is(gEnv.snow > .25f, WN_SNOW);
    is(gEnv.rain > .3f && gEnv.snow <= .25f, WN_RAIN);
    is(gEnv.night() > .6f, WN_NIGHT);
    is(gEnv.hour > 6 && gEnv.hour < 10.5f, WN_MORNING);
    is(gEnv.rain < .05f && gEnv.fog < .3f && gEnv.hour > 9 && gEnv.hour < 18 && gEnv.snow <= .05f, WN_SUN);
    is(ds == WalkNet::PATH || ds == WalkNet::DRIVE, WN_PARK);
    is(ds == WalkNet::TOWN, WN_JERSEY);
    is(ds == WalkNet::DECK, WN_BRIDGE);
    is(hero.mode == PM_BOARD || player.board, WN_BOARD);
    is(hero.heat > .5f, WN_WANTED);
    is(hero.hp < .45f, WN_HURT);
    is(town.fans > 400, WN_FAME);
    is(gShirt > 0, WN_BIJAN);
    is(hero.cash > 5000, WN_RICH);
    is(hero.mode == PM_FOOT && isGun(hero.weapon), WN_GUN);
    return w;
  }
  static int bits(int w) {
    int n = 0;
    for (; w; w &= w - 1) n++;
    return n;
  }
  // Something that fits him, the hour and the player, and that has not been said lately.
  int choose(int i, bool they) {
    const int w = situation(i), grave = w & (WN_WANTED | WN_GUN | WN_HURT);
    float sum = 0;
    int pick = -1;
    for (int k = 0; k < CHATS_N; k++) {
      const Chat &c = CHATS[k];
      if ((c.open != nullptr) != they || (c.when & ~w)) continue;
      float q = 1 + 3.5f * bits(c.when);
      if (c.when == WN_SUN || c.when == WN_MORNING || c.when == WN_RICH || c.when == WN_BOARD || c.when == WN_NIGHT) q = 2;  // these fit nearly everybody
      if (grave) q *= c.when & grave ? 6.f : .3f;
      if ((w & (WN_PHONE | WN_JOG)) && !(c.when & (WN_PHONE | WN_JOG))) q *= .15f;
      for (int o : lately)
        if (o == k) q *= .02f;
      sum += q;
      if (r.f() * sum < q) pick = k;
    }
    if (pick >= 0) lately[latelyAt++ % 24] = pick;
    return pick;
  }
  void say(int i, const char *s) {
    auto &n = life.npc[i];
    n.say = s;
    n.sayT = 1.6f + .045f * (float)strlen(s);
    life.hushT = std::max(life.hushT, 5.f);
  }
  void end() {
    if (who >= 0 && life.npc[who].id == id) met[metAt++ & 7] = id;
    who = near_ = -1;
    stage = NOBODY;
    turn = REST;
    engaged = rude = bye = fight = false;
    mine[0] = mine[1] = reply = nullptr;
    openT = r.r(9, 22);
    voices_.partner = gPartner = -1;
  }
  bool known(int n) const {
    for (int q : met)
      if (q == n && n) return true;
    return false;
  }
  void take(int i, int chat, int st) {
    who = i;
    id = life.npc[i].id;
    cur = chat;
    stage = st;
    engaged = rude = bye = fight = false;
    gift = 0;
    t = wait = 0;
    voices_.partner = gPartner = i;
  }
  void offer() {
    const Chat &c = CHATS[cur];
    turn = ANSWER;
    t = 0;
    if (stage == BEGIN) mine[0] = c.nice, mine[1] = c.rude;
    if (stage == MORE) mine[0] = c.nice2, mine[1] = c.rude2;
    if (stage == ROW) {
      row = r.i(64);
      mine[0] = SORRY[row % 8].you;
      mine[1] = PUSH[row / 8].you;
    }
  }
  // k 0: friendly, 1: not
  void pick(int k) {
    const Chat &c = CHATS[cur];
    auto &n = life.npc[who];
    engaged = true;
    reply = nullptr;
    bye = false;
    if (stage == BEGIN) reply = k ? c.rudeA : c.niceA;
    if (stage == MORE) reply = k ? c.rude2A : c.nice2A;
    if (stage == ROW) reply = k ? PUSH[row / 8].them : SORRY[row % 8].them;
    const int was_ = stage;
    if (k)
      rudes++;
    else
      kind_++;
    if (!k && was_ == ROW) rude = false, bye = true;
    if (!k && was_ == BEGIN) {
      if (c.nice2)
        stage = MORE;
      else
        bye = true, gift = c.gift;
    }
    if (!k && was_ == MORE) bye = true, gift = c.gift;
    if (k && was_ != ROW) stage = ROW, rude = true;
    if (k && was_ == ROW) {
      bye = true;
      const bool armed = hero.mode == PM_FOOT && isGun(hero.weapon);
      fight = n.guts > (armed ? .97f : .60f) && !(n.kit & (KT_PRAM | KT_DOG)) && hero.mode == PM_FOOT;
      if (fight) reply = FIGHTING[r.i(6)];
    }
    talkAs(mine[k]);
  }
  void talkAs(const char *s) {
    const float guess = 1.0f + .052f * (float)strlen(s);
    words = s;  // shown by paint(): the story's own subtitles are left alone
    voices_.speak(Voices::YOU, s, Voices::you(), 1);
    turn = YOU;
    t = 0;
    wait = guess;
  }
  bool quiet(int i) const { return !voices_.speaking(i); }

  // ---- presents ----
  void give() {
    auto &n = life.npc[who];
    if (!gift) return;
    if (gift != GF_TIP && r.chance(.35f)) return;
    gifts++;
    switch (gift) {
      case GF_CASH: {
        const int m = 5 + 5 * r.i(4);
        hero.cash += m;
        snd.play(SX_CASH, .6f);
        gDash.hint(fmt("They gave you $%d", m), 3);
      } break;
      case GF_FOOD:
        hero.hp = std::min(1.f, hero.hp + .3f);
        snd.play(SX_CATCH, .5f);
        gDash.hint("That helped. You feel better", 3);
        break;
      case GF_FANS:
        town.fans += 6 + r.i(12);
        gDash.hint("They will tell their friends about you", 3);
        break;
      case GF_FOCUS:
        town.focus = sat(town.focus + .2f);
        gDash.hint("That cleared your head. More focus", 3);
        break;
      case GF_TIP: {  // the nearest place he may not know, on the map
        std::vector<Blip> b;
        gStreetMarks(b);
        const Blip *best = nullptr;
        float bd = 1e9f;
        for (auto &q : b) {
          const float d = len(flat(q.p - hero.p));
          if (d > 60 && d < bd) bd = d, best = &q;
        }
        if (!best) break;
        if (!gDash.pinOn && !gDash.goalOn) gDash.pinOn = true, gDash.pin = best->p;
        gDash.hint(std::string("On your map: ") + (best->name ? best->name : "a good place"), 5);
      } break;
    }
    (void)n;
  }

  // ---- once a tick ----
  void step(const Input &in, float dt) {
    t += dt;
    openT -= dt;
    couples(dt);
    const bool room = canSpeak() && !shops.ui() && !town.ui() && !ramps.on && !town.ball.on && !town.rod.st && !spots.busy();
    if (stage == NOBODY) {
      idle(in, dt, room);
      return;
    }
    auto &n = life.npc[who];
    const float d = len(n.p - hero.p);
    if (!n.on || n.id != id || !Life::up(n) || (Life::upset(n) && turn != THEM) || !room || d > (engaged ? 6.f : 8.f)) {
      if (turn == THEM && n.on && n.id == id && bye) give();
      end();
      return;
    }
    if (engaged) {
      n.chat = .4f;
      if (n.hold == HD_CALL && n.act == Life::AC_CALL) n.hold = HD_NONE;
      if (n.mate >= 0 && len(life.npc[n.mate].p - n.p) < 4 && fine(n.mate)) life.npc[n.mate].chat = .4f;
      if (hero.mode == PM_FOOT && len(flat(hero.v)) < .4f) hero.yaw = lerpAng(hero.yaw, Life::toYaw(flat(n.p - hero.p)), 1 - expf(-7 * dt));
    }
    switch (turn) {
      case ANSWER:
        if (taken()) break;
        if (in.hit[K_ACT])
          pick(0);
        else if (in.hit[K_T])
          pick(1);
        else if (t > (engaged ? 9.f : 7.f)) {
          if (engaged && !rude) say(who, WAITED[r.i(5)]);
          end();
        }
        break;
      case YOU:
        if ((t > .5f && quiet(Voices::YOU) && gVoiced) || t > (gVoiced ? 9.f : wait)) {
          if (wait < 90) wait = 100, t = 9.0f - (gVoiced ? .22f : 0);  // a breath before the answer
          if (t < 9) break;
          say(who, reply);
          if (rude) n.react = std::max(n.react, .5f);
          turn = THEM;
          t = 0;
        }
        break;
      case THEM:
        if (t < .6f || !quiet(who) || (!gVoiced && n.sayT > .2f)) break;
        if (!bye) {
          offer();
          break;
        }
        talks++;
        if (fight) {
          fights++;
          const int k = who;
          end();
          life.npc[k].chat = 0;
          life.npc[k].guts = std::max(life.npc[k].guts, .99f);
          life.provoke(k, hero.p);
        } else {
          const bool cross = rude;
          give();
          n.stopT = 25;
          if (cross) n.want = std::max(n.want, 1.7f);  // off with him
          end();
        }
        break;
      default:
        end();
    }
  }
  void idle(const Input &in, float dt, bool room) {
    (void)dt;
    near_ = -1;
    if (!room || taken()) return;
    const float sp = len(flat(hero.v));
    const vec3 f = yawDir(hero.yaw), eye = yawDir(mcam.yaw);
    float best = 1e9f;
    for (int i = 0; i < NPC_N && sp < 2.6f; i++) {
      const auto &n = life.npc[i];
      if (!n.on) continue;
      const vec3 to = flat(n.p - hero.p);
      const float d = len(to);
      if (d > 3.1f || d < .2f || !fine(i)) continue;
      const float a = std::max(dot(to / d, f), dot(to / d, eye));
      if (a < .35f || (known(n.id) && a < .9f)) continue;
      const float q = d * (1.8f - a);
      if (q < best) best = q, near_ = i;
    }
    if (near_ >= 0 && (in.hit[K_ACT] || in.hit[K_T])) {
      const int i = near_, c = choose(i, false);
      if (c < 0) return;
      take(i, c, BEGIN);
      mine[0] = CHATS[c].nice;
      mine[1] = CHATS[c].rude;
      pick(in.hit[K_ACT] ? 0 : 1);
      return;
    }
    // now and then somebody starts by himself
    if (openT > 0 || !gDash.line.empty()) return;
    openT = 1.2f;
    int k = -1;
    best = 1e9f;
    for (int i = 0; i < NPC_N; i++) {
      const auto &n = life.npc[i];
      if (!n.on || n.sayT > 0 || known(n.id)) continue;
      const vec3 to = flat(n.p - hero.p);
      const float d = len(to);
      if (d > 5.5f || d < .7f || !fine(i) || dot(to / d, eye) < .25f || (n.jog && sp > 1)) continue;
      if (n.sp > .3f && dot(flat(n.v), to) > .4f && d > 2.5f) continue;  // walking away
      if (!W.clear(n.p + vec3{0, 1.5f, 0}, hero.p + vec3{0, 1.4f, 0})) continue;
      if (d < best) best = d, k = i;
    }
    if (k >= 0) hello(k, choose(k, true));
  }
  void hello(int k, int c) {
    if (c < 0) return;
    take(k, c, BEGIN);
    say(k, CHATS[c].open);
    life.look(life.npc[k], hero.p + vec3{0, 1.5f, 0}, 4);
    offer();
  }

  // ---- couples ----
  struct {
    int a = -1, b = -1, ia = 0, ib = 0, k = 0, i = 0;
    float t = 0;
  } duo;
  int duoLast = -1;
  void couples(float dt) {
    if (duo.a >= 0) {
      auto &x = life.npc[duo.a], &y = life.npc[duo.b];
      if (!x.on || !y.on || x.id != duo.ia || y.id != duo.ib || !Life::up(x) || !Life::up(y) || Life::upset(x) || Life::upset(y) || len(x.p - y.p) > 4 || len(x.p - hero.p) > 20 ||
          who == duo.a || who == duo.b) {
        duo.a = -1;
        gossipT = r.r(6, 14);
        return;
      }
      life.hushT = std::max(life.hushT, 2.f);
      duo.t -= dt;
      const int was_ = duo.i & 1 ? duo.a : duo.b;  // who spoke last
      if (duo.t > 0 || (duo.i && (gVoiced ? !quiet(was_) : life.npc[was_].sayT > .3f))) return;
      const char *s = GOSSIP[duo.k][duo.i];
      if (!s) {
        duo.a = -1;
        gossipT = r.r(10, 24);
        return;
      }
      auto &n = duo.i & 1 ? y : x;
      n.say = s;
      n.sayT = 1.6f + .045f * (float)strlen(s);
      duo.i++;
      duo.t = .55f;
      return;
    }
    if ((gossipT -= dt) > 0 || who >= 0) return;
    gossipT = 1.5f;
    for (int k = 0, i0 = r.i(NPC_N); k < NPC_N; k++) {
      const int i = (i0 + k) % NPC_N;
      const auto &n = life.npc[i];
      if (!n.on || n.puppet || n.sayT > 0 || !Life::up(n) || Life::upset(n)) continue;
      const int m = n.mate >= 0 ? n.mate : n.mode == Life::M_SIT ? n.pal : -1;
      if (m < 0 || m >= NPC_N || !life.npc[m].on || !Life::up(life.npc[m]) || Life::upset(life.npc[m]) || len(life.npc[m].p - n.p) > 3 || len(n.p - hero.p) > 13) continue;
      int g = r.i(GOSSIP_N);
      if (g == duoLast) g = (g + 1) % GOSSIP_N;
      duoLast = g;
      duo = {i, m, n.id, life.npc[m].id, g, 0, 0};
      return;
    }
  }

  // ---- what is on the screen ----
  void paint() {
    const auto C = [](unsigned c, float a = 1) { return Ink::C(c, a); };
    const bool ask = turn == ANSWER && !taken();
    if (turn == YOU && words) {
      const float w = ink.width(FN_BODY, 21, words) + ink.width(FN_CAPS, 19, "DEX:") + 9, x = ink.W * .5f - w * .5f, y = ink.H - 158, a = sat(t * 9);
      ink.shade(x - 22, y - 17, w + 44, 34, 16, 14, C(Ink::NIGHT, .6f * a));
      ink.text(FN_CAPS, 19, x, y, C(Ink::CAB, a), "DEX:", -1, Hud::ol(2));
      ink.text(FN_BODY, 21, x + w, y, C(0xffffff, a), words, 1, Hud::ol(2));
    }
    showA = damp(showA, ask || (stage == NOBODY && near_ >= 0) ? 1.f : 0.f, 14, 1 / 60.f);
    if (showA < .03f) return;
    const float X = ink.W * .5f;
    if (ask) {  // his two answers, word for word
      float w = 0;
      for (const char *s : mine) w = std::max(w, ink.width(FN_BODY, 19, s));
      w += gPadUI ? 78 : 62;
      const float x = X - w * .5f, y = ink.H - 196;
      Ink::Dim d(ink, showA);
      ink.box(x - 14, y - 22, w + 28, 80, 11, C(0x101016, .84f), {0, 0, 0, -1}, 2, C(0x5ad0b0, .55f));
      for (int k = 0; k < 2; k++) {
        const float yy = y + 2 + k * 34.f;
        ink.prompt(x, yy, k ? "T" : "E", gPadUI ? 14.f : 15.f);
        ink.text(FN_BODY, 19, x + (gPadUI ? 50 : 34), yy + .5f, C(k ? 0xffb09a : 0xd8ffe8), mine[k], -1);
      }
      const float left = 1 - sat(t / (engaged ? 9.f : 7.f));
      ink.box(x - 6, y + 51, std::max(4.f, (w + 12) * left), 3, 1.5f, C(0x5ad0b0, .8f));
      return;
    }
    if (near_ < 0) return;
    const float ks = gPadUI ? 13.f : 14.f, w = ink.promptW("E", ks) + ink.promptW("T", ks) + ink.width(FN_BODY, 18, "Talk") + ink.width(FN_BODY, 18, "Tease") + 38,
                x = X - w * .5f, y = ink.H - 124;
    Ink::Dim d(ink, showA);
    ink.plate(x - 12, y - 18, w + 24, 36, .80f, 8);
    float q = x + ink.prompt(x, y, "E", gPadUI ? 13.f : 14.f) + 8;
    q += ink.text(FN_BODY, 18, q, y + .5f, C(0xffffff), "Talk", -1) + 22;
    q += ink.prompt(q, y, "T", gPadUI ? 13.f : 14.f) + 8;
    ink.text(FN_BODY, 18, q, y + .5f, C(0xffffff), "Tease", -1);
  }
};
static Talk talk;
