/* HD MODELS: the hole the MK9 PS Vita reader goes in. There is none yet: the
 * layout of that game's meshes and textures on the Vita can only be written
 * down from a readable package (docs/research/MK9-VITA-ASSET-EXTRACTION.md),
 * so `reader` is null and the page says the conversion is not available.
 *
 * A reader is an async function
 *
 *     reader(fighter, { bytes, open }) -> { name, bytes, beside, scale? }
 *
 *   fighter  { id, name, from, model }, a row of lib/hdmodels.js FIGHTERS
 *   bytes    his package, whole
 *   open     async name -> another package's bytes ("Core.xxx"), or null
 *
 * and answers what REPLACE MODEL is given (modelin.js readModel): a PSK with
 * its bones and weights, and beside it the pictures, the .mat files and the
 * bone map (skeleton.bones.txt) the launcher brings for that game. It throws
 * for a package it does not understand; it never guesses. */
export const reader = null;
