// Fjord — Twilight Lofoten glacial basalt fjord, razor-sharp faceted granite peaks
// streaked with snow couloirs, jagged basalt skerries, glacial ice, and a slender
// warm-lit headland lighthouse + rorbu cottage.
#include "common.hpp"

static const v3 LIGHT_DIR = norm(v3(-0.66f, 0.24f, -0.71f));
static const v3 BEACON_POS = v3(17.2f, 6.25f, -44.0f);

inline float fjordCenter(float z) {
  return 4.5f * std::sin(z * 0.016f + 0.3f) + 2.8f * std::sin(z * 0.036f - 0.6f);
}

inline float terrainH(float x, float z, float& gully, int oct = 7) {
  float cx = fjordCenter(z);
  float distZ = max(0.f, -z);
  // Wide regal fjord channel so peaks sit cleanly inside the frame beneath the aurora sky
  float halfW = 19.5f + 6.5f * std::sin(z * 0.018f + 0.9f) - distZ * 0.018f;
  halfW = max(10.5f, halfW);
  float side = std::fabs(x - cx);

  float wx = fbm2(x * 0.025f, z * 0.025f, 3) * 7.5f;
  float wz = fbm2(x * 0.025f + 13.7f, z * 0.025f + 5.1f, 3) * 7.5f;
  float r1 = ridged2((x + wx) * 0.020f, (z + wz) * 0.020f, oct, 0.56f);
  float r2 = ridged2((x - wz * 0.45f) * 0.056f + 27.f, (z + wx * 0.45f) * 0.056f, max(3, oct - 2), 0.55f);
  float r3 = oct >= 6 ? ridged2(x * 0.145f + 4.f, z * 0.145f - 9.f, 3, 0.52f) : 0.5f;
  float broad = fbm2u(x * 0.008f + 3.3f, z * 0.008f - 4.1f, 4);

  // Steep Lofoten valley walls kept below the upper sky band (silhouetted summits!)
  float wall = ss(halfW - 1.5f, halfW + 30.f, side);
  float steep = std::pow(wall, 1.42f);

  // Iconic Reinefjord-style sharp pyramidal spires with distinct silhouetted summits
  float leftSpire  = gauss((x + 34.f) / 14.5f) * gauss((z + 78.f) / 19.f) * 23.5f;
  float leftNear   = gauss((x + 28.f) / 11.5f) * gauss((z + 46.f) / 15.f) * 12.5f;
  float rightSpire = gauss((x - 40.f) / 16.5f) * gauss((z + 92.f) / 22.f) * 27.0f;
  float rightHorn  = gauss((x - 26.f) / 10.0f) * gauss((z + 64.f) / 14.f) * 16.5f;
  float midPeak    = gauss((x - 14.f) / 11.0f) * gauss((z + 136.f) / 18.f) * 23.5f;
  float farCenter  = gauss((x + 8.f) / 16.0f) * gauss((z + 178.f) / 24.f) * 24.5f;
  float farWall    = ss(125.f, 240.f, distZ) * (10.f + 22.f * ridged2(x * 0.015f + 7.f, z * 0.015f, max(3, oct - 1), 0.56f));

  // Deep crisp vertical avalanche couloirs / chutes cutting down cliffs
  float couloir = ridged2((x + wx * 0.4f) * 0.125f, (z + wz * 0.4f) * 0.088f, max(3, oct - 2), 0.54f);
  gully = 1.f - couloir;

  float h = -1.8f;
  h += steep * (14.5f * r1 + 7.2f * r2 + 6.5f * broad) * ss(22.f, 68.f, distZ + side * 0.65f);
  h += (leftSpire + leftNear + rightSpire + rightHorn + midPeak + farCenter) * (0.48f + 0.72f * r1 + 0.28f * r2);
  h += farWall * (0.62f + 0.58f * r1);
  // Crisp vertical angular ridging & couloir carving
  h += (r3 - 0.5f) * steep * 2.2f;
  h -= gully * ss(3.f, 18.f, h) * 3.1f;

  // Jagged fractured rocky basalt skerry promontory on right midground for lighthouse (17.2, -44)
  float px = (x - 18.0f) / 6.2f, pz = (z + 44.2f) / 4.0f;
  float pd = px * px + pz * pz;
  if (pd < 5.5f) {
    float env = std::exp(-pd * 0.92f);
    float crag = ridged2(x * 0.42f + 3.1f, z * 0.42f - 1.7f, 5, 0.58f);
    float ledge = fbm2(x * 0.85f, z * 0.85f, 3);
    float raw = env * (2.6f + 2.4f * crag + 0.6f * ledge);
    // Flat small terraced pad right under lighthouse & cottage
    float pad = std::exp(-(sq((x - 17.6f) / 1.9f) + sq((z + 44.0f) / 1.4f)));
    raw = mixf(raw, 2.35f, pad * 0.85f);
    // Low ragged reef linking to right shore
    float reef = gauss((z + 46.5f) / 2.6f) * ss(17.f, 29.f, x) * (1.2f + 1.8f * crag);
    h = max(h, max(raw, reef) - 0.75f * (1.f - env));
  }

  // Sharp low rugged basalt shoreline shelf at far bottom-left corner (framing foreground depth)
  if (x < -8.f && z > -24.f) {
    float fx = (x + 17.5f) / 5.8f, fz = (z + 10.5f) / 3.8f;
    float fe = std::exp(-(fx * fx + fz * fz));
    float fc = ridged2(x * 0.68f - 5.f, z * 0.68f + 2.f, 5, 0.58f);
    float shelf = fe * (1.1f + 2.4f * fc);
    float stepped = std::floor(shelf * 1.4f) / 1.4f + ss(0.25f, 0.8f, std::fmod(max(0.f, shelf * 1.4f), 1.f)) / 1.4f;
    h = max(h, mixf(shelf, stepped, 0.45f) - 0.8f * (1.f - fe));
  }
  return h;
}

inline v3 terrainNormal(float x, float z, float t) {
  float e = clamp(t * 0.0018f, 0.03f, 0.75f);
  float g;
  float hx = terrainH(x + e, z, g, 7) - terrainH(x - e, z, g, 7);
  float hz = terrainH(x, z + e, g, 7) - terrainH(x, z - e, g, 7);
  return norm(v3(-hx, 2.f * e, -hz));
}

// Sculpted angular dark-faceted glacial iceberg + tiny companion floes
inline float sdIceberg(v3 p) {
  v3 q = p - v3(-9.2f, 0.05f, -29.0f);
  v2 rq = rot2({q.x, q.z}, 0.52f);
  q.x = rq.x; q.z = rq.y;
  float b = sdBox(q - v3(0.f, 0.75f, 0.f), v3(2.9f, 1.35f, 1.75f)) - 0.08f;
  // Dramatic cleaved diagonal iceberg pinnacles
  float c1 = q.y - (1.95f - 0.58f * std::fabs(q.x + 0.65f) - 0.62f * std::fabs(q.z));
  float c2 = q.y - (1.25f - 0.48f * std::fabs(q.x - 1.45f) - 0.55f * std::fabs(q.z - 0.2f));
  float d = max(b, min(c1, c2) * 0.7f);
  float shelf = sdBox(q - v3(1.1f, 0.16f, 0.65f), v3(1.6f, 0.24f, 0.95f)) - 0.05f;
  d = min(d, shelf);
  float facet = (ridged2(q.x * 1.15f + q.y * 0.75f, q.z * 1.15f - q.y * 0.55f, 3) - 0.5f) * 0.34f;
  d += facet;

  // Smaller distant berg + tiny brash ice chunks for realism
  v3 q2 = p - v3(-2.6f, 0.0f, -56.f);
  float b2 = sdBox(q2 - v3(0, 0.38f, 0), v3(2.0f, 0.52f, 1.25f)) - 0.08f;
  b2 = max(b2, q2.y - (0.86f - 0.28f * std::fabs(q2.x - 0.35f)));
  b2 += (ridged2(q2.x * 1.4f, q2.z * 1.4f, 2) - 0.5f) * 0.22f;
  d = min(d, b2);

  const v3 chunks[3] = {{-5.2f, -0.02f, -25.2f}, {-12.6f, -0.02f, -31.8f}, {-6.8f, -0.02f, -33.5f}};
  for (int i = 0; i < 3; i++) {
    v3 qc = p - chunks[i];
    float ch = sdBox(qc, v3(0.55f - i * 0.1f, 0.12f, 0.38f)) - 0.04f;
    d = min(d, ch);
  }
  return d;
}

// Slender classic Nordic lighthouse + pitched-roof red rorbu keeper cottage
inline v2 sdLighthouse(v3 p) {
  v3 q = p - v3(17.2f, 2.25f, -44.0f);
  float r = 0.44f - 0.12f * sat(q.y / 3.6f);
  float tower = sdCappedCyl(q - v3(0, 1.75f, 0), 1.85f, r);
  float gallery = sdCappedCyl(q - v3(0, 3.62f, 0), 0.08f, 0.46f);
  float lantern = sdCappedCyl(q - v3(0, 3.92f, 0), 0.24f, 0.27f);
  float capR = max(0.03f, 0.42f * (1.f - max(0.f, q.y - 4.14f) / 0.48f));
  float cap = sdCappedCyl(q - v3(0, 4.38f, 0), 0.24f, capR);
  float spire = sdCapsule(q, v3(0, 4.60f, 0), v3(0, 4.92f, 0), 0.025f);

  // Adjacent Nordic rorbu cottage with pitched snow-covered roof
  v3 qc = q - v3(1.22f, 0.42f, -0.25f);
  float house = sdBox(qc, v3(0.76f, 0.50f, 0.56f));
  float roof = sdBox(qc - v3(0, 0.68f, 0), v3(0.86f, 0.34f, 0.68f));
  roof = max(roof, qc.y - (1.02f - 0.78f * std::fabs(qc.z)));

  v2 res = {tower, 1.f};
  if (gallery < res.x) res = {gallery, 2.f};
  if (lantern < res.x) res = {lantern, 3.f};
  if (cap < res.x) res = {cap, 2.f};
  if (spire < res.x) res = {spire, 2.f};
  if (house < res.x) res = {house, 4.f};
  if (roof < res.x) res = {roof, 5.f}; // snow-dusted roof
  return res;
}

inline v3 skyColor(v3 rd) {
  float y = max(rd.y, 0.f);
  // Deep velvety Nordic midnight-indigo zenith -> rich slate-teal -> luminous pale cyan-amber horizon
  v3 zen = {0.005f, 0.011f, 0.030f};
  v3 mid = {0.016f, 0.044f, 0.092f};
  v3 hor = {0.095f, 0.205f, 0.285f};
  v3 col = mix(hor, mid, ss(0.0f, 0.22f, y));
  col = mix(col, zen, ss(0.15f, 0.62f, y));

  float az = std::atan2(rd.x, -rd.z);
  // Subtle lingering rose-amber Nordic twilight glow low in the distant fjord gap
  float afterglow = gauss((az + 0.14f) * 2.1f) * std::exp(-y * 10.5f);
  col += v3(0.26f, 0.13f, 0.11f) * afterglow;

  // Delicate base aurora ribbon (live WebGL2 adds smooth drifting multi-curtain vertical rays!)
  float ax = az * 1.45f;
  float arc = 0.23f + 0.055f * std::sin(ax * 2.4f - 0.3f) + 0.032f * std::sin(ax * 5.2f + 1.1f);
  float f = y - arc;
  if (f > -0.03f && f < 0.34f) {
    float veil = ss(-0.03f, 0.025f, f) * std::exp(-max(0.f, f) * 8.8f);
    float rays = 0.42f + 0.58f * sq(noise2(az * 130.f, 2.7f));
    float fold = 0.45f + 0.55f * noise2(az * 42.f + f * 18.f, 7.3f);
    v3 aHue = mix(v3(0.04f, 0.58f, 0.44f), v3(0.22f, 0.12f, 0.42f), ss(0.04f, 0.22f, f));
    col += aHue * veil * rays * fold * 0.42f * (0.35f + 0.65f * std::cos(az * 2.8f + 0.2f));
  }

  // Crisp faint polar stars (live WebGL2 adds subtle twinkling overlay)
  if (y > 0.04f) {
    v2 uv = {az, std::asin(clamp(rd.y, -1.f, 1.f))};
    v2 g = uv * 230.f;
    int ix = (int)std::floor(g.x), iy = (int)std::floor(g.y);
    float r = h2(ix + 17, iy - 31);
    if (r > 0.985f) {
      v2 o = h22(ix + 5, iy + 13) * 0.6f + v2(0.2f);
      float s = ss(0.15f, 0.01f, std::hypot(g.x - ix - o.x, g.y - iy - o.y));
      col += mix(v3(0.78f, 0.88f, 1.f), v3(1.f, 0.92f, 0.80f), h2(ix, iy)) * s * ss(0.04f, 0.26f, y) * 0.95f;
    }
  }

  // Subtle backlit twilight cirrus wisps
  if (y > 0.015f) {
    v2 cp = v2(rd.x, rd.z) / (y + 0.14f) * v2(0.8f, 2.2f);
    float w = fbm2(cp.x * 0.4f, cp.y * 0.4f, 4);
    float c = fbm2u(cp.x * 1.7f + w * 2.1f, cp.y * 1.7f - w, 5);
    float cm = ss(0.52f, 0.80f, c) * ss(0.015f, 0.12f, y) * ss(0.48f, 0.14f, y);
    col = mix(col, mix(v3(0.10f, 0.14f, 0.22f), v3(0.32f, 0.20f, 0.19f), afterglow), cm * 0.46f);
  }
  return col;
}

inline float softShadow(v3 ro, v3 rd) {
  float res = 1.f, t = 1.0f, g;
  for (int i = 0; i < 32; i++) {
    v3 p = ro + rd * t;
    float h = p.y - terrainH(p.x, p.z, g, 5);
    if (h < 0.02f) return 0.f;
    res = min(res, 9.5f * h / t);
    t += clamp(h * 0.6f, 0.6f, 7.5f);
    if (t > 145.f) break;
  }
  return sat(res);
}

struct TraceHit { float t; int kind; float gully; };

inline TraceHit traceSolid(v3 ro, v3 rd, float maxT) {
  TraceHit hit = {maxT, 0, 0.f};
  float t = 1.5f, prevT = t, g = 0.f;
  for (int i = 0; i < 205; i++) {
    v3 p = ro + rd * t;
    float h = p.y - terrainH(p.x, p.z, g, t < 90.f ? 7 : 5);
    if (h < 0.f) {
      float a = prevT, b = t;
      for (int k = 0; k < 6; k++) {
        float m = 0.5f * (a + b);
        v3 pm = ro + rd * m;
        if (pm.y - terrainH(pm.x, pm.z, g, 7) < 0.f) b = m; else a = m;
      }
      hit = {b, 1, g};
      break;
    }
    prevT = t;
    t += clamp(h * 0.36f, 0.10f, max(0.30f, t * 0.028f));
    if (t > maxT || p.y > 58.f) break;
  }

  // Iceberg bounding march
  if (rd.z < -0.1f) {
    float ti = 14.f;
    for (int i = 0; i < 72 && ti < min(hit.t, 68.f); i++) {
      float d = sdIceberg(ro + rd * ti);
      if (d < 0.012f) { hit = {ti, 2, 0.f}; break; }
      ti += max(0.05f, d * 0.68f);
    }
  }

  // Lighthouse bounding sphere around (17.5, 4.4, -44.0)
  v3 oc = v3(17.5f, 4.4f, -44.0f) - ro;
  float proj = dot(oc, rd);
  if (proj > 0.f && dot(oc, oc) - proj * proj < 26.f) {
    float tl = max(2.f, proj - 5.2f);
    for (int i = 0; i < 80 && tl < min(hit.t, proj + 5.2f); i++) {
      v2 d = sdLighthouse(ro + rd * tl);
      if (d.x < 0.006f) { hit = {tl, 2 + (int)d.y, 0.f}; break; }
      tl += max(0.008f, d.x * 0.72f);
    }
  }
  return hit;
}

inline v3 shadeSolid(v3 ro, v3 rd, TraceHit hit) {
  v3 p = ro + rd * hit.t;
  v3 n, albedo, emissive(0.f);
  float rough = 0.85f;

  if (hit.kind == 1) {
    n = terrainNormal(p.x, p.z, hit.t);
    // Erg-inspired nested multi-frequency fractured alpine gneiss / basalt strata & scree detail!
    float strata = fbm2(p.x * 0.22f + p.z * 0.16f, p.y * 1.45f, 6, 0.60f);
    float crack  = ridged2(p.x * 0.48f - p.y * 0.18f, p.z * 0.48f + p.y * 0.28f, 5, 0.56f);
    float micro  = fbm2(p.x * 2.1f + strata * 1.2f, p.z * 2.1f + p.y * 1.8f, 4, 0.58f);
    float vFlute = fbm2(p.x * 1.15f + p.z * 0.95f, p.y * 0.26f, 5, 0.56f);
    float facet  = ss(-0.08f, 0.30f, (crack - 0.5f) * 0.9f + strata * 0.45f + micro * 0.35f + vFlute * 0.32f);
    n = norm(n + v3(vFlute * 0.28f + micro * 0.14f, strata * 0.18f + (facet - 0.5f) * 0.22f, vFlute * 0.24f + micro * 0.14f));

    // Deep brooding dark Lofoten granite & wet basalt (rich contrast against crisp snow!)
    v3 rockDark = {0.010f, 0.015f, 0.024f};
    v3 rockMid  = {0.038f, 0.048f, 0.064f};
    v3 rockLit  = {0.072f, 0.084f, 0.102f};
    v3 rock = mix(rockDark, rockMid, facet);
    rock = mix(rock, rockLit, ss(0.62f, 0.96f, crack) * 0.55f);
    rock *= 0.80f + 0.42f * micro;
    // Wet glossy dark tidal band right along waterline
    float wet = ss(1.4f, 0.0f, p.y);
    rock *= mixf(1.f, 0.36f, wet);

    // Sharp realistic snow: clings ONLY to flatter ledges, narrow diagonal couloirs & sharp crests!
    float snowSlope = ss(0.56f, 0.84f, n.y + strata * 0.14f + (hit.gully - 0.45f) * 0.22f);
    float snowElev  = ss(0.85f, 5.2f, p.y + strata * 2.8f);
    float chute     = ss(0.54f, 0.80f, hit.gully) * ss(0.32f, 0.58f, n.y) * ss(2.8f, 12.f, p.y);
    float ledgeSnow = ss(0.42f, 0.66f, n.y) * ss(0.12f, 0.35f, strata) * ss(2.0f, 10.f, p.y) * 0.65f;
    float snow = sat(max(max(snowSlope * snowElev, chute * 0.92f), ledgeSnow));
    // Crisp dark rock breaks through thin snow
    snow *= ss(0.18f, 0.52f, 0.65f - crack * 0.55f + snow * 0.6f);

    v3 snowCol = mix(v3(0.42f, 0.54f, 0.72f), v3(0.84f, 0.89f, 0.96f), ss(0.48f, 0.92f, n.y));
    albedo = mix(rock, snowCol, snow);
    rough = mixf(mixf(0.76f, 0.22f, wet), 0.38f, snow);
  } else if (hit.kind == 2) {
    float e = 0.02f;
    n = norm(v3(
      sdIceberg(p + v3(e,0,0)) - sdIceberg(p - v3(e,0,0)),
      sdIceberg(p + v3(0,e,0)) - sdIceberg(p - v3(0,e,0)),
      sdIceberg(p + v3(0,0,e)) - sdIceberg(p - v3(0,0,e))));
    float grain = fbm2(p.x * 3.8f, p.z * 3.8f + p.y * 3.2f, 3);
    n = norm(n + v3(grain * 0.16f));
    float topSnow = ss(0.50f, 0.82f, n.y);
    // Natural muted glacial slate-ice (NOT neon cyan!) with crisp bright snowy facets
    v3 ice = mix(v3(0.032f, 0.105f, 0.155f), v3(0.14f, 0.28f, 0.38f), ss(0.0f, 1.3f, p.y));
    albedo = mix(ice, v3(0.68f, 0.78f, 0.88f), topSnow * 0.85f);
    // Dark waterline contact undercut shadow
    albedo *= mixf(0.32f, 1.f, ss(0.0f, 0.32f, p.y));
    rough = 0.22f;
    emissive = v3(0.008f, 0.038f, 0.056f) * ss(0.8f, 0.05f, p.y) * (1.f - topSnow);
  } else {
    float e = 0.008f;
    n = norm(v3(
      sdLighthouse(p + v3(e,0,0)).x - sdLighthouse(p - v3(e,0,0)).x,
      sdLighthouse(p + v3(0,e,0)).x - sdLighthouse(p - v3(0,e,0)).x,
      sdLighthouse(p + v3(0,0,e)).x - sdLighthouse(p - v3(0,0,e)).x));
    if (hit.kind == 3) {
      // Classic Nordic white lighthouse tower with subtle crimson mid-stripe
      bool stripe = (p.y > 3.95f && p.y < 4.55f);
      albedo = stripe ? v3(0.42f, 0.08f, 0.07f) : v3(0.76f, 0.78f, 0.82f);
    } else if (hit.kind == 4) albedo = {0.035f, 0.038f, 0.048f};
    else if (hit.kind == 5) { albedo = {1.f, 0.85f, 0.52f}; emissive = {4.8f, 2.55f, 0.82f}; }
    else if (hit.kind == 6) {
      albedo = {0.30f, 0.075f, 0.065f};
      // Two tiny warm glowing cottage windows
      float wx = std::fabs(p.x - 18.42f);
      if ((std::fabs(wx - 0.30f) < 0.10f) && p.y > 2.48f && p.y < 2.74f && p.z > -43.75f) {
        emissive = {3.2f, 1.55f, 0.42f};
      }
    } else albedo = {0.68f, 0.76f, 0.88f}; // snowy cottage roof
  }

  float sh = hit.t < 155.f ? softShadow(p + n * 0.10f, LIGHT_DIR) : 0.65f;
  float ndl = max(0.f, dot(n, LIGHT_DIR));
  v3 keyCol  = {0.82f, 0.86f, 0.98f};
  v3 skyFill = mix(v3(0.022f, 0.052f, 0.085f), v3(0.068f, 0.21f, 0.27f), 0.5f + 0.5f * n.y);
  v3 warmRim = v3(0.38f, 0.22f, 0.18f) * max(0.f, dot(n, norm(v3(-0.35f, 0.12f, 0.92f)))) * 0.16f;

  float g, ao = 1.f;
  if (hit.kind == 1) {
    float hAvg = 0.5f * (terrainH(p.x + 1.5f, p.z, g, 4) + terrainH(p.x, p.z + 1.5f, g, 4));
    ao = clamp(0.62f - (hAvg - p.y) * 0.24f, 0.20f, 1.f);
  }

  v3 col = albedo * (keyCol * ndl * sh * 1.45f + skyFill * ao + warmRim);
  v3 hv = norm(LIGHT_DIR - rd);
  float spec = std::pow(max(0.f, dot(n, hv)), mixf(16.f, 88.f, 1.f - rough));
  col += keyCol * spec * sh * (1.f - rough) * 0.55f;

  // Tight warm beacon light on skerry rock & tower gallery
  v3 toB = BEACON_POS - p;
  float bd2 = dot(toB, toB);
  if (bd2 < 120.f) {
    float bd = std::sqrt(bd2);
    float att = std::exp(-bd * 0.36f) / (0.6f + bd2 * 0.22f);
    col += albedo * v3(3.2f, 1.55f, 0.45f) * att * (0.2f + 0.8f * max(0.f, dot(n, toB / max(bd, 0.01f))));
  }
  col += emissive;

  // Height-layered crisp Nordic twilight fog (never washes out the dark foreground granite!)
  float fogD = 1.f - std::exp(-max(0.f, hit.t - 18.f) * 0.0068f);
  float hFac = 0.36f + 0.82f * std::exp(-max(0.f, p.y) * 0.105f);
  float fog = sat(fogD * hFac);
  v3 fogCol = mix(v3(0.032f, 0.088f, 0.138f), v3(0.085f, 0.185f, 0.255f), ss(25.f, 175.f, hit.t));
  fogCol += v3(0.065f, 0.035f, 0.038f) * gauss((p.x + 12.f) * 0.018f) * ss(75.f, 200.f, hit.t);
  return mix(col, fogCol, fog);
}

int main(int argc, char** argv) {
  Camera cam(v3(0.0f, 3.6f, 12.0f), v3(0.0f, 6.8f, -45.0f), 47.f);
  return renderMain(argc, argv, [&](float u, float v, float aspect) -> Sample {
    v3 rd = cam.ray(u, v, aspect);
    float waterT = rd.y < -1e-4f ? (-cam.ro.y / rd.y) : 1e6f;
    TraceHit hit = traceSolid(cam.ro, rd, min(waterT, 285.f));

    v3 col;
    float depth = 0.f, waterMask = 0.f, skyMask = 0.f;
    if (hit.kind != 0) {
      col = shadeSolid(cam.ro, rd, hit);
      depth = sat(std::pow(18.f / max(hit.t, 6.f), 0.72f));
    } else if (waterT < 285.f) {
      v3 wp = cam.ro + rd * waterT;
      waterMask = 1.f;
      depth = sat(std::pow(18.f / max(waterT, 6.f), 0.72f));
      float rip  = fbm2(wp.x * 0.78f, wp.z * 3.1f, 4) * 0.013f * ss(190.f, 10.f, waterT);
      float ripX = fbm2(wp.x * 0.78f + 0.12f, wp.z * 3.1f, 4) * 0.013f * ss(190.f, 10.f, waterT);
      v3 wn = norm(v3((rip - ripX) * 2.0f, 1.f, rip * 1.25f));
      v3 rrd = refl(rd, wn);
      rrd.y = max(rrd.y, 0.002f);
      TraceHit rhit = traceSolid(wp + v3(0, 0.02f, 0), rrd, 250.f);
      v3 rc = rhit.kind != 0 ? shadeSolid(wp, rrd, rhit) : skyColor(rrd);
      // Warm shimmer ribbon from lighthouse lantern on calm dark water
      float bProjX = BEACON_POS.x * (waterT / max(1.f, 12.f - BEACON_POS.z));
      if (wp.z > BEACON_POS.z) {
        float trail = std::exp(-std::fabs(wp.x - bProjX) * 2.2f) * std::exp(-(wp.z - BEACON_POS.z) * 0.065f);
        rc += v3(1.65f, 0.82f, 0.24f) * trail * (0.45f + 0.55f * noise2(wp.x * 3.5f, wp.z * 7.5f));
      }
      float fres = 0.12f + 0.88f * std::pow(1.f - max(0.f, dot(-rd, wn)), 4.2f);
      v3 deep = {0.005f, 0.014f, 0.028f};
      col = mix(deep, rc * 0.74f, fres);
      float wFog = sat(1.f - std::exp(-max(0.f, waterT - 18.f) * 0.0068f)) * 0.58f;
      col = mix(col, v3(0.055f, 0.135f, 0.195f), wFog);
    } else {
      col = skyColor(rd);
      skyMask = 1.f;
    }

    // Crisp restrained lantern glow + twin faint horizontal lighthouse light beams!
    v3 ob = BEACON_POS - cam.ro;
    float bp = dot(ob, rd);
    if (bp > 0.f && (hit.kind == 0 || hit.t >= bp - 0.5f)) {
      v3 delta = (ob - rd * bp) / max(bp, 1.f);
      float bd = len(delta);
      col += v3(1.45f, 0.78f, 0.26f) * (std::exp(-bd * 165.f) * 0.48f + std::exp(-bd * 42.f) * 0.09f);
      // Faint volumetric rotating searchlight beams cutting across the misty fjord
      float beam = std::exp(-std::fabs(delta.y + delta.x * 0.08f) * (160.f / (1.f + std::fabs(delta.x) * 18.f)))
                 * std::exp(-std::fabs(delta.x) * 8.5f) * ss(0.002f, 0.018f, std::fabs(delta.x));
      col += v3(0.95f, 0.78f, 0.48f) * beam * 0.11f;
    }
    return {col, depth, waterMask, skyMask};
  });
}
