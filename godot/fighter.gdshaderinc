// A FIGHTER FROM MORTAL KOMBAT X lit as that game lights him, one light for both
// places he is seen in: a fight (runtime/render/shaders/mkx.hlsli reads this
// file) and the character select, where he stands on the Rooftop (fighter.gd).
// In HLSL's names; whoever reads it gives first MKX_ROOM(uv), MKX_LOOP and the
// lights, lb_mk* (runtime/render/rgl.h). After a change the game's own are
// built with src/runtime/render/shaders/build.py.
#define MKX_TILE 128.0
#define MKX_TALL 144.0                  // under it, that stage's table of tones
#define MKX_RANGE 16.0

// the light in the stage's own colour: as bright, its hue drawn to it
float3 mkx_tone(float3 c)
{
    return lerp(c, lb_mktone.rgb * dot(c, float3(0.2126, 0.7152, 0.0722)), lb_mktone.w);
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
    // Mortal Kombat Mobile's and 1's sheets say how rough each point is, and which
    // are metal: up to half, cloth and skin; from there back, metal (hdlight.js masked)
    if (k0.x > 1.5) {
        rough = clamp(1.0 - abs(2.0 * sheet.b - 1.0), 0.05, 1.0);
        metal = max(metal, sheet.b > 0.5 ? 1.0 : 0.0);
        spec = k0.z;
        under = saturate(k1.z);
    }
    float3 V = normalize(lb_mkeye.xyz - wp), G = normalize(n0), F = cross(px, py), T, B, N, P, W;
    float dt = tx.x * ty.y - ty.x * tx.y, sg = dt < 0.0 ? -1.0 : 1.0;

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
    MKX_LOOP for (int i = 0; i < many; i++) {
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

