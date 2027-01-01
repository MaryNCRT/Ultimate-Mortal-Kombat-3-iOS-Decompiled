/* the animals of Rain's and Noob Saibot's animalities, drawn (port_animals.c) */
#ifndef PORT_ANIMALS_H
#define PORT_ANIMALS_H

/* the elephant standing at `at`, facing `dir` along x, its frame between two
 * of its twenty; `px` the size of one of its units in the world */
void port_elephant_draw(const float at[3], int dir, float px, int a, int b, float mix);

/* the centipede along a path: `path` gives the place (x ahead, z up, in
 * units) and the way at so far along it, its mouth at `head`; `open` its
 * hooks; `steps` its legs' clock.
 * What of it is under the floor (at[2]) is left out */
typedef void (*CENTIPATH)(float along, float out[2], float way[2]);
void port_centipede_draw(const float at[3], int dir, float px, float head,
                         float open, float steps, CENTIPATH path);

/* the objects of their friendships (tools/build/friends.py): the ball and the
 * pin turned by `turn` about a point `up` over their own floor, the ball lit
 * where it is and not where it was painted; the flower between two shapes */
void port_ball_draw(const float at[3], float px, float turn);
void port_pin_draw(const float at[3], float px, float turn, float up, float tall);
void port_flower_draw(const float at[3], int dir, float px, int colour, int a, int b, float mix);

/* a picture upright at `at`, turned by `turn`; or flat on the floor */
struct TEXTURE;
void port_animal_picture(struct TEXTURE *tex, const float at[3], float w, float h,
                         float turn, int flat, float alpha);
#endif
