// Karst — Misty Guilin / Li River limestone karst spires & winding jade-silver river
// at luminous golden-blue dawn, rich with fluted limestone cliffs, lush canopy-tufted
// domes, layered mist, and a tiny dark lantern-lit bamboo sampan silhouette.
#include "common.hpp"

// Golden sun cleanly framed through the open central misty mountain pass!
static const v3 SUN_DIR = norm(v3(-0.02f, 0.195f, -0.980f));
static const v3 SAMPAN_POS = v3(1.55f, 0.0f, -18.5f);
static const v3 SAMPAN_LIGHT = v3(2.22f, 0.36f, -18.35f);

struct Spire { float x, z, r, h, flat, seed; };
static const Spire SPIRES[] = {
  // Bold asymmetric foreground framing sentinel domes (higher left, lower open right for natural Li River balance)
  {-17.2f, -29.f, 8.4f, 18.8f, 2.3f, 1.1f},
  {-10.5f, -35.f, 5.2f, 12.2f, 2.5f, 1.9f},
  { 20.5f, -34.f, 8.2f, 14.5f, 2.4f, 2.3f},
  { 14.2f, -41.f, 5.0f,  9.2f, 2.6f, 2.8f},
  // Iconic staggered asymmetric midground limestone haystack towers
  {-14.8f, -59.f, 6.8f, 21.8f, 2.6f, 3.7f},
  { -9.8f, -66.f, 4.4f, 15.2f, 2.9f, 4.2f},
  { 11.2f, -54.f, 6.2f, 23.2f, 2.7f, 4.9f},
  {  7.4f, -62.f, 4.2f, 14.8f, 2.8f, 5.1f},
  {-29.5f, -52.f, 10.8f, 24.5f, 2.4f, 5.4f},
  { 30.5f, -58.f, 11.2f, 25.8f, 2.3f, 6.2f},
  // Deeper cathedral-like valley tiers receding into glowing golden mist
  {-20.5f, -86.f, 8.8f, 28.5f, 2.5f, 7.8f},
  { -7.8f, -92.f, 5.4f, 22.0f, 2.8f, 8.5f},
  { 10.4f, -88.f, 6.2f, 24.5f, 2.7f, 9.1f},
  { 23.5f, -94.f, 9.4f, 30.0f, 2.4f, 10.6f},
  {-36.5f, -95.f, 12.8f, 31.5f, 2.3f, 11.2f},
  { 38.5f, -98.f, 13.5f, 32.5f, 2.3f, 12.7f},
  // Far pale misty ranges framing the glowing sun pass (low in center so sun shines clear!)
  {-24.0f, -132.f, 11.2f, 33.5f, 2.5f, 13.3f},
  {-11.8f, -138.f, 7.8f,  25.5f, 2.7f, 14.1f},
  { 13.5f, -130.f, 9.2f,  29.5f, 2.6f, 14.8f},
  { 28.5f, -142.f, 12.5f, 34.5f, 2.4f, 16.4f},
  {-40.0f, -140.f, 14.5f, 36.0f, 2.3f, 17.9f},
  // Very distant delicate low saddle silhouettes right beneath the rising dawn sun
  { -4.8f, -178.f, 9.5f,  19.5f, 2.8f, 18.6f},
  {  5.6f, -182.f, 9.8f,  21.0f, 2.7f, 19.2f},
  {-18.5f, -176.f, 12.5f, 31.0f, 2.4f, 20.5f},
  { 20.5f, -180.f, 13.0f, 32.0f, 2.4f, 21.8f},
  { 35.0f, -178.f, 14.0f, 34.5f, 2.3f, 22.1f},
  {-34.0f, -178.f, 14.0f, 34.0f, 2.3f, 22.9f},
};
static constexpr int NSPIRES = sizeof(SPIRES) / sizeof(SPIRES[0]);

inline float riverCenter(float z) {
  return 4.2f * std::sin(z * 0.032f + 0.4f) + 1.8f * std::sin(z * 0.072f - 0.8f);
}

inline float karstH(float x, float z, int oct = 6) {
  float h = -1.2f;
  // Wide serene glassy river; lush dark mossy bases sweeping straight out of the water
  float rc = riverCenter(z);
  float rw = 16.5f + 2.4f * std::sin(z * 0.044f) - max(0.f, -z) * 0.032f;
  rw = max(5.2f, rw);
  float bankNoise = fbm2(x * 0.16f, z * 0.16f, 3) * 2.4f;
  float bank = ss(rw - 1.2f, rw + 5.8f, std::fabs(x - rc) + bankNoise);
  h += bank * (0.55f + 1.05f * fbm2u(x * 0.14f, z * 0.14f, 3));

  float warpX = oct >= 5 ? fbm2(x * 0.085f, z * 0.085f, 3) : 0.f;
  float warpZ = oct >= 5 ? fbm2(x * 0.085f + 11.f, z * 0.085f - 7.f, 3) : 0.f;
  // Dense organic bumpy jungle tree-crown clusters across all summits & upper slopes!
  float canopyBump = 0.f;
  if (oct >= 6) {
    float c1 = ridged2(x * 0.72f + 3.f, z * 0.72f - 5.f, 3, 0.56f);
    float c2 = fbm2u(x * 1.95f, z * 1.95f, 2);
    canopyBump = (c1 * 0.65f + c2 * 0.35f) * 0.95f;
  }

  for (int i = 0; i < NSPIRES; i++) {
    const Spire& s = SPIRES[i];
    float dx = x - s.x;
    float dz = z - s.z;
    float rMax = s.r * 2.15f;
    if (std::fabs(dx) > rMax || std::fabs(dz) > rMax) continue;
    float ang = std::atan2(dz, dx);
    // Asymmetric eroded multi-lobed Guilin tower cross-section
    float lobe = 1.f + 0.22f * std::sin(ang * 3.f + s.seed * 2.1f)
                     + 0.14f * std::cos(ang * 5.f - s.seed * 1.3f)
                     + 0.08f * std::sin(ang * 9.f + s.seed * 4.7f);
    float d = std::hypot(dx, dz * 1.08f) / (s.r * lobe) + warpX * 0.14f + warpZ * 0.08f;
    if (d < 1.65f) {
      // Iconic steep-walled, subtly rounded-dome Guilin limestone profile (flat = 2.2..2.9)
      float prof = std::exp(-std::pow(max(0.f, d) * 1.04f, s.flat));
      float sh = s.h * prof;
      if (oct >= 5) {
        float crag = ridged2(x * 0.24f + s.seed * 7.f, z * 0.24f - s.seed * 5.f, 4, 0.56f);
        sh *= 0.80f + 0.34f * crag;
        // Crisp horizontal karst bedding ledges & lush domed tree-canopy tufts on top!
        sh += std::sin(sh * 1.25f + s.seed) * 0.32f * ss(0.12f, 0.82f, prof);
        sh += canopyBump * ss(0.28f, 0.86f, prof);
      }
      // Smooth organic union so adjacent clustered towers merge naturally
      h = -smin(-h, -(sh - 0.5f), 1.4f);
    }
  }
  return h;
}

inline v3 karstNormal(float x, float z, float t) {
  float e = clamp(t * 0.002f, 0.035f, 0.72f);
  float hx = karstH(x + e, z, 6) - karstH(x - e, z, 6);
  float hz = karstH(x, z + e, 6) - karstH(x, z - e, 6);
  return norm(v3(-hx, 2.f * e, -hz));
}

// Delicate, tiny traditional dark bamboo sampan raft silhouette + lone fisherman & jewel lantern
inline v2 sdSampan(v3 wp) {
  v3 p = wp - SAMPAN_POS;
  v2 r = rot2({p.x, p.z}, -0.26f);
  p.x = r.x; p.z = r.y;
  v2 res = {1e5f, 1.f};
  auto U = [&](float d, float m) { if (d < res.x) res = {d, m}; };
  float bend = 0.11f * p.x * p.x;
  float hull = sdBox(p - v3(0, 0.035f + bend, 0), v3(0.88f, 0.032f, 0.16f - 0.07f * sq(p.x))) - 0.012f;
  U(hull, 1.f);
  // Slender crouched/standing fisherman silhouette
  U(sdCapsule(p, v3(-0.28f, 0.07f, 0.f), v3(-0.26f, 0.44f, 0.f), 0.058f), 1.f);
  float hr = std::hypot(p.x + 0.26f, p.z);
  float hat = max(max(p.y - (0.58f - hr * 0.54f), 0.47f - p.y), hr - 0.19f);
  U(hat * 0.75f, 1.f);
  // Graceful thin bamboo punting pole & bow lantern rod
  U(sdCapsule(p, v3(-0.32f, 0.34f, 0.f), v3(-0.92f, -0.02f, 0.14f), 0.011f), 1.f);
  U(sdCapsule(p, v3(0.56f, 0.08f, 0.f), v3(0.70f, 0.44f, 0.f), 0.010f), 1.f);
  // Tiny delicate glowing warm amber lantern at prow
  U(len(wp - SAMPAN_LIGHT) - 0.052f, 2.f);
  return res;
}

inline v3 dawnSky(v3 rd) {
  float y = max(rd.y, 0.f);
  // Rich poetic deep slate-teal dawn zenith -> muted jade-mist -> luminous golden-peach horizon
  v3 zen = {0.024f, 0.078f, 0.112f};
  v3 mid = {0.105f, 0.225f, 0.258f};
  v3 hor = {0.68f, 0.56f, 0.38f};
  v3 col = mix(hor, mid, ss(0.0f, 0.25f, y));
  col = mix(col, zen, ss(0.18f, 0.68f, y));

  float sd = len(rd - SUN_DIR);
  col += v3(0.76f, 0.48f, 0.20f) * std::exp(-sd * 3.8f) * 0.62f;
  col += v3(1.25f, 0.88f, 0.44f) * std::exp(-sd * 13.f) * 0.72f;
  col += v3(2.4f, 1.98f, 1.38f) * ss(0.026f, 0.017f, sd) * 1.25f;

  if (y > 0.012f) {
    v2 cp = v2(rd.x, rd.z) / (y + 0.13f) * v2(0.72f, 1.95f);
    float w = fbm2(cp.x * 0.42f, cp.y * 0.42f, 4);
    float n = fbm2u(cp.x * 1.6f + w * 2.0f, cp.y * 1.6f - w, 5, 0.54f);
    float mask = ss(0.40f, 0.78f, n) * ss(0.012f, 0.13f, y) * ss(0.62f, 0.18f, y);
    v3 cShad = {0.11f, 0.20f, 0.24f};
    v3 cLit  = mix(v3(0.78f, 0.60f, 0.40f), v3(1.28f, 0.98f, 0.62f), std::exp(-sd * 3.8f));
    float rim = mask * (1.f - mask) * std::exp(-sd * 4.2f) * 2.4f;
    col = mix(col, mix(cLit, cShad, ss(0.44f, 0.78f, n + 0.15f)), mask * 0.68f);
    col += v3(1.15f, 0.85f, 0.46f) * rim;
  }
  return col;
}

inline float softShadow(v3 ro, v3 rd) {
  float res = 1.f, t = 1.2f;
  for (int i = 0; i < 28; i++) {
    v3 p = ro + rd * t;
    float h = p.y - karstH(p.x, p.z, 4);
    if (h < 0.025f) return 0.f;
    res = min(res, 7.5f * h / t);
    t += clamp(h * 0.58f, 0.75f, 8.f);
    if (t > 130.f) break;
  }
  return sat(res);
}

inline v3 shadeTerrain(v3 ro, v3 rd, float t) {
  v3 p = ro + rd * t;
  v3 n = karstNormal(p.x, p.z, t);

  // Rich Erg-style vertical limestone rain-fluting, exposed pale rock scars & lush bumpy dark jade canopy!
  float flute  = fbm2(p.x * 1.45f + p.z * 1.25f, p.y * 0.16f, 6, 0.60f);
  float streak = ridged2(p.x * 1.15f - p.z * 0.85f, p.y * 0.12f, 5, 0.56f);
  float ledge  = fbm2(p.x * 0.35f, p.y * 2.2f + p.z * 0.35f, 4, 0.56f);
  float crown1 = fbm2u(p.x * 1.85f, p.z * 1.85f + p.y * 1.45f, 4, 0.58f);
  float crown2 = fbm2u(p.x * 5.2f, p.z * 5.2f + p.y * 4.2f, 3, 0.56f);
  float facet  = ss(-0.08f, 0.28f, flute * 0.85f + (streak - 0.5f) * 0.65f + ledge * 0.38f);
  n = norm(n + v3(flute * 0.28f + (crown2 - 0.5f) * 0.20f,
                  (crown1 - 0.5f) * 0.28f + ledge * 0.14f,
                  flute * 0.24f + (crown2 - 0.5f) * 0.20f));

  // Exposed dark-wet & pale-chalky vertical limestone cliffs
  v3 rockDark = {0.018f, 0.032f, 0.036f};
  v3 rockPale = {0.195f, 0.205f, 0.185f};
  v3 rock = mix(rockDark, rockPale, facet * 0.78f);
  rock *= 0.78f + 0.44f * crown2;
  // Lush deep emerald-jade subtropical pine/bamboo canopy clinging to crowns, terraces & riverbanks
  float vegSlope = ss(0.24f, 0.62f, n.y + (crown1 - 0.42f) * 0.42f + ledge * 0.22f);
  float vegBank  = ss(2.8f, 0.4f, p.y) * ss(0.1f, 0.65f, p.y);
  float veg = sat(max(vegSlope, vegBank * 0.92f));
  v3 jadeDeep = {0.008f, 0.032f, 0.028f};
  v3 jadeMid  = {0.028f, 0.082f, 0.056f};
  v3 jadeLit  = {0.062f, 0.125f, 0.072f};
  v3 jade = mix(jadeDeep, jadeMid, crown1);
  jade = mix(jade, jadeLit, ss(0.55f, 0.92f, crown2) * 0.55f);
  v3 albedo = mix(rock, jade, veg);
  // Dark wet mossy bank edge right at waterline (keeps foreground banks calm, lush & velvety, never muddy)
  albedo *= mixf(0.22f, 1.f, ss(0.0f, 1.8f, p.y));

  float sh = t < 135.f ? softShadow(p + n * 0.18f, SUN_DIR) : 0.7f;
  float ndl = max(0.f, dot(n, SUN_DIR));
  v3 skyFill = mix(v3(0.028f, 0.072f, 0.092f), v3(0.16f, 0.29f, 0.31f), 0.5f + 0.5f * n.y);
  v3 sunCol  = {1.95f, 1.38f, 0.72f};
  v3 col = albedo * (skyFill * 0.88f + sunCol * ndl * sh * 1.45f);

  // Luminous golden backlit rim tracing the sun-facing misty flanks of every karst spire!
  float fres = std::pow(1.f - max(0.f, dot(n, -rd)), 3.0f);
  float sunAlign = std::pow(max(0.f, dot(rd, SUN_DIR) * 0.5f + 0.5f), 2.6f);
  float sideLit = ss(-0.35f, 0.45f, dot(n, norm(v3(-p.x, 0.35f, -15.f))));
  col += v3(1.15f, 0.78f, 0.36f) * fres * sunAlign * (0.28f + 0.72f * sideLit) * (0.35f + 0.65f * sh) * 0.72f;

  // Painterly high-contrast Guilin morning mist (keeps foreground peaks rich dark emerald, glows gold in the far pass!)
  float fogD = 1.f - std::exp(-max(0.f, t - 20.f) * 0.0086f);
  float lowMist = 0.44f + 0.92f * std::exp(-max(0.f, p.y - 1.2f) * 0.105f);
  float cloudRibbon = gauss((p.y - 6.8f) / 3.4f) * ss(42.f, 115.f, t) * (0.35f + 0.50f * fbm2u(p.x * 0.055f, p.z * 0.055f, 3));
  float fog = sat(fogD * lowMist + cloudRibbon);
  float warmBlend = std::pow(max(0.f, dot(rd, SUN_DIR) * 0.5f + 0.5f), 2.8f) * ss(36.f, 155.f, t);
  v3 fogCol = mix(v3(0.115f, 0.235f, 0.268f), v3(0.88f, 0.68f, 0.42f), warmBlend * 0.86f);
  return mix(col, fogCol, fog);
}

inline bool traceTerrain(v3 ro, v3 rd, float maxT, float& hitT) {
  float t = 1.8f, prevT = t;
  for (int i = 0; i < 260; i++) {
    v3 p = ro + rd * t;
    float h = p.y - karstH(p.x, p.z, t < 110.f ? 6 : 4);
    if (h < 0.f) {
      float a = prevT, b = t;
      for (int k = 0; k < 6; k++) {
        float m = 0.5f * (a + b);
        v3 pm = ro + rd * m;
        if (pm.y - karstH(pm.x, pm.z, 6) < 0.f) b = m; else a = m;
      }
      hitT = b; return true;
    }
    prevT = t;
    t += clamp(h * 0.24f, 0.08f, max(0.28f, t * 0.024f));
    if (t > maxT || p.y > 46.f) break;
  }
  return false;
}

int main(int argc, char** argv) {
  Camera cam(v3(0.35f, 3.2f, 2.0f), v3(-0.25f, 6.0f, -45.0f), 46.f);
  return renderMain(argc, argv, [&](float u, float v, float aspect) -> Sample {
    v3 rd = cam.ray(u, v, aspect);
    float waterT = rd.y < -1e-4f ? (-cam.ro.y / rd.y) : 1e6f;

    float st = 1e6f; int smat = 0;
    v3 os = SAMPAN_POS + v3(0, 0.30f, 0) - cam.ro;
    float sp = dot(os, rd);
    if (sp > 0.f && dot(os, os) - sp * sp < 3.2f) {
      float ts = max(1.f, sp - 1.8f);
      for (int i = 0; i < 64 && ts < min(waterT + 0.4f, sp + 1.8f); i++) {
        v2 d = sdSampan(cam.ro + rd * ts);
        if (d.x < 0.004f) { st = ts; smat = (int)d.y; break; }
        ts += max(0.008f, d.x * 0.72f);
      }
    }

    float hitT = 1e6f;
    bool hit = traceTerrain(cam.ro, rd, min(waterT, 225.f), hitT);

    v3 col;
    float depth = 0.f, waterMask = 0.f, skyMask = 0.f;

    if (smat != 0 && (!hit || st < hitT)) {
      v3 p = cam.ro + rd * st;
      if (smat == 2) col = {5.2f, 2.35f, 0.56f};
      else {
        // Crisp dark ink silhouette of traditional bamboo sampan & fisherman (only faint rim right beside lantern!)
        col = {0.008f, 0.014f, 0.016f};
        float ld = len(p - SAMPAN_LIGHT);
        col += v3(0.45f, 0.18f, 0.04f) * std::exp(-ld * 5.5f);
      }
      depth = clamp(std::pow(14.f / max(st, 5.f), 0.75f), 0.55f, 1.f);
    } else if (hit) {
      col = shadeTerrain(cam.ro, rd, hitT);
      depth = clamp(std::pow(18.f / max(hitT, 6.f), 0.72f), 0.04f, 1.f);
    } else if (waterT < 225.f) {
      v3 wp = cam.ro + rd * waterT;
      waterMask = 1.f;
      depth = clamp(std::pow(18.f / max(waterT, 6.f), 0.72f), 0.04f, 0.98f);
      float rip  = fbm2(wp.x * 0.95f, wp.z * 3.4f, 3) * 0.008f * ss(120.f, 8.f, waterT);
      float ripX = fbm2(wp.x * 0.95f + 0.1f, wp.z * 3.4f, 3) * 0.008f * ss(120.f, 8.f, waterT);
      v3 wn = norm(v3((rip - ripX) * 1.4f, 1.f, rip * 1.25f));
      v3 rrd = refl(rd, wn);
      rrd.y = max(rrd.y, 0.001f);
      float rht = 1e6f;
      v3 rc = traceTerrain(wp + v3(0, 0.02f, 0), rrd, 200.f, rht) ? shadeTerrain(wp, rrd, rht) : dawnSky(rrd);
      // Delicate shimmering amber lantern pinpoint reflection beneath sampan
      float ldx = (wp.x - SAMPAN_LIGHT.x) * 5.2f;
      float ldz = (wp.z - SAMPAN_LIGHT.z - 0.65f) * 0.75f;
      if (wp.z > SAMPAN_LIGHT.z - 0.25f) {
        rc += v3(2.8f, 1.25f, 0.30f) * std::exp(-std::hypot(ldx, ldz) * 2.4f) * 0.85f;
      }
      // Warm golden sun shimmer path softly reflecting down the center of the river
      float sGlint = std::exp(-sq((wp.x - riverCenter(wp.z)) * 0.22f)) * ss(22.f, 105.f, waterT);
      rc += v3(0.58f, 0.40f, 0.18f) * sGlint * 0.38f;

      float fres = 0.22f + 0.78f * std::pow(1.f - max(0.f, dot(-rd, wn)), 3.4f);
      v3 jadeWater = {0.012f, 0.042f, 0.048f};
      col = mix(jadeWater, rc * 0.78f, fres);
      float wFog = sat(1.f - std::exp(-max(0.f, waterT - 18.f) * 0.0086f)) * 0.72f;
      col = mix(col, v3(0.32f, 0.38f, 0.34f), wFog);
    } else {
      col = dawnSky(rd);
      skyMask = 1.f;
    }

    // Tiny crisp warm glow around sampan bow lantern
    v3 ol = SAMPAN_LIGHT - cam.ro;
    float lp = dot(ol, rd);
    if (lp > 0.f && (!hit || hitT >= lp - 0.18f)) {
      float ld = len(ol - rd * lp) / max(lp, 1.f);
      col += v3(1.65f, 0.78f, 0.20f) * (std::exp(-ld * 185.f) * 0.52f + std::exp(-ld * 48.f) * 0.08f);
    }
    return {col, depth, waterMask, skyMask};
  });
}
