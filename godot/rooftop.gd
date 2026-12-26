extends Node3D
## THE ROOFTOP in Godot's own 3D, empty, under the main menu (menu.gd).
##
## Its models, their places and what moves are read from the player's copy
## (.scene, .meshset, .events: docs/formats, docs/engine/STAGES.md) and its
## textures through the library (UMK3Game.picture). Nothing of it is a
## picture: the temple, the gargoyles and the city are the stage's meshes.
## The light, the sky's movement and the wet floor are this screen's own.

const S := 0.0085                       # the stage's units to metres: a fighter is 212 tall
const TICK := 30.0                      # the stage's frames a second

var game: RefCounted                    # UMK3Game, for the textures
var res := ""                           # the player's res/
var clock := 0.0
var still := false
var eye := Camera3D.new()
var vortex: ShaderMaterial
var heavens: ShaderMaterial
var drifting: Array = []                # [node, places, speed, first frame]
var glows: Array = []
var bolt := 0.0                         # a flash inside the vortex, dying
var next_bolt := 4.0
var storm: DirectionalLight3D
var textures := {}


static func at(b: PackedByteArray, o: int, n: int) -> String:
	var s := b.slice(o, o + n)
	var end := s.find(0)
	return s.slice(0, end if end >= 0 else n).get_string_from_ascii()


# ------------------------------------------------------------------ files

func texture(name_: String) -> ImageTexture:
	if textures.has(name_):
		return textures[name_]
	var im: Image = null
	var raw := OS.get_user_data_dir().path_join("picture.raw")
	var size: int = game.picture(res.path_join("Textures/%s.pvr" % name_), raw)
	if size:
		im = Image.create_from_data(size & 0xffff, size >> 16, false, Image.FORMAT_RGBA8, FileAccess.get_file_as_bytes(raw))
		im.generate_mipmaps()
	textures[name_] = ImageTexture.create_from_image(im) if im else null
	return textures[name_]


## The relief the picture suggests: its lights stand out, its lines sink
func relief(name_: String, deep: float) -> ImageTexture:
	var t := texture(name_)
	if t == null:
		return null
	var im := t.get_image()
	im.clear_mipmaps()
	im.convert(Image.FORMAT_RGBA8)
	im.bump_map_to_normal_map(deep)
	im.generate_mipmaps()
	return ImageTexture.create_from_image(im)


## A .meshset (variant A): name -> [mesh, its texture's name]
func meshes(file: String) -> Dictionary:
	var b := FileAccess.get_file_as_bytes(res.path_join(file))
	var out := {}
	var o := 4
	for i in (b.decode_s32(0) if b.size() > 4 else 0):
		var name_ := at(b, o, 64)
		var picture := at(b, o + 64, 64).get_basename()
		var nv := b.decode_s32(o + 128)
		var nf := b.decode_s32(o + 132)
		var k := 1.0 / b.decode_float(o + 136)
		o += 140
		var idx := PackedInt32Array()
		idx.resize(nf * 3)
		for f in nf:                    # GL's front is the other way round
			idx[f * 3] = b.decode_u16(o + f * 6)
			idx[f * 3 + 1] = b.decode_u16(o + f * 6 + 4)
			idx[f * 3 + 2] = b.decode_u16(o + f * 6 + 2)
		o += nf * 6
		var points := PackedVector3Array()
		var uvs := PackedVector2Array()
		var normals := PackedVector3Array()
		points.resize(nv)
		uvs.resize(nv)
		normals.resize(nv)
		for v in nv:
			var p := o + v * 26
			points[v] = Vector3(b.decode_s16(p), b.decode_s16(p + 2), b.decode_s16(p + 4)) * k
			uvs[v] = Vector2(b.decode_float(p + 6), b.decode_float(p + 10))
			normals[v] = Vector3(b.decode_float(p + 14), b.decode_float(p + 18), b.decode_float(p + 22)).normalized()
		o += nv * 26
		var a := []
		a.resize(Mesh.ARRAY_MAX)
		a[Mesh.ARRAY_VERTEX] = points
		a[Mesh.ARRAY_TEX_UV] = uvs
		a[Mesh.ARRAY_NORMAL] = normals
		a[Mesh.ARRAY_INDEX] = idx
		var raw := ArrayMesh.new()
		raw.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES, a)
		var tool := SurfaceTool.new()
		tool.create_from(raw, 0)
		tool.generate_tangents()
		out[name_] = [tool.commit(), picture]
	return out


## A .scene: {frames, objects: [[name, each frame's place]]}
func scene(file: String) -> Dictionary:
	var b := FileAccess.get_file_as_bytes(res.path_join(file))
	if b.size() < 12:
		return {"frames": 0, "objects": []}
	var n := b.decode_s32(0)
	var frames := b.decode_s32(4)
	var o := 8 + n * (64 + 12 * frames)
	var places: Array[Transform3D] = []
	for i in b.decode_s32(o):
		var p := o + 4 + i * 40
		var q := Quaternion(b.decode_float(p), b.decode_float(p + 4), b.decode_float(p + 8), b.decode_float(p + 12)).normalized()
		var big := Vector3(b.decode_float(p + 16), b.decode_float(p + 20), b.decode_float(p + 24))
		places.append(Transform3D(Basis(q).scaled_local(big), Vector3(b.decode_float(p + 28), b.decode_float(p + 32), b.decode_float(p + 36))))
	var objects := []
	for i in n:
		var p := 8 + i * (64 + 12 * frames)
		var which := PackedInt32Array()
		which.resize(frames)
		for f in frames:
			which[f] = b.decode_u16(p + 64 + f * 12 + 8)
		objects.append([at(b, p, 64), which])
	return {"frames": frames, "objects": objects, "places": places}


## The .events tracks: [scene, colour, speed, its first key's place]
func events(file: String) -> Array:
	var b := FileAccess.get_file_as_bytes(res.path_join(file))
	var out := []
	var o := 4
	for i in (b.decode_s32(0) if b.size() > 4 else 0):
		var keys := b.decode_s32(o + 0x108)
		var p := o + 0x10c + 8
		var m := []
		for k in 12:
			m.append(b.decode_s32(p + k * 4) / 4096.0)
		out.append([at(b, o, 64).to_upper(), Color(b.decode_float(o + 0x40), b.decode_float(o + 0x44), b.decode_float(o + 0x48)), b.decode_float(o + 0xb0),
				Transform3D(Vector3(m[0], m[1], m[2]), Vector3(m[3], m[4], m[5]), Vector3(m[6], m[7], m[8]), Vector3(m[9], m[10], m[11]))])
		o += 0x10c + 0x38 * keys
	return out


# ------------------------------------------------------------------ looks

const NOISE := """
float hash(vec2 p) { uvec2 q = uvec2(ivec2(floor(p))) * uvec2(1597334673u, 3812015801u); uint n = (q.x ^ q.y) * 1597334673u; return float(n >> 8u) / 16777215.0; }
float noise(vec2 p) {
	vec2 i = floor(p), f = fract(p); f = f * f * (3.0 - 2.0 * f);
	return mix(mix(hash(i), hash(i + vec2(1, 0)), f.x), mix(hash(i + vec2(0, 1)), hash(i + vec2(1, 1)), f.x), f.y);
}
float fbm(vec2 p) { float s = 0.0, a = 0.5; for (int i = 0; i < 5; i++) { s += a * noise(p); p = mat2(vec2(1.6, 1.2), vec2(-1.2, 1.6)) * p + 7.3; a *= 0.5; } return s; }
"""

func shader(code: String) -> ShaderMaterial:
	var m := ShaderMaterial.new()
	var s := Shader.new()
	s.code = code
	m.shader = s
	return m


## The stone and the walls: the stage's own pictures, under this light
func stone(picture: String, deep: float, rough: float, tint := Color.WHITE) -> StandardMaterial3D:
	var m := StandardMaterial3D.new()
	m.albedo_texture = texture(picture)
	m.albedo_color = tint
	m.normal_enabled = true
	m.normal_texture = relief(picture, deep)
	m.normal_scale = 0.8
	m.roughness = rough
	m.metallic_specular = 0.35
	m.texture_filter = BaseMaterial3D.TEXTURE_FILTER_LINEAR_WITH_MIPMAPS_ANISOTROPIC
	return m


## The floor after the rain: worn dry at places, a mirror of the sky at others
func wet(picture: String) -> ShaderMaterial:
	var m := shader("shader_type spatial;\n" + NOISE + """
uniform sampler2D tex : source_color, filter_linear_mipmap_anisotropic, repeat_enable;
uniform sampler2D bump : hint_normal, filter_linear_mipmap_anisotropic, repeat_enable;
varying vec3 at;
void vertex() { at = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz; }
void fragment() {
	vec3 c = texture(tex, UV).rgb;
	float up = smoothstep(0.7, 0.95, (INV_VIEW_MATRIX * vec4(NORMAL, 0.0)).y);
	float pool = smoothstep(0.44, 0.62, fbm(at.xz * 0.9) + (0.42 - dot(c, vec3(0.333))) * 0.35) * up;
	float worn = fbm(at.xz * 3.1 + at.y * 2.0);
	c *= mix(0.62, 1.0, worn);
	ALBEDO = c * vec3(0.95, 0.96, 1.0) * mix(0.62, 0.26, pool);
	NORMAL_MAP = mix(texture(bump, UV).rgb, vec3(0.5, 0.5, 1.0), pool * 0.92);
	NORMAL_MAP_DEPTH = 0.8;
	ROUGHNESS = mix(0.82, 0.16, pool);
	SPECULAR = mix(0.2, 0.42, pool);
}""")
	m.set_shader_parameter("tex", texture(picture))
	m.set_shader_parameter("bump", relief(picture, 3.0))
	return m


## The far city, card behind card: the farther the darker, against the red
## sky. Its windows keep their light, and a few go out and come back.
func city(picture: String, near: float) -> ShaderMaterial:
	var m := shader("shader_type spatial;\nrender_mode unshaded, cull_disabled, shadows_disabled, fog_disabled;\n" + NOISE + """
uniform sampler2D tex : source_color, filter_linear_mipmap, repeat_enable;
uniform float near = 1.0;
void fragment() {
	vec4 t = texture(tex, UV);
	ALPHA = t.a;
	ALPHA_SCISSOR_THRESHOLD = 0.5;
	float l = dot(t.rgb, vec3(0.3, 0.55, 0.15));
	float red = clamp((t.r - max(t.g, t.b)) * 2.6, 0.0, 1.0);
	float lamp = smoothstep(0.16, 0.42, min(t.r, t.g) - t.b) * smoothstep(0.25, 0.6, l);
	vec2 cell = floor(UV * 90.0);
	lamp *= step(0.12, fract(hash(cell) + TIME * 0.011 * (0.3 + hash(cell + 3.0))));
	vec3 wall = mix(vec3(l) * vec3(0.34, 0.20, 0.21), vec3(0.62, 0.075, 0.04) * (l * 1.5 + 0.05), red);
	ALBEDO = wall * near + vec3(0.13, 0.012, 0.010) * (1.0 - near) + vec3(1.7, 0.95, 0.38) * lamp * (0.5 + near);
}""")
	m.set_shader_parameter("tex", texture(picture))
	m.set_shader_parameter("near", near)
	return m


## The sky: the stage's own black to red, and clouds that turn about the hole
const HEAVENS := """
uniform vec3 hole = vec3(0.0, 0.42, -1.0);
uniform float bolt = 0.0;
vec3 heavens(vec3 d, float t) {
	float up = clamp(d.y, -0.2, 1.0);
	vec3 c = mix(vec3(0.235, 0.010, 0.006), vec3(0.055, 0.003, 0.004), smoothstep(-0.02, 0.20, up));
	c = mix(c, vec3(0.006, 0.002, 0.003), smoothstep(0.16, 0.62, up));
	vec2 p = d.xz / max(d.y + 0.16, 0.06);          // a ceiling of cloud, seen from under it
	vec2 h = hole.xz / max(hole.y + 0.16, 0.06);
	vec2 q = p - h;
	float r = length(q);
	float turn = 2.6 / (0.6 + r) + t * 0.022;
	q = mat2(vec2(cos(turn), sin(turn)), vec2(-sin(turn), cos(turn))) * q;
	float n = fbm(q * 1.1 + vec2(t * 0.012, 0.0));
	float m = fbm(q * 2.7 - vec2(0.0, t * 0.02) + n * 1.6);
	float thick = smoothstep(0.34, 0.78, n * 0.62 + m * 0.45);
	float lit = exp(-r * 0.55);
	vec3 cloud = mix(vec3(0.010, 0.004, 0.005), vec3(0.42, 0.030, 0.014), smoothstep(0.40, 0.75, m) * (0.16 + lit)) + vec3(1.0, 0.30, 0.20) * bolt * lit * m * 0.6;
	return mix(c * (1.0 + bolt * 0.5), cloud, thick * smoothstep(-0.02, 0.10, d.y) * 0.85);
}
"""

func sky_shader() -> ShaderMaterial:
	return shader("shader_type sky;\n" + NOISE + HEAVENS + "void sky() { COLOR = heavens(EYEDIR, TIME); }")


## The vortex: the stage's own disc, its picture wound up and drawn as light
func vortex_look(picture: String) -> ShaderMaterial:
	var m := shader("shader_type spatial;\nrender_mode unshaded, blend_premul_alpha, cull_disabled, depth_draw_never, shadows_disabled, fog_disabled;\n" + NOISE + """
uniform sampler2D tex : source_color, filter_linear_mipmap, repeat_disable;
uniform float bolt = 0.0;
void fragment() {
	vec2 p = (UV - 0.5) * 2.0;
	float r = length(p);
	float a = atan(p.y, p.x);
	float wind = a - TIME * 0.16 - 1.1 / (r + 0.22);
	vec2 q = vec2(cos(wind), sin(wind)) * r;
	vec3 t = texture(tex, q * 0.5 + 0.5).rgb;
	float arms = fbm(vec2(wind * 1.6 + 20.0, r * 5.0 - TIME * 0.10)) ;
	float arms2 = fbm(vec2(cos(wind), sin(wind)) * (2.0 + r * 5.0) + TIME * 0.05);
	float edge = 1.0 - smoothstep(0.62, 1.0, r + (arms2 - 0.5) * 0.35);
	float hole = smoothstep(0.17, 0.33, r + (arms2 - 0.5) * 0.06);
	float rim = exp(-(r - 0.31) * (r - 0.31) / 0.0056);
	vec3 c = t * mix(0.35, 1.9, arms2) * edge * hole;
	c += vec3(1.25, 0.20, 0.07) * rim * mix(0.25, 1.5, arms2) * hole;
	c += vec3(1.0, 0.34, 0.24) * bolt * edge * smoothstep(0.45, 0.8, arms2) * 1.8;
	float solid = edge * mix(0.75, 1.0, 1.0 - hole);
	ALBEDO = c;
	ALPHA = solid * 0.85;
}""")
	m.set_shader_parameter("tex", texture(picture))
	return m


## Smoke between the buildings: the stage's own clouds, dark, thinning upwards
func smoke(picture: String) -> ShaderMaterial:
	var m := shader("""shader_type spatial;
render_mode unshaded, cull_disabled, depth_draw_never, shadows_disabled, fog_disabled;
uniform sampler2D tex : source_color, filter_linear_mipmap, repeat_enable;
uniform sampler2D depth : hint_depth_texture, filter_nearest, repeat_disable;
uniform float shown = 1.0;
void fragment() {
	vec4 t = texture(tex, UV);
	vec4 w = INV_PROJECTION_MATRIX * vec4(SCREEN_UV * 2.0 - 1.0, texture(depth, SCREEN_UV).r, 1.0);
	float soft = clamp((-w.z / w.w + VERTEX.z) / 1.6, 0.0, 1.0);
	ALBEDO = t.rgb * vec3(0.30, 0.105, 0.095);
	ALPHA = t.a * 0.62 * soft * shown;
}""")
	m.set_shader_parameter("tex", texture(picture))
	return m


func glow_look(colour: Color) -> StandardMaterial3D:
	var g := GradientTexture2D.new()
	g.gradient = Gradient.new()
	g.gradient.set_color(0, Color.WHITE)
	g.gradient.set_color(1, Color(0, 0, 0))
	g.gradient.add_point(0.25, Color(0.42, 0.42, 0.42))
	g.fill = GradientTexture2D.FILL_RADIAL
	g.fill_from = Vector2(0.5, 0.5)
	g.fill_to = Vector2(1.0, 0.5)
	var m := StandardMaterial3D.new()
	m.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
	m.blend_mode = BaseMaterial3D.BLEND_MODE_ADD
	m.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
	m.billboard_mode = BaseMaterial3D.BILLBOARD_ENABLED
	m.billboard_keep_scale = true       # else the stage's scale is lost: 95 m each
	m.albedo_texture = g
	m.albedo_color = colour
	m.disable_fog = true
	return m


# ------------------------------------------------------------------ build

func put(mesh: Mesh, look: Material, where: Transform3D, shade := true) -> MeshInstance3D:
	var o := MeshInstance3D.new()
	o.mesh = mesh
	o.material_override = look
	o.transform = where
	if not shade:
		o.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	$Stage.add_child(o)
	return o


func build() -> void:
	var stage := Node3D.new()
	stage.name = "Stage"
	stage.scale = Vector3.ONE * S
	add_child(stage)
	var set_ := meshes("ROOFTOP_LEVEL_SCENE.meshset")
	var sc := scene("ROOFTOP_LEVEL_SCENE.scene")
	for o: Array in sc.objects:
		if o[0].begins_with("EVENT") or not set_.has(o[0]):
			continue
		var mesh: ArrayMesh = set_[o[0]][0]
		var picture: String = set_[o[0]][1]
		var where: Transform3D = sc.places[o[1][0]]
		var look: Material
		var shade := true
		match o[0]:
			"Plane002": look = wet(picture)
			"Circle001": look = stone(picture, 4.0, 0.62, Color(0.80, 0.82, 0.90))
			"Gargoyle_New": look = stone(picture, 5.0, 0.55, Color(0.95, 0.97, 1.05))
			"Box004": look = stone(picture, 4.0, 0.8, Color(0.95, 0.80, 0.78))
			"Box45": look = stone(picture, 3.0, 0.7, Color(0.62, 0.52, 0.56))
			"Plane006": continue        # the sky's gradient: sky_shader has it, all round
			"Rectangle001":
				vortex = vortex_look(picture)
				look = vortex
				shade = false
			_:
				look = city(picture, {"ATST_buildingsFrontLayer": 1.0, "ATST_buildings2ndLayer": 0.62}.get(o[0], 0.34))
				shade = false
		var node := put(mesh, look, where, shade)
		if OS.has_environment("UMK3_LOG_ROOFTOP"):
			print(o[0], " ", stage.transform * node.transform * mesh.get_aabb())
	for e: Array in events("ROOFTOP_LEVEL_SCENE.events"):
		var its := meshes(e[0] + ".meshset")
		var sc2 := scene(e[0] + ".scene")
		for o: Array in sc2.objects:
			if not its.has(o[0]):
				continue
			if e[0] == "ROOFTOP_CLOUDS":
				var places := []
				for p in o[1]:
					places.append(e[3] * sc2.places[p])
				var node := put(its[o[0]][0], smoke(its[o[0]][1]), places[0], false)
				# they start spread out, as they are after a while of the stage
				drifting.append([node, places, e[2], places.size() * (0.42 + 0.21 * drifting.size())])
			else:
				var spot: Transform3D = e[3] * sc2.places[o[1][0]]
				var q := QuadMesh.new()
				q.size = Vector2.ONE * 95
				var g := put(q, glow_look(Color(1.0, 0.07, 0.03)), Transform3D(Basis.IDENTITY, spot.origin), false)
				glows.append(g)
	light()
	embers()


func light() -> void:
	var env := Environment.new()
	heavens = sky_shader()
	env.sky = Sky.new()
	env.sky.sky_material = heavens
	env.sky.process_mode = Sky.PROCESS_MODE_INCREMENTAL
	env.sky.radiance_size = Sky.RADIANCE_SIZE_128
	env.background_mode = Environment.BG_SKY
	env.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
	env.ambient_light_color = Color(0.44, 0.40, 0.42)
	env.ambient_light_energy = 0.62
	env.reflected_light_source = Environment.REFLECTION_SOURCE_SKY
	env.tonemap_mode = Environment.TONE_MAPPER_ACES
	env.tonemap_exposure = 1.0
	env.ssao_enabled = true
	env.ssao_radius = 0.9
	env.ssao_intensity = 3.0
	env.ssr_enabled = true
	env.ssr_max_steps = 96
	env.ssr_fade_out = 1.2
	env.ssr_depth_tolerance = 0.4
	env.glow_enabled = true
	env.glow_intensity = 0.55
	env.glow_bloom = 0.03
	env.glow_hdr_threshold = 0.9
	env.fog_enabled = true
	env.fog_mode = Environment.FOG_MODE_DEPTH
	env.fog_light_color = Color(0.105, 0.012, 0.012)
	env.fog_light_energy = 1.0
	env.fog_depth_begin = 7.0
	env.fog_depth_end = 46.0
	env.fog_density = 0.72
	env.fog_sky_affect = 0.0
	env.adjustment_enabled = true
	env.adjustment_contrast = 1.08
	env.adjustment_saturation = 1.04
	var world := WorldEnvironment.new()
	world.environment = env
	add_child(world)

	# the vortex, from behind and above: the edges of all that stands
	storm = DirectionalLight3D.new()
	storm.light_color = Color(1.0, 0.27, 0.15)
	storm.light_energy = 1.35
	storm.shadow_enabled = true
	storm.shadow_blur = 1.6
	storm.directional_shadow_max_distance = 40
	add_child(storm)
	storm.look_at_from_position(Vector3(-2, 7.5, -9), Vector3.ZERO)
	# the night, from the front and to the left, cold
	var moon := DirectionalLight3D.new()
	moon.light_color = Color(0.74, 0.79, 0.92)
	moon.light_energy = 1.05
	moon.light_specular = 0.7
	moon.shadow_enabled = true
	moon.directional_shadow_max_distance = 40
	add_child(moon)
	moon.look_at_from_position(Vector3(-6, 7, 6), Vector3.ZERO)
	for g: Node3D in glows:             # the temple's eyes and windows, on its stone
		var l := OmniLight3D.new()
		l.light_color = Color(1.0, 0.13, 0.05)
		l.light_energy = 0.55
		l.omni_range = 1.3
		add_child(l)
		l.position = g.transform.origin * S + Vector3(0, 0, 0.35)


func embers() -> void:
	var p := CPUParticles3D.new()
	p.amount = 70
	p.lifetime = 11
	p.preprocess = 11
	p.emission_shape = CPUParticles3D.EMISSION_SHAPE_BOX
	p.emission_box_extents = Vector3(7, 0.4, 4)
	p.position = Vector3(0, -0.2, -1.0)
	p.gravity = Vector3(0.012, 0.022, 0)
	p.direction = Vector3(0.5, 1, 0)
	p.spread = 50
	p.initial_velocity_min = 0.08
	p.initial_velocity_max = 0.34
	p.scale_amount_min = 0.4
	p.scale_amount_max = 1.3
	var q := QuadMesh.new()
	q.size = Vector2(0.022, 0.022)
	var look := glow_look(Color(1.0, 0.34, 0.10))
	look.vertex_color_use_as_albedo = true
	look.billboard_mode = BaseMaterial3D.BILLBOARD_PARTICLES
	look.emission_enabled = true
	look.emission = Color(1.0, 0.25, 0.06)
	look.emission_energy_multiplier = 0.8
	q.material = look
	var ramp := Gradient.new()
	ramp.set_color(0, Color(1, 1, 1, 0))
	ramp.set_color(1, Color(1, 0.3, 0.2, 0))
	ramp.add_point(0.15, Color(1, 1, 1, 0.9))
	ramp.add_point(0.7, Color(1, 0.6, 0.4, 0.5))
	p.color_ramp = ramp
	p.mesh = q
	add_child(p)


# ------------------------------------------------------------------- live

## The eye: from the vortex (0) down to the roof (1), then a slow sway
const HIGH := [Vector3(2.6, 2.7, 4.6), Vector3(2.0, 9.5, -14.0), 52.0]
const ROOF := [Vector3(3.2, 1.62, 5.7), Vector3(2.85, 1.78, -8.0), 36.0]

func _ready() -> void:
	build()
	add_child(eye)
	eye.far = 400
	eye.near = 0.1
	look(0.0)


func look(down: float) -> void:
	var from: Array = ROOF
	var test := OS.get_environment("UMK3_ROOFTOP_EYE").split_floats(" ", false)
	if test.size() == 7:
		from = [Vector3(test[0], test[1], test[2]), Vector3(test[3], test[4], test[5]), test[6]]
	var k := smoothstep(0.0, 1.0, down)
	var sway := Vector3(sin(clock * 0.13) * 0.16, sin(clock * 0.19 + 1.0) * 0.04, 0)
	eye.fov = lerpf(HIGH[2], from[2], k)
	eye.look_at_from_position(HIGH[0].lerp(from[0], k) + sway, HIGH[1].lerp(from[1], k) + sway * 0.35)


func _process(delta: float) -> void:
	clock += delta
	for d: Array in drifting:
		var places: Array = d[1]
		var f := fposmod(d[3] + clock * TICK * d[2], places.size())
		var i := int(f)
		var o: MeshInstance3D = d[0]
		o.transform = places[i].interpolate_with(places[mini(i + 1, places.size() - 1)], f - i)
		var gone := minf(f, places.size() - f) / 260.0      # in and out where it starts over
		(o.material_override as ShaderMaterial).set_shader_parameter("shown", clampf(gone, 0, 1))
	next_bolt -= delta
	if next_bolt < 0:
		next_bolt = randf_range(5.0, 11.0)
		bolt = randf_range(0.5, 1.0)
	bolt = maxf(bolt - delta * 1.7, 0)
	var flash := bolt * bolt * (0.75 + 0.25 * sin(clock * 47.0))
	vortex.set_shader_parameter("bolt", flash)
	heavens.set_shader_parameter("bolt", flash)
	storm.light_energy = 1.35 * (1.0 + flash * 0.9)
	for i in glows.size():
		var g: MeshInstance3D = glows[i]
		g.scale = Vector3.ONE * (0.92 + 0.10 * sin(clock * 1.7 + i * 1.9) + 0.04 * sin(clock * 6.1 + i))
