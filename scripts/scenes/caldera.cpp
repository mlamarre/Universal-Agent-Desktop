// Caldera — Icelandic obsidian volcanic basalt canyon & braided molten lava river
// with organic dark cooling pahoehoe crust rafts, fine incandescent veins, and a
// smoking stratovolcano silhouette at brooding twilight.
#include "common.hpp"

inline float riverCenter(float z) {
  return 4.6f * std::sin(z * 0.040f - 0.35f) + 2.2f * std::sin(z * 0.088f + 0.8f) - 1.2f;
}
inline float riverHalfW(float z) {
  return 3.9f + 1.3f * std::sin(z * 0.052f + 1.2f) + max(0.f, -z) * 0.012f;
}

inline float canyonH(float x, float z, float& riverDist, int oct = 7) {
  float cx = riverCenter(z);
  float hw = riverHalfW(z);
  riverDist = std::fabs(x - cx) - hw;
  float cx2 = cx - 4.5f * std::cos(z * 0.058f + 0.5f) - 2.4f;
  float rd2 = std::fabs(x - cx2) - 1.15f;
  riverDist = min(riverDist, rd2 + ss(22.f, 0.f, -z) * 1.8f);

  float distZ = max(0.f, -z);
  float wx = fbm2(x * 0.055f, z * 0.055f, 3) * 4.5f;
  float bank = ss(-1.0f, 5.2f, riverDist + wx * 0.65f);
  float wall = ss(4.2f, 24.f, riverDist + wx);

  float r1 = ridged2((x + wx * 0.5f) * 0.026f + 5.1f, z * 0.026f - 2.3f, oct, 0.56f);
  float r2 = ridged2(x * 0.092f, z * 0.092f + 13.7f, max(3, oct - 2), 0.54f);
  float r3 = oct >= 6 ? ridged2(x * 0.28f - 7.f, z * 0.28f + 3.f, 3, 0.52f) : 0.5f;

  // Sculpted jagged volcanic canyon cliffs with soft subtle strata terraces (no blocky discontinuities!)
  float rawWall = wall * (9.5f + 17.5f * r1 + 5.8f * r2 + (r3 - 0.5f) * 1.8f);
  float strata = std::sin(rawWall * 1.15f + fbm2(x * 0.14f, z * 0.14f, 3) * 2.2f) * 0.35f;
  float cliffH = rawWall + strata * wall;

  // Rough dark ropy cooled pahoehoe crust banks rising cleanly above the flat molten channel
  float pahoehoe = bank * (0.45f + 0.95f * fbm2u(x * 0.42f, z * 0.42f, max(3, oct - 2), 0.56f));
  float channel = 0.06f * fbm2(x * 0.8f, z * 0.35f, 3);
  // Gently lift far valley floor past z = -105 so it meets the volcano skirt cleanly with zero sky gap
  float farFloor = ss(100.f, 165.f, distZ) * 4.8f;
  float plainH = max(0.f, pahoehoe + channel + farFloor);

  // Monumental distant stratovolcano cone rising beyond the misty valley mouth
  float vx = (x + 10.f) / 42.f, vz = (z + 162.f) / 40.f;
  float vr = std::hypot(vx, vz);
  float cone = max(0.f, 1.f - vr) * 44.f * (0.76f + 0.36f * r1);
  float calderaCut = ss(0.24f, 0.06f, vr) * 8.5f;
  float volc = max(0.f, cone - calderaCut) * ss(85.f, 125.f, distZ);
  float farRidge = ss(105.f, 195.f, distZ) * (4.f + 15.f * r1);

  return max(plainH + cliffH, max(volc, farRidge));
}

inline v3 canyonNormal(float x, float z, float t) {
  float e = clamp(t * 0.0018f, 0.025f, 0.65f);
  float rd;
  float hx = canyonH(x + e, z, rd, 7) - canyonH(x - e, z, rd, 7);
  float hz = canyonH(x, z + e, rd, 7) - canyonH(x, z - e, rd, 7);
  return norm(v3(-hx, 2.f * e, -hz));
}

// Realistic Icelandic Fagradalsfjall molten lava: mostly dark blackened cooling crust rafts
// torn open by organic, domain-warped, narrow incandescent crimson-orange-gold veins!
inline float magmaTemp(float x, float y, float z, float riverDist) {
  // Strictly keep lava inside the flat valley floor (NEVER climbing up the distant volcano cone!)
  float floorMask = ss(1.35f, 0.22f, y) * ss(-120.f, -88.f, z);
  if (floorMask <= 0.001f) {
    // Only a subtle delicate glowing magma notch right inside the distant volcano summit crater lip
    float vr = std::hypot((x + 10.f) / 6.2f, (z + 162.f) / 5.2f);
    if (vr < 1.3f && y > 26.f) {
      float cr = gauss(vr * 1.45f) * ss(26.f, 31.f, y) * ss(36.f, 32.f, y);
      float streak = ss(0.22f, 0.72f, fbm2u(x * 0.45f, y * 0.35f, 3));
      return sat(cr * streak * 0.72f);
    }
    return 0.f;
  }

  // Flow-aligned coordinate stretched smoothly along the winding river centerline
  float u = x - riverCenter(z);
  float v = z * 0.34f;
  // Strong multi-octave viscous fluid domain warping breaks up ALL geometric regularity!
  float qx = fbm2(u * 0.36f, v * 0.42f, 4, 0.56f) * 2.15f;
  float qy = fbm2(u * 0.36f + 7.4f, v * 0.42f - 5.2f, 4, 0.56f) * 2.65f;
  float rx = fbm2((u + qx) * 0.78f + 1.9f, (v + qy) * 0.85f, 4, 0.54f) * 1.15f;
  float ry = fbm2((u + qx) * 0.78f - 6.3f, (v + qy) * 0.85f + 4.1f, 4, 0.54f) * 1.35f;

  // Narrow jagged incandescent tear ribbons via warped ridged noise (no regular polygons!)
  float f1 = ridged2((u + qx + rx) * 0.62f, (v + qy + ry) * 0.48f, 5, 0.54f);
  float f2 = ridged2((u - ry * 0.7f) * 1.45f + 11.f, (v + rx * 0.7f) * 1.15f, 4, 0.52f);
  float crust = fbm2u(u * 0.52f + qx * 0.45f, v * 0.55f + qy * 0.45f, 4);

  // Taper width naturally toward the cooled edges; hottest active ribbon down the central thread
  float edgeWarp = fbm2(u * 0.55f, v * 0.85f, 3) * 1.15f;
  float inRiver = ss(0.45f, -0.95f, riverDist + edgeWarp);
  float centerThread = std::exp(-sq((u + qx * 0.65f) / 1.45f));

  // Rich dramatic obsidian-black cooling crust rafts (~62%) cracked open by vivid braided molten lava rivers (~38%)
  float vein1 = std::pow(ss(0.42f, 0.88f, f1), 1.65f);
  float vein2 = std::pow(ss(0.50f, 0.92f, f2), 1.95f) * 0.72f;
  float hotCore = centerThread * ss(0.32f, 0.78f, crust) * (0.48f + 0.65f * vein1);

  float temp = inRiver * (vein1 * 0.95f + vein2 * 0.58f + hotCore * 0.92f);
  // Subtle glowing cooling fractures branching into adjacent cooled pahoehoe plain
  float bankHair = ss(2.8f, 0.0f, max(0.f, riverDist)) * std::pow(ss(0.68f, 0.96f, f1), 2.3f) * 0.58f;
  return sat(max(temp, bankHair) * floorMask);
}

inline v3 volcanicSky(v3 rd) {
  float y = max(rd.y, 0.f);
  v3 zen = {0.010f, 0.013f, 0.028f};
  v3 mid = {0.034f, 0.030f, 0.052f};
  v3 hor = {0.165f, 0.062f, 0.028f};
  v3 col = mix(hor, mid, ss(0.0f, 0.22f, y));
  col = mix(col, zen, ss(0.16f, 0.62f, y));

  float az = std::atan2(rd.x, -rd.z);
  float vGlow = gauss((az + 0.068f) * 4.8f) * std::exp(-y * 8.5f);
  col += v3(0.68f, 0.18f, 0.04f) * vGlow * 0.58f;
  col += v3(0.28f, 0.08f, 0.03f) * gauss((az + 0.02f) * 2.0f) * std::exp(-y * 5.2f) * 0.32f;

  // Faint crisp stars peeking through the upper twilight zenith
  if (y > 0.18f) {
    v2 uv = {az, std::asin(clamp(rd.y, -1.f, 1.f))};
    v2 g = uv * 230.f;
    int ix = (int)std::floor(g.x), iy = (int)std::floor(g.y);
    if (h2(ix + 9, iy - 17) > 0.988f) {
      v2 o = h22(ix, iy) * 0.6f + v2(0.2f);
      float s = ss(0.14f, 0.01f, std::hypot(g.x - ix - o.x, g.y - iy - o.y));
      col += v3(0.78f, 0.84f, 0.96f) * s * ss(0.18f, 0.42f, y) * 0.65f;
    }
  }

  if (y > 0.01f) {
    v2 cp = v2(rd.x, rd.z) / (y + 0.15f) * v2(0.85f, 1.55f);
    float w = fbm2(cp.x * 0.45f, cp.y * 0.45f, 4);
    float n = fbm2u(cp.x * 1.4f + w * 2.4f, cp.y * 1.4f - w * 1.1f, 6, 0.56f);
    float mask = ss(0.34f, 0.78f, n) * ss(0.01f, 0.14f, y);
    float pa = az + 0.068f - max(0.f, y - 0.10f) * 1.05f;
    float plumeEnv = gauss(pa / (0.055f + max(0.f, y - 0.10f) * 0.88f)) * ss(0.08f, 0.16f, y) * ss(0.54f, 0.18f, y);
    float plumeN = fbm2u(az * 9.5f - y * 5.5f + w, y * 13.f, 5);
    float plume = plumeEnv * ss(0.28f, 0.72f, plumeN);

    v3 ashDark = {0.016f, 0.015f, 0.024f};
    v3 ashLit  = {0.36f, 0.11f, 0.042f};
    float under = sat((1.f - n) * 0.85f * std::exp(-y * 4.2f) + vGlow * 0.92f);
    col = mix(col, mix(ashDark, ashLit, under), mask * 0.78f);
    v3 pCol = mix(v3(0.024f, 0.020f, 0.026f), v3(0.68f, 0.20f, 0.058f), ss(0.38f, 0.11f, y) * (0.35f + 0.65f * plumeN));
    col = mix(col, pCol, plume * 0.76f);
  }
  return col;
}

int main(int argc, char** argv) {
  Camera cam(v3(0.8f, 5.2f, 6.0f), v3(-1.2f, 3.8f, -45.0f), 48.f);
  return renderMain(argc, argv, [&](float u, float v, float aspect) -> Sample {
    v3 rd = cam.ray(u, v, aspect);
    float t = 1.6f, prevT = t, rdist = 0.f;
    bool hit = false;
    for (int i = 0; i < 240; i++) {
      v3 p = cam.ro + rd * t;
      float h = p.y - canyonH(p.x, p.z, rdist, t < 80.f ? 7 : 5);
      if (h < 0.f) {
        float a = prevT, b = t;
        for (int k = 0; k < 6; k++) {
          float m = 0.5f * (a + b);
          v3 pm = cam.ro + rd * m;
          if (pm.y - canyonH(pm.x, pm.z, rdist, 7) < 0.f) b = m; else a = m;
        }
        t = b; hit = true; break;
      }
      prevT = t;
      t += clamp(h * 0.38f, 0.07f, max(0.28f, t * 0.028f));
      if (t > 320.f || p.y > 56.f) break;
    }
    if (!hit && rd.y < -0.002f) {
      t = min(310.f, (0.2f - cam.ro.y) / rd.y);
      hit = true;
    }

    if (!hit) return {volcanicSky(rd), 0.f, 0.f, 0.f};

    v3 p = cam.ro + rd * t;
    canyonH(p.x, p.z, rdist, 7);
    v3 n = canyonNormal(p.x, p.z, t);

    // Rich Erg-inspired nested fractured obsidian & columnar basalt cliff detail
    float flute  = fbm2(p.x * 2.0f + p.z * 1.7f, p.y * 0.28f, 5, 0.58f);
    float crack  = ridged2(p.x * 0.65f, p.z * 0.65f + p.y * 0.35f, 4, 0.56f);
    float strata = fbm2(p.x * 0.45f, p.y * 2.4f, 4, 0.56f);
    float grain  = fbm2(p.x * 5.2f, p.z * 5.2f, 3, 0.56f);
    float ropy   = std::sin((p.x - riverCenter(p.z)) * 3.2f + p.z * 2.6f + flute * 3.5f) * 0.5f + 0.5f;
    float onFloor = ss(1.4f, 0.2f, p.y);
    n = norm(n + v3(flute * 0.26f + grain * 0.12f, strata * 0.16f + (crack - 0.5f) * 0.18f + ropy * onFloor * 0.14f, flute * 0.22f + grain * 0.12f));

    v3 basalt = mix(v3(0.012f, 0.013f, 0.018f), v3(0.052f, 0.055f, 0.066f), sat(0.42f + flute * 0.78f + (crack - 0.5f) * 0.48f));
    basalt *= 0.78f + 0.44f * grain;
    // Cooled obsidian lava crust rafts stay deeply dark & glossy for stunning contrast against incandescent fissures
    float inCrust = ss(1.5f, -1.2f, rdist) * onFloor;
    basalt *= mixf(1.f, 0.48f, inCrust);
    float gloss = mixf(0.38f, 0.78f, onFloor * ropy);

    // Cool moody slate-indigo twilight sky light on upper basalt column caps (brings out crisp 3D cliff relief!)
    v3 skyDir = norm(v3(0.34f, 0.84f, -0.42f));
    float skyNdl = 0.22f + 0.78f * max(0.f, dot(n, skyDir));
    v3 coolSky = mix(v3(0.032f, 0.044f, 0.078f), v3(0.22f, 0.29f, 0.44f), ss(0.22f, 0.90f, n.y));
    float fres = 0.04f + 0.96f * std::pow(1.f - max(0.f, dot(n, -rd)), 4.4f);
    v3 col = basalt * coolSky * skyNdl * 2.15f + v3(0.16f, 0.22f, 0.36f) * fres * max(0.f, n.y) * gloss * 0.68f;

    // Warm copper-orange volcanic under-glow bounced upward onto canyon cliffs & banks (NOT washing out flat black crust!)
    float cx = riverCenter(p.z);
    v3 lavaPt = v3(cx + clamp(p.x - cx, -riverHalfW(p.z), riverHalfW(p.z)), 0.25f, min(p.z, -2.f));
    v3 toLava = lavaPt - p;
    float ld = len(toLava);
    v3 lDir = toLava / max(ld, 0.05f);
    float wallBias = ss(-0.5f, 2.8f, rdist) * 0.85f + ss(0.3f, 2.8f, p.y) * 0.65f;
    float underFace = sat(0.16f + 0.95f * dot(n, lDir) + 0.52f * max(0.f, -n.y));
    float underAtt = std::exp(-ld * 0.135f) / (0.85f + ld * 0.24f) * sat(wallBias + 0.08f);
    underAtt *= ss(-128.f, -82.f, p.z);
    float glowAmt = sat(underFace * underAtt * 2.05f);
    col += (basalt * 4.8f + v3(0.018f, 0.006f, 0.003f)) * v3(2.2f, 0.48f, 0.08f) * glowAmt;
    v3 hvl = norm(lDir - rd);
    col += v3(1.45f, 0.32f, 0.05f) * std::pow(max(0.f, dot(n, hvl)), 32.f) * underAtt * gloss * 0.95f;

    float heat = magmaTemp(p.x, p.y, p.z, rdist);
    if (heat > 0.02f) {
      col = mix(col, blackbody(heat), ss(0.02f, 0.16f, heat));
    }

    // Restrained smoky warm-underlit atmospheric valley haze (starts past foreground so black lava crust stays razor-sharp!)
    float fogD = 1.f - std::exp(-max(0.f, t - 26.f) * 0.0088f);
    float lowHaze = 0.42f + 0.72f * std::exp(-max(0.f, p.y) * 0.115f);
    float fog = sat(fogD * lowHaze);
    float hotHaze = ss(15.f, 0.f, max(0.f, rdist)) * std::exp(-max(0.f, p.y) * 0.14f) * ss(-135.f, -70.f, p.z);
    v3 fogCol = mix(v3(0.028f, 0.024f, 0.038f), v3(0.24f, 0.072f, 0.024f), sat(hotHaze * 0.72f + ss(70.f, 175.f, t) * 0.38f));
    col = mix(col, fogCol, fog);

    float depth = clamp(std::pow(14.f / max(t, 5.f), 0.74f), 0.05f, 1.f);
    return {col, depth, heat, sat(glowAmt + hotHaze * fog * 0.65f)};
  });
}
