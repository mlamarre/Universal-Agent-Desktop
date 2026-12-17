#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <vector>

using std::clamp;
using std::max;
using std::min;
using std::vector;

constexpr float PI = 3.14159265358979323846f;

inline float sat(float x) { return x < 0.f ? 0.f : (x > 1.f ? 1.f : x); }
inline float sq(float x) { return x * x; }
inline float mixf(float a, float b, float t) { return a + (b - a) * t; }
inline float ss(float a, float b, float x) {
  float t = sat((x - a) / (b - a));
  return t * t * (3.f - 2.f * t);
}
inline float gauss(float x) { return std::exp(-x * x); }

struct v2 {
  float x, y;
  v2(float a = 0.f) : x(a), y(a) {}
  v2(float a, float b) : x(a), y(b) {}
  v2 operator+(v2 b) const { return {x + b.x, y + b.y}; }
  v2 operator-(v2 b) const { return {x - b.x, y - b.y}; }
  v2 operator*(float s) const { return {x * s, y * s}; }
  v2 operator*(v2 b) const { return {x * b.x, y * b.y}; }
  v2 operator/(float s) const { return {x / s, y / s}; }
};
inline float dot(v2 a, v2 b) { return a.x * b.x + a.y * b.y; }
inline float len(v2 a) { return std::sqrt(a.x * a.x + a.y * a.y); }
inline v2 rot2(v2 p, float a) {
  float c = std::cos(a), s = std::sin(a);
  return {c * p.x - s * p.y, s * p.x + c * p.y};
}

struct v3 {
  float x, y, z;
  v3(float a = 0.f) : x(a), y(a), z(a) {}
  v3(float a, float b, float c) : x(a), y(b), z(c) {}
  v3 operator+(v3 b) const { return {x + b.x, y + b.y, z + b.z}; }
  v3 operator-(v3 b) const { return {x - b.x, y - b.y, z - b.z}; }
  v3 operator-() const { return {-x, -y, -z}; }
  v3 operator*(float s) const { return {x * s, y * s, z * s}; }
  v3 operator*(v3 b) const { return {x * b.x, y * b.y, z * b.z}; }
  v3 operator/(float s) const { return {x / s, y / s, z / s}; }
  v3& operator+=(v3 b) { x += b.x; y += b.y; z += b.z; return *this; }
  v3& operator*=(float s) { x *= s; y *= s; z *= s; return *this; }
};
inline v3 operator*(float s, v3 a) { return a * s; }
inline float dot(v3 a, v3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline v3 cross(v3 a, v3 b) {
  return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
inline float len(v3 a) { return std::sqrt(dot(a, a)); }
inline v3 norm(v3 a) {
  float l = len(a);
  return l > 1e-8f ? a / l : v3(0, 1, 0);
}
inline v3 mix(v3 a, v3 b, float t) { return a + (b - a) * t; }
inline v3 refl(v3 d, v3 n) { return d - n * (2.f * dot(d, n)); }
inline v3 absv(v3 a) { return {std::fabs(a.x), std::fabs(a.y), std::fabs(a.z)}; }
inline v3 maxv(v3 a, float b) { return {max(a.x, b), max(a.y, b), max(a.z, b)}; }

inline uint32_t hash32(uint32_t a) {
  a ^= a >> 16;
  a *= 0x7feb352du;
  a ^= a >> 15;
  a *= 0x846ca68bu;
  return a ^ (a >> 16);
}
inline float h1(int x) { return hash32(uint32_t(x) * 374761393u) * (1.f / 4294967296.f); }
inline float h2(int x, int y) {
  return hash32(uint32_t(x) * 3179573u + uint32_t(y) * 8917399u + 1013904223u) * (1.f / 4294967296.f);
}
inline float h3(int x, int y, int z) {
  return hash32(uint32_t(x) * 3179573u + uint32_t(y) * 8917399u + uint32_t(z) * 1664525u + 97u) * (1.f / 4294967296.f);
}
inline v2 h22(int x, int y) {
  uint32_t n = hash32(uint32_t(x) * 374761393u + uint32_t(y) * 668265263u);
  return {(n & 0xffffu) * (1.f / 65536.f), (n >> 16) * (1.f / 65536.f)};
}

inline float noise2(float x, float y) {
  int i = (int)std::floor(x), j = (int)std::floor(y);
  float u = x - i, v = y - j;
  u = u * u * (3.f - 2.f * u);
  v = v * v * (3.f - 2.f * v);
  float a = h2(i, j), b = h2(i + 1, j), c = h2(i, j + 1), d = h2(i + 1, j + 1);
  return mixf(mixf(a, b, u), mixf(c, d, u), v);
}
inline float noise3(float x, float y, float z) {
  int i = (int)std::floor(x), j = (int)std::floor(y), k = (int)std::floor(z);
  float u = x - i, v = y - j, w = z - k;
  u = u * u * (3.f - 2.f * u);
  v = v * v * (3.f - 2.f * v);
  w = w * w * (3.f - 2.f * w);
  float n00 = mixf(h3(i, j, k), h3(i + 1, j, k), u);
  float n10 = mixf(h3(i, j + 1, k), h3(i + 1, j + 1, k), u);
  float n01 = mixf(h3(i, j, k + 1), h3(i + 1, j, k + 1), u);
  float n11 = mixf(h3(i, j + 1, k + 1), h3(i + 1, j + 1, k + 1), u);
  return mixf(mixf(n00, n10, v), mixf(n01, n11, v), w);
}

inline float fbm2(float x, float y, int oct = 6, float gain = 0.5f, float lac = 2.02f) {
  float s = 0.f, a = 0.5f, norm_a = 0.f;
  float ca = 0.8f * lac, sa = 0.6f * lac;
  for (int i = 0; i < oct; i++) {
    s += a * (noise2(x, y) - 0.5f);
    norm_a += a;
    float nx = ca * x - sa * y;
    y = sa * x + ca * y + 17.3f;
    x = nx + 31.7f;
    a *= gain;
  }
  return s / norm_a;
}
inline float fbm2u(float x, float y, int oct = 6, float gain = 0.5f) {
  return fbm2(x, y, oct, gain) + 0.5f;
}
inline float ridged2(float x, float y, int oct = 7, float gain = 0.52f) {
  float s = 0.f, a = 0.5f, weight = 1.f, norm_a = 0.f;
  for (int i = 0; i < oct; i++) {
    float n = 1.f - std::fabs(noise2(x, y) * 2.f - 1.f);
    n = n * n * weight;
    weight = clamp(n * 1.85f, 0.f, 1.f);
    s += n * a;
    norm_a += a;
    float nx = 1.62f * x - 1.24f * y + 19.1f;
    y = 1.24f * x + 1.62f * y + 47.7f;
    x = nx;
    a *= gain;
  }
  return s / norm_a;
}
inline float fbm3(v3 p, int oct = 5, float gain = 0.5f) {
  float s = 0.f, a = 0.5f, norm_a = 0.f;
  for (int i = 0; i < oct; i++) {
    s += a * (noise3(p.x, p.y, p.z) - 0.5f);
    norm_a += a;
    p = v3(p.x * 1.61f - p.z * 1.21f + 13.7f,
           p.y * 2.01f + 7.3f,
           p.x * 1.21f + p.z * 1.61f + 29.1f);
    a *= gain;
  }
  return s / norm_a;
}

// Voronoi returning {edgeDist, f1, cellId}
inline v3 voronoiEdge(float x, float y, float jitter = 0.88f) {
  int ix = (int)std::floor(x), iy = (int)std::floor(y);
  float fx = x - ix, fy = y - iy;
  float md = 8.f;
  int mx = 0, my = 0;
  v2 mr;
  for (int j = -1; j <= 1; j++) {
    for (int i = -1; i <= 1; i++) {
      v2 o = h22(ix + i, iy + j) * jitter + v2(0.5f * (1.f - jitter));
      v2 r = v2((float)i + o.x - fx, (float)j + o.y - fy);
      float d = dot(r, r);
      if (d < md) { md = d; mr = r; mx = i; my = j; }
    }
  }
  float edge = 8.f;
  for (int j = -1; j <= 1; j++) {
    for (int i = -1; i <= 1; i++) {
      if (i == mx && j == my) continue;
      v2 o = h22(ix + i, iy + j) * jitter + v2(0.5f * (1.f - jitter));
      v2 r = v2((float)i + o.x - fx, (float)j + o.y - fy);
      v2 diff = r - mr;
      float dl = len(diff);
      if (dl > 1e-5f) {
        edge = min(edge, dot((mr + r) * 0.5f, diff / dl));
      }
    }
  }
  return {edge, std::sqrt(md), h2(ix + mx, iy + my)};
}

inline float sdBox(v3 p, v3 b) {
  v3 q = absv(p) - b;
  return len(maxv(q, 0.f)) + min(max(q.x, max(q.y, q.z)), 0.f);
}
inline float sdCapsule(v3 p, v3 a, v3 b, float r) {
  v3 pa = p - a, ba = b - a;
  float h = sat(dot(pa, ba) / max(dot(ba, ba), 1e-8f));
  return len(pa - ba * h) - r;
}
inline float sdCappedCyl(v3 p, float h, float r) {
  v2 d = {std::fabs(std::hypot(p.x, p.z)) - r, std::fabs(p.y) - h};
  return min(max(d.x, d.y), 0.f) + std::hypot(max(d.x, 0.f), max(d.y, 0.f));
}
inline float smin(float a, float b, float k) {
  float h = max(k - std::fabs(a - b), 0.f) / k;
  return min(a, b) - h * h * k * 0.25f;
}

inline v3 aces(v3 x) {
  x = maxv(x, 0.f);
  v3 n = x * (x * 2.51f + v3(0.03f));
  v3 d = x * (x * 2.43f + v3(0.59f)) + v3(0.14f);
  return {sat(n.x / d.x), sat(n.y / d.y), sat(n.z / d.z)};
}
inline v3 toSRGB(v3 c) {
  auto f = [](float v) {
    v = sat(v);
    return v <= 0.0031308f ? 12.92f * v : 1.055f * std::pow(v, 1.f / 2.4f) - 0.055f;
  };
  return {f(c.x), f(c.y), f(c.z)};
}

inline v3 blackbody(float t) {
  // t in [0, 1]: cooled crust -> crimson -> molten orange -> incandescent gold-cream
  t = sat(t);
  v3 c0 = {0.015f, 0.008f, 0.007f};
  v3 c1 = {0.38f, 0.025f, 0.005f};
  v3 c2 = {1.55f, 0.24f, 0.012f};
  v3 c3 = {3.8f, 1.35f, 0.14f};
  v3 c4 = {7.2f, 5.2f, 2.3f};
  if (t < 0.25f) return mix(c0, c1, t / 0.25f);
  if (t < 0.55f) return mix(c1, c2, (t - 0.25f) / 0.30f);
  if (t < 0.82f) return mix(c2, c3, (t - 0.55f) / 0.27f);
  return mix(c3, c4, (t - 0.82f) / 0.18f);
}

struct Camera {
  v3 ro, right, up, fwd;
  float fovScale;
  Camera(v3 pos, v3 target, float vfovDeg) : ro(pos) {
    fwd = norm(target - pos);
    right = norm(cross(fwd, v3(0, 1, 0)));
    up = cross(right, fwd);
    fovScale = std::tan(vfovDeg * 0.5f * PI / 180.f);
  }
  v3 ray(float u, float v, float aspect) const {
    // u, v in [0, 1], v=0 top, v=1 bottom
    float px = (u * 2.f - 1.f) * aspect * fovScale;
    float py = (1.f - v * 2.f) * fovScale;
    return norm(right * px + up * py + fwd);
  }
};

struct Sample {
  v3 col;
  float depth;
  float maskA;
  float maskB;
};

template <typename Fn>
int renderMain(int argc, char** argv, Fn shade) {
  int W = argc > 1 ? std::atoi(argv[1]) : 1280;
  int H = W * 9 / 16;
  int AA = argc > 2 ? std::atoi(argv[2]) : 1;
  float aspect = (float)W / (float)H;
  vector<uint8_t> out((size_t)W * H * 6);

  // R2 quasirandom subpixel offsets for crisp AA
  #pragma omp parallel for schedule(dynamic, 4)
  for (int j = 0; j < H; j++) {
    for (int i = 0; i < W; i++) {
      v3 col(0.f);
      float depth = 0.f, mA = 0.f, mB = 0.f;
      int n = AA * AA;
      for (int sy = 0; sy < AA; sy++) {
        for (int sx = 0; sx < AA; sx++) {
          float ox = (sx + 0.5f + (h2(i * 7 + sx, j * 13 + sy) - 0.5f) * (AA > 1 ? 0.55f : 0.f)) / AA;
          float oy = (sy + 0.5f + (h2(i * 19 + sx, j * 5 + sy) - 0.5f) * (AA > 1 ? 0.55f : 0.f)) / AA;
          Sample s = shade((i + ox) / W, (j + oy) / H, aspect);
          col += s.col;
          depth += s.depth;
          mA += s.maskA;
          mB += s.maskB;
        }
      }
      float inv = 1.f / n;
      col *= inv;
      depth *= inv;
      mA *= inv;
      mB *= inv;

      // Subtle vignette & filmic output
      float u = (i + 0.5f) / W, v = (j + 0.5f) / H;
      float vig = 1.f - 0.22f * (sq(u - 0.5f) * 1.15f + sq(v - 0.48f) * 0.9f);
      col *= vig;
      v3 srgb = toSRGB(aces(col));
      auto* p = &out[((size_t)j * W + i) * 6];
      p[0] = (uint8_t)clamp(srgb.x * 255.f + 0.5f, 0.f, 255.f);
      p[1] = (uint8_t)clamp(srgb.y * 255.f + 0.5f, 0.f, 255.f);
      p[2] = (uint8_t)clamp(srgb.z * 255.f + 0.5f, 0.f, 255.f);
      p[3] = (uint8_t)clamp(depth * 255.f + 0.5f, 0.f, 255.f);
      p[4] = (uint8_t)clamp(mA * 255.f + 0.5f, 0.f, 255.f);
      p[5] = (uint8_t)clamp(mB * 255.f + 0.5f, 0.f, 255.f);
    }
  }
  std::fwrite(out.data(), 1, out.size(), stdout);
  return 0;
}
