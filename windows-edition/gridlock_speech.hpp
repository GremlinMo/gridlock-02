// Spoken English. Nearly every line is recorded (data/voices.gpk, made by tools/make_voices.py): six voices for the street, one for the player, one for everybody
// in the story. Without that file Windows' own speech voices read into memory; nothing leaves the computer. Every person gets a size, a pitch and a pace of his own.
// Who says what, and from where it is heard, is decided in gridlock_talk.hpp. If Windows has no English voice, everybody falls back to speech bubbles.
#pragma once
#include <objbase.h>
#include <ole2.h>
#include <sapi.h>

#include <algorithm>
#include <atomic>
#include <cctype>
#include <cmath>
#include <condition_variable>
#include <cstring>
#include <deque>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
#include "gridlock_pack.hpp"

namespace gridvoice {
static constexpr float SR = 44100;

struct Persona {
  int voice = 0;             // which of the voices of that kind
  bool fem = false;
  int pitch = 0, rate = 0;   // -10 .. 10, as Windows counts them
  float size = 1;            // of the whole voice: under 1 a bigger person, over 1 a smaller one
  std::string tape;          // whose recordings: m0-m2 and f0-f2 on the street, "you", or a name of the story
  bool radio = false;        // heard over the police radio
};

// Somebody of his own out of a number. Measured with a speech recogniser: a voice made bigger than it is, or hurried, loses its words, a slightly smaller one
// gains some. So people differ mostly in pitch.
inline Persona someone(uint32_t h, bool fem) {
  Persona p;
  p.fem = fem;
  p.voice = (int)(h % 12);
  p.pitch = (int)(h >> 8 & 15) % 10 - (fem ? 5 : 4);
  p.rate = -(int)(h >> 14 & 1);
  const float u = (h >> 22 & 255) / 255.f;
  p.size = fem ? .97f + .16f * u : 1.f + .13f * u;
  p.tape = std::string(fem ? "f" : "m") + char('0' + (h >> 4 & 0xffff) % 3);
  return p;
}

// The words as they should be read out: street spelling made plain, capitals taken down so that they are not spelt letter by letter.
inline std::string plain(const std::string &in) {
  static const std::pair<const char *, const char *> W[] = {
      {"y'know", "you know"}, {"outta", "out of"}, {"offa", "off of"}, {"gimme", "give me"}, {"ya", "you"}, {"'em", "them"}, {"'scuse", "excuse"},
      {"fuhgeddaboudit", "forget about it"}, {"lemme", "let me"}, {"kinda", "kind of"}, {"ain't", "ain't"}, {"mommyyy", "mommy"}, {"hmm", "hmm"},
      {"mmm", "mm"}, {"cuz", "because"}, {"c'mon", "come on"}, {"wanna", "want to"}, {"gotta", "got to"}, {"st", "street"}, {"av", "avenue"},
      {"nah", "nah"}, {"mph", "miles an hour"}, {"whoa-ho-ho", "whoa ho ho"}, {"knish", "kuh nish"}, {"'bout", "about"}, {"o'clock", "oh clock"}};
  static const char *const KEEP[] = {"NYC", "TV", "NYPD", "BMX", "DJ", "FM", "ID", "I", "A", "DVD", "CD", "SUV", "MTA", "PS"};
  std::string out, w;
  auto flush = [&](char next) {
    if (w.empty()) return;
    std::string tail;
    const bool ing = w.size() > 3 && w.back() == '\'' && tolower(w[w.size() - 2]) == 'n' && tolower(w[w.size() - 3]) == 'i';
    if (ing) w.back() = isupper((unsigned char)w[0]) && isupper((unsigned char)w[1]) ? 'G' : 'g';
    while (!w.empty() && w.back() == '\'') w.pop_back();
    if (w.empty()) return;
    bool keep = false;
    for (const char *k : KEEP) keep |= w == k;
    if (!keep) {
      int up = 0;
      for (char c : w) up += isupper((unsigned char)c) != 0;
      if (up > 1)
        for (char &c : w) c = (char)tolower((unsigned char)c);
      std::string low = w;
      for (char &c : low) c = (char)tolower((unsigned char)c);
      // yooo, aaah: one of each is enough
      std::string one;
      for (size_t i = 0; i < low.size(); i++) {
        size_t n = 1;
        while (i + n < low.size() && low[i + n] == low[i]) n++;
        if (n > 2 && isalpha((unsigned char)low[i])) {
          one += low[i];
          if (low[i] == 'm') one += 'm';
          i += n - 1;
        } else
          one += low[i];
      }
      if (one != low) w = low = one;
      for (auto &q : W)
        if (low == q.first) w = q.second;
      if (low == "911") w = "nine one one";
    }
    out += w + tail;
    w.clear();
    (void)next;
  };
  for (size_t i = 0; i <= in.size(); i++) {
    const char c = i < in.size() ? in[i] : 0;
    if (c && (isalnum((unsigned char)c) || c == '\'' || (c == '-' && !w.empty() && i + 1 < in.size() && isalpha((unsigned char)in[i + 1])))) {
      w += c;
      continue;
    }
    flush(c);
    if (!c) break;
    if (c == '-' && i + 1 < in.size() && in[i + 1] == '-')
      out += ", ", i++;
    else if (c == '&')
      out += " and ";
    else if (strchr(" .,!?$%:;", c))
      out += c;
    else if ((unsigned char)c < 128)
      out += ' ';
  }
  return out;
}

// Speaks on the thread that made it. Windows' engine falls over, and the whole game with it, when several threads are in it at the same time, though each has a
// voice of its own (three at once: gone within seconds, three times out of four). So one after the other.
class Speaker {
  static std::mutex &turn() {
    static std::mutex m;
    return m;
  }
  ISpVoice *voice = nullptr;
  std::vector<ISpObjectToken *> token[2];  // men, women
  bool com = false;
  static bool english(const wchar_t *l) {  // "409" or "409;9": the primary language is 9
    while (l && *l) {
      wchar_t *e = nullptr;
      const unsigned long id = wcstoul(l, &e, 16);
      if (e == l) break;
      if ((id & 0x3ff) == 9) return true;
      l = *e ? e + 1 : e;
    }
    return false;
  }

 public:
  int count(bool fem) const { return (int)token[fem].size(); }
  bool open() {
    static const GUID cVoice = {0x96749377, 0x3391, 0x11d2, {0x9e, 0xe3, 0, 0xc0, 0x4f, 0x79, 0x73, 0x96}},
                      iVoice = {0x6c44df74, 0x72b9, 0x4992, {0xa1, 0xec, 0xef, 0x99, 0x6e, 0x04, 0x22, 0xd4}},
                      cCat = {0xa910187f, 0x0c7a, 0x45ac, {0x92, 0xcc, 0x59, 0xed, 0xaf, 0xb7, 0x7b, 0x53}},
                      iCat = {0x2d3d3845, 0x39af, 0x4850, {0xbb, 0xf9, 0x40, 0xb4, 0x97, 0x80, 0x01, 0x1d}};
    std::lock_guard<std::mutex> alone(turn());
    com = SUCCEEDED(CoInitializeEx(nullptr, COINIT_MULTITHREADED));
    if (FAILED(CoCreateInstance(cVoice, nullptr, CLSCTX_ALL, iVoice, (void **)&voice)) || !voice) return false;
    // the newer set of voices first; the older one only if that has none
    for (const wchar_t *from : {L"HKEY_LOCAL_MACHINE\\SOFTWARE\\Microsoft\\Speech_OneCore\\Voices", L"HKEY_LOCAL_MACHINE\\SOFTWARE\\Microsoft\\Speech\\Voices"}) {
      ISpObjectTokenCategory *cat = nullptr;
      if (FAILED(CoCreateInstance(cCat, nullptr, CLSCTX_ALL, iCat, (void **)&cat)) || !cat) continue;
      IEnumSpObjectTokens *list = nullptr;
      if (SUCCEEDED(cat->SetId(from, FALSE)) && SUCCEEDED(cat->EnumTokens(nullptr, nullptr, &list)) && list) {
        ISpObjectToken *t = nullptr;
        while (list->Next(1, &t, nullptr) == S_OK && t) {
          ISpDataKey *a = nullptr;
          LPWSTR lang = nullptr, sex = nullptr;
          if (SUCCEEDED(t->OpenKey(L"Attributes", &a)) && a) {
            a->GetStringValue(L"Language", &lang);
            a->GetStringValue(L"Gender", &sex);
            a->Release();
          }
          if (english(lang) && SUCCEEDED(voice->SetVoice(t)))
            token[sex && !wcscmp(sex, L"Female")].push_back(t);
          else
            t->Release();
          CoTaskMemFree(lang);
          CoTaskMemFree(sex);
          t = nullptr;
        }
        list->Release();
      }
      cat->Release();
      if (!token[0].empty() || !token[1].empty()) break;
    }
    return !token[0].empty() || !token[1].empty();
  }
  ~Speaker() {
    std::lock_guard<std::mutex> alone(turn());
    for (auto &k : token)
      for (auto *t : k) t->Release();
    if (voice) voice->Release();
    if (com) CoUninitialize();
  }

  // One line as sound, 44.1 kHz, trimmed, at an even loudness.
  std::vector<float> say(const std::string &text, const Persona &p) {
    static const GUID cStream = {0x715d9c59, 0x4442, 0x11d2, {0x96, 0x05, 0, 0xc0, 0x4f, 0x8e, 0xe6, 0x28}},
                      iStream = {0x12e3cca9, 0x7518, 0x44c5, {0xa5, 0xe7, 0xba, 0x5a, 0x79, 0xcb, 0x92, 0x9e}},
                      wfx = {0xc31adbae, 0x527f, 0x4ff5, {0xa2, 0x30, 0xf6, 0x2b, 0xb6, 0x1f, 0xf7, 0x0c}};
    std::vector<float> out;
    if (!voice) return out;
    std::lock_guard<std::mutex> alone(turn());
    const auto &kind = token[p.fem].empty() ? token[!p.fem] : token[p.fem];
    if (kind.empty() || FAILED(voice->SetVoice(kind[(size_t)std::abs(p.voice) % kind.size()]))) return out;
    IStream *mem = nullptr;
    ISpStream *s = nullptr;
    if (FAILED(CreateStreamOnHGlobal(nullptr, TRUE, &mem))) return out;
    if (SUCCEEDED(CoCreateInstance(cStream, nullptr, CLSCTX_ALL, iStream, (void **)&s))) {
      WAVEFORMATEX f{WAVE_FORMAT_PCM, 1, (DWORD)SR, (DWORD)SR * 2, 2, 16, 0};
      // a bigger or smaller voice is played slower or faster: the reading speed makes up for that
      const float size = std::max(.7f, std::min(1.4f, p.size));
      const int pit = std::max(-10, std::min(10, p.pitch)), rate = std::max(-10, std::min(10, p.rate - (int)lroundf(10 * logf(size) / logf(3.f))));
      std::wstring x = L"<pitch absmiddle=\"" + std::to_wstring(pit) + L"\"/><rate absspeed=\"" + std::to_wstring(rate) + L"\"/>";
      for (char c : plain(text)) x += (wchar_t)(unsigned char)c;
      if (SUCCEEDED(s->SetBaseStream(mem, wfx, &f)) && SUCCEEDED(voice->SetOutput(s, FALSE)) && SUCCEEDED(voice->Speak(x.c_str(), SPF_IS_XML, nullptr))) {
        STATSTG st{};
        HGLOBAL g = nullptr;
        if (SUCCEEDED(mem->Stat(&st, STATFLAG_NONAME)) && SUCCEEDED(GetHGlobalFromStream(mem, &g)))
          if (const short *d = (const short *)GlobalLock(g)) {
            finish(d, (size_t)st.cbSize.QuadPart / 2, size, out);
            GlobalUnlock(g);
          }
      }
      voice->SetOutput(nullptr, FALSE);
      s->Release();
    }
    mem->Release();
    return out;
  }

 private:
  static void finish(const short *d, size_t n, float size, std::vector<float> &out) {
    size_t a = 0, b = n;
    while (a < b && std::abs(d[a]) < 260) a++;
    while (b > a && std::abs(d[b - 1]) < 260) b--;
    if (b - a < 400) return;
    a = a > 300 ? a - 300 : 0;
    b = std::min(n, b + 900);
    const size_t m = (size_t)((b - a - 4) / size);
    out.resize(m);
    float hp = 0, was = 0;
    for (size_t i = 0; i < m; i++) {
      const double q = a + 1 + i * (double)size;
      const size_t k = (size_t)q;
      const float f = (float)(q - (double)k);
      auto at = [&](size_t j) { return j < n ? d[j] / 32768.f : 0.f; };
      const float p0 = at(k - 1), p1 = at(k), p2 = at(k + 1), p3 = at(k + 2);
      const float s = p1 + .5f * f * (p2 - p0 + f * (2 * p0 - 5 * p1 + 4 * p2 - p3 + f * (3 * (p1 - p2) + p3 - p0)));
      hp = .985f * (hp + s - was);  // nothing below a chest
      was = s;
      out[i] = hp;
    }
    // loud and quiet syllables brought closer together, then all lines to one level: a street is no quiet room
    float env = .05f;
    double sum = 0;
    size_t cnt = 0;
    for (float &x : out) {
      const float v = fabsf(x);
      env += (v - env) * (v > env ? .02f : .0006f);
      x *= powf(std::max(env, .012f) / .12f, -.45f);
      if (v > .01f) sum += x * x, cnt++;
    }
    const float k = .17f / sqrtf((float)(sum / std::max<size_t>(1, cnt)) + 1e-9f);
    for (float &x : out) x = .9f * tanhf(x * k * 1.1f);
    const size_t e = std::min<size_t>(out.size() / 4, 500);
    for (size_t i = 0; i < e; i++) out[i] *= (float)i / e, out[out.size() - 1 - i] *= (float)i / e;
  }
};

// The recorded lines. Clips are named after the voice and the exact words.
class Recorded {
  gridpack::Pack pack;

 public:
  bool open() {
    const auto p = gridpack::where("voices.gpk");
    return !p.empty() && pack.open(p);
  }
  size_t count() const { return pack.head.size(); }
  const gridpack::Head *find(const std::string &tape, const std::string &text) const {
    return tape.empty() || pack.head.empty() ? nullptr : pack.find(gridpack::key(text.c_str(), gridpack::key((tape + "|").c_str())));
  }
  // 44.1 kHz. A voice may be a little bigger or smaller than it was recorded, by playing it slower or faster.
  std::vector<float> say(const gridpack::Head &h, const Persona &p) const {
    std::vector<float> x, o;
    if (!pack.read(h, x) || x.size() < 64) return o;
    const float size = p.tape[0] == 'm' || p.tape[0] == 'f' ? std::max(.94f, std::min(1.07f, 1 + (p.size - 1.05f) * .72f)) : 1.f;
    const double step = h.rate / (double)SR * (p.tape.size() == 2 ? size : 1.f);
    const size_t n = (size_t)((double)x.size() / step);
    o.resize(n);
    enum { HALF = 10, FINE = 128 };  // a windowed sinc: straight lines between the samples would hiss
    static const std::vector<float> K = [] {
      std::vector<float> k((size_t)(FINE + 1) * HALF * 2);
      for (int f = 0; f <= FINE; f++)
        for (int i = 0; i < HALF * 2; i++) {
          const float t = (float)(i - HALF + 1) - (float)f / FINE, w = fabsf(t) < HALF ? .5f + .5f * cosf(3.14159265f * t / HALF) : 0;
          k[(size_t)f * HALF * 2 + i] = w * (fabsf(t) < 1e-5f ? 1.f : sinf(3.14159265f * t) / (3.14159265f * t));
        }
      return k;
    }();
    for (size_t i = 0; i < n; i++) {
      const double q = (double)i * step;
      const long a = (long)q;
      const float *k = &K[(size_t)((q - a) * FINE + .5) * HALF * 2];
      float s = 0;
      for (int j = 0; j < HALF * 2; j++) {
        const long at = a + j - HALF + 1;
        if (at >= 0 && at < (long)x.size()) s += x[(size_t)at] * k[j];
      }
      o[i] = s;
    }
    if (p.radio) onAir(o);
    return o;
  }

 private:
  static void onAir(std::vector<float> &o) {  // a small loudspeaker, a button that clicks, a bit of static
    const size_t lead = 2600, tail = 5200;
    o.insert(o.begin(), lead, 0.f);
    o.insert(o.end(), tail, 0.f);
    uint32_t r = 90210;
    float h1 = 0, h2 = 0, w1 = 0, w2 = 0, l1 = 0, l2 = 0, l3 = 0;
    const size_t n = o.size();
    for (size_t i = 0; i < n; i++) {
      r = r * 1664525u + 1013904223u;
      const float noise = (float)(int32_t)r / 2147483648.f, end = (float)(n - i);
      const float open = i < 90 ? 1.f : end < tail * .55f ? 2.6f * std::min(1.f, end / 900) : 1.f;
      float x = o[i] * 1.5f + noise * .030f * open * std::min(1.f, end / 200);
      if (i < 60) x += noise * .35f;
      h1 = .955f * (h1 + x - w1), w1 = x;
      h2 = .955f * (h2 + h1 - w2), w2 = h1;
      const float y = tanhf(h2 * 3.2f) * .55f;
      l1 += (y - l1) * .33f;
      l2 += (l1 - l2) * .33f;
      l3 += (l2 - l3) * .5f;
      o[i] = l3 * 1.25f;
    }
  }
};

// The reader at work: lines go in, sound comes out a moment later, without holding up the game.
class Engine {
  struct Job {
    uint32_t id;
    std::string text;
    Persona who;
  };
  struct Done {
    uint32_t id;
    std::vector<float> w;
  };
  std::mutex m;
  std::condition_variable cv;
  std::deque<Job> in;
  std::deque<Done> out;
  std::thread t;
  bool stop = false, busy = false;
  uint32_t ids = 0;
  Recorded tapes;

 public:
  std::atomic<int> state{0};  // 0 not known yet, 1 there are voices, -1 there are none
  std::atomic<int> men{0}, women{0}, clips{0};  // men, women: voices in Windows; clips: recorded lines
  std::atomic<bool> again{false};               // a new pack is on the disk
  long missed = 0;                              // lines nobody recorded
  std::vector<std::string> misses;
  // How long somebody of the story speaks, 0 if it is not recorded.
  float length(const std::string &tape, const std::string &text) {
    std::lock_guard<std::mutex> l(m);
    const auto *h = tapes.find(tape, text);
    return h ? (float)h->n / h->rate : 0;
  }
  void refresh() {
    std::lock_guard<std::mutex> l(m);
    again = true;
    cv.notify_all();
  }
  void start() {
    if (t.joinable()) return;
    t = std::thread([this] {
      {
        Recorded r;
        const bool got = r.open();
        std::lock_guard<std::mutex> l(m);
        tapes = std::move(r);
        clips = (int)tapes.count();
        if (got) state = 1;
      }
      // Windows reads only where there are no recordings at all: now and then its engine fails, and takes the whole game with it.
      Speaker s;
      const bool ok = clips == 0 && s.open();
      men = s.count(false);
      women = s.count(true);
      if (ok) s.say("Hello", Persona());  // the first word takes longest
      state = ok || clips > 0 ? 1 : -1;
      std::unique_lock<std::mutex> l(m);
      while (!stop) {
        if (again) {
          again = false;
          tapes.open();
          clips = (int)tapes.count();
          if (clips > 0) state = 1;
        }
        if (in.empty()) {
          busy = false;
          cv.notify_all();
          cv.wait(l, [&] { return stop || again || !in.empty(); });
          continue;
        }
        busy = true;
        Job j = std::move(in.front());
        in.pop_front();
        const gridpack::Head *h = tapes.find(j.who.tape, j.text);
        if (!h && clips > 0 && misses.size() < 200) missed++, misses.push_back(j.who.tape + "|" + j.text);
        l.unlock();
        std::vector<float> w;
        if (h) w = tapes.say(*h, j.who);  // only this thread changes the pack
        if (w.empty() && ok && clips == 0) w = s.say(j.text, j.who);
        l.lock();
        out.push_back({j.id, std::move(w)});
      }
    });
  }
  uint32_t ask(const std::string &text, const Persona &who) {
    std::lock_guard<std::mutex> l(m);
    in.push_back({++ids, text, who});
    busy = true;
    cv.notify_all();
    return ids;
  }
  bool fetch(uint32_t &id, std::vector<float> &w) {
    std::lock_guard<std::mutex> l(m);
    if (out.empty()) return false;
    id = out.front().id;
    w = std::move(out.front().w);
    out.pop_front();
    return true;
  }
  void settle() {  // tests: wait until everything asked for is there
    std::unique_lock<std::mutex> l(m);
    cv.wait(l, [&] { return stop || (in.empty() && !busy); });
  }
  ~Engine() {
    {
      std::lock_guard<std::mutex> l(m);
      stop = true;
    }
    cv.notify_all();
    if (t.joinable()) t.join();
  }
};
static Engine engine;

// What a crowd is heard saying from across the street.
static const char *const SMALLTALK[] = {
    "So I told her, you can keep the couch.", "No, the other train. The express.", "Two coffees, one black, one with milk.", "He never called me back.",
    "I have a meeting at three.", "Did you eat already?", "It was cheaper last year.", "She got the job, can you believe it?", "We could just walk, it's nice out.",
    "I left my keys at the office.", "My brother lives around here.", "That place closed down in the spring.", "He said Tuesday, I heard Tuesday.",
    "You have to try the soup.", "I only need five minutes.", "They're digging up the street again.", "Tell your mother I said hello.", "What time is the movie?",
    "I can't, I'm working late.", "It's the third floor, no elevator.", "We used to come here all the time.", "Is this seat taken?", "The game starts at eight.",
    "I'm not paying that much for parking.", "Call me when you get home.", "It looked bigger in the picture.", "You turn left at the bank.",
    "Hold my bag for a second.", "I think it's going to rain.", "He plays drums, badly.", "Well, that's what the doctor said.", "Nobody told me anything.",
    "Let's get a table outside.", "It was right here yesterday."};
static constexpr int SMALLTALK_N = (int)(sizeof SMALLTALK / sizeof *SMALLTALK);
}  // namespace gridvoice
