extends Node3D
## THE FIGHTER OF THE CHARACTER SELECT, standing on the Rooftop: a model of that
## scene like any other, not a picture over it. The game still poses him, with
## his model and his pictures; what it would have drawn comes here each frame
## (UMK3Game.him: rgl_caught in runtime/render/rgl_ff.c) and is drawn under the
## Rooftop's own light -- the vortex, the lightning and its shadows -- by the
## same files a fight reads: rooftop.gdshaderinc and fighter.gdshaderinc.
## With the classic graphics he is as the game draws him, his picture alone.

const METRE := 0.95                     # one of the game's units
const ROW := 512                        # corners in a row of `data`, three texels each
const HEAD := 16
const LIGHTS := 16
const DRAW := 20
const LIGHT := "res://fighter.gdshaderinc"

const TOP := """shader_type spatial;
render_mode ambient_light_disabled, specular_disabled, fog_disabled, %s;
#define saturate(x) clamp(x, 0.0, 1.0)
#define ddx dFdx
#define ddy dFdy
#define MKX_LOOP
#define MKX_ROOM(uv) textureLod(room, uv, 0.0)
uniform sampler2D room : filter_linear, repeat_disable;
uniform vec4 lb_mk[64];
uniform vec4 lb_mktone = vec4(1.0, 1.0, 1.0, 0.0);
uniform vec4 lb_mkeye;
uniform vec4 lb_mkup;
uniform vec4 lb_mkright;
uniform vec4 lb_mkaway;
"""
const BODY := """
uniform sampler2D data : filter_nearest, repeat_disable;
uniform sampler2D pic : filter_linear_mipmap_anisotropic, %s;
uniform sampler2D sheet : filter_linear_mipmap_anisotropic, %s;
uniform vec4 k0;
uniform vec4 k1;
uniform vec3 him;
uniform bool pictured;
uniform bool material_;                 // he has that game's
uniform bool bare;                      // the classic graphics: his picture alone
uniform float least = 0.0;
uniform float shown = 1.0;
varying vec3 at;
varying vec3 looks;
varying vec4 tint;
varying vec3 sun;

void vertex() {
	ivec2 o = ivec2((VERTEX_ID %% 512) * 3, VERTEX_ID / 512);
	vec4 a = texelFetch(data, o, 0), b = texelFetch(data, o + ivec2(1, 0), 0);
	at = a.xyz;
	looks = b.xyz;
	tint = texelFetch(data, o + ivec2(2, 0), 0);
	UV = vec2(a.w, b.w);
	VERTEX = vec3(a.x, a.z, -a.y) * 0.95;
	NORMAL = vec3(b.x, b.z, -b.y);
#ifdef SHINES
	// a hair nearer the eye than the skin it lies on
	VERTEX += normalize((inverse(MODEL_MATRIX) * vec4(CAMERA_POSITION_WORLD, 1.0)).xyz - VERTEX) * SHINES;
#endif
}

vec3 turned(vec3 v) { return vec3(v.x, v.z, -v.y); }

float grain(vec3 p) {
	return roof_noise(p.xz + p.y * vec2(1.7, 2.3));
}

void fragment() {
	vec4 tc = pictured ? texture(pic, UV) : vec4(1.0);
	float a = tc.a * tint.a;
	if (a < least)
		discard;
	// he burns away from the head down, and comes back so
	float edge = 0.0;
	if (shown < 1.0) {
		vec3 q = at - him;
		float n = grain(q * 9.0) * 0.55 + grain(q * 27.0 + 7.0) * 0.30 + clamp(q.z / 2.1, 0.0, 1.0) * 0.15;
		float d = shown * 1.16 - 0.08 - n;
		if (d < 0.0)
			discard;
		edge = 1.0 - smoothstep(0.0, 0.05, d);
	}
#ifdef SHINES
	// it has its own light: an eye, a vein, a lamp in the chest (skin_mats.c glow_draw)
	ALBEDO = vec3(0.0);
	EMISSION = pow(tc.rgb * tint.rgb, vec3(2.2)) * (1.0 - edge) * 1.25;
	ALPHA = a * smoothstep(0.0, 1.0, shown);
#else
	vec3 px = dFdx(at), py = dFdy(at), n0 = looks, c;
	vec2 tx = dFdx(UV), ty = dFdy(UV);
	vec3 al = pow(tc.rgb, vec3(2.2)) * pow(tint.rgb, vec3(material_ ? 1.0 : 2.2));
	sun = vec3(0.0);
	// a point with no way to look, or no number at all, is one white ball once the glow spreads it
	if (!(dot(n0, n0) >= 0.25))
		n0 = cross(px, py);
	if (!(dot(n0, n0) > 1e-20))
		n0 = lb_mkeye.xyz - at;
	if (!(dot(NORMAL, NORMAL) > 0.25))
		NORMAL = VIEW;
	if (bare)
		c = al;
	else {
		vec3 V = normalize(lb_mkeye.xyz - at), G = normalize(n0), N, F = cross(px, py);
		float hollow = 1.0, high = max(at.z - him.z, 0.0) * 0.6375;
		F = dot(F, V) < 0.0 ? -F : F;
		G = dot(F, G) < 0.0 ? -G : G;
		N = G;
		c = al;
		if (material_) {
			vec4 ks = texture(sheet, UV);
			c = pow(max(mkx_light(pow(tc.rgb, vec3(2.2)), ks, n0, at, px, py, tx, ty, k0, k1, vec4(1.0, him)) * tint.rgb, vec3(0.0)), vec3(2.2));
			// his relief, as mkx_roof_fighter has it
			float sg = tx.x * ty.y - ty.x * tx.y < 0.0 ? -1.0 : 1.0;
			vec3 T = (px * ty.y - py * tx.y) * sg, B = (py * tx.x - px * ty.x) * sg;
			T -= G * dot(G, T);
			B -= G * dot(G, B);
			T *= inversesqrt(max(dot(T, T), 1e-20));
			B *= inversesqrt(max(dot(B, B), 1e-20));
			vec2 r = ks.rg * 2.0 - 1.0 - 1.0 / 255.0;
			N = normalize(T * r.x + B * r.y + G * sqrt(max(1.0 - dot(r, r), 0.0)));
			hollow = ks.a;
			al = pow(tc.rgb, vec3(2.2));
		}
		N = turned(N);
		c = roof_fighter(c, al, N, turned(G), turned(V), hollow, high, now_);
		sun = roof_sun(al, N, hollow, high, now_);     // what a shadow takes: given back in light()
		c = max(c - sun, vec3(0.0));
	}
	if (!(dot(c, c) < 1e6))
		c = al;
	if (!(dot(sun, sun) < 1e6))
		sun = vec3(0.0);
	ALBEDO = vec3(1.0);
	EMISSION = c * (1.0 - edge) + vec3(1.0, 0.16, 0.02) * edge * 1.6;
	sun *= 1.0 - edge;
%s#endif
}

void light() { if (LIGHT_IS_DIRECTIONAL && ATTENUATION >= 0.0) DIFFUSE_LIGHT += sun * ATTENUATION; }
"""

## One fighter as last given: two of them, so that one burns away while the next comes
class Body:
	var node := MeshInstance3D.new()
	var mesh := ArrayMesh.new()
	var data: ImageTexture
	var made := -1
	var draws: Array = []               # [first, count, what makes its shader]
	var used: Array = []                # the numbers of its pictures
	var shown := 0.0
	var ready := false

var roof: Node3D
var rd := RenderingServer.get_rendering_device()
var live := Body.new()
var past := Body.new()
var shaders := {}
var lent := {}                          # an image's number -> [Texture2DRD, frames unused]
var light_time := 0


func _ready() -> void:
	for b: Body in [live, past]:
		b.node.mesh = b.mesh
		b.node.custom_aabb = AABB(Vector3(-4, -1, -3), Vector3(8, 5, 6))
		b.node.visible = false
		add_child(b.node)


## The game's picture `handle`, as it lies on the card: nothing is copied
func picture(game: Object, handle: int, born: int) -> Texture2D:
	if handle == 0 or born == 0:
		return null
	if not lent.has(born):
		var b: PackedByteArray = game.lend(handle)
		if b.size() < 32 or b.decode_s64(0) == 0:
			return null
		var levels := b.decode_s64(24)  # under 0: compressed (bc7.gd)
		var t := Texture2DRD.new()
		t.texture_rd_rid = rd.texture_create_from_extension(
				RenderingDevice.TEXTURE_TYPE_2D, RenderingDevice.DATA_FORMAT_BC7_UNORM_BLOCK if levels < 0 else RenderingDevice.DATA_FORMAT_R8G8B8A8_UNORM,
				RenderingDevice.TEXTURE_SAMPLES_1, RenderingDevice.TEXTURE_USAGE_SAMPLING_BIT,
				b.decode_s64(0), b.decode_s64(8), b.decode_s64(16), 1, 1, absi(levels))
		lent[born] = [t, 0]
	return lent[born][0]


## Those neither of the two wears any more, given back: the game keeps an image
## it has let go for a few seconds (rgl_vk.c), and this is well within them
func give_back(all := false) -> void:
	for born: int in lent.keys():
		var l: Array = lent[born]
		var worn := not all and (live.used.has(born) or (past.used.has(born) and past.shown > 0))
		l[1] = 0 if worn else l[1] + 1
		if all or l[1] > 20:
			var t: Texture2DRD = l[0]
			var rid := t.texture_rd_rid
			t.texture_rd_rid = RID()
			rd.free_rid(rid)
			lent.erase(born)


func shader(flags: int) -> Shader:
	flags &= 1 | 2 | 4 | 32 | 64
	if not shaders.has(flags):
		var s := Shader.new()
		var wrap := "repeat_disable" if flags & 4 else "repeat_enable"
		var mode := "cull_back" if flags & 2 else "cull_disabled"
		if flags & 32:                      # what glows, over him or added to him
			mode += ", depth_draw_never, shadows_disabled" + (", blend_add" if flags & 64 else "")
		elif flags & 1:
			mode += ", depth_prepass_alpha"
		var names: String = roof.NAMES
		var top := TOP % mode
		if flags & 32:
			top += "#define SHINES %s\n" % ("0.004" if flags & 64 else "0.0015")
		s.code = top + names + FileAccess.get_file_as_string(roof.LIGHT) + FileAccess.get_file_as_string(LIGHT) \
				+ (BODY % [wrap, wrap, "\tALPHA = a;\n" if flags & 1 else ""])
		if roof.lit_as == "cave":           # its light is all in one, no sun apart
			s.code = s.code.replace("= roof_fighter(", "= cave_fighter(").replace("sun = roof_sun(al, N, hollow, high, now_);",
					"sun = vec3(0.0);\n\t\tc += al * vec3(1.02, 0.88, 0.72) * clamp(dot(N, vec3(-0.45, 0.48, 0.75)), 0.0, 1.0) * 0.85 * mix(0.45, 1.0, hollow);      // and one for who is looked at")
		shaders[flags] = s
	return shaders[flags]


## The light's files changed while the game is open: read again, seen at once
func fresh() -> void:
	var now := FileAccess.get_modified_time(LIGHT) + FileAccess.get_modified_time(roof.LIGHT)
	if now != light_time:
		if light_time:
			shaders.clear()
			live.made = -1
		light_time = now


## What the game drew of him this frame
## (`who` 4: the second of the two VERSUS shows)
func take(game: Object, away_: float, who := 0) -> void:
	fresh()
	var h: PackedByteArray = game.him(who)
	if h.size() < (HEAD + LIGHTS * 16) * 4:
		return
	var nv := h.decode_s32(0)
	var nd := h.decode_s32(8)
	if nv == 0 or nd == 0:
		return
	var b := live
	var im := Image.create_from_data(ROW * 3, (nv + ROW - 1) / ROW, false, Image.FORMAT_RGBAF, game.him(who + 1))
	if b.data == null or b.data.get_height() != im.get_height():
		b.data = ImageTexture.create_from_image(im)
	else:
		b.data.update(im)
	var o := (HEAD + LIGHTS * 16) * 4
	var draws := []
	for i in nd:
		var d := o + i * DRAW * 4
		draws.append([h.decode_s32(d), h.decode_s32(d + 4), h.decode_s32(d + 24)])
	if b.made != h.decode_s32(12) or draws != b.draws:
		b.made = h.decode_s32(12)
		b.draws = draws
		build(b, nv, (game.him(who + 2) as PackedByteArray).to_int32_array())

	var hd: bool = h.decode_s32(36) != 0 and not roof.own
	tones = h.decode_s32(32)
	var lights := PackedVector4Array()
	for i in LIGHTS * 4:
		var p := HEAD * 4 + i * 16
		lights.append(Vector4(h.decode_float(p), h.decode_float(p + 4), h.decode_float(p + 8), h.decode_float(p + 12)))
	b.used = [h.decode_s32(20)]
	var room := picture(game, h.decode_s32(16), h.decode_s32(20))
	var away: float = away_ / 1000.0 / METRE
	for i in nd:
		var d := o + i * DRAW * 4
		var m: ShaderMaterial = b.mesh.surface_get_material(i)
		var pic := picture(game, h.decode_s32(d + 8), h.decode_s32(d + 16))
		var sheet := picture(game, h.decode_s32(d + 12), h.decode_s32(d + 20))
		b.used.append(h.decode_s32(d + 16))
		b.used.append(h.decode_s32(d + 20))
		var f := []
		for k in 8:
			f.append(h.decode_float(d + 32 + k * 4))
		m.set_shader_parameter("data", b.data)
		m.set_shader_parameter("pic", pic)
		m.set_shader_parameter("pictured", pic != null)
		m.set_shader_parameter("sheet", sheet)
		m.set_shader_parameter("material_", sheet != null and room != null and hd)
		m.set_shader_parameter("bare", not hd)
		m.set_shader_parameter("room", room)
		m.set_shader_parameter("least", h.decode_float(d + 28) if h.decode_s32(d + 24) & 16 else 0.0)
		m.set_shader_parameter("k0", Vector4(f[0], f[1], f[2], f[3]))
		m.set_shader_parameter("k1", Vector4(f[4], f[5], f[6], f[7]))
		m.set_shader_parameter("him", Vector3(away, 0, 0))
		m.set_shader_parameter("lb_mk", lights)
		m.set_shader_parameter("lb_mkaway", Vector4(0, 1, 0, 100.0))
		m.set_shader_parameter("lb_mkright", Vector4(1, 0, 0, h.decode_s32(24)))
		m.set_shader_parameter("lb_mkup", Vector4(0, 0, 1, h.decode_float(28)))
	b.ready = true


func build(b: Body, nv: int, index: PackedInt32Array) -> void:
	var none := PackedVector3Array()
	none.resize(nv)
	b.mesh.clear_surfaces()
	for d: Array in b.draws:
		var a := []
		a.resize(Mesh.ARRAY_MAX)
		a[Mesh.ARRAY_VERTEX] = none
		a[Mesh.ARRAY_INDEX] = index.slice(d[0], d[0] + d[1])
		b.mesh.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES, a)
		var m := ShaderMaterial.new()
		m.shader = shader(d[2])
		m.render_priority = 1 if d[2] & 32 else 0
		b.mesh.surface_set_material(b.mesh.get_surface_count() - 1, m)


## Nothing to be seen, drawn with the shader of `flags`: so it is compiled (shaders.gd)
func sample(flags: int) -> MeshInstance3D:
	var b := Body.new()
	b.draws = [[0, 3, flags]]
	build(b, 3, PackedInt32Array([0, 1, 2]))
	b.node.mesh = b.mesh
	return b.node


## He is to change: what is here burns away, and the next one comes in the other
func swap() -> void:
	var b := past
	past = live
	live = b
	live.shown = 0.0
	live.ready = false
	live.node.visible = false


func see(eye: Camera3D, time: float) -> void:
	var from := (eye.global_position - global_position) / METRE / scale.x
	for b: Body in [live, past]:
		b.node.visible = b.ready and b.shown > 0
		if not b.node.visible:
			continue
		for i in b.mesh.get_surface_count():
			var m: ShaderMaterial = b.mesh.surface_get_material(i)
			m.set_shader_parameter("shown", b.shown)
			m.set_shader_parameter("lb_mkeye", Vector4(from.x, -from.z, from.y, tones))
			m.set_shader_parameter("now_", time)
	give_back()

var tones := 0.0


func rest() -> void:
	for b: Body in [live, past]:
		b.shown = 0.0
		b.ready = false
		b.node.visible = false
		b.used = []
		b.made = -1
		b.draws = []
		b.mesh.clear_surfaces()
	give_back(true)


func _exit_tree() -> void:
	rest()
