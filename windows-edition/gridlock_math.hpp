#pragma once
// The C library of this compiler works out sinf, expf, powf and their like on the old x87 unit, which takes many times longer than it has to, and the game asks
// for them hundreds of thousands of times a second. These do the same in double precision with a short series; the result is the same float but for the
// last bit now and then. Whatever is out of the ordinary (infinities, numbers that are none, huge angles) still goes to the library.
#include <emmintrin.h>
#include <cmath>
#include <cstdint>
#include <cstring>
namespace quick {
inline double sinSeries(double r, double z) {
  return r + r * z * (-1. / 6 + z * (1. / 120 + z * (-1. / 5040 + z * (1. / 362880 - z * (1. / 39916800)))));
}
inline double cosSeries(double z) {
  return 1 + z * (-.5 + z * (1. / 24 + z * (-1. / 720 + z * (1. / 40320 + z * (-1. / 3628800 + z * (1. / 479001600))))));
}
inline double quarter(double x, int &n) {  // what is left of an angle after n quarter turns
  n = _mm_cvtsd_si32(_mm_set_sd(x * .63661977236758134308));
  return x - n * 1.57079632679489655800 - n * 6.12323399573676603587e-17;
}
inline float sin(float a) {
  if (!(__builtin_fabsf(a) < 1e6f)) return ::sinf(a);
  int n;
  const double r = quarter(a, n), z = r * r, v = n & 1 ? cosSeries(z) : sinSeries(r, z);
  return (float)(n & 2 ? -v : v);
}
inline float cos(float a) {
  if (!(__builtin_fabsf(a) < 1e6f)) return ::cosf(a);
  int n;
  const double r = quarter(a, n), z = r * r, v = n & 1 ? sinSeries(r, z) : cosSeries(z);
  return (float)((n + 1) & 2 ? -v : v);
}
inline double exp2of(double x) {  // 2 to the x for x within -1000 .. 1000
  const int n = _mm_cvtsd_si32(_mm_set_sd(x));
  const double r = (x - n) * .69314718055994530942,
               v = 1 + r * (1 + r * (1. / 2 + r * (1. / 6 + r * (1. / 24 + r * (1. / 120 + r * (1. / 720 + r * (1. / 5040 + r * (1. / 40320 + r * (1. / 362880)))))))));
  const uint64_t b = (uint64_t)(n + 1023) << 52;
  double s;
  memcpy(&s, &b, 8);
  return v * s;
}
inline float exp(float a) {
  if (!(a > -100 && a < 88)) return (float)::exp((double)a);
  return (float)exp2of(a * 1.44269504088896340736);
}
inline float pow(float a, float b) {
  if (!(a > 0 && a < 1e30f && __builtin_fabsf(b) < 1e6f)) return (float)::pow((double)a, (double)b);
  const double x = a;
  uint64_t u;
  memcpy(&u, &x, 8);
  const uint64_t k = (u - 0x3fe6a09e667f3bcdull) >> 52;  // so that what remains lies between the root of a half and the root of two
  u -= k << 52;
  double m;
  memcpy(&m, &u, 8);
  const double s = (m - 1) / (m + 1), z = s * s,
               l = 2 * s * (1 + z * (1. / 3 + z * (1. / 5 + z * (1. / 7 + z * (1. / 9 + z * (1. / 11 + z * (1. / 13)))))));
  const double e = b * ((double)((int64_t)(k << 52) >> 52) + l * 1.44269504088896340736);
  if (!(e > -140 && e < 127.5)) return (float)::pow((double)a, (double)b);
  return (float)exp2of(e);
}
inline float atan2(float y, float x) {
  const float ax = __builtin_fabsf(x), ay = __builtin_fabsf(y), hi = ax > ay ? ax : ay;
  if (!(hi > 0 && hi < 1e30f)) return ::atan2f(y, x);
  double t = (double)(ax > ay ? ay : ax) / hi, o = 0;
  if (t > .41421356237309504880) {
    t = (t - 1) / (t + 1);
    o = .78539816339744830962;
  }
  const double z = t * t;
  double r = o + t * (1 + z * (-1. / 3 + z * (1. / 5 + z * (-1. / 7 + z * (1. / 9 + z * (-1. / 11 + z * (1. / 13 + z * (-1. / 15 + z * (1. / 17 + z * (-1. / 19 + z * (1. / 21 + z * (-1. / 23 + z * (1. / 25)))))))))))));
  if (ay > ax) r = 1.57079632679489661923 - r;
  if (x < 0) r = 3.14159265358979323846 - r;
  return __builtin_copysignf((float)r, y);
}
inline float mod(float a, float b) {
  const double q = (double)a / b;
  if (!(q > -6e7 && q < 6e7)) return ::fmodf(a, b);
  return __builtin_copysignf((float)(a - (double)(int32_t)q * b), a);
}
}  // namespace quick
#define sinf quick::sin
#define cosf quick::cos
#define expf quick::exp
#define powf quick::pow
#define atan2f quick::atan2
#define fmodf quick::mod
