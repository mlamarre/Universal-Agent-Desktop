// Orbit — Colossal Cassini-style ringed gas giant rising over a raking-lit
// cratered basalt exoplanet ridge.
#include "common.hpp"

static const v3 SUN_DIR = norm(v3(-0.80f, 0.34f, -0.49f));
static const v3 P_CENTER = v3(44.f, 29.f, -152.f);
static const float P_RAD = 33.5f;
static const v3 P_AXIS = norm(v3(-0.23f, 0.89f, 0.39f));
static const v3 P_U = norm(cross(v3(0, 1, 0), P_AXIS));
static const v3 P_V = cross(P_AXIS, P_U);
static const float R_IN = P_RAD * 1.26f;
static const float R_OUT = P_RAD * 2.44f;

static const v3 M_CENTER = v3(-38.f, 39.f, -160.f);
static const float M_RAD = 2.55f;

// Realistic shallow smooth lunar impact craters (depth:diameter ~ 1:8, zero boundary clipping!)
inline float craterLayer(float x, float z, float scale, float seed) {
  float sx = x * scale + seed * 17.3f, sz = z * scale - seed * 29.1f;
  int ix = (int)std::floor(sx), iz = (int)std::floor(sz);
  float fx = sx - ix, fz = sz - iz;
  float acc = 0.f;
  for (int j = -1; j <= 1; j++) {
    for (int i = -1; i <= 1; i++) {
      float rnd = h2(ix + i, iz + j);
      if (rnd < 0.46f) continue;
      v2 o = h22(ix + i + 31, iz + j - 19) * 0.56f + v2(0.22f);
      float rad = 0.14f + 0.22f * sq(h2(ix + i - 7, iz + j + 53));
      float d = std::hypot(i + o.x - fx, j + o.y - fz) / rad;
      if (d >= 1.55f) continue;
      float bowl = d < 1.f ? (d * d - 1.f) * (1.f - 0.25f * d * d) * 0.18f : 0.f;
      float rim = std::exp(-sq((d - 0.98f) * 3.8f)) * 0.048f * ss(1.55f, 1.15f, d);
      float peak = rad > 0.28f ? std::exp(-sq(d * 5.8f)) * 0.022f : 0.f;
      acc += (bowl + rim + peak) * (rad / 0.28f);
    }
  }
  return acc / scale;
}

inline float ridgeH(float x, float z, int oct = 7) {
  float distZ = max(0.f, -z);
  float wx = fbm2(x * 0.042f, z * 0.042f, 3) * 4.0f;
  float r1 = ridged2((x + wx) * 0.032f, z * 0.032f, oct, 0.55f);
  float r2 = ridged2(x * 0.115f + 9.3f, z * 0.115f, max(3, oct - 2), 0.54f);
  float r3 = oct >= 6 ? ridged2(x * 0.34f - 4.1f, z * 0.34f + 7.2f, 3, 0.52f) : 0.5f;
  float f = fbm2(x * 0.06f, z * 0.06f, max(3, oct - 2));

  // Sweeping near foreground ridge — lowered slightly on right to showcase more of the rings
  float nearCrestZ = -19.0f - 5.2f * std::sin(x * 0.082f + 0.6f) + x * 0.18f;
  float nearBand = std::exp(-sq((z - nearCrestZ) / 9.2f));
  float nearSlope = ss(-2.f, 20.f, -x) * 4.2f + ss(10.f, 30.f, x) * 1.4f;
  float nearH = nearBand * (2.2f + nearSlope + 2.9f * r1 + 1.15f * r2 + (r3 - 0.5f) * 0.72f);

  // Far jagged terraced crater rim with graceful open saddle beneath the ringed giant
  float farCrestZ = -80.f + 14.f * std::sin(x * 0.028f + 1.2f);
  float farBand = ss(38.f, 78.f, distZ) * std::exp(-sq((z - farCrestZ) / 28.f));
  float saddle = 1.f - 0.66f * gauss((x - 8.f) / 32.f);
  float farH = farBand * saddle * (7.2f + 12.8f * r1 + 4.4f * r2);

  float edgeRim = ss(108.f, 168.f, distZ) * saddle * (3.5f + 10.5f * r1);
  float h = -3.8f + f * 1.2f + nearH + farH + edgeRim;

  if (oct >= 5) {
    h += craterLayer(x, z, 0.075f, 1.f) * 0.58f;
    h += craterLayer(x, z, 0.21f, 2.f) * 0.46f;
  }
  if (oct >= 7 && distZ < 48.f) {
    h += craterLayer(x, z, 0.62f, 3.f) * 0.34f;
    // Scattered low angular regolith rocks & scree (gentle, no hard vertical jumps)
    v3 vor = voronoiEdge(x * 0.48f + f * 0.6f, z * 0.48f);
    float boulder = ss(0.24f, 0.04f, vor.y) * ss(0.78f, 0.96f, vor.z) * nearBand;
    h += boulder * 0.34f;
  }
  return h;
}

inline v3 ridgeNormal(float x, float z, float t) {
  float e = clamp(t * 0.0014f, 0.015f, 0.45f);
  float hx = ridgeH(x + e, z, 7) - ridgeH(x - e, z, 7);
  float hz = ridgeH(x, z + e, 7) - ridgeH(x, z - e, 7);
  return norm(v3(-hx, 2.f * e, -hz));
}

inline float lunarShadow(v3 ro, v3 rd) {
  float res = 1.f, t = 0.16f;
  for (int i = 0; i < 46; i++) {
    v3 p = ro + rd * t;
    float h = p.y - ridgeH(p.x, p.z, 5);
    if (h < 0.004f) return 0.f;
    res = min(res, 22.f * h / t);
    t += clamp(h * 0.45f, 0.09f, 4.0f);
    if (t > 125.f) break;
  }
  return sat(res);
}

inline v2 raySphere(v3 ro, v3 rd, v3 c, float r) {
  v3 oc = ro - c;
  float b = dot(oc, rd);
  float h = b * b - dot(oc, oc) + r * r;
  if (h < 0.f) return {-1.f, -1.f};
  h = std::sqrt(h);
  return {-b - h, -b + h};
}

inline bool ringSample(float r, float& alpha, v3& col) {
  if (r < R_IN || r > R_OUT) return false;
  float u = (r - R_IN) / (R_OUT - R_IN);
  float f1 = std::sin(u * 165.f) * 0.5f + 0.5f;
  float f2 = std::sin(u * 410.f + 1.4f) * 0.5f + 0.5f;
  float f3 = std::sin(u * 890.f - 0.7f) * 0.5f + 0.5f;
  float fn = noise2(u * 135.f, 4.2f);
  float fine = 0.54f + 0.22f * f1 + 0.14f * f2 + 0.07f * f3 + 0.18f * (fn - 0.5f);

  float dens = 0.f;
  dens += ss(0.0f, 0.035f, u) * ss(0.24f, 0.19f, u) * 0.24f * (0.6f + 0.4f * f1);
  dens += ss(0.19f, 0.225f, u) * ss(0.605f, 0.58f, u) * 0.90f * fine;
  dens += ss(0.665f, 0.682f, u) * ss(0.93f, 0.905f, u) * 0.60f * fine;
  dens += gauss((u - 0.968f) / 0.008f) * 0.36f;
  dens *= 1.f - 0.94f * gauss((u - 0.842f) / 0.0065f);
  dens *= 1.f - 0.58f * gauss((u - 0.16f) / 0.0055f);

  alpha = sat(dens);
  v3 cCrepe = {0.24f, 0.22f, 0.22f};
  v3 cB     = mix(v3(0.76f, 0.66f, 0.52f), v3(0.94f, 0.87f, 0.74f), sat(f1 * 0.6f + fn * 0.5f));
  v3 cA     = mix(v3(0.60f, 0.59f, 0.58f), v3(0.79f, 0.77f, 0.74f), f2);
  col = mix(cCrepe, cB, ss(0.16f, 0.26f, u));
  col = mix(col, cA, ss(0.60f, 0.70f, u));
  return alpha > 0.002f;
}

inline v3 shadeRing(v3 ro, v3 rd, float& tHit, float& alpha, float& litMask) {
  float denom = dot(rd, P_AXIS);
  if (std::fabs(denom) < 1e-4f) return {};
  tHit = dot(P_CENTER - ro, P_AXIS) / denom;
  if (tHit <= 0.f) return {};
  v3 hp = ro + rd * tHit - P_CENTER;
  float r = len(hp);
  v3 rcol;
  if (!ringSample(r, alpha, rcol)) return {};
  float b = dot(hp, SUN_DIR);
  float sh = 1.f;
  if (b < 0.f) {
    float perp = std::sqrt(max(0.f, dot(hp, hp) - b * b));
    sh = ss(P_RAD * 0.975f, P_RAD * 1.03f, perp);
  }
  float fwdScatter = 0.86f + 0.42f * std::pow(max(0.f, dot(rd, SUN_DIR)), 3.f);
  litMask = alpha * sh;
  return rcol * (sh * fwdScatter * 1.30f + (1.f - sh) * 0.014f);
}

inline v3 shadePlanet(v3 p, v3 rd) {
  v3 n = norm(p - P_CENTER);
  float lat = dot(n, P_AXIS);
  float lon = std::atan2(dot(n, P_V), dot(n, P_U));

  // Silky, ultra-fine Cassini Saturn zonal jet streams (less blobby warp, finer atmospheric banding)
  v3 sp = n * 3.1f;
  float turb = fbm3(sp * v3(1.1f, 8.5f, 1.1f), 5, 0.52f);
  float fine = fbm3(sp * v3(2.4f, 26.f, 2.4f) + v3(turb * 1.4f, turb * 0.22f, 0.f), 5, 0.50f);
  float bandY = lat + turb * 0.028f + fine * 0.0085f;

  v3 cEq   = {0.90f, 0.83f, 0.69f};
  v3 cMid  = {0.72f, 0.61f, 0.47f};
  v3 cBelt = {0.50f, 0.41f, 0.33f};
  v3 cPole = {0.26f, 0.35f, 0.44f};

  float b1 = std::sin(bandY * 26.f) * 0.5f + 0.5f;
  float b2 = std::sin(bandY * 64.f + 1.1f) * 0.5f + 0.5f;
  float b3 = std::cos(bandY * 138.f - 0.6f) * 0.5f + 0.5f;
  float b4 = std::sin(bandY * 240.f + 2.3f) * 0.5f + 0.5f;
  v3 col = mix(cBelt, cMid, b1);
  col = mix(col, cEq, ss(0.32f, 0.88f, b2 * 0.65f + (1.f - std::fabs(lat)) * 0.42f));
  col = mix(col, cBelt * 0.9f, b3 * 0.18f + b4 * 0.08f);
  float sd = std::hypot((lon + 0.72f) * 2.5f, (lat + 0.24f) * 7.5f);
  col = mix(col, v3(0.86f, 0.75f, 0.60f), gauss(sd * 1.8f) * 0.36f);
  col = mix(col, cPole, ss(0.58f, 0.90f, std::fabs(bandY)));
  col *= 0.94f + 0.12f * fine;

  // Ring shadow cast onto planet cloud tops
  float rSh = 1.f;
  float denom = dot(SUN_DIR, P_AXIS);
  if (std::fabs(denom) > 1e-4f) {
    float tr = dot(P_CENTER - p, P_AXIS) / denom;
    if (tr > 0.f) {
      float rr = len(p + SUN_DIR * tr - P_CENTER);
      float ra = 0.f; v3 rc;
      if (ringSample(rr, ra, rc)) rSh = 1.f - ra * 0.90f;
    }
  }

  float ndl = dot(n, SUN_DIR);
  float ndv = max(0.f, dot(n, -rd));
  float diff = std::pow(sat((ndl + 0.12f) / 1.12f), 1.35f) * std::pow(max(ndv, 0.05f), 0.18f);
  v3 lit = col * (diff * rSh * 1.48f + 0.004f);
  float term = gauss((ndl + 0.03f) * 5.8f) * rSh;
  lit += v3(0.38f, 0.20f, 0.09f) * term * 0.24f;
  float fres = std::pow(1.f - ndv, 4.6f);
  float limbSun = ss(-0.16f, 0.45f, ndl);
  lit += v3(0.28f, 0.58f, 1.05f) * fres * limbSun * (0.78f * rSh + 0.22f);
  lit += v3(0.75f, 0.88f, 1.15f) * std::pow(1.f - ndv, 18.f) * ss(-0.06f, 0.35f, ndl) * 0.92f;
  return lit;
}

inline v3 spaceSky(v3 rd) {
  // Deep crisp obsidian space (reined-in off-screen solar glow so it stays rich & starry, not hazy brown)
  v3 col = {0.003f, 0.005f, 0.011f};
  v3 mw = norm(v3(0.45f, 0.82f, 0.35f));
  float lat = dot(rd, mw);
  float band = gauss(lat * 4.8f);
  float dust = fbm3(rd * 5.8f, 5, 0.56f);
  float rift = ss(-0.05f, 0.25f, fbm3(rd * 10.f + v3(4.f), 4));
  v3 mwCol = mix(v3(0.018f, 0.028f, 0.052f), v3(0.045f, 0.042f, 0.040f), band);
  col += mwCol * band * sat(0.42f + dust * 1.05f) * (1.f - 0.60f * rift * gauss(lat * 12.f));

  float sd = max(0.f, dot(rd, SUN_DIR));
  col += v3(0.18f, 0.16f, 0.14f) * std::pow(sd, 12.f) * 0.38f;
  col += v3(0.55f, 0.50f, 0.42f) * std::pow(sd, 48.f) * 0.36f;

  v2 uv = {std::atan2(rd.x, -rd.z), std::asin(clamp(rd.y, -1.f, 1.f))};
  for (int L = 0; L < 2; L++) {
    float sc = L == 0 ? 195.f : 360.f;
    v2 g = uv * sc;
    int ix = (int)std::floor(g.x), iy = (int)std::floor(g.y);
    float r = h2(ix + L * 71, iy - L * 43);
    if (r > (L == 0 ? 0.985f : 0.990f)) {
      v2 o = h22(ix + 11, iy + 29) * 0.6f + v2(0.2f);
      float d = std::hypot(g.x - ix - o.x, g.y - iy - o.y);
      float s = ss(L == 0 ? 0.15f : 0.11f, 0.01f, d);
      float temp = h2(ix * 3, iy * 5);
      v3 scCol = mix(v3(0.76f, 0.86f, 1.f), v3(1.f, 0.88f, 0.72f), temp);
      col += scCol * s * (L == 0 ? 1.55f : 0.82f);
    }
  }
  return col;
}

int main(int argc, char** argv) {
  Camera cam(v3(-1.5f, 4.3f, 4.0f), v3(4.5f, 7.6f, -45.0f), 46.f);
  return renderMain(argc, argv, [&](float u, float v, float aspect) -> Sample {
    v3 rd = cam.ray(u, v, aspect);

    v3 bg = spaceSky(rd);
    float skyMask = 1.f, bgDepth = 0.f, ringLit = 0.f;

    v2 mh = raySphere(cam.ro, rd, M_CENTER, M_RAD);
    if (mh.x > 0.f) {
      v3 mp = cam.ro + rd * mh.x;
      v3 mn = norm(mp - M_CENTER);
      float cr = fbm3(mn * 7.5f, 4);
      float ndl = sat(dot(mn, SUN_DIR));
      bg = v3(0.72f, 0.69f, 0.64f) * (0.76f + 0.38f * cr) * (ndl * 1.45f + 0.022f);
      skyMask = 0.f; bgDepth = 0.05f;
    }

    v2 ph = raySphere(cam.ro, rd, P_CENTER, P_RAD);
    float rt = -1.f, ra = 0.f, rl = 0.f;
    v3 rc = shadeRing(cam.ro, rd, rt, ra, rl);
    if (ph.x > 0.f) {
      bg = shadePlanet(cam.ro + rd * ph.x, rd);
      skyMask = 0.f; bgDepth = 0.08f;
      if (ra > 0.f && rt < ph.x) {
        bg = mix(bg, rc, ra); ringLit = rl; bgDepth = 0.12f;
      }
    } else if (ra > 0.f) {
      bg = mix(bg, rc, ra); skyMask = 1.f - ra; ringLit = rl; bgDepth = mixf(0.f, 0.10f, ra);
    }

    v3 oc = P_CENTER - cam.ro;
    float proj = dot(oc, rd);
    if (proj > 0.f) {
      float perp = std::sqrt(max(0.f, dot(oc, oc) - proj * proj));
      if (perp > P_RAD) {
        v3 edgeN = norm(rd * proj - oc);
        float sunSide = ss(-0.14f, 0.65f, dot(edgeN, SUN_DIR));
        bg += v3(0.22f, 0.48f, 0.95f) * std::exp(-(perp - P_RAD) * 0.85f) * sunSide * 0.24f;
      }
    }

    // Tight high-precision raymarch across cratered lunar basalt terrain
    float t = 2.5f, prevT = t;
    bool hit = false;
    for (int i = 0; i < 235; i++) {
      v3 p = cam.ro + rd * t;
      float h = p.y - ridgeH(p.x, p.z, t < 55.f ? 7 : 5);
      if (h < 0.f) {
        float a = prevT, b = t;
        for (int k = 0; k < 7; k++) {
          float m = 0.5f * (a + b);
          v3 pm = cam.ro + rd * m;
          if (pm.y - ridgeH(pm.x, pm.z, 7) < 0.f) b = m; else a = m;
        }
        t = b; hit = true; break;
      }
      prevT = t;
      t += clamp(h * 0.28f, 0.04f, max(0.20f, t * 0.025f));
      if (t > 175.f || p.y > 22.f) break;
    }

    if (!hit) return {bg, bgDepth, ringLit, skyMask};

    v3 p = cam.ro + rd * t;
    v3 n = ridgeNormal(p.x, p.z, t);
    // Crisp rugged basalt & dusty regolith micro-relief
    float grain1 = fbm2(p.x * 2.2f, p.z * 2.2f, 5, 0.58f);
    float grain2 = fbm2(p.x * 9.5f, p.z * 9.5f, 3, 0.56f);
    float strata = fbm2(p.x * 0.35f, p.y * 2.4f + p.z * 0.25f, 5, 0.58f);
    float crack  = ridged2(p.x * 0.85f, p.z * 0.85f + p.y * 0.4f, 4, 0.56f);
    n = norm(n + v3(grain1 * 0.22f + grain2 * 0.14f + strata * 0.12f,
                    (crack - 0.5f) * 0.14f,
                    grain1 * 0.22f + grain2 * 0.14f));

    v3 dust   = {0.23f, 0.215f, 0.20f};
    v3 basalt = {0.072f, 0.076f, 0.088f};
    float slope = ss(0.58f, 0.92f, n.y);
    v3 albedo = mix(basalt, dust, slope * (0.58f + 0.55f * strata)) * (0.78f + 0.36f * grain1 + 0.20f * grain2 + 0.18f * (crack - 0.5f));

    float sh = lunarShadow(p + n * 0.05f, SUN_DIR);
    float ndl = max(0.f, dot(n, SUN_DIR));
    float ndv = max(0.f, dot(n, -rd));
    float dusty = ndl / (ndl + ndv + 0.38f) * 1.75f;
    v3 sunCol = {1.88f, 1.75f, 1.54f};

    // Subtle rich warm-slate planetshine illuminating the shadowed foreground-left ridge ridges!
    v3 toP = norm(P_CENTER - p);
    float pBounce = max(0.f, dot(n, toP) * 0.72f + 0.28f);
    v3 planetShine = v3(0.095f, 0.122f, 0.165f) * pBounce + v3(0.085f, 0.072f, 0.052f) * max(0.f, dot(n, toP));

    float rim = std::pow(1.f - ndv, 4.8f) * ss(0.f, 0.65f, dot(rd, SUN_DIR) + 0.42f) * sh;
    v3 col = albedo * (sunCol * dusty * sh + planetShine * (0.55f + 0.45f * slope)) + v3(0.36f, 0.32f, 0.26f) * rim * 0.42f;

    float sep = ss(32.f, 150.f, t) * 0.20f;
    col = mix(col, v3(0.055f, 0.065f, 0.085f), sep);

    float depth = clamp(0.28f + 0.72f * std::pow(16.f / max(t, 6.f), 0.75f), 0.24f, 1.f);
    return {col, depth, 0.f, 0.f};
  });
}
