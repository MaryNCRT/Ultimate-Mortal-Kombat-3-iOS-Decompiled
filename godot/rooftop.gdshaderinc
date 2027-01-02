// THE ROOFTOP, one light for both places it is seen in: under the main menu
// (rooftop.gd) and in a fight with HD MODELS (runtime/render/shaders/mkx.hlsli
// reads this same file). A change here is a change in the two of them; after
// one, the game's own are built with src/runtime/render/shaders/build.py.
//
// In HLSL's names; whoever reads it gives first, for its own language:
//   ROOF_PIC(uv, gx, gy)   the piece's picture, as it is
//   ROOF_SKY(uv)           the red sky, Mortal Kombat X's, as it is
// Places are metres from the stage's middle: right, up, towards the eye.
// What a piece is: 6 the sky, 7 the vortex, 8 9 10 the city from near to far,
// 11 the floor, 12 smoke, 13 the parapet, 14 gargoyles, 15 the temple,
// 16 the building. What comes back is as the screen shows it, and its alpha.
//
// THE STREET, under the options (street.gd) and in its fight, is lit by it too:
// 20 the sky, 21 22 23 24 the city from near to far, 25 the road with its lamps
// and stalls, 26 the pavement, 27 the bank, 28 the ground far off, 29 the
// papers in the wind, 30 what the lamps light in the air. No vortex there: the
// same red sky, the same cold night before it, and the street's own lamps.
//
// KAHN'S KAVE, in its fight: 40 the far wall, 41 the rock and the stairs, 42 the
// ground about it all, 43 the throne, 44 Shao Kahn, 45 the stalagmites, 46 the
// floor, 47 the lava, 48 the torches' glare, 49 their flames. No sky: the lava
// lights it from below, the two torches the throne, and a cold breath the front.

float roof_noise(float2 p)
{
    float2 i = floor(p);
    float2 f = p - i;
    float4 h = frac(sin(float4(dot(i, float2(12.71, 31.17)), dot(i + float2(1.0, 0.0), float2(12.71, 31.17)),
                               dot(i + float2(0.0, 1.0), float2(12.71, 31.17)), dot(i + float2(1.0, 1.0), float2(12.71, 31.17)))) * 4375.85);
    f = f * f * (3.0 - 2.0 * f);
    return lerp(lerp(h.x, h.y, f.x), lerp(h.z, h.w, f.x), f.y);
}

float roof_fbm(float2 p)
{
    float s = 0.0;
    float a = 0.5;
    for (int i = 0; i < 5; i++) {
        s += a * roof_noise(p);
        p = float2(1.6 * p.x - 1.2 * p.y, 1.2 * p.x + 1.6 * p.y) + 7.3;
        a *= 0.5;
    }
    return s;
}

float3 roof_linear(float3 c)
{
    return pow(max(c, float3(0.0, 0.0, 0.0)), float3(2.2, 2.2, 2.2));
}

// a flash inside the vortex now and then, dying
float roof_bolt(float t)
{
    float n = floor(t / 7.3);
    float s = t - n * 7.3 - 4.5 * roof_noise(float2(n * 3.7, 1.5));
    float b = max(0.55 + 0.45 * roof_noise(float2(n * 5.1, 9.5)) - s * 1.7, 0.0);
    return s < 0.0 ? 0.0 : b * b * (0.75 + 0.25 * sin(s * 47.0));
}

// Mortal Kombat X's red sky all round, two of it going by one another as its
// own does, lit by what flashes in the vortex; and over it the clouds that
// turn about the vortex, a ceiling seen from under it
float3 roof_heavens(float3 d, float3 hole, float t)
{
    float high = clamp(asin(clamp(d.y, -1.0, 1.0)) / 1.15, 0.0, 1.0);
    float2 uv = float2(atan2(d.x, -d.z) / 3.14159265, 0.985 - 0.97 * high);
    float3 far = roof_linear(ROOF_SKY(float2(frac(uv.x + t * 0.0009), uv.y)));
    float3 near = roof_linear(ROOF_SKY(float2(frac(0.37 - uv.x * 1.5 + t * 0.0023), uv.y * 0.93)));
    float3 c = far * 1.25 + near * 0.75 + float3(0.16, 0.006, 0.004) * (1.0 - smoothstep(-0.02, 0.20, d.y));
    c *= lerp(1.0, 0.35, smoothstep(0.30, 0.80, d.y));

    float2 q = d.xz / max(d.y + 0.16, 0.06) - hole.xz / max(hole.y + 0.16, 0.06);
    float r = length(q);
    float a = 2.6 / (0.6 + r) + t * 0.022;
    q = float2(cos(a) * q.x - sin(a) * q.y, sin(a) * q.x + cos(a) * q.y);
    float n = roof_fbm(q * 1.1 + float2(t * 0.012, 0.0));
    float m = roof_fbm(q * 2.7 - float2(0.0, t * 0.02) + n * 1.6);
    float thick = smoothstep(0.34, 0.78, n * 0.62 + m * 0.45);
    float lit = exp(-r * 0.55);
    float bolt = roof_bolt(t);
    float3 cloud = lerp(float3(0.010, 0.004, 0.005), float3(0.42, 0.030, 0.014), smoothstep(0.40, 0.75, m) * (0.16 + lit)) + float3(1.0, 0.30, 0.20) * bolt * lit * m * 0.6;
    return lerp(c * (1.0 + bolt * 0.5), cloud, thick * smoothstep(-0.02, 0.10, d.y) * 0.85);
}

// The vortex burns: its light on everything here goes up and down and round
// with it, never twice alike. How much, about 1, and where from
float roof_burn(float t)
{
    return 0.86 + 0.34 * roof_noise(float2(t * 1.7, 3.1)) + 0.16 * (roof_noise(float2(t * 6.3, 9.7)) - 0.5);
}
float3 roof_from(float t)
{
    return normalize(float3(-0.1685 + 0.20 * sin(t * 0.63) + 0.10 * (roof_noise(float2(t * 1.3, 5.0)) - 0.5), 0.6319, -0.7583));
}

// ACES, a little contrast and colour
float3 roof_shown(float3 c)
{
    float3 v = float3(dot(c, float3(0.59719, 0.35458, 0.04823)), dot(c, float3(0.07600, 0.90834, 0.01566)), dot(c, float3(0.02840, 0.13383, 0.83777))) * 1.8;
    v = (v * (v + 0.0245786) - 0.000090537) / (v * (0.983729 * v + 0.4329510) + 0.238081);
    v = float3(dot(v, float3(1.60475, -0.53108, -0.07367)), dot(v, float3(-0.10208, 1.10813, -0.00605)), dot(v, float3(-0.00327, -0.07276, 1.07602)));
    v = pow(clamp(v / 0.7966, float3(0.0, 0.0, 0.0), float3(1.0, 1.0, 1.0)), float3(1.0 / 2.2, 1.0 / 2.2, 1.0 / 2.2));
    v = lerp(float3(0.5, 0.5, 0.5), v, 1.08);
    float g = dot(v, float3(0.333333, 0.333333, 0.333333));
    return clamp(lerp(float3(g, g, g), v, 1.04), float3(0.0, 0.0, 0.0), float3(1.0, 1.0, 1.0));
}

// The street's lamps, where the stage has them: four posts with two heads each,
// and the bank's six globes. `s` the same on what shines, `v` to the eye
float3 street_lamps(float3 at, float3 n, float3 v, float tight, out float3 s)
{
    float3 c = float3(0.0, 0.0, 0.0);
    s = c;
    for (int i = 0; i < 14; i++) {
        float3 p;
        float3 hue = float3(0.80, 0.83, 0.74);
        float power;
        if (i < 8) {
            int post = i / 2;
            p = float3(post == 0 ? -8.87 : post == 1 ? -2.98 : post == 2 ? 2.92 : 8.46, 3.12, i - post * 2 == 0 ? -1.28 : -2.58);
        } else {
            int k = i - 8;
            p = k == 0 ? float3(-4.50, 2.28, -9.30) : k == 1 ? float3(-4.02, 2.17, -9.30) : k == 2 ? float3(4.46, 2.28, -9.30)
              : k == 3 ? float3(4.93, 2.17, -9.30) : k == 4 ? float3(-2.16, 1.60, -10.05) : float3(2.18, 1.60, -10.05);
            hue = float3(1.0, 0.62, 0.27);
        }
        float3 l = p - at;
        float d = length(l);
        l /= max(d, 0.001);
        if (i < 8)                      // hooded: down, and a little about
            power = 2.6 * smoothstep(0.42, 0.92, l.y) / (1.0 + d * d * 0.42);
        else
            power = 0.62 / (0.25 + d * d * 1.5);
        c += hue * power * clamp(dot(n, l) * 0.8 + 0.2, 0.0, 1.0);
        s += hue * (i < 8 ? 1.0 : 0.5) * pow(clamp(dot(reflect(-v, n), l), 0.0, 1.0), tight) / (1.0 + d * 0.25);
    }
    return c;
}

float roof_grey(float2 uv, float2 gx, float2 gy)
{
    return dot(ROOF_PIC(uv, gx, gy).rgb, float3(0.3, 0.55, 0.15));
}

// ---- KAHN'S KAVE

float cave_hash(float2 p)
{
    float3 q = frac(float3(p.x, p.y, p.x) * 0.1031);
    q += dot(q, q.yzx + 33.33);
    return frac((q.x + q.y) * q.z);
}
float cave_noise(float2 p)
{
    float2 i = floor(p);
    float2 f = p - i;
    f = f * f * (3.0 - 2.0 * f);
    return lerp(lerp(cave_hash(i), cave_hash(i + float2(1.0, 0.0)), f.x), lerp(cave_hash(i + float2(0.0, 1.0)), cave_hash(i + float2(1.0, 1.0)), f.x), f.y);
}
float cave_fbm(float2 p)
{
    float s = 0.0;
    float a = 0.5;
    for (int i = 0; i < 5; i++) {
        s += a * cave_noise(p);
        p = float2(1.6 * p.x - 1.2 * p.y, 1.2 * p.x + 1.6 * p.y) + 7.3;
        a *= 0.5;
    }
    return s;
}

float3 cave_torch(int i) { return float3(i == 0 ? -0.5 : 1.5, 1.78, -5.86); }
float cave_flame(float t, float i) { return 0.80 + 0.30 * cave_noise(float2(t * 5.3 + i * 17.0, 2.0 + i)) + 0.12 * (cave_noise(float2(t * 14.0, i * 9.0)) - 0.5); }
float cave_breath(float t) { return 0.86 + 0.28 * cave_noise(float2(t * 0.6, 4.0)); }

// the lava on a face: a lake behind the floor, from side to side, under it all
float3 cave_lava(float3 at, float3 n, float t)
{
    float3 q = float3(at.x, -0.12, clamp(at.z, -7.3, -4.1)) - at;
    float d2 = dot(q, q);
    float3 l = normalize(q + float3(0.0, -0.02, at.z < -5.6 ? 0.55 : -0.10));
    float patch_ = lerp(0.55, 1.35, cave_fbm(float2(at.x * 0.7 + t * 0.05, t * 0.11)));      // it flows: brighter here, then there
    return float3(1.0, 0.185, 0.030) * clamp(dot(n, l) * 0.68 + 0.32, 0.0, 1.0) * patch_ * cave_breath(t) / (0.22 + d2 * 1.15);
}

float3 cave_torches(float3 at, float3 n, float3 v, float tight, float t, out float3 s)
{
    float3 c = float3(0.0, 0.0, 0.0);
    s = c;
    for (int i = 0; i < 2; i++) {
        float3 l = cave_torch(i) + float3(0.0, 0.10, 0.28) - at;
        float d = length(l);
        l /= max(d, 0.001);
        float3 hue = float3(1.0, 0.44, 0.13) * cave_flame(t, float(i));
        c += hue * clamp(dot(n, l) * 0.85 + 0.15, 0.0, 1.0) * 1.15 / (0.30 + d * d * 0.85);
        s += hue * pow(clamp(dot(reflect(-v, n), l), 0.0, 1.0), tight) / (0.6 + d * 0.5);
    }
    return c;
}

// rock as it stands: columns with sharp ridges, split across
float cave_rock(float2 p)
{
    float2 q = p + float2((cave_fbm(p * 2.4) - 0.5) * 0.30, (cave_fbm(p * 2.1 + 40.0) - 0.5) * 0.35);
    float a = cave_noise(float2(q.x * 1.25, q.y * 0.30));
    float b = 1.0 - abs(2.0 * cave_noise(float2(q.x * 3.1 + 5.0, q.y * 0.75)) - 1.0);
    return a * 0.55 + b * b * 0.16 + cave_fbm(p * float2(5.5, 3.6) + 20.0) * 0.42;
}

// the ground's stone, the same under the floor's picture and past its edges
float3 cave_ground(float3 at)
{
    float2 p = at.xz;
    float slab = cave_fbm(p * 1.3);
    float grain = cave_fbm(p * 9.0);
    return float3(0.066, 0.052, 0.047) * lerp(0.75, 1.15, slab) * lerp(0.55, 1.45, grain);
}

float4 cave_look(float kind, float2 uv, float2 gx, float2 gy, float3 at, float3 px, float3 py, float3 n0, float3 eye, float lt, float ao, float t)
{
    float3 e = at - eye;
    float far = length(e);
    float3 d = e / max(far, 0.001);
    float3 v = -d;
    float4 pic = ROOF_PIC(uv, gx, gy);
    float3 al = roof_linear(pic.rgb);
    float lum = dot(al, float3(0.3, 0.55, 0.15));
    float grey = roof_grey(uv, gx, gy);
    if (kind > 48.5)                    // the flames, added
        return float4(roof_shown(al * float3(1.5, 0.80, 0.34) * 1.5), 1.0);
    if (kind > 47.5)                    // their glare: warm and small, no white ball
        return float4(roof_shown(lum * lum * float3(0.62, 0.20, 0.050) * 0.55 * cave_flame(t, at.x > 0.5 ? 1.0 : 0.0)), 1.0);
    if (kind > 46.5) {                  // the lava: crust going by, what burns under it in the cracks
        float2 p = at.xz * float2(0.85, 1.7) + float2(t * 0.045, 0.0);
        float w = cave_fbm(p + float2(0.0, t * 0.02));
        float cracks = 1.0 - smoothstep(0.0, 0.16, abs(cave_fbm(p * 1.9 + w * 1.7 - float2(t * 0.03, 0.0)) - 0.48));
        float hot = clamp(cracks * 0.85 + smoothstep(0.42, 0.75, w) * 0.65, 0.0, 1.0);
        float3 c = lerp(float3(0.045, 0.004, 0.002), float3(0.95, 0.150, 0.018), hot) + float3(0.70, 0.36, 0.07) * pow(hot, 6.0) * 0.8;
        return float4(roof_shown(c * cave_breath(t) * (1.0 - smoothstep(4.6, 7.0, abs(at.x - 0.45)))), 1.0);
    }

    if (kind < 40.5)                    // one wall, seen through what stands before it: no edge of a card
        at = eye + d * ((-9.44 - eye.z) / min(d.z, -0.05));

    // the face, and the relief its picture suggests
    float3 f = cross(px, py);
    f *= rsqrt(max(dot(f, f), 1e-20));
    if (dot(f, d) > 0.0)
        f = -f;
    float3 g = dot(n0, n0) > 0.25 ? normalize(n0) : f;
    if (dot(g, f) < 0.0)
        g = -g;
    float sg = gx.x * gy.y - gy.x * gx.y < 0.0 ? -1.0 : 1.0;
    float3 a = (px * gy.y - py * gx.y) * sg;
    float3 b = (py * gx.x - px * gy.x) * sg;
    a -= g * dot(g, a);
    b -= g * dot(g, b);
    a *= rsqrt(max(dot(a, a), 1e-20));
    b *= rsqrt(max(dot(b, b), 1e-20));
    float2 slope = float2(roof_grey(uv + float2(0.002, 0.0), gx, gy), roof_grey(uv + float2(0.0, 0.002), gx, gy)) - grey;
    slope *= 4.0 / (1.0 + far * 0.10);

    float red = clamp((al.r - max(al.g, al.b) * 1.6) * 3.0, 0.0, 1.0);     // the light painted on them: the lava's, and it is alive now
    float worn = lerp(0.62, 1.15, cave_fbm(float2(at.x + at.z * 0.7, at.y) * 2.1));
    float foot = 1.0;
    float shine = 0.010;
    float tight = 14.0;
    float front = 1.0;                  // how much of the light over the fight reaches it
    float3 glow = float3(0.0, 0.0, 0.0);
    if (kind < 40.5) {                  // the far wall: rock where there was nothing, dying upwards and to the sides
        float h = cave_rock(at.xy);
        float2 k = float2(cave_rock(at.xy + float2(0.03, 0.0)), cave_rock(at.xy + float2(0.0, 0.03))) - h;
        float s_ = max(al.g, al.b) * 1.35 * (1.0 - red);           // the arch and the crags drawn on what stands before it
        g = normalize(float3(-k.x * 9.0, -k.y * 9.0, 1.0));
        al = float3(0.120, 0.100, 0.098) * lerp(0.20, 1.2, smoothstep(0.35, 0.85, h)) + float3(1.0, 0.86, 0.80) * s_ * 6.0 / (1.0 + s_ * 14.0);
        foot = (1.0 - smoothstep(1.4, 5.6, at.y)) * (1.0 - smoothstep(6.8, 9.9, abs(at.x - 0.4)));
        front = 0.20;
        glow = float3(0.060, 0.0075, 0.0015) * exp(-max(at.y, 0.0) * 0.9) * lerp(0.25, 1.2, h) * foot;
    } else if (kind < 41.5) {
        float s_ = max(al.g, al.b) * 1.35 + al.r * 0.06;
        al = float3(1.0, 0.90, 0.86) * (s_ * 9.0 / (1.0 + s_ * 18.0) + 0.045);
        glow = float3(1.0, 0.150, 0.022) * red * pow(pic.r, 2.2) * lerp(0.15, 1.0, cave_fbm(at.xy * 2.6 + float2(0.0, -t * 0.25))) * 0.55 * exp(-max(at.y, 0.0) * 1.5);
        foot = lerp(0.40, 1.0, smoothstep(-0.2, 1.4, at.y));
        front = 0.85;
    } else if (kind < 42.5) {
        al = cave_ground(at);
        foot = lerp(0.45, 1.0, smoothstep(-3.6, 0.2, at.z)) * (at.y < -0.03 ? 0.4 : 1.0);
    } else if (kind < 43.5) {           // the throne: stone and old hide, not red paint
        float s_ = lum * 1.1 + al.r * 0.22;
        al = lerp(float3(1.0, 0.56, 0.44) * s_, al, 0.30) * 3.1 / (1.0 + s_ * 7.0) + 0.028;
        foot = lerp(0.35, 1.0, smoothstep(-0.2, 1.2, at.y));
        front = 0.62;
        shine = 0.05;
    } else if (kind < 44.5) {
        al = lerp(float3(1.0, 0.86, 0.74) * lum * 1.3, al, 0.55) * 2.0 / (1.0 + lum * 2.5) + 0.004;
        foot = lerp(0.45, 1.0, smoothstep(0.35, 1.3, at.y));
        front = 0.75;
        shine = 0.09;
        tight = 22.0;
    } else if (kind < 45.5) {
        float s_ = max(al.g, al.b) * 1.2 + al.r * 0.12;
        al = float3(1.0, 0.80, 0.71) * (s_ * 8.0 / (1.0 + s_ * 18.0) + 0.050);
        glow = float3(1.0, 0.150, 0.022) * red * pow(pic.r, 2.2) * 0.50 * exp(-max(at.y, 0.0) * 1.9);
        foot = lerp(0.35, 1.0, smoothstep(-0.1, 1.1, at.y));
        front = 0.75;
    } else {                            // the floor: the grate over the fire, iron, and worn stone
        float fire = smoothstep(0.10, 0.45, al.r - al.b);
        float pulse = lerp(0.35, 1.25, cave_fbm(at.xz * 1.5 + float2(t * 0.16, t * 0.07))) * cave_breath(t);
        glow = pow(max(pic.rgb, 0.0), float3(2.2, 1.7, 2.0)) * float3(0.95, 0.40, 0.16) * fire * pulse * 0.62;
        float iron = smoothstep(0.0, 0.03, al.b - al.r);
        al *= lerp(float3(4.2, 3.7, 3.6) / (1.0 + lum * 12.0) * lerp(0.6, 1.25, cave_fbm(at.xz * 7.0)), float3(1.25, 1.28, 1.38), iron) * (1.0 - fire * 0.85);
        al += cave_ground(at) * (1.0 - fire) * (1.0 - iron);     // it goes on where the picture was black
        shine = lerp(0.030, 0.16, iron) * (1.0 - fire);
        tight = 26.0;
        foot = lerp(0.45, 1.0, smoothstep(-3.6, 0.2, at.z));
    }
    float3 n = normalize(g - (a * slope.x + b * slope.y));
    float hollow = kind > 40.5 && kind < 45.5 && !(kind > 41.5 && kind < 42.5) ? lerp(0.50, 1.0, smoothstep(0.02, 0.25, grey)) : 1.0;

    // before any lamp: embers from below, cold from the open front, nothing above
    float3 air = lerp(float3(0.095, 0.017, 0.008), float3(0.050, 0.052, 0.072), clamp(n.y * 0.45 + n.z * 0.35 + 0.5, 0.0, 1.0));
    float3 c = al * air * foot * worn * hollow * ao;
    float3 s;
    float3 fires = cave_torches(at, n, v, tight, t, s);
    float shut = lerp(1.0, ao, 0.6) * lerp(hollow, 1.0, 0.4);
    c += al * worn * shut * (cave_lava(at, n, t) * 1.15 + fires * 1.15);
    c += s * shine * hollow;
    // over the fight, from the front and above: the one its shadows are of
    float3 l1 = float3(-0.36, 0.80, 0.48);
    float pool = exp(-dot(at.xz - float2(0.4, 0.6), at.xz - float2(0.4, 0.6)) * 0.050);
    float3 c1 = float3(0.78, 0.66, 0.62) * 1.55 * front * lerp(0.28, 1.0, lt) * (kind > 45.5 || (kind > 41.5 && kind < 42.5) ? pool : 1.0);
    c += al * c1 * clamp(dot(n, l1), 0.0, 1.0) * foot * worn * shut;
    // the edge the lake behind gives what stands before it
    if (kind > 42.5 && kind < 45.5) {
        float edge = dot(g, v);
        c += float3(0.62, 0.100, 0.018) * pow(1.0 - clamp(edge, 0.0, 1.0), 3.0) * smoothstep(0.0, 0.25, edge) * (0.06 + al) * exp(-max(at.y, 0.0) * 0.8);
    }
    c += glow * (kind > 45.5 ? 1.0 : cave_breath(t));
    // the heat over the lake, thinner upwards; never over the floor
    float deep = clamp((-3.4 - at.z) / 4.5, 0.0, 1.0) * (1.0 - smoothstep(5.6, 8.6, abs(at.x - 0.45)));
    c = lerp(c, float3(0.060, 0.0085, 0.0025), deep * 0.42 * exp(-max(at.y, 0.0) * 1.1) * lerp(0.4, 1.2, cave_fbm(float2(at.x * 0.8 + t * 0.06, at.y * 1.4 - t * 0.14))));
    return float4(roof_shown(c), 1.0);
}

// A fighter there: the lake behind and below him, the torches, the cold front
float3 cave_fighter(float3 c, float3 al, float3 n, float3 g, float3 v, float hollow, float high, float t)
{
    float foot = lerp(0.62, 1.0, smoothstep(0.0, 0.9, high));
    float deep = lerp(0.45, 1.0, hollow) * foot;
    float3 air = lerp(float3(0.130, 0.026, 0.012), float3(0.085, 0.082, 0.098), clamp(n.y * 0.45 + n.z * 0.35 + 0.5, 0.0, 1.0));
    float3 l1 = float3(-0.36, 0.80, 0.48);
    float3 l0 = normalize(float3(0.10, 0.05, -1.0));
    float up = (n.y * 0.5 + 0.5) * 0.6 + clamp(dot(n, l1) * 0.5 + 0.5, 0.0, 1.0) * 0.4;
    float burn = cave_breath(t) * lerp(0.9, 1.1, cave_flame(t, 0.0));
    c *= lerp(0.42, 1.18, smoothstep(0.18, 0.88, up)) * lerp(0.6, 1.0, deep);
    c += al * air * deep;
    c += al * float3(0.78, 0.66, 0.62) * clamp(dot(n, l1), 0.0, 1.0) * 0.30 * deep;
    c += al * float3(1.0, 0.235, 0.050) * clamp((dot(n, l0) + 0.20) / 1.20, 0.0, 1.0) * 0.95 * deep * burn;
    float edge = pow(1.0 - clamp(dot(lerp(g, n, 0.5), v), 0.0, 1.0), 2.4) * clamp(dot(g, l0) * 0.7 + 0.55, 0.0, 1.0);
    return c + float3(1.15, 0.260, 0.060) * edge * (0.14 + al) * hollow * burn;
}

// SCISLAC (60 the floor, 61 the rock): the vortex behind it all, violet, and a
// cold light over the fight. What turns behind them is the game's own, as it is
float scis_breath(float t) { return 0.90 + 0.20 * cave_noise(float2(t * 0.45, 11.0)); }
float3 scis_from(float t) { return normalize(float3(0.18 * sin(t * 0.37), 0.42, -0.90)); }

// the vortex as what shines sees it: dark at its heart, its arms round it going
// by, the violet thinner outwards. r: which way; blur: how worn the mirror is
float3 scis_sky(float3 r, float t, float blur)
{
    float2 p = r.xy / max(-r.z, 0.12) - float2(-0.02, 0.10);
    p.y *= 1.35;
    float o = length(p);
    float w = atan2(p.y, p.x) + t * 0.10 + 1.3 * log(o + 0.12);
    float arms = cave_fbm(float2(cos(w), sin(w)) * (1.5 + o) + 9.0);
    arms = lerp(smoothstep(0.28, 0.72, arms), 0.45, blur);
    float heart = smoothstep(0.14, 0.62 + blur * 0.2, o);
    float3 c = lerp(float3(0.10, 0.045, 0.42), float3(0.62, 0.38, 1.35), arms * arms) * heart;
    return c * lerp(1.0, 0.45, smoothstep(0.9, 2.6, o)) * smoothstep(-0.25, 0.05, -r.z);
}

// what a light shines on a face as rough as that
float scis_shine(float3 n, float3 v, float3 l, float rough, float f0)
{
    float3 h = normalize(l + v);
    float a2 = max(rough * rough * rough * rough, 0.004);
    float k = clamp(dot(n, h), 0.0, 1.0);
    k = k * k * (a2 - 1.0) + 1.0;
    return min(a2 / (k * k) * f0 * 0.25 * clamp(dot(n, l), 0.0, 1.0) / max(dot(n, v), 0.25), 0.55);
}

float4 scis_look(float kind, float2 uv, float2 gx, float2 gy, float3 at, float3 px, float3 py, float3 n0, float3 eye, float lt, float ao, float t)
{
    float3 e = at - eye;
    float far = length(e);
    float3 d = e / max(far, 0.001);
    float3 v = -d;
    float3 al = roof_linear(ROOF_PIC(uv, gx, gy).rgb);
    float grey = roof_grey(uv, gx, gy);
    float3 f = cross(px, py);
    f *= rsqrt(max(dot(f, f), 1e-20));
    if (dot(f, d) > 0.0)
        f = -f;
    float3 g = dot(n0, n0) > 0.25 ? normalize(n0) : f;
    if (dot(g, f) < 0.0)
        g = -g;
    float sg = gx.x * gy.y - gy.x * gx.y < 0.0 ? -1.0 : 1.0;
    float3 a = (px * gy.y - py * gx.y) * sg;
    float3 b = (py * gx.x - px * gy.x) * sg;
    a -= g * dot(g, a);
    b -= g * dot(g, b);
    a *= rsqrt(max(dot(a, a), 1e-20));
    b *= rsqrt(max(dot(b, b), 1e-20));
    float2 slope = float2(roof_grey(uv + float2(0.002, 0.0), gx, gy), roof_grey(uv + float2(0.0, 0.002), gx, gy)) - grey;
    slope *= 3.6 / (1.0 + far * 0.10);
    float3 l0 = scis_from(t);
    float3 l1 = float3(-0.36, 0.80, 0.48);
    float breath = scis_breath(t);
    float shadow = clamp(lt, 0.0, 1.0);
    bool rock = kind > 60.5;
    float up = smoothstep(0.7, 0.95, g.y);

    // the floor: stone polished by who fought there, worn dull at places
    float worn = lerp(0.70, 1.16, cave_fbm(float2(at.x + at.z * 0.7, at.y + at.z * 0.5) * 1.9));
    float gloss = rock ? 0.0 : smoothstep(0.40, 0.64, cave_fbm(at.xz * float2(0.8, 1.1) + 3.0) + (0.34 - grey) * 0.35) * up;
    al *= rock ? float3(1.05, 1.02, 1.25) : float3(0.74, 0.64, 1.42) * lerp(1.0, 0.55, gloss);   // the violet its picture was given by the old light
    float rough = rock ? 0.38 : lerp(0.66, 0.30, gloss);
    float f0 = rock ? 0.055 : lerp(0.030, 0.050, gloss);
    float hollow = lerp(0.38, 1.0, smoothstep(0.03, 0.30, grey));
    float foot = rock ? lerp(0.30, 1.0, smoothstep(-0.6, 1.6, at.y)) : lerp(0.42, 1.0, smoothstep(-0.26, -0.02, at.y));
    float mid = exp(-dot(at.xz - float2(0.2, 0.5), at.xz - float2(0.2, 0.5)) * 0.030);      // softer to the sides
    float3 n = normalize(g - (a * slope.x + b * slope.y) * (1.0 - gloss * 0.70));
    float nv = max(dot(n, v), 0.001);

    // before any lamp: violet from the vortex behind, cold from before, little from below
    float3 air = lerp(float3(0.20, 0.13, 0.50), float3(0.20, 0.21, 0.36), clamp(n.z * 0.65 + 0.5, 0.0, 1.0));
    air = lerp(float3(0.045, 0.030, 0.11), air, clamp(n.y * 0.5 + 0.5, 0.0, 1.0));
    float3 c = al * air * foot * hollow * ao;
    float shade = lerp(foot, 1.0, 0.30) * lerp(1.0, ao, 0.6) * lerp(hollow, 1.0, 0.4);
    float3 c0 = float3(0.98, 0.50, 1.75) * 1.15 * breath * (rock ? 1.0 : lerp(0.30, 1.0, shadow));
    float3 c1 = float3(0.88, 0.90, 1.06) * (rock ? 0.80 : 1.05 * lerp(0.40, 1.0, mid)) * lerp(0.10, 1.0, shadow);
    c += al * shade * (c0 * clamp((dot(n, l0) + 0.15) / 1.15, 0.0, 1.0) + c1 * clamp(dot(n, l1), 0.0, 1.0));
    c += (c0 * scis_shine(n, v, l0, rough, f0) * (rock ? 1.3 : 0.34) + c1 * scis_shine(n, v, l1, rough, f0)) * shade;
    c *= worn;
    if (!rock)
        c *= lerp(0.16, 1.0, pow(shadow, 1.5));     // who stands there, on all of it

    // the vortex in what shines: the floor a mirror where it is polished, the rock in its facets
    float3 r = reflect(d, n);
    float fres = f0 + (1.0 - f0) * pow(1.0 - nv, 5.0);
    float3 sky = scis_sky(rock ? r : normalize(float3(r.x, max(r.y, 0.01), r.z)), t, rough);
    c += sky * fres * breath * (rock ? 0.85 * hollow : lerp(0.10, 0.62, gloss) * lerp(0.45, 1.0, shadow)) * foot * lerp(0.4, 1.0, ao);
    float edge = dot(g, v);
    if (rock)                           // the edge the vortex gives what stands before it
        c += float3(0.46, 0.20, 1.10) * pow(1.0 - clamp(edge, 0.0, 1.0), 3.0) * smoothstep(0.0, 0.20, edge) * (0.12 + al) * foot * breath;
    return float4(roof_shown(c), 1.0);
}

// A fighter there: that game's lamps were a warm room's and left him black
// before so bright a sky. The same two lights as the floor has under him, as
// the menu's fighter has his: dark where neither reaches, what shines of each
// on him, and the vortex round his edges
float3 scis_fighter(float3 c, float3 al, float3 n, float3 g, float3 v, float hollow, float high, float t)
{
    float foot = lerp(0.58, 1.0, smoothstep(0.0, 0.9, high));
    float deep = lerp(0.38, 1.0, hollow) * foot;
    float breath = scis_breath(t);
    float3 l0 = scis_from(t);
    float3 l1 = float3(-0.36, 0.80, 0.48);
    float3 c0 = float3(0.90, 0.42, 1.75) * breath;
    float3 c1 = float3(0.96, 0.94, 1.08);
    float lum = dot(c, float3(0.3, 0.55, 0.15));
    float lit = (n.y * 0.5 + 0.5) * 0.5 + clamp(dot(n, l1) * 0.5 + 0.5, 0.0, 1.0) * 0.5;
    c = lerp(float3(0.88, 0.90, 1.10) * lum, c, 0.35) * 0.55 * deep * lerp(0.40, 1.20, smoothstep(0.20, 0.88, lit));       // what it shines, without its brown
    float3 air = lerp(float3(0.20, 0.11, 0.46), float3(0.22, 0.22, 0.34), clamp(n.z * 0.65 + 0.5, 0.0, 1.0));
    air = lerp(float3(0.060, 0.038, 0.13), air, clamp(n.y * 0.5 + 0.5, 0.0, 1.0));
    c += al * air * deep;
    c += al * c1 * 1.30 * clamp((dot(n, l1) + 0.08) / 1.08, 0.0, 1.0) * deep;
    c += al * float3(0.80, 0.84, 1.05) * 0.26 * clamp(dot(n, float3(0.35, 0.10, 0.93)), 0.0, 1.0) * deep;
    c += al * c0 * 0.85 * clamp((dot(n, l0) + 0.15) / 1.15, 0.0, 1.0) * deep;
    c += (c0 * scis_shine(n, v, l0, 0.46, 0.040) * 0.9 + c1 * scis_shine(n, v, l1, 0.46, 0.040)) * deep * hollow;
    float edge = pow(1.0 - clamp(dot(lerp(g, n, 0.5), v), 0.0, 1.0), 2.4) * clamp(dot(g, l0) * 0.7 + 0.55, 0.0, 1.0);
    return c + float3(0.70, 0.32, 1.55) * edge * (0.15 + al) * hollow * breath;
}

// uv, gx, gy: where the picture is read, and how that changes on the screen;
// at, px, py: the place, the same; n0: the way its face looks; eye: the eye's
// place; lt, ao: how much of the lights and of the open air reaches it; t: seconds
float4 roof_look(float kind, float2 uv, float2 gx, float2 gy, float3 at, float3 px, float3 py, float3 n0, float3 eye, float lt, float ao, float t)
{
    if (kind > 59.5)
        return scis_look(kind, uv, gx, gy, at, px, py, n0, eye, lt, ao, t);
    if (kind > 39.5)
        return cave_look(kind, uv, gx, gy, at, px, py, n0, eye, lt, ao, t);
    bool street = kind > 19.5;
    float3 hole = street ? float3(-9.0, 21.0, -60.0) : float3(1.937, 4.137, -11.225);    // the vortex, 5.27 across its half
    float3 e = at - eye;
    float far = length(e);
    float3 d = e / max(far, 0.001);
    float3 h = normalize(hole - eye);
    if (kind < 6.5 || (street && kind < 20.5))
        return float4(roof_shown(roof_heavens(d, h, t)), 1.0);
    if (kind < 7.5) {                   // its picture wound up, drawn as light over the sky
        float2 p = (uv - 0.5) * 2.0;
        float r = length(p);
        float wind = atan2(p.y, p.x) - t * 0.16 - 1.1 / (r + 0.22);
        float2 q = float2(cos(wind), sin(wind));
        float arms = roof_fbm(q * (2.0 + r * 5.0) + t * 0.05);
        float edge = 1.0 - smoothstep(0.62, 1.0, r + (arms - 0.5) * 0.35);
        float open = smoothstep(0.17, 0.33, r + (arms - 0.5) * 0.06);
        float3 c = roof_linear(ROOF_PIC(q * r * 0.5 + 0.5, gx, gy).rgb) * lerp(0.35, 1.9, arms) * edge * open;
        c += float3(1.25, 0.20, 0.07) * exp(-(r - 0.31) * (r - 0.31) / 0.0056) * lerp(0.25, 1.5, arms) * open * roof_burn(t);
        c += float3(1.0, 0.34, 0.24) * roof_bolt(t) * edge * smoothstep(0.45, 0.8, arms) * 1.8;
        c += roof_heavens(d, h, t) * (1.0 - edge * lerp(0.75, 1.0, 1.0 - open) * 0.85);
        return float4(roof_shown(c), smoothstep(0.0, 0.05, edge));
    }
    float4 pic = ROOF_PIC(uv, gx, gy);
    float3 al = roof_linear(pic.rgb);
    if (kind > 29.5)                    // the lamps' light in the air, added
        return float4(roof_shown(al * float3(0.80, 0.83, 0.74) * 0.13), 1.0);
    if (kind < 10.5 || (street && kind < 24.5)) {   // the farther the darker, against the sky; its windows keep their light
        float near = street ? (kind < 21.5 ? 0.95 : kind < 22.5 ? 0.74 : kind < 23.5 ? 0.50 : 0.32) : kind < 8.5 ? 1.0 : kind < 9.5 ? 0.62 : 0.34;
        float l = dot(al, float3(0.3, 0.55, 0.15));
        float red = clamp((al.r - max(al.g, al.b)) * 2.6, 0.0, 1.0);
        float lamp = smoothstep(0.16, 0.42, min(al.r, al.g) - al.b) * smoothstep(0.25, 0.6, l);
        float2 cell = floor(uv * 90.0);
        float own = roof_noise(cell);
        lamp *= step(0.12, frac(own + t * 0.011 * (0.3 + own)));
        float3 wall = lerp(float3(0.34, 0.20, 0.21) * l, float3(0.62, 0.075, 0.04) * (l * 1.5 + 0.05), red);
        wall *= lerp(0.35, 1.0, smoothstep(-2.0, 2.5, at.y));
        return float4(roof_shown(wall * near + float3(0.13, 0.012, 0.010) * (1.0 - near) + float3(1.7, 0.95, 0.38) * lamp * (0.5 + near)), 1.0);
    }
    if (kind > 11.5 && kind < 12.5)
        return float4(roof_shown(dot(al, float3(0.3, 0.55, 0.15)) * float3(0.42, 0.075, 0.060)),
                      0.62 * smoothstep(0.0, 0.24, frac(uv.x)) * smoothstep(0.0, 0.24, 1.0 - frac(uv.x)));     // no edge of its card

    // stone. Its face, and the relief its picture suggests: its lights stand out
    float3 f = cross(px, py);
    f *= rsqrt(max(dot(f, f), 1e-20));
    if (dot(f, d) > 0.0)
        f = -f;
    float3 g = dot(n0, n0) > 0.25 && !(kind > 26.5 && kind < 27.5) ? normalize(n0) : f;     // (the bank's own lean to one side)
    if (dot(g, f) < 0.0)
        g = -g;
    float sg = gx.x * gy.y - gy.x * gx.y < 0.0 ? -1.0 : 1.0;
    float3 a = (px * gy.y - py * gx.y) * sg;
    float3 b = (py * gx.x - px * gy.x) * sg;
    a -= g * dot(g, a);
    b -= g * dot(g, b);
    a *= rsqrt(max(dot(a, a), 1e-20));
    b *= rsqrt(max(dot(b, b), 1e-20));
    float grey = roof_grey(uv, gx, gy);
    float2 slope = float2(roof_grey(uv + float2(0.0025, 0.0), gx, gy), roof_grey(uv + float2(0.0, 0.0025), gx, gy)) - grey;
    slope *= 3.2 / (1.0 + far * 0.10);

    float pool = 0.0;
    float rough = 0.62;
    float f0 = 0.028;
    float glow = 0.0;                   // a lamp's own glass, a window with light behind
    float foot = 1.0;                   // lit beforehand: how much of the open air reaches so low
    if (street) {
        float lum = dot(al, float3(0.3, 0.55, 0.15));
        float flat_ = smoothstep(0.7, 0.95, g.y);
        if (kind < 26.5 || (kind > 27.5 && kind < 28.5)) {      // the road and the pavement after the rain too
            float ground = flat_ * (1.0 - smoothstep(0.27, 0.34, at.y));
            pool = smoothstep(0.46, 0.66, roof_fbm(at.xz * float2(0.55, 0.9)) + (0.42 - lum) * 0.22) * ground * (kind < 25.5 ? 1.0 : 0.6);
            al *= lerp((at.y < 0.27 ? float3(3.4, 3.4, 3.6) : float3(1.7, 1.6, 1.8)) / (1.0 + lum * 9.0), lerp(0.66, 1.0, roof_fbm(at.xz * 2.3)) * float3(1.0, 1.02, 1.12) * lerp(0.95, 0.42, pool), ground);
            rough = lerp(0.80, 0.30, pool);
            f0 = lerp(0.018, 0.034, pool);
            foot = lerp(lerp(0.75, 1.0, smoothstep(0.0, 1.6, at.y)), lerp(0.45, 1.0, smoothstep(-9.0, 1.0, at.z)), ground);
            glow = kind < 25.5 ? smoothstep(0.45, 0.8, lum) * step(3.0, at.y) * 2.2 : 0.0;
        } else if (kind < 27.5) {       // the bank: its picture's own light held down, its lamps and doors lit
            float warm = smoothstep(0.05, 0.22, al.r - al.b) * smoothstep(0.10, 0.30, lum);
            float globe = smoothstep(0.35, 0.7, lum) * step(-9.55, at.z) * step(1.95, at.y) * step(at.y, 2.55)
                        + smoothstep(0.30, 0.6, lum) * step(abs(abs(at.x) - 2.17), 0.22) * step(1.38, at.y) * step(at.y, 1.84) * step(-10.25, at.z);
            glow = max(globe * 1.5, warm * 0.75 * step(at.y, 2.4) * step(at.z, -10.3));
            al = al * 3.0 / (1.0 + lum * 9.0) * lerp(float3(0.68, 0.69, 0.78), float3(0.95, 0.72, 0.50), clamp(warm, 0.0, 1.0) * step(at.y, 2.0));
            foot = lerp(0.40, 1.0, smoothstep(0.0, 4.5, at.y)) * lerp(1.0, 0.45, smoothstep(6.0, 11.0, at.y));
        } else
            al *= 0.40;                 // paper
    } else if (kind < 11.5) {           // the floor after the rain: worn dry at places, a mirror at others
        float up = smoothstep(0.7, 0.95, g.y);
        pool = smoothstep(0.44, 0.62, roof_fbm(at.xz * 0.9) + (0.42 - dot(al, float3(0.333, 0.333, 0.333))) * 0.35) * up;
        al *= lerp(0.62, 1.0, roof_fbm(at.xz * 3.1 + at.y * 2.0)) * float3(0.95, 0.96, 1.0) * lerp(0.34, 0.14, pool);
        rough = lerp(0.82, 0.30, pool);
        f0 = lerp(0.016, 0.034, pool);
        foot = lerp(0.55, 1.0, smoothstep(-2.3, 0.6, at.z));    // darker under the parapet
    } else if (kind < 13.5) {
        al *= float3(0.604, 0.638, 0.787);
        foot = lerp(0.45, 1.25, smoothstep(-0.05, 1.0, at.y));
    } else if (kind < 14.5) {
        al *= float3(0.89, 0.93, 1.11);
        foot = lerp(0.38, 1.0, smoothstep(0.1, 1.5, at.y));
    } else if (kind < 15.5) {
        al *= float3(0.89, 0.604, 0.571);
        foot = lerp(0.18, 1.0, smoothstep(-1.2, 2.6, at.y));
    } else {
        al *= float3(0.342, 0.233, 0.274);
        foot = lerp(0.15, 1.0, smoothstep(-2.0, 3.0, at.y));
    }
    float3 n = normalize(g - (a * slope.x + b * slope.y) * (1.0 - pool * 0.95));
    float3 v = -d;
    float nv = max(dot(n, v), 0.001);

    // before any lamp, as the fighters are: red from the sky behind, cold from
    // the night before it, little from below; dark in the hollows, worn unevenly
    float worn = lerp(0.72, 1.18, roof_fbm(float2(at.x + at.z * 0.7, at.y) * 1.7));
    float hollow = lerp(0.42, 1.0, smoothstep(0.04, 0.34, grey));
    float3 air = lerp(float3(0.215, 0.026, 0.017), float3(0.085, 0.092, 0.135), clamp(n.z * 0.65 + 0.5, 0.0, 1.0));
    air = lerp(float3(0.026, 0.008, 0.009), air, clamp(n.y * 0.5 + 0.5, 0.0, 1.0));
    float bolt = roof_bolt(t);
    float3 c = al * air * foot * worn * hollow * ao * (1.0 + bolt * 0.8);

    // the vortex from behind and above; the night from the front, cold
    float3 l0 = roof_from(t);
    float3 l1 = float3(-0.5455, 0.6364, 0.5455);
    float3 c0 = float3(1.35, 0.0803, 0.0265) * lt * (street ? 0.38 : roof_burn(t)) * (1.0 + bolt * 0.9);
    float3 c1 = float3(0.532, 0.615, 0.868) * (street ? 1.5 : 1.0) * lerp(0.35, 1.0, lt);
    float shade = lerp(foot, 1.0, 0.45) * lerp(1.0, ao, 0.5) * lerp(hollow, 1.0, 0.5);
    c += al * shade * (c0 * clamp((dot(n, l0) + 0.18) / 1.18, 0.0, 1.0) + c1 * clamp(dot(n, l1), 0.0, 1.0));
    float a2 = max(rough * rough * rough * rough, 0.004);
    float k = clamp(dot(n, normalize(l0 + v)), 0.0, 1.0);
    k = k * k * (a2 - 1.0) + 1.0;
    c += c0 * min(a2 / (k * k) * f0 * 0.25 * clamp(dot(n, l0), 0.0, 1.0) / max(nv, 0.2), 1.0) * shade;
    k = clamp(dot(n, normalize(l1 + v)), 0.0, 1.0);
    k = k * k * (a2 - 1.0) + 1.0;
    c += c1 * min(a2 / (k * k) * f0 * 0.18 * clamp(dot(n, l1), 0.0, 1.0) / max(nv, 0.2), 1.0) * shade;
    if (street) {
        float3 wet;
        float3 lamps = street_lamps(at, n, v, lerp(9.0, 70.0, pool), wet);
        c += al * lamps * lerp(ao, 1.0, 0.3) * lerp(hollow, 1.0, 0.5) + wet * (0.012 + pool * 0.20 * (0.25 + pow(1.0 - nv, 3.0)));
        c += pow(max(pic.rgb, 0.0), float3(1.6, 1.6, 1.6)) * glow;
    }
    if (kind > 12.5 && !(street && pool > 0.01)) {      // the edge the sky behind gives what stands
        float edge = dot(g, v);
        float rim = pow(1.0 - clamp(edge, 0.0, 1.0), 3.0) * smoothstep(0.0, 0.22, edge) * smoothstep(-0.3, 0.6, g.y + 0.3);
        c += float3(0.62, 0.060, 0.030) * rim * foot * (0.10 + al) * (1.0 + bolt) * (kind > 15.5 ? 0.4 : 1.0);
    }
    if (pool > 0.01) {                  // the sky and the vortex in the water
        float3 r = reflect(d, n);
        r.y = max(r.y, 0.02);
        float2 x = r.xz * ((hole.y - at.y) / r.y) - (hole.xz - at.xz);
        float o = length(x) / 5.27;
        float3 sky = roof_heavens(normalize(r), h, t);
        if (!street)
            sky += float3(1.25, 0.20, 0.07) * exp(-(o - 0.33) * (o - 0.33) / 0.03) * 1.1;
        c += sky * (f0 + (1.0 - f0) * pow(1.0 - nv, 5.0)) * pool * lerp(0.45, 1.0, lt) * (street ? 0.85 : 1.5) * foot;
    }
    c = lerp(c, float3(0.0106, 0.0009, 0.0009), clamp((far - 7.0) / 39.0, 0.0, 1.0) * 0.72);
    return float4(roof_shown(c), 1.0);
}

// The vortex's own light on a fighter, what a shadow takes from him
float3 roof_sun(float3 al, float3 n, float hollow, float high, float t)
{
    float deep = lerp(0.45, 1.0, hollow) * lerp(0.62, 1.0, smoothstep(0.0, 0.9, high));
    return al * float3(1.35, 0.110, 0.040) * roof_burn(t) * clamp((dot(n, roof_from(t)) + 0.25) / 1.25, 0.0, 1.0) * deep * (1.0 + roof_bolt(t) * 0.9);
}

// A fighter in that same light, over the one he has: what the open air gives
// each face by where it looks, before any lamp -- red from the sky behind him,
// cold from the night before him, little from the ground, none in his hollows
// -- and then the vortex, on what looks at it and on his edges. c: him, linear;
// al: his picture; n: his face with its relief, g: without; v: to the eye;
// hollow: his sheet's; high: metres over the ground
float3 roof_fighter(float3 c, float3 al, float3 n, float3 g, float3 v, float hollow, float high, float t)
{
    float bolt = roof_bolt(t);
    float burn = roof_burn(t);
    float3 l0 = roof_from(t);
    float3 l1 = float3(-0.5455, 0.6364, 0.5455);
    float foot = lerp(0.62, 1.0, smoothstep(0.0, 0.9, high));
    float deep = lerp(0.45, 1.0, hollow) * foot;
    float3 air = lerp(float3(0.30, 0.036, 0.024), float3(0.110, 0.115, 0.160), clamp(n.z * 0.65 + 0.5, 0.0, 1.0));
    air = lerp(float3(0.260, 0.022, 0.018), air, clamp(n.y * 0.5 + 0.5, 0.0, 1.0));
    float up = (n.y * 0.5 + 0.5) * 0.6 + clamp(dot(n, l1) * 0.5 + 0.5, 0.0, 1.0) * 0.4;
    c *= lerp(0.42, 1.25, smoothstep(0.18, 0.88, up)) * lerp(0.6, 1.0, deep);
    c += al * air * deep * (1.0 + bolt * 0.8);
    c += roof_sun(al, n, hollow, high, t);
    c += al * float3(0.532, 0.615, 0.868) * clamp(dot(n, l1), 0.0, 1.0) * 0.34 * deep;
    float edge = pow(1.0 - clamp(dot(lerp(g, n, 0.5), v), 0.0, 1.0), 2.4) * clamp(dot(g, l0) * 0.7 + 0.55, 0.0, 1.0);
    return c + float3(1.45, 0.120, 0.045) * edge * (0.17 + al) * hollow * burn * (1.0 + bolt);
}
