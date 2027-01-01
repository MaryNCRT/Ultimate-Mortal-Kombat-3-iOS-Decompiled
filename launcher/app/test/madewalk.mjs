/* A walk made by hand on a fighter's own bones, out of the way she stands in
 * her own game: her body kept as she stands, each foot flat and still on the
 * floor while it carries her, up on its toes as it leaves, over and down on
 * its heel; hips and chest turn a little against each other.
 *
 * stance: the worlds of a frame, [{ r: 9 by columns, t }], x ahead, z up
 * o: travel (cm a cycle; less than 0 backwards), frames, duty (how much of the
 *    cycle a foot is down), raise (hips), lane (how much of the stance's width),
 *    yaw { Left, Right } (degrees each foot points out), lift
 * -> the worlds of each frame, the last as the first, `travel` further on */
const mul = (a, b) => [0, 1, 2].flatMap(c => [0, 1, 2].map(r => a[r] * b[c * 3] + a[3 + r] * b[c * 3 + 1] + a[6 + r] * b[c * 3 + 2]));
const tr = m => [m[0], m[3], m[6], m[1], m[4], m[7], m[2], m[5], m[8]];
const on = (a, v) => [0, 1, 2].map(r => a[r] * v[0] + a[3 + r] * v[1] + a[6 + r] * v[2]);
const add = (a, b) => a.map((x, i) => x + b[i]), sub = (a, b) => a.map((x, i) => x - b[i]), dot = (a, b) => a.reduce((s, x, i) => s + x * b[i], 0);
const cross = (a, b) => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]], unit = v => { const l = Math.hypot(...v); return v.map(x => x / l); };
const about = ([x, y, z], deg) => { const a = deg * Math.PI / 180, c = Math.cos(a), s = Math.sin(a), k = 1 - c; return [c + x * x * k, y * x * k + z * s, z * x * k - y * s, x * y * k - z * s, c + y * y * k, z * y * k + x * s, x * z * k + y * s, y * z * k - x * s, c + z * z * k]; };
const smooth = x => { x = Math.max(0, Math.min(1, x)); return x * x * (3 - 2 * x); };
const UP = [0, 0, 1];

export function madeWalk(bones, stance, o) {
    const { frames, duty, raise, lane, yaw, lift } = o, long = Math.abs(o.travel), at = n => bones.findIndex(b => b.name === n), W0 = stance;
    const hips = at('Hips'), under = (i, top) => { for (; i > 0; i = bones[i].parent) if (i === top) return true; return false; };
    const legs = ['Left', 'Right'].map((side, k) => {
        const [thigh, shin, foot, toe] = ['UpLeg', 'Leg', 'Foot', 'ToeBase'].map(n => at(side + n)), A = W0[thigh].t, B = W0[shin].t, C = W0[foot].t, D = W0[toe].t;
        const now = Math.atan2(D[1] - C[1], D[0] - C[0]) * 180 / Math.PI, turn = about(UP, yaw[side] - now), ahead = on(about(UP, yaw[side]), [1, 0, 0]);
        return { thigh, shin, foot, toe, off: k * 0.5, turn, ahead, across: cross(UP, ahead), la: Math.hypot(...sub(B, A)), lb: Math.hypot(...sub(C, B)), d0: unit(sub(B, A)), e0: unit(sub(C, B)), y: C[1] * lane, z: C[2],
            ball: on(turn, sub(D, C)), mid: k ? -4 : 4 };
    });
    const mid = (W0[legs[0].foot].t[0] + W0[legs[1].foot].t[0]) / 2;
    /* where an ankle is from her middle, and how far its toes point down */
    const down = p => (p < 0.12 * duty ? -9 * (1 - smooth(p / (0.12 * duty))) : 34 * smooth((p - 0.6 * duty) / (0.4 * duty)) * (p > 0.6 * duty ? 1 : 0));
    const foot = (l, p) => {
        const flat = q => { /* standing: the heel's pivot before it is flat, the ball's after */
            const deg = down(q), M = about(l.across, deg), x = (duty / 2 - q) * long + l.mid, C = [x, l.y, l.z];
            if (deg <= 0) { const heel = [...l.ahead.slice(0, 2).map(v => v * -11), -l.z]; return { C: sub(add(C, heel), on(M, heel)), deg }; }
            return { C: sub(add(C, l.ball), on(M, l.ball)), deg };
        };
        if (p < duty) return flat(p);
        const a = flat(duty - 1e-6), b = flat(0), t = (p - duty) / (1 - duty), v = -long * (1 - duty) * 0.8, h = [2 * t ** 3 - 3 * t * t + 1, t ** 3 - 2 * t * t + t, -2 * t ** 3 + 3 * t * t, t ** 3 - t * t];
        return { C: [h[0] * a.C[0] + h[1] * v + h[2] * b.C[0] + h[3] * v, l.y, a.C[2] + (b.C[2] - a.C[2]) * smooth(t) + lift * Math.sin(Math.PI * Math.sqrt(t))], deg: a.deg + (b.deg - a.deg) * smooth(t)  };
    };
    const one = u => {
        const turnHips = 5 * Math.cos(2 * Math.PI * u), P = W0[hips].t, H = add([mid + (P[0] - mid) * 0.5, P[1], P[2]], [0, 1.2 * Math.sin(2 * Math.PI * (u - duty / 2 + 0.25)) * Math.sign(legs[0].y - legs[1].y || 1), raise + 1.3 * Math.cos(4 * Math.PI * (u - duty / 2))]);
        const Mh = about(UP, -turnHips), Mu = about(UP, turnHips * 0.5), W = W0.map((w, i) => {
            if (i === 0 || !under(i, hips)) return { r: w.r, t: add(w.t, [0, 0, 0]) };
            const M = i === hips || legs.some(l => under(i, l.thigh)) ? Mh : Mu; return { r: mul(M, w.r), t: add(on(M, sub(w.t, P)), H) };
        });
        for (const l of legs) {
            const p = (((u + l.off) % 1) + 1) % 1, f = foot(l, p), A = W[l.thigh].t, C = add(f.C, [mid, 0, 0]), to = sub(C, A), L = Math.min(Math.hypot(...to), (l.la + l.lb) * 0.997), e = unit(to);
            const n1 = unit(cross(cross(e, l.ahead), e)), x = (l.la ** 2 - l.lb ** 2 + L * L) / (2 * L), y = Math.sqrt(Math.max(0, l.la ** 2 - x * x));
            const B = add(A, add(e.map(v => v * x), n1.map(v => v * y))), C1 = add(A, e.map(v => v * L)), n0 = unit(cross(l.d0, l.e0)), n = unit(cross(sub(B, A), sub(C1, B)));
            const frame = (d, k) => [...d, ...k, ...cross(d, k)], Mt = mul(frame(unit(sub(B, A)), n), tr(frame(l.d0, n0))), Ms = mul(frame(unit(sub(C1, B)), n), tr(frame(l.e0, n0)));
            const Mf = mul(about(l.across, f.deg), l.turn), Mb = mul(about(l.across, p < duty ? Math.min(0, f.deg) : f.deg * 0.35 * (1 - smooth((p - duty) / (1 - duty))) + Math.min(0, f.deg)), l.turn);
            const T1 = add(C1, on(Mf, sub(W0[l.toe].t, W0[l.foot].t)));
            W0.forEach((w, i) => {
                const [M, a, b] = under(i, l.toe) ? [Mb, l.toe, T1] : under(i, l.foot) ? [Mf, l.foot, C1] : under(i, l.shin) ? [Ms, l.shin, B] : under(i, l.thigh) ? [Mt, l.thigh, A] : [null];
                if (M) W[i] = { r: mul(M, w.r), t: add(on(M, sub(w.t, W0[a].t)), b) };
            });
            l.short = Math.max(l.short || 0, Math.hypot(...to) - L);
        }
        return W;
    };
    const out = Array.from({ length: frames }, (_, k) => { const u = k / (frames - 1), W = one(o.travel < 0 ? 1 - u : u); return W.map((w, i) => (i && under(i, hips) ? { r: w.r, t: add(w.t, [o.travel * u, 0, 0]) } : w)); });
    out.short = legs.map(l => +l.short.toFixed(2));
    return out;
}
