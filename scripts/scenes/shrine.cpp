// Shrine — Rain-washed Kyoto/Hakone Myojin Torii gate & dark misty mountain lake
// at moody blue hour, lit by a delicate veiled moon and a shadowed stone yukimi-doro lantern.
#include "common.hpp"

static const v3 TORII_POS = v3(-2.4f, 0.f, -21.5f);
static const float TORII_YAW = 0.22f;
static const v3 LANTERN_POS = v3(3.45f, 0.62f, -9.8f);
static const v3 FLAME_POS = v3(3.45f, 1.66f, -9.8f);
static const v3 MOON_DIR = norm(v3(0.28f, 0.29f, -0.915f));

// Authentic classical Myojin Torii gate SDF (graceful balanced proportions)
inline v2 sdTorii(v3 wp) {
  v3 p = wp - TORII_POS;
  v2 r = rot2({p.x, p.z}, TORII_YAW);
  p.x = r.x; p.z = r.y;

  v2 res = {1e5f, 1.f};
  auto U = [&](float d, float m) { if (d < res.x) res = {d, m}; };

  float span = 2.68f;
  float batter = 0.042f;
  for (float s : {-1.f, 1.f}) {
    v3 q = p;
    q.x -= s * (span - q.y * batter);
    float rad = 0.29f - 0.016f * sat(q.y / 6.0f);
    U(sdCappedCyl(q - v3(0, 2.95f, 0), 3.0f, rad), 1.f);
    // Dark carved wet stone nemaki collar bases
    U(sdCappedCyl(q - v3(0, 0.48f, 0), 0.54f, 0.40f + 0.04f * ss(0.65f, 0.f, q.y)), 3.f);
    U(sdCappedCyl(q - v3(0, 1.04f, 0), 0.06f, 0.35f), 2.f);
    U(sdCappedCyl(q - v3(0, 5.48f, 0), 0.13f, 0.33f), 2.f);
    // Kusabi tie-beam wedges
    U(sdBox(p - v3(s * (span - 4.30f * batter), 4.30f, 0), v3(0.46f, 0.075f, 0.14f)), 2.f);
  }

  // Refined subtle Myojin upward sweep on kasagi & shimaki (authentic Hakone curvature)
  float ax = std::fabs(p.x);
  float curve = 0.024f * ax * ax * ss(0.9f, 4.7f, ax);
  v3 qk = p - v3(0, 5.82f + curve, 0);
  float kW = 4.58f + qk.y * 0.72f;
  float kasagi = sdBox(qk - v3(0, 0.22f, 0), v3(kW, 0.16f, 0.40f)) - 0.018f;
  kasagi = max(kasagi, qk.y - (0.43f - 0.22f * std::fabs(p.z)));
  U(kasagi, 2.f);

  float shimaki = sdBox(qk - v3(0, -0.02f, 0), v3(4.28f, 0.13f, 0.30f)) - 0.014f;
  U(shimaki, 1.f);

  float nuki = sdBox(p - v3(0, 4.30f, 0), v3(3.82f, 0.21f, 0.11f)) - 0.014f;
  U(nuki, 1.f);

  float strut = sdBox(p - v3(0, 5.04f, 0), v3(0.17f, 0.70f, 0.09f));
  U(strut, 1.f);
  float frame = sdBox(p - v3(0, 5.06f, 0.04f), v3(0.41f, 0.52f, 0.08f)) - 0.01f;
  U(frame, 2.f);
  if (std::fabs(p.x) < 0.33f && std::fabs(p.y - 5.06f) < 0.44f && std::fabs(p.z - 0.11f) < 0.04f) {
    bool border = std::fabs(p.x) > 0.28f || std::fabs(p.y - 5.06f) > 0.39f;
    if (border) U(sdBox(p - v3(0, 5.06f, 0.09f), v3(0.32f, 0.43f, 0.035f)), 4.f);
  }
  return res;
}

// Craggy wet mossy basalt shoreline ledge extending off lower-right + stone Yukimi-doro lantern
inline v2 sdLanternAndRocks(v3 wp, bool includeFlame = true) {
  v3 p = wp - LANTERN_POS;
  v2 res = {1e5f, 5.f};
  auto U = [&](float d, float m) { if (d < res.x) res = {d, m}; };

  // Fractured multi-tiered dark basalt shoreline rock outcrop (smooth SDF + sharp shader facets to avoid overstepping)
  float f1 = fbm2(wp.x * 0.65f + 2.1f, wp.z * 0.65f - 1.3f, 4);
  float f2 = fbm2(wp.x * 1.45f, wp.z * 1.45f + wp.y * 0.9f, 3);
  v3 qr = wp - v3(4.35f, -0.18f, -9.2f);
  float rockMain = (len(qr * v3(0.38f, 1.32f, 0.56f)) - 1.02f + f1 * 0.26f + f2 * 0.08f) * 0.72f;
  // Soft organic flat mossy terrace directly under the lantern legs
  float pad = max(wp.y - (0.58f + f1 * 0.05f), len(v2(wp.x - 3.45f, wp.z + 9.8f)) - 0.86f + f1 * 0.14f);
  rockMain = smin(rockMain, pad, 0.24f);
  // Secondary broad jagged dark rock extending right toward frame edge
  v3 qr2 = wp - v3(6.3f, 0.08f, -10.5f);
  float rock2 = (len(qr2 * v3(0.36f, 1.05f, 0.52f)) - 1.15f + f1 * 0.30f) * 0.72f;
  // Small angular dark mossy rock beside left of lantern
  v3 qr3 = wp - v3(2.45f, -0.12f, -9.05f);
  float rock3 = (len(qr3 * v3(0.88f, 1.45f, 0.95f)) - 0.52f + f2 * 0.14f) * 0.75f;
  U(smin(rockMain, smin(rock2, rock3, 0.18f), 0.18f), 7.f);

  // Irregular fractured natural wet slate stepping stones skimming the dark mirror water
  const v3 steps[3] = {{2.05f, -0.01f, -10.9f}, {0.92f, -0.03f, -12.6f}, {-0.02f, -0.05f, -14.5f}};
  for (int i = 0; i < 3; i++) {
    v3 qs = wp - steps[i];
    v2 rs = rot2({qs.x, qs.z}, 0.6f + i * 1.3f);
    float ang = std::atan2(rs.y, rs.x);
    float rad = (0.58f - i * 0.07f) * (1.f + 0.16f * std::sin(ang * 3.f + i) + 0.09f * std::cos(ang * 5.f));
    float st = max(std::hypot(rs.x, rs.y * 1.18f) - rad, std::fabs(qs.y) - 0.09f) - 0.02f + f2 * 0.03f;
    U(st * 0.85f, 7.f);
  }

  // 3 graceful arched stone legs of Yukimi-doro lantern
  for (int i = 0; i < 3; i++) {
    float a = i * 2.0944f + 0.42f;
    v3 ca = {std::cos(a) * 0.46f, -0.05f, std::sin(a) * 0.46f};
    v3 cb = {std::cos(a) * 0.20f, 0.62f, std::sin(a) * 0.20f};
    U(sdCapsule(p, ca, cb, 0.095f), 5.f);
  }
  // Hexagonal carved platform (chudai)
  float ang6 = std::atan2(p.z, p.x);
  float hex = std::cos(std::floor(0.5f + ang6 / 1.0472f) * 1.0472f - ang6) * std::hypot(p.x, p.z);
  float plat = max(hex - 0.42f, std::fabs(p.y - 0.69f) - 0.095f) - 0.015f;
  U(plat, 5.f);

  // Glowing warm shoji firebox (hibukuro)
  if (includeFlame) {
    U(sdCappedCyl(p - v3(0, 1.04f, 0), 0.23f, 0.22f), 6.f);
  }
  // 6 crisp carved dark granite corner pillars + horizontal lattice ring around firebox
  for (int i = 0; i < 6; i++) {
    float a = i * 1.0472f + 0.18f;
    v3 ca = {std::cos(a) * 0.245f, 0.78f, std::sin(a) * 0.245f};
    v3 cb = {std::cos(a) * 0.245f, 1.30f, std::sin(a) * 0.245f};
    U(sdCapsule(p, ca, cb, 0.036f), 5.f);
  }
  // Thin horizontal dark frame bars at top & bottom of firebox
  U(sdCappedCyl(p - v3(0, 0.80f, 0), 0.028f, 0.27f), 5.f);
  U(sdCappedCyl(p - v3(0, 1.28f, 0), 0.028f, 0.27f), 5.f);

  // Wide sweeping hexagonal curved mossy umbrella roof (kasa) with sculpted upturned eaves
  float pr = std::hypot(p.x, p.z);
  float roofTop = 1.62f - 0.44f * hex * hex + 0.10f * hex * hex * hex;
  float roofBot = 1.29f - 0.08f * hex;
  float kasa = max(max(p.y - roofTop, roofBot - p.y), hex - 0.84f);
  U(kasa * 0.68f - 0.018f + f2 * 0.01f, 5.f);
  // Subtle ribbed roof ridges along the 6 hexagonal corners
  U(len((p - v3(0, 1.76f, 0)) * v3(1.15f, 0.72f, 1.15f)) - 0.13f, 5.f);
  return res;
}

// Moody nocturnal rain-cloud sky with delicate half-veiled pale moon
inline v3 skyColor(v3 rd, float& moonGlow) {
  float y = max(rd.y, 0.f);
  v3 zen = {0.012f, 0.024f, 0.048f};
  v3 mid = {0.042f, 0.074f, 0.118f};
  v3 hor = {0.145f, 0.205f, 0.268f};
  v3 col = mix(hor, mid, ss(0.0f, 0.26f, y));
  col = mix(col, zen, ss(0.18f, 0.70f, y));

  float md = len(rd - MOON_DIR);
  moonGlow = std::exp(-md * 5.2f);

  if (y > 0.008f) {
    v2 cp = v2(rd.x, rd.z) / (y + 0.18f) * v2(0.85f, 1.65f);
    float w = fbm2(cp.x * 0.45f, cp.y * 0.45f, 4);
    float n = fbm2u(cp.x * 1.45f + w * 2.2f, cp.y * 1.45f - w * 1.2f, 6, 0.55f);
    float mask = ss(0.30f, 0.76f, n) * ss(0.008f, 0.14f, y);
    v3 cDark = {0.022f, 0.038f, 0.068f};
    v3 cLit  = mix(v3(0.095f, 0.142f, 0.198f), v3(0.54f, 0.64f, 0.76f), moonGlow);
    v3 cloud = mix(cLit, cDark, ss(0.34f, 0.78f, n + 0.14f));
    col = mix(col, cloud, mask * 0.84f);
    float gap = 1.f - 0.58f * mask;
    col += v3(0.46f, 0.58f, 0.74f) * std::exp(-md * 18.f) * 0.48f * gap;
    // Crisp smaller delicate full moon
    if (md < 0.024f) {
      float cr = 0.08f * fbm2(rd.x * 180.f, rd.y * 180.f, 3);
      col = mix(col, v3(1.15f - cr, 1.18f - cr, 1.24f - cr) * (0.55f + 0.45f * gap), ss(0.024f, 0.020f, md));
    }
  }
  return col;
}

// 6 atmospheric misty Japanese mountain ridges with natural organic cedar-forest crowns (NO barcode stripes!)
inline v3 ridges(v3 rd, float& depth, float& skyMask) {
  float mg = 0.f;
  v3 col = skyColor(rd, mg);
  depth = 0.f; skyMask = 1.f;
  if (rd.y < -0.01f || rd.y > 0.38f) return col;
  float az = std::atan2(rd.x, -rd.z);

  for (int i = 0; i < 6; i++) {
    float k = (float)i;
    float frac = k / 5.f;
    float s = az + k * 13.7f;
    float saddle = 0.28f + 0.72f * ss(0.06f, 0.64f, std::fabs(az - (i % 2 ? 0.08f : -0.12f)));
    float macro = fbm2u(s * (2.4f + k * 0.5f), k * 4.1f + 1.5f, 5, 0.54f);
    float ridge = ridged2(s * (3.8f + k * 0.6f), k * 2.7f, 4, 0.52f);
    float baseH = mixf(0.21f, 0.068f, frac) * saddle * (0.45f + 0.65f * macro + 0.35f * ridge);
    if (i == 4) baseH += gauss((az + 0.50f) * 3.6f) * 0.115f;
    if (i == 5) baseH += gauss((az - 0.58f) * 4.0f) * 0.088f;

    // Subtle dense conifer-crown micro-serration along ridge crest (tiny, natural, anti-aliased)
    float tf = mixf(260.f, 115.f, frac);
    float t1 = fbm2u(az * tf + k * 19.f, k * 7.3f, 3, 0.58f);
    float t2 = 1.f - std::fabs(noise2(az * tf * 1.9f, k * 11.1f) * 2.f - 1.f);
    float trees = (t1 * 0.65f + t2 * 0.35f) * mixf(0.0045f, 0.016f, frac * frac) * ss(0.01f, 0.04f, baseH);
    float h = baseH + trees;

    if (rd.y < h) {
      // Soft misty forest slope interior (horizontal fog bands + subtle dark pine texture)
      float canopy = fbm2u(az * mixf(95.f, 42.f, frac) + k * 5.f, rd.y * mixf(190.f, 88.f, frac), 4, 0.56f);
      v3 pineDark = {0.008f, 0.018f, 0.030f};
      v3 pineMid  = {0.022f, 0.042f, 0.058f};
      v3 baseCol  = mix(pineDark, pineMid, canopy);

      v3 mistCol = mix(v3(0.115f, 0.175f, 0.238f), v3(0.24f, 0.31f, 0.39f), mg * 0.65f);
      float haze = mixf(0.76f, 0.14f, std::pow(frac, 0.9f));
      // Soft misty fog blanket pooling strictly along the low shoreline of each tier (separating depth cleanly!)
      float lowMist = std::exp(-max(0.f, rd.y) * mixf(26.f, 42.f, frac)) * mixf(0.68f, 0.38f, frac);
      float band = gauss((rd.y - mixf(0.065f, 0.022f, frac)) / 0.018f) * (0.22f + 0.35f * fbm2u(az * 6.f + k * 9.f, k * 3.f, 3));
      v3 rCol = mix(baseCol, mistCol, sat(haze + lowMist + band * (1.f - frac * 0.35f)));
      // Very soft subtle silver-mist bloom hugging mountain silhouette (no sharp white outline)
      float rim = ss(0.008f, 0.0f, h - rd.y) * (0.04f + 0.14f * mg) * (1.f - frac * 0.65f);
      rCol += v3(0.24f, 0.34f, 0.44f) * rim;
      col = rCol;
      depth = mixf(0.05f, 0.28f, frac);
      skyMask = 0.f;
    }
  }
  return col;
}

// Accurate point-light shadow from lantern flame through stone lantern roof/legs/pillars!
inline float flameShadow(v3 p) {
  v3 toF = FLAME_POS - p;
  float dist = len(toF);
  if (dist < 0.28f) return 1.f;
  v3 dir = toF / dist;
  float res = 1.f, t = 0.04f;
  for (int i = 0; i < 28 && t < dist - 0.24f; i++) {
    float d = sdLanternAndRocks(p + dir * t, false).x;
    if (d < 0.003f) return 0.f;
    res = min(res, 10.f * d / t);
    t += clamp(d * 0.75f, 0.02f, 0.25f);
  }
  return sat(res);
}

inline v3 traceForeground(v3 ro, v3 rd, float maxT, float& hitT, int& hitMat) {
  hitT = maxT; hitMat = 0;
  float t = 1.0f;
  for (int i = 0; i < 195 && t < maxT; i++) {
    v3 p = ro + rd * t;
    v2 dt = sdTorii(p);
    v2 dl = sdLanternAndRocks(p, true);
    v2 d = dt.x < dl.x ? dt : dl;
    if (d.x < 0.0035f) { hitT = t; hitMat = (int)d.y; break; }
    t += clamp(d.x * 0.48f, 0.010f, 0.85f);
    if (t > 42.f) break;
  }
  if (hitMat == 0) return {};

  v3 p = ro + rd * hitT;
  float e = 0.006f;
  auto map = [&](v3 q) { return min(sdTorii(q).x, sdLanternAndRocks(q, true).x); };
  v3 n = norm(v3(
    map(p + v3(e,0,0)) - map(p - v3(e,0,0)),
    map(p + v3(0,e,0)) - map(p - v3(0,e,0)),
    map(p + v3(0,0,e)) - map(p - v3(0,0,e))));

  float grain = fbm2(p.x * 8.f + p.z * 6.f, p.y * 8.f, 4, 0.56f);
  float fine  = fbm2(p.x * 20.f, p.z * 20.f + p.y * 16.f, 3);
  float crack = ridged2(p.x * 2.4f, p.z * 2.4f + p.y * 1.9f, 4, 0.55f);
  if (hitMat == 7) {
    n = norm(n + v3((crack - 0.5f) * 0.28f + grain * 0.14f, fine * 0.08f, (crack - 0.5f) * 0.24f + grain * 0.14f));
  } else {
    n = norm(n + v3(grain * 0.06f + fine * 0.04f));
  }
  float moss = ss(0.38f, 0.80f, n.y) * ss(-0.08f, 0.28f, fbm2(p.x * 3.6f, p.z * 3.6f, 4));

  v3 albedo, emissive(0.f);
  float rough = 0.28f;
  if (hitMat == 1) {
    // Rich moody weathered wet cinnabar vermilion lacquer
    albedo = mix(v3(0.36f, 0.042f, 0.028f), v3(0.54f, 0.078f, 0.042f), 0.5f + grain * 0.55f);
    albedo *= mixf(0.48f, 1.f, ss(0.75f, 2.1f, p.y));
    rough = 0.20f;
  } else if (hitMat == 2) {
    albedo = v3(0.022f, 0.026f, 0.034f) * (0.8f + 0.4f * grain);
    rough = 0.22f;
  } else if (hitMat == 3 || hitMat == 5 || hitMat == 7) {
    v3 stone = mix(v3(0.016f, 0.020f, 0.024f), v3(0.052f, 0.056f, 0.060f), sat(0.40f + grain * 0.7f + (crack - 0.5f) * 0.45f));
    v3 mossCol = {0.014f, 0.048f, 0.024f};
    albedo = mix(stone, mossCol, moss * (hitMat == 3 ? 0.30f : 0.76f));
    albedo *= mixf(0.32f, 1.f, ss(0.0f, 0.42f, p.y));
    rough = mixf(0.32f, 0.72f, moss);
  } else if (hitMat == 4) {
    albedo = {0.58f, 0.44f, 0.16f};
    emissive = {0.10f, 0.07f, 0.02f};
  } else if (hitMat == 6) {
    // Warm delicate glowing shoji paper firebox with subtle paper grain
    float paper = 0.88f + 0.24f * fine;
    float core = 1.f - 0.38f * std::fabs(p.y - FLAME_POS.y) / 0.23f;
    albedo = {1.f, 0.72f, 0.34f};
    emissive = v3(5.6f, 2.35f, 0.52f) * core * paper;
  }

  float ndl = max(0.f, dot(n, MOON_DIR));
  v3 skyFill = mix(v3(0.032f, 0.056f, 0.088f), v3(0.16f, 0.24f, 0.34f), 0.5f + 0.5f * n.y);
  v3 col = albedo * (skyFill * 0.92f + v3(0.48f, 0.62f, 0.82f) * ndl * 0.95f);

  // Crisp rain-slicked silver specular & Fresnel sheen on wet lacquer, slate & granite
  float fres = 0.04f + 0.96f * std::pow(1.f - max(0.f, dot(n, -rd)), 4.8f);
  v3 hv = norm(MOON_DIR - rd);
  float spec = std::pow(max(0.f, dot(n, hv)), mixf(22.f, 110.f, 1.f - rough));
  col += v3(0.42f, 0.54f, 0.70f) * (spec * 0.28f + fres * max(0.08f, n.y + 0.18f) * 0.16f) * (1.f - rough);

  // Raymarched shadowed warm candlelight (keeps top of lantern roof dark & moody!)
  if (hitMat != 6) {
    v3 toF = FLAME_POS - p;
    float fd2 = dot(toF, toF);
    float fd = std::sqrt(fd2);
    float fsh = fd < 4.5f ? flameShadow(p + n * 0.025f) : 1.f;
    float att = std::exp(-fd * 0.42f) / (0.18f + fd2 * 0.55f);
    float fndl = max(0.f, dot(n, toF / max(fd, 0.01f)));
    col += albedo * v3(4.6f, 1.85f, 0.42f) * att * (fndl * fsh * 2.8f + 0.04f);
    v3 hvf = norm(toF / max(fd, 0.01f) - rd);
    col += v3(2.8f, 1.15f, 0.26f) * std::pow(max(0.f, dot(n, hvf)), 42.f) * att * fsh * (1.f - rough) * 1.15f;
  }

  col += emissive;
  float fog = sat(1.f - std::exp(-max(0.f, hitT - 5.f) * 0.015f));
  return mix(col, v3(0.12f, 0.18f, 0.24f), fog);
}

int main(int argc, char** argv) {
  Camera cam(v3(0.25f, 2.35f, 0.5f), v3(-0.30f, 2.30f, -24.0f), 45.f);
  return renderMain(argc, argv, [&](float u, float v, float aspect) -> Sample {
    v3 rd = cam.ray(u, v, aspect);
    float waterT = rd.y < -1e-4f ? (-cam.ro.y / rd.y) : 1e6f;

    float hitT = 1e6f; int hitMat = 0;
    v3 fgCol = traceForeground(cam.ro, rd, min(waterT, 42.f), hitT, hitMat);

    v3 col;
    float depth = 0.f, waterMask = 0.f, glowMask = 0.f;

    if (hitMat != 0) {
      col = fgCol;
      depth = clamp(0.32f + 0.68f * std::pow(8.5f / max(hitT, 4.5f), 0.9f), 0.30f, 1.f);
      if (hitMat == 6) glowMask = 1.f;
      else if (hitMat == 5 || hitMat == 7) {
        v3 p = cam.ro + rd * hitT;
        glowMask = sat(std::exp(-len(p - FLAME_POS) * 0.65f) * 0.65f);
      }
    } else if (waterT < 220.f) {
      v3 wp = cam.ro + rd * waterT;
      waterMask = 1.f;
      depth = clamp(std::pow(10.f / max(waterT, 5.f), 0.78f), 0.06f, 0.98f);
      float rip  = fbm2(wp.x * 1.5f, wp.z * 4.2f, 3) * 0.007f * ss(85.f, 5.f, waterT);
      float ripX = fbm2(wp.x * 1.5f + 0.1f, wp.z * 4.2f, 3) * 0.007f * ss(85.f, 5.f, waterT);
      v3 wn = norm(v3((rip - ripX) * 1.4f, 1.f, rip * 1.2f));
      v3 rrd = refl(rd, wn);
      rrd.y = max(rrd.y, 0.001f);

      float rht = 1e6f; int rhm = 0;
      v3 rc = traceForeground(wp + v3(0, 0.02f, 0), rrd, 42.f, rht, rhm);
      if (rhm == 0) {
        float rd0, rs0;
        rc = ridges(rrd, rd0, rs0);
      }
      // Subtle flickering golden lantern shimmer reflection path across dark mirror lake
      float fDist = len(wp - v3(FLAME_POS.x, 0.f, FLAME_POS.z));
      float projX = FLAME_POS.x * (waterT / (cam.ro.z - FLAME_POS.z));
      float lTrail = std::exp(-sq((wp.x - projX) * 1.65f)) * std::exp(-std::fabs(wp.z - FLAME_POS.z) * 0.22f) * ss(-13.f, -8.8f, wp.z);
      rc += v3(2.4f, 0.98f, 0.22f) * lTrail * 0.65f;
      glowMask = sat(lTrail * 0.9f + std::exp(-fDist * 0.55f) * 0.28f);

      float fres = 0.18f + 0.82f * std::pow(1.f - max(0.f, dot(-rd, wn)), 3.6f);
      v3 deep = {0.008f, 0.016f, 0.030f};
      col = mix(deep, rc * 0.72f, fres);
      float wFog = sat(1.f - std::exp(-max(0.f, waterT - 6.f) * 0.014f));
      col = mix(col, v3(0.115f, 0.175f, 0.238f), sat(wFog * 0.88f + ss(140.f, 220.f, waterT)));
    } else {
      float sk = 0.f;
      col = ridges(rd, depth, sk);
    }

    // Soft shoreline mist dissolving the flat water-to-mountain horizon seam completely
    if (hitMat == 0) {
      float seam = std::exp(-std::fabs(rd.y) * 58.f);
      col = mix(col, v3(0.120f, 0.180f, 0.242f), seam * 0.92f);
    }
    v3 of = FLAME_POS - cam.ro;
    float fp = dot(of, rd);
    if (fp > 0.f && (hitMat == 0 || hitT >= fp - 0.30f)) {
      float fd = len(of - rd * fp) / max(fp, 1.f);
      float halo = std::exp(-fd * 42.f) * 0.30f + std::exp(-fd * 11.f) * 0.08f;
      col += v3(1.65f, 0.72f, 0.18f) * halo;
      glowMask = max(glowMask, sat(halo * 1.8f));
    }
    return {col, depth, waterMask, glowMask};
  });
}
