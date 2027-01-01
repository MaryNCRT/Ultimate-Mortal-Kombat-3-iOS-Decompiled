/*
 * godot_host.h -- the game inside Godot (UMK3_GODOT). Port, not in the binary.
 *
 * The game keeps its own main loop. godot_host.c runs it on a stack of its
 * own, on Godot's main thread, and goes back to Godot at every plat_swap;
 * the platform layer (win32_gl.c) and the Vulkan backend (rgl_vk.c) ask here
 * for what Godot owns: the window, its size and the graphics device.
 */
#ifndef UMK3_GODOT_HOST_H
#define UMK3_GODOT_HOST_H

#include <stddef.h>
#include <stdint.h>

/* Godot's Vulkan objects (RenderingDevice.get_driver_resource) */
typedef struct {
    uint64_t instance, physical, device, queue;
    uint32_t family;
} godot_vk;

extern godot_vk godot_gpu;
extern void    *godot_window;           /* the HWND of Godot's main window */
extern int      godot_w, godot_h;       /* the size the game draws at */

/* what the game drew last: a VkImage, R8G8B8A8, left ready to be sampled;
 * two take turns, and the serial changes when both are made again (a resize) */
void godot_pictures_made(void);
void godot_picture(uint64_t image, int w, int h);

/* the window the game asks for: 0 a window of w x h, 1 borderless over the
 * monitor, 2 exclusive fullscreen */
void godot_window_want(int mode, int w, int h);

/* Godot's own main menu: 0 the game's is used, 1 Godot's, 2 Godot's and it is
 * up, and the keys and pads are its (godot/menu.gd) */
extern int godot_menu;

/* what comes built into the game (base/ beside the library): textures/, the
 * added pictures, and mods/, the essential ones. The path of `rel` in it; a
 * file of the player's own in the game folder goes first. */
const char *godot_base(const char *rel, char *out, size_t n);

/* back to Godot until its next frame */
void godot_yield(void);

/* called all through a load: back to Godot when this frame has had enough of
 * it, so that its screens go on moving. 1: it went. Only on the game's own
 * stack, and never while a fighter is being given away (rgl_catch) */
int godot_breathe(void);

#endif
