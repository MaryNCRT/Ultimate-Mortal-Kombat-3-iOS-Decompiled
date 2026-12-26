// ILUMINACION MKX: a fighter from Mortal Kombat X lit as that game lights
// him, in this port's own code (docs/mods/HD-MODELS.md). Read by ff.hlsl and
// by ff.frag, which names HLSL's types for GLSL; each gives before it
// MKX_ROOM(uv), what the room gives back (level 0, linear, clamped), and the
// light block's lb_mk* (rgl.h).
//
// Every light of the stage is added into one direction and one colour a pixel
// (two bands of spherical harmonics), and that is what the material answers:
// a soft diffuse, or the light under the skin, a highlight, the room all
// round and in its reflection, all of it under the material's own shade; then
// that game's tone curve.
#define MKX_TILE 128.0
#define MKX_TALL 144.0                  // under it, that stage's table of tones
#define MKX_RANGE 16.0

// the light in the stage's own colour: as bright, its hue drawn to it
float3 mkx_tone(float3 c)
{
    return lerp(c, lb_mktone.rgb * dot(c, float3(0.2126, 0.7152, 0.0722)), lb_mktone.w);
}

// soft noise, 0..1
float mkx_noise(float2 p)
{
    float2 i = floor(p), f = p - i;
    float4 h = frac(sin(float4(dot(i, float2(12.71, 31.17)), dot(i + float2(1.0, 0.0), float2(12.71, 31.17)),
                               dot(i + float2(0.0, 1.0), float2(12.71, 31.17)), dot(i + float2(1.0, 1.0), float2(12.71, 31.17)))) * 4375.85);
    f = f * f * (float2(3.0, 3.0) - 2.0 * f);
    return lerp(lerp(h.x, h.y, f.x), lerp(h.z, h.w, f.x), f.y);
}

// what stands on a stage lit beforehand, as that game's stages come with
// theirs in maps of light (this game's have none): cool from the sky above,
// dark where it meets the ground, in its turns and in its hollows, and the
// moon from a side on what faces it. al: its picture, linear; N: how it lies.
// xyz: the light added, seen through the mist too; w: how much of its own it keeps
float4 mkx_form(float3 al, float3 N, float3 P)
{
    float3 E = P - lb_mkeye.xyz;
    float k = lb_mkvig.w * smoothstep(7.0, 10.0, length(E)) * (1.0 - smoothstep(0.7, 0.9, abs(N.z)) * step(P.z - lb_mkfog2.z, 0.6));
    if (k <= 0.0 || dot(E, E) > 52900.0)
        return float4(0.0, 0.0, 0.0, 1.0);
    float h = max(P.z - lb_mkfog2.z, 0.0), side = dot(P, lb_mkright.xyz);
    // worn and grown unevenly: broad and fine, along it and up it
    float n = mkx_noise(float2(side * 0.9, h * 1.1)) * 0.55 + mkx_noise(float2(side * 3.1 + 5.0, h * 3.7)) * 0.3 + mkx_noise(float2(side * 9.0, h * 11.0)) * 0.15;
    float foot = lerp(0.3, 1.0, smoothstep(0.0, 1.6, h + (n - 0.5) * 0.8));
    float sky = 0.35 + 0.65 * clamp(N.z * 0.5 + 0.5, 0.0, 1.0);
    float3 to = normalize(lb_mkright.xyz * 0.62 + float3(0.0, 0.0, 0.62) - lb_mkaway.xyz * 0.48);
    // the moon that casts the fighters' shadows and edges them, and its spill from a side
    float moon = pow(max(dot(N, to), 0.0), 1.5) * 0.8 + max(dot(N, lb_mkcast.xyz), 0.0) * 1.2, edge = pow(1.0 - abs(dot(N, normalize(E))), 3.0);
    float hollow = lerp(0.6, 1.3, smoothstep(0.25, 0.75, n)) * foot;
    float3 lit = lb_mkform.rgb * lb_mkform.rgb * 0.16 * sky + lb_mkform.rgb * (moon + edge * 0.5)
               + (lb_mkform.rgb * 0.4 + 0.15) * max(-dot(N, lb_mkaway.xyz), 0.0);
    return float4((al + float3(0.012, 0.014, 0.018) * lb_mkform.w) * lit * hollow * k, lerp(1.0, clamp(hollow * (0.7 + 0.6 * sky), 0.0, 1.4), k));
}

// a fighter shaped by where the light is: down from over him, his far side
// and what looks down in shade, his folds deep; and the edge that what burns
// behind him gives him (mkx_body, mkx_rim). c: linear
float3 mkx_body(float3 c, float3 N, float3 P)
{
    float w = lb_mkmore.w, l = dot(c, float3(0.3, 0.59, 0.11));
    float3 V = normalize(lb_mkeye.xyz - P);
    float on = (N.z * 0.5 + 0.5) * 0.7 + (0.5 - 0.5 * dot(N, lb_mkaway.xyz)) * 0.3;
    float edge = pow(1.0 - abs(dot(N, V)), 2.5) * clamp(dot(N, lb_mkaway.xyz) * 0.8 + 0.5, 0.0, 1.0);
    if (w <= 0.0)
        return c;
    c *= lerp(1.0, (0.28 + 1.05 * smoothstep(0.2, 0.85, on)) * (0.6 + 0.65 * l / (l + 0.05)), w);
    return c + lb_mkrim.rgb * lb_mkrim.w * edge;
}

// a stage's stones brought out: their faces up, their joints down, by how
// light the picture is there (its lighting file's mkx_stones)
float mkx_stones(float3 pic, float kind)
{
    float l = dot(pic, float3(0.3, 0.59, 0.11));
    return kind > 2.5 && kind < 4.5 ? lerp(1.0, 0.35 + 1.35 * smoothstep(0.06, 0.42, l), lb_mkmore.z) : 1.0;
}

// the stage's mist (its lighting file's mkx_fog), as that game's: over the
// stage, its sky and the fighters alike, by how much of it lies between them
// and the eye -- none up to a distance, then thicker, and thinner with height.
// No sheet of it is drawn, so it cuts nothing. c, P: the colour as seen, where
float3 mkx_fog(float3 c, float3 P, float kind, float4 form)
{
    if (lb_mkfog.w <= 0.0)
        return c;
    float3 D = P - lb_mkeye.xyz;
    float L = max(length(D), 1e-3), v = 1.0;
    D /= L;
    bool sky = kind > 4.5 || L > 300.0;
    // at night what stands far back is a shape against the sky, and its mist
    // darker too; the sky itself, past all of it, keeps its light
    float far = lb_mknight.x * smoothstep(lb_mknight.y, lb_mknight.y + max(lb_mknight.z, 0.1), L);
    c *= sky ? 1.0 : (1.0 - far) * form.w;
    // a stage's pale stone held down, so that the fighters and what burns
    // stand out; what has a colour of its own, a flame, is left
    if (kind > 2.5 && kind < 3.5 && !sky && lb_mkmore.x > 0.0) {
        float hi = max(c.r, max(c.g, c.b)), of = (hi - min(c.r, min(c.g, c.b))) / max(hi, 1e-3);
        c /= 1.0 + lb_mkmore.x * max(hi - 0.12, 0.0) * (1.0 - smoothstep(0.75, 0.92, of) * (c.g > c.r ? 1.0 : 0.0));
    }
    // the end of the ground and the foot of the sky go into one same haze, so
    // no edge shows where one stops and the other begins
    c = lerp(c, lb_mkhaze.rgb, lb_mkhaze.w * (sky ? 1.0 : smoothstep(22.0, 130.0, L)) * (sky ? 1.0 - smoothstep(0.045, 0.2, D.z) : P.z - lb_mkfog2.z < 0.3 ? 1.0 : 1.0 - smoothstep(-0.02, 0.005, D.z)));
    // the moon's glow in the air, wide behind the shapes and faint before them
    if (lb_mkmoon.w > 0.0) {
        float g = max(dot(D, normalize(lb_mkmoon.xyz - lb_mkeye.xyz)), 0.0);
        g = lb_mknight.w * (pow(g, 90.0) + 0.45 * pow(g, 16.0));
        c += float3(0.16, 0.22, 0.50) * g * (sky ? 1.0 : 0.12 * far);
    }
    // darker to the picture's sides, about two centres as that game's vignette
    if (lb_mkvig.x > 0.0) {
        float ahead = max(dot(D, lb_mkaway.xyz), 1e-3);
        float2 at = float2(dot(D, lb_mkright.xyz), dot(D, lb_mkup.xyz)) / ahead;
        at.x = max(abs(at.x) - lb_mkvig.y, 0.0);
        v = 1.0 - lb_mkvig.x * smoothstep(0.12, lb_mkvig.z, length(at));
        c *= v;
        form.xyz *= v;
    }
    // walked from the eye: wisps that drift and turn along the ground, some
    // higher than others, thinning upwards; lit by how far they are, so what
    // stands among them cuts no shape out of them
    float3 got = float3(0.0, 0.0, 0.0);
    float left = 1.0, run = clamp(L - lb_mkfog2.x, 0.0, 34.0), dl = run / 5.0, time = lb_mkfog2.w;
    for (int i = 0; i < 5; i++) {
        float d = lb_mkfog2.x + (float(i) + 0.5) * dl;
        float3 X = lb_mkeye.xyz + D * d;
        float h = max(X.z - lb_mkfog2.z, 0.0);
        float2 q = float2(dot(X, lb_mkright.xyz), dot(X, lb_mkaway.xyz));
        float n = mkx_noise(float2(q.x * 0.30 + time * 0.10, q.y * 0.40 + h * 0.7));
        float m = mkx_noise(float2(q.x * 0.85 - time * 0.13 + n * 1.6, q.y * 0.7 + h * 2.4 - time * 0.06));
        float thick = lb_mkfog.w * exp(-h * lb_mkfog2.y / (0.4 + 1.9 * n)) * (0.15 + 2.1 * smoothstep(0.28, 0.85, n * 0.55 + m * 0.45))
                    * smoothstep(0.0, 4.0, d - lb_mkfog2.x);
        float a = 1.0 - exp(-thick * dl);
        got += left * a * lb_mkfog.rgb * (0.75 + 0.6 * m) * (1.0 - 0.75 * lb_mknight.x * smoothstep(lb_mknight.y, lb_mknight.y + 24.0, d));
        left *= 1.0 - a;
    }
    float3 one = float3(1.0, 1.0, 1.0);
    // the mist that lies on the ground: the floor's end, the grass past it and
    // the foot of what stands there all go down into it, so none has an edge
    if (kind > 2.5 && !sky) {
        float h = max(P.z - lb_mkfog2.z, 0.0), low = mkx_noise(float2(dot(P, lb_mkright.xyz) * 0.8 + time * 0.12, dot(P, lb_mkaway.xyz) * 0.5));
        // (a grave's foot is painted black, grass before black ground: up to
        // there it is the ground's)
        float up = h / (0.75 + 0.35 * low), lie = smoothstep(lb_mkfog2.x + 0.6, lb_mkfog2.x + 3.0, L) * exp(-up * up * 1.6) * (1.0 - smoothstep(18.0, 75.0, L)) * lb_mkform.w;
        left *= 1.0 - lie;
        got = lerp(got, lb_mkfog.rgb * (0.26 + 0.16 * low) * (1.0 - 0.6 * lb_mknight.x * smoothstep(lb_mknight.y, lb_mknight.y + 30.0, L)), lie);
    }
    return pow(pow(max(c, float3(0.0, 0.0, 0.0)), one * 2.2) * left + got * v + form.xyz * (1.0 - 0.6 * far) * (0.3 + 0.7 * left), one / 2.2);
}

// the direction on an octahedron folded in a square (hdlight.js roomOf)
float3 mkx_room_at(float3 d, float level)
{
    float3 a = abs(d);
    float2 q;
    float4 c;
    d /= max(a.x + a.y + a.z, 1e-6);
    q = d.xy;
    if (d.z < 0.0)
        q = float2((1.0 - abs(d.y)) * (d.x < 0.0 ? -1.0 : 1.0), (1.0 - abs(d.x)) * (d.y < 0.0 ? -1.0 : 1.0));
    q = (q * 0.5 + 0.5) * (MKX_TILE - 1.0) + 0.5;
    c = MKX_ROOM(float2((q.x + level * MKX_TILE) / (MKX_TILE * 8.0), q.y / MKX_TALL));
    c.rgb *= c.a;
    return c.rgb * c.rgb * MKX_RANGE;
}

float3 mkx_room(float3 d, float level)
{
    float l = clamp(level, 0.0, 7.0), f = floor(l);
    return mkx_tone(lerp(mkx_room_at(d, f), mkx_room_at(d, min(f + 1.0, 7.0)), l - f));
}

// light as that game's screen shows it: its tone curve, gamma, and the stage's
// table of tones (hdlight.js tonesOf: 16 a side, blue across)
float3 mkx_tones(float3 lin)
{
    float3 c = lin * (0.25 * lin + 0.015) / (lin * (0.25 * lin + 0.1) + 0.045) * 1.537702;
    c = pow(saturate(c), float3(1.0 / 2.2, 1.0 / 2.2, 1.0 / 2.2));
    if (lb_mkeye.w > 0.5) {
        float b = c.b * 15.0, f = floor(b);
        float2 q = float2(c.r * 15.0 + 0.5, MKX_TILE + c.g * 15.0 + 0.5);
        c = lerp(MKX_ROOM(float2((q.x + f * 16.0) / (MKX_TILE * 8.0), q.y / MKX_TALL)).rgb,
                 MKX_ROOM(float2((q.x + min(f + 1.0, 15.0) * 16.0) / (MKX_TILE * 8.0), q.y / MKX_TALL)).rgb, b - f);
    }
    return c;
}

// one of the stage's lights at P: its colour there, and where it comes from
float3 mkx_lamp(int i, float3 P, out float3 L)
{
    float4 q0 = lb_mk[i * 4], q1 = lb_mk[i * 4 + 1], q2 = lb_mk[i * 4 + 2], q3 = lb_mk[i * 4 + 3];
    float3 D = q0.xyz - P;
    float r, at;
    if (q3.x > 1.5)                     // a tube: from its nearest point
        D.y = clamp(D.y, -200.0, 200.0) == D.y ? 0.0 : D.y - 200.0 * sign(D.y);
    r = length(D);
    L = D / max(r, 1e-3);
    at = pow(saturate(1.0 - r * r * q0.w * q0.w), q1.w);
    if (q3.x > 0.5) {
        float cn = saturate((-dot(L, q2.xyz) - q2.w) * q3.y);
        at *= cn * cn;
    }
    return mkx_tone(q1.rgb) * at;
}

// al: the picture, linear; sheet: the normal's x y, the zone, the shade; n0:
// the vertex's normal; wp: where, in the world; its and the picture's slopes;
// k0 roughness, specularity, k1 metal, light under the skin, the PRIMARY's
// and the ALTERNATE's; k2 the kind, and the fighter's own place in the world.
// Gives the colour as the screen shows it.
float3 mkx_light(float3 al, float4 sheet, float3 n0, float3 wp, float3 px, float3 py, float2 tx, float2 ty,
                 float4 k0, float4 k1, float4 k2)
{
    float rough = clamp(lerp(k0.x, k0.y, sheet.b), 0.05, 1.0), spec = lerp(k0.z, k0.w, sheet.b);
    float metal = saturate(lerp(k1.x, k1.y, sheet.b)), under = saturate(lerp(k1.z, k1.w, sheet.b));
    float3 V = normalize(lb_mkeye.xyz - wp), G = normalize(n0), F = cross(px, py), T, B, N, P, W;
    float dt = tx.x * ty.y - ty.x * tx.y, sg = dt < 0.0 ? -1.0 : 1.0;
    int i;

    if (dot(F, V) < 0.0)
        F = -F;
    if (dot(F, G) < 0.0)                // the inside of a cloth
        G = -G;
    // the way the picture's x and y run over him
    T = (px * ty.y - py * tx.y) * sg;
    B = (py * tx.x - px * ty.x) * sg;
    T -= G * dot(G, T);
    B -= G * dot(G, B);
    T *= rsqrt(max(dot(T, T), 1e-24));
    B *= rsqrt(max(dot(B, B), 1e-24));
    N.xy = sheet.rg * 2.0 - 1.0 - 1.0 / 255.0;
    N.z = sqrt(saturate(1.0 - dot(N.xy, N.xy)));
    N = normalize(T * N.x + B * N.y + G * N.z);

    // to that game's axes: away from the camera, along the fight, up; centimetres
    P = wp - k2.yzw;
    P = float3(dot(P, lb_mkaway.xyz), dot(P, lb_mkright.xyz), dot(P, lb_mkup.xyz)) * lb_mkaway.w;
    #define MKX_TURN(v) float3(dot(v, lb_mkaway.xyz), dot(v, lb_mkright.xyz), dot(v, lb_mkup.xyz))
    G = MKX_TURN(G);
    N = MKX_TURN(N);
    V = MKX_TURN(V);

    float3 s0 = float3(0.0, 0.0, 0.0), sr = s0, sg3 = s0, sb = s0, sum = s0;
    int many = int(lb_mkright.w);
    MKX_LOOP for (i = 0; i < many; i++) {
        float3 L, c = mkx_lamp(i, P, L);
        c *= saturate((dot(G, L) + 0.5) * 0.666667) * 1.143;
        s0 += c * 0.282095;
        sr += L * c.r * 0.488603;
        sg3 += L * c.g * 0.488603;
        sb += L * c.b * 0.488603;
        sum += L * dot(c, float3(0.333333, 0.333333, 0.333333)) * 0.488603;
    }
    float boost = lb_mkup.w;
    s0 *= boost; sr *= boost; sg3 *= boost; sb *= boost; sum *= boost;

    float3 way = sr + sg3 + sb, D, C, S, Cs, H, dif, skin, body = al * (1.0 - metal), sheen, env, lit;
    float sl = length(sum);
    D = way * rsqrt(max(dot(way, way), 1e-12));
    C = max((float3(dot(sr, D), dot(sg3, D), dot(sb, D)) * 1.444698 + s0 * 0.834096) / 2.782869, float3(0.0, 0.0, 0.0));
    S = sum / max(sl, 1e-6);
    Cs = C * min(sl, 1.0);

    float nl = saturate(dot(N, D)), nv = max(dot(N, V), 1e-4), dh, ns, nh, sh, k, f90, a2, d, f0d;
    H = normalize(D + V);
    dh = saturate(dot(D, H));
    f90 = 2.0 * rough * dh * dh - 0.5;
    dif = body * nl * (1.0 + f90 * exp2(-8.65617 * nl)) * (1.0 + f90 * exp2(-8.65617 * nv));

    // the light under the skin: how far it goes round by how tight the form is
    W = normalize(lerp(N, G, 0.6));
    {
        float3 dn = abs(ddx(G)) + abs(ddy(G)), dp = abs(px) + abs(py);
        float flat_ = saturate(length(dp) * lb_mkaway.w * 0.1 / max(length(dn), 1e-5));
        float x = dot(W, D), soft = 0.314 * pow(1.0 - flat_, 0.6);
        float t = 0.5 * (x + sqrt(x * x + soft * soft)) * (1.0 - 0.15 * saturate(x) * (1.0 - flat_));
        skin = saturate((al * 0.25 + 0.75) * t) * body;
    }
    lit = C * lerp(dif, skin, under);

    // the highlight
    f0d = (1.0 - (1.0 + 0.8 * spec)) / (2.0 + 0.8 * spec);
    f0d *= f0d;
    sheen = lerp(float3(f0d, f0d, f0d), al, metal);
    H = normalize(S + V);
    ns = saturate(dot(N, S));
    nh = saturate(dot(N, H));
    sh = saturate(dot(S, H));
    a2 = rough * rough;
    a2 *= a2;
    d = (a2 - 1.0) * nh * nh + 1.0;
    k = 0.5 + 0.5 * rough;
    k *= k;
    k *= k;
    lit += Cs * (sheen + (1.0 - sheen) * exp2(-8.65617 * sh)) * a2 / (d * d) * ns
           / (4.0 * (ns * (1.0 - k) + k) * (nv * (1.0 - k) + k));

    // the room: all round, and in its reflection
    {
        float fr = exp2(-8.65617 * nv), sa = (1.0 - fr) / (1.0 + 2.226 * pow(nv, 0.75) * pow(rough, max(4.1 * pow(nv, 1.3), 0.3)));
        float sb2 = fr * (1.0 - rough) * (1.0 - rough);
        float3 R = reflect(-V, N);
        env = mkx_room(N, 7.0) * body;
        env += mkx_room(R, rough * rough * 7.0 - 0.5) * (sheen * sa + sb2) * min(dot(C, float3(0.3, 0.59, 0.11)), 1.0);
        lit += env;
    }
    lit *= sheet.a;
    return mkx_tones(lit);
}

// what that light adds on this game's stage, linear. The stage's own light is
// painted in its pictures and lit by its own lamps where they are (ff.hlsl's
// ENHANCED LIGHTING), and stays: its colours are the stage's. base: it, as
// painted; al: the picture; nb: its relief, in the picture's space; k0.w: how
// much of that game's lamps (its lighting file)
float3 mkx_stage(float3 base, float3 al, float3 nb, float3 n0, float3 wp, float3 px, float3 py, float2 tx, float2 ty,
                 float3 mid, float4 k0)
{
    float3 V = normalize(lb_mkeye.xyz - wp), F = cross(px, py), G, T, B, N, P, R, hue, lit = float3(0.0, 0.0, 0.0);
    float sg = tx.x * ty.y - ty.x * tx.y < 0.0 ? -1.0 : 1.0, lum = dot(al, float3(0.3, 0.59, 0.11)), nv, rough, k, a2, f0 = 0.04;
    // where its painted light goes out -- a floor's far edge fades to black so
    // that its end is not seen -- the lamps go out with it
    float paint = saturate(dot(base, float3(0.3, 0.59, 0.11)) / max(lum, 1e-4) * 2.0);
    int i, many = int(lb_mkright.w);

    // what shines on stone or wood has the stone's own colour: white over a
    // painted stage reads as a veil
    hue = lerp(float3(1.0, 1.0, 1.0), al / max(max(al.r, max(al.g, al.b)), 1e-3), 0.8);
    F *= rsqrt(max(dot(F, F), 1e-24));
    if (dot(F, V) < 0.0)
        F = -F;
    G = dot(n0, n0) > 0.25 ? normalize(n0) : F;
    if (dot(G, F) < 0.0)
        G = -G;
    T = (px * ty.y - py * tx.y) * sg;
    B = (py * tx.x - px * ty.x) * sg;
    T -= G * dot(G, T);
    B -= G * dot(G, B);
    T *= rsqrt(max(dot(T, T), 1e-24));
    B *= rsqrt(max(dot(B, B), 1e-24));
    N = normalize(T * nb.x + B * nb.y + G * max(nb.z, 0.2));
    P = wp - mid;
    P = MKX_TURN(P) * lb_mkaway.w;
    N = MKX_TURN(N);
    V = MKX_TURN(V);
    nv = max(dot(N, V), 1e-3);
    rough = lerp(0.75, 0.35, saturate(lum * 3.0));      // what is worn and pale shines
    a2 = rough * rough;
    a2 *= a2;
    k = (0.5 + 0.5 * rough) * (0.5 + 0.5 * rough) * 0.5;
    MKX_LOOP for (i = 0; i < many; i++) {
        float3 L, c = mkx_lamp(i, P, L), H = normalize(L + V);
        float nl = saturate(dot(N, L)), nh = saturate(dot(N, H)), d = (a2 - 1.0) * nh * nh + 1.0;
        float s = (f0 + (1.0 - f0) * exp2(-8.65617 * saturate(dot(L, H)))) * a2 / (d * d) / (4.0 * (nl * (1.0 - k) + k) * (nv * (1.0 - k) + k));
        lit += c * nl * (al + s * hue) * (k0.w * paint);
    }
    R = reflect(-V, N);
    lit += hue * mkx_room(R, rough * rough * 7.0) * (f0 + (1.0 - rough) * exp2(-8.65617 * nv))
           * saturate(dot(base, float3(0.3, 0.59, 0.11)) * 6.0) * (paint * 0.6);
    // never to white: the more there is already, the less is added
    return lit / (1.0 + dot(lit, float3(0.3, 0.59, 0.11)) * 2.0);
}

// ------------------------------------------------------------- THE ROOFTOP
//
// Lit by the very file that lights it under the main menu. Its places in the
// menu's metres: the world is the scene's units, 75 to one, from (1.70, 1.24).
#include "../../../../godot/rooftop.gdshaderinc"

float3 roof_turn(float3 v) { return float3(v.x, v.z, -v.y) * 0.6375; }

// a fighter there (its lighting file has no mist: mkvig.y under 0 says which it is)
float3 mkx_roof_fighter(float3 c, float3 al, float4 sheet, float3 n0, float3 wp, float3 px, float3 py, float2 tx, float2 ty)
{
    float3 V = normalize(lb_mkeye.xyz - wp), G = normalize(n0), F = cross(px, py), T, B, N;
    float sg = tx.x * ty.y - ty.x * tx.y < 0.0 ? -1.0 : 1.0;
    if (dot(F, V) < 0.0)
        F = -F;
    if (dot(F, G) < 0.0)
        G = -G;
    T = (px * ty.y - py * tx.y) * sg;
    B = (py * tx.x - px * ty.x) * sg;
    T -= G * dot(G, T);
    B -= G * dot(G, B);
    T *= rsqrt(max(dot(T, T), 1e-24));
    B *= rsqrt(max(dot(B, B), 1e-24));
    N.xy = sheet.rg * 2.0 - 1.0 - 1.0 / 255.0;
    N.z = sqrt(saturate(1.0 - dot(N.xy, N.xy)));
    N = normalize(T * N.x + B * N.y + G * N.z);
    return roof_fighter(c, al, roof_turn(N) / 0.6375, roof_turn(G) / 0.6375, roof_turn(V) / 0.6375, sheet.a,
                        max(wp.z - lb_mkfog2.z, 0.0) * 0.6375, lb_mkfog2.w);
}

float4 mkx_roof(float kind, float2 uv, float2 gx, float2 gy, float3 wp, float3 px, float3 py, float3 n0, float lt, float ao)
{
    float3 from = float3(1.70, 1.24, 0.0);
    return roof_look(kind, uv, gx, gy, roof_turn(wp - from), roof_turn(px), roof_turn(py), roof_turn(n0) / 0.6375, roof_turn(lb_mkeye.xyz - from), lt, ao, lb_mkfog2.w);
}
