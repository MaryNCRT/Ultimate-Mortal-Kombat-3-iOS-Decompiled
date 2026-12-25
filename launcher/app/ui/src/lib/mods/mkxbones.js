/* Mortal Kombat X's skeleton on the fighters' (bonemap.js has the syntax).
 * The body, arms and legs are known by name (retarget.js); these are the ones
 * that are not, and the fingers. The names were read from the player's own
 * packages with UE Viewer; one map serves all of that game's costumes. */
const FINGERS = [['Thumb', 1], ['Index', 2], ['Middle', 3], ['Ring', 4], ['Pinky', 5]];
const lines = [];
for (const [side, s] of [['Left', '.L'], ['Right', '.R']]) {
    /* the upper arm's own helper, though its name says lower arm */
    lines.push(`${side}LowerArmRoll_helper = upperarm${s} follow`);
    for (const [f, n] of FINGERS)
        lines.push(`${side}Hand${f}1 = finger${n}_1${s}`, `${side}Hand${f}2 = finger${n}_2${s}`, `${side}Hand${f}3 = finger${n}_2${s} follow`);
}
export const MKX_BONES = `# Mortal Kombat X\n[bones]\n${lines.join('\n')}\n[options]\nkeep = on\n`;
