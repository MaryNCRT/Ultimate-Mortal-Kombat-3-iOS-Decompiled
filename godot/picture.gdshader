shader_type canvas_item;
render_mode blend_disabled, unshaded;

// The game leaves codes of its own in the picture's alpha: only its colour
// is shown.
void fragment() {
	COLOR = vec4(texture(TEXTURE, UV).rgb, 1.0);
}
