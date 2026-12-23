// Packs of recorded sound: engines and thunder (data/sounds.gpk), the voices of the street (data/voices.gpk). One file each, made by tools/make_pack.cpp.
//   Layout, little endian: "GPK1", number of clips, then one Head per clip in order of its key, then the sound itself: 4-bit IMA ADPCM, two samples a byte, low
//   half first, the predictor starting from Head::s0 and Head::step0.
// Stands alone: the game and the tool share it.
#pragma once
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <algorithm>
#include <filesystem>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif
namespace gridpack {
inline uint64_t key(const char *s, uint64_t h = 1469598103934665603ull) {  // FNV-1a
  for (; *s; s++) h = (h ^ (unsigned char)*s) * 1099511628211ull;
  return h;
}
struct Head {
  uint64_t key;
  uint32_t at, n, rate;  // at: byte offset in the file; n: samples
  float a, b;            // what they mean is up to the clip
  int16_t s0;
  uint8_t step0, gain;  // gain: 255 = full
};
static_assert(sizeof(Head) == 32, "pack layout");
inline const int *steps() {
  static const int t[89] = {7,    8,    9,    10,   11,   12,   13,   14,   16,   17,   19,   21,   23,   25,   28,   31,   34,   37,   41,    45,    50,    55,    60,    66,    73,    80,    88,    97,    107,   118,
                            130,  143,  157,  173,  190,  209,  230,  253,  279,  307,  337,  371,  408,  449,  494,  544,  598,  658,  724,   796,   876,   963,   1060,  1166,  1282,  1411,  1552,  1707,  1878,  2066,
                            2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630,  9493,  10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767};
  return t;
}
struct Adpcm {
  int s = 0, k = 0;
  int get(int c) {
    static const int up[8] = {-1, -1, -1, -1, 2, 4, 6, 8};
    const int q = steps()[k];
    int d = q >> 3;
    if (c & 4) d += q;
    if (c & 2) d += q >> 1;
    if (c & 1) d += q >> 2;
    s = std::max(-32768, std::min(32767, c & 8 ? s - d : s + d));
    k = std::max(0, std::min(88, k + up[c & 7]));
    return s;
  }
  int put(int x) {  // the code that comes nearest to x
    const int q = steps()[k];
    int d = x - s, c = 0;
    if (d < 0) c = 8, d = -d;
    if (d >= q) c |= 4, d -= q;
    if (d >= q >> 1) c |= 2, d -= q >> 1;
    if (d >= q >> 2) c |= 1;
    get(c);
    return c;
  }
};
inline FILE *rb(const std::filesystem::path &p) {
#ifdef _WIN32
  return _wfopen(p.c_str(), L"rb");
#else
  return fopen(p.c_str(), "rb");
#endif
}
// A pack on the disk. Clips are read when they are asked for; the table stays in memory.
struct Pack {
  std::vector<Head> head;
  std::filesystem::path path;
  bool open(const std::filesystem::path &p) {
    head.clear();
    path = p;
    FILE *f = rb(p);
    if (!f) return false;
    char m[4];
    uint32_t n = 0;
    bool ok = fread(m, 1, 4, f) == 4 && !memcmp(m, "GPK1", 4) && fread(&n, 4, 1, f) == 1 && n < 200000;
    if (ok) {
      head.resize(n);
      ok = fread(head.data(), sizeof(Head), n, f) == n;
    }
    fseek(f, 0, SEEK_END);
    const long long size = ftell(f);
    fclose(f);
    if (ok)
      for (auto &h : head) ok = ok && h.rate >= 8000 && h.rate <= 48000 && h.n < 48000u * 120 && h.step0 < 89 && (long long)h.at + (h.n + 1) / 2 <= size;
    if (!ok) head.clear();
    return ok;
  }
  const Head *find(uint64_t k) const {
    auto i = std::lower_bound(head.begin(), head.end(), k, [](const Head &h, uint64_t q) { return h.key < q; });
    return i != head.end() && i->key == k ? &*i : nullptr;
  }
  const Head *find(const std::string &name) const { return find(key(name.c_str())); }
  bool read(const Head &h, std::vector<float> &o) const {
    FILE *f = rb(path);
    if (!f) return false;
    std::vector<uint8_t> b((h.n + 1) / 2);
    const bool ok = fseek(f, (long)h.at, SEEK_SET) == 0 && fread(b.data(), 1, b.size(), f) == b.size();
    fclose(f);
    if (!ok) return false;
    Adpcm q{h.s0, h.step0};
    const float g = h.gain / 255.f / 32768;
    o.resize(h.n);
    for (uint32_t i = 0; i < h.n; i++) o[i] = q.get(i & 1 ? b[i >> 1] >> 4 : b[i >> 1] & 15) * g;
    return true;
  }
};
// Where the packs are: in "data" beside the program; if nobody may write there, with the saved games.
inline std::filesystem::path besideGame() {
  std::filesystem::path p;
#ifdef _WIN32
  wchar_t b[1024];
  const DWORD n = GetModuleFileNameW(nullptr, b, 1024);
  if (n && n < 1024) p = std::filesystem::path(std::wstring(b, n)).parent_path();
#endif
  return p / "data";
}
inline std::filesystem::path withSaves() {
#ifdef _WIN32
  const wchar_t *h = _wgetenv(L"LOCALAPPDATA");
  if (h && *h) return std::filesystem::path(h) / L"GRIDLOCK 02" / L"data";
#endif
  return {};
}
inline std::filesystem::path where(const char *file) {  // empty: nowhere
  std::error_code e;
  for (const auto &d : {besideGame(), withSaves()})
    if (!d.empty() && std::filesystem::is_regular_file(d / file, e)) return d / file;
  return {};
}
}  // namespace gridpack
