// Makes a sound pack for the game out of wav files. See gridlock_pack.hpp for the format.
//   g++ -std=c++17 -O2 -static tools/make_pack.cpp -o make_pack.exe
//   make_pack.exe list.txt out.gpk
// Each line of the list: name <tab> file.wav <tab> a <tab> b. The wav files are 16 bits, one channel. A name that starts with # is the key itself, in hex.
#include "../gridlock_pack.hpp"
#include <cmath>
using namespace gridpack;
static bool wav(const std::string &p, std::vector<int16_t> &o, uint32_t &rate) {
  FILE *f = fopen(p.c_str(), "rb");
  if (!f) return false;
  char h[12];
  bool ok = fread(h, 1, 12, f) == 12 && !memcmp(h, "RIFF", 4), mono = false;
  while (ok) {
    char id[4];
    uint32_t n;
    if (fread(id, 1, 4, f) != 4 || fread(&n, 4, 1, f) != 1) break;
    if (!memcmp(id, "fmt ", 4)) {
      uint8_t b[64] = {};
      ok = n <= 64 && fread(b, 1, n, f) == n;
      mono = b[2] == 1 && b[14] == 16;
      memcpy(&rate, b + 4, 4);
    } else if (!memcmp(id, "data", 4)) {
      o.resize(n / 2);
      o.resize(fread(o.data(), 2, o.size(), f));
      break;
    } else
      fseek(f, n + (n & 1), SEEK_CUR);
  }
  fclose(f);
  return ok && mono && !o.empty();
}
int main(int c, char **v) {
  if (c != 3) return fprintf(stderr, "make_pack list.txt out.gpk\n"), 2;
  FILE *l = fopen(v[1], "rb");
  if (!l) return fprintf(stderr, "no list\n"), 1;
  struct Clip {
    Head h;
    std::vector<uint8_t> b;
  };
  std::vector<Clip> clips;
  char line[2048];
  double noise = 0, sound = 0;
  while (fgets(line, sizeof line, l)) {
    std::vector<std::string> q(1);
    for (char *p = line; *p && *p != '\n' && *p != '\r'; p++)
      if (*p == '\t')
        q.push_back("");
      else
        q.back() += *p;
    if (q.size() < 2) continue;
    std::vector<int16_t> x;
    Clip k{};
    if (!wav(q[1], x, k.h.rate)) return fprintf(stderr, "cannot read %s\n", q[1].c_str()), 1;
    int top = 1;
    for (int s : x) top = std::max(top, std::abs(s));
    const double up = std::min(12.0, 32000.0 / top);  // coded at full height, played back as it was
    k.h.gain = (uint8_t)std::lround(255 / up);
    const double g = 255.0 / std::max<int>(1, k.h.gain);
    if (!k.h.gain) k.h.gain = 1;
    k.h.key = q[0][0] == '#' ? strtoull(q[0].c_str() + 1, nullptr, 16) : key(q[0].c_str());
    k.h.n = (uint32_t)x.size();
    k.h.a = q.size() > 2 ? (float)atof(q[2].c_str()) : 0;
    k.h.b = q.size() > 3 ? (float)atof(q[3].c_str()) : 0;
    auto at = [&](size_t i) { return (int)std::max(-32768.0, std::min(32767.0, x[i] * g)); };
    k.h.s0 = (int16_t)at(0);
    double best = 1e30;
    for (int s = 0; s < 80; s += 8) {  // the first step size that follows the beginning best
      Adpcm a{k.h.s0, s};
      double e = 0;
      for (size_t i = 0; i < x.size() && i < 300; i++) {
        a.put(at(i));
        e += (double)(a.s - at(i)) * (a.s - at(i));
      }
      if (e < best) best = e, k.h.step0 = (uint8_t)s;
    }
    Adpcm a{k.h.s0, k.h.step0};
    k.b.assign((x.size() + 1) / 2, 0);
    for (size_t i = 0; i < x.size(); i++) {
      const int code = a.put(at(i));
      k.b[i >> 1] |= (uint8_t)(i & 1 ? code << 4 : code);
      noise += (double)(a.s - at(i)) * (a.s - at(i));
      sound += (double)at(i) * at(i);
    }
    clips.push_back(std::move(k));
  }
  fclose(l);
  std::sort(clips.begin(), clips.end(), [](const Clip &a, const Clip &b) { return a.h.key < b.h.key; });
  for (size_t i = 1; i < clips.size(); i++)
    if (clips[i].h.key == clips[i - 1].h.key) return fprintf(stderr, "two clips of the same name\n"), 1;
  FILE *f = fopen(v[2], "wb");
  if (!f) return fprintf(stderr, "cannot write\n"), 1;
  const uint32_t n = (uint32_t)clips.size();
  uint32_t at = 8 + n * (uint32_t)sizeof(Head);
  fwrite("GPK1", 1, 4, f);
  fwrite(&n, 4, 1, f);
  for (auto &k : clips) {
    k.h.at = at;
    at += (uint32_t)k.b.size();
    fwrite(&k.h, sizeof k.h, 1, f);
  }
  for (auto &k : clips) fwrite(k.b.data(), 1, k.b.size(), f);
  fclose(f);
  printf("%u clips, %.1f MB, signal to noise %.1f dB\n", n, at / 1048576.0, 10 * log10(sound / std::max(1.0, noise)));
}
