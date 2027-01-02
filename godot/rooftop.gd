extends Node3D
## THE ROOFTOP in Godot's own 3D, empty, under the main menu (menu.gd).
##
## Its models, their places and what moves are read from the player's copy
## (.scene, .meshset, .events: docs/formats, docs/engine/STAGES.md) and its
## textures through the library (UMK3Game.picture). Nothing of it is a
## picture: the temple, the gargoyles and the city are the stage's meshes.
## Its light is rooftop.gdshaderinc, the very one a fight has there.

const S := 0.0085                       # the stage's units to metres: a fighter is 212 tall
const TICK := 30.0                      # the stage's frames a second

var game: RefCounted                    # UMK3Game, for the textures
var res := ""                           # the player's res/
var clock := 0.0
var still := false
var eye := Camera3D.new()
var drifting: Array = []                # [node, places, speed, first frame]
var glows: Array = []
var storm: DirectionalLight3D
var textures := {}
var looks: Array = []                   # F4: [node, its look here, the game's own, or null: not drawn in it]
var turning: Array = []                 # what the stage itself turns: [node, places]
var own := false
var sparks: CPUParticles3D
var world: WorldEnvironment
var here: Environment
var plain: Environment


static func at(b: PackedByteArray, o: int, n: int) -> String:
	var s := b.slice(o, o + n)
	var end := s.find(0)
	return s.slice(0, end if end >= 0 else n).get_string_from_ascii()


# ------------------------------------------------------------------ files

func texture(name_: String) -> ImageTexture:
	if textures.has(name_):
		return textures[name_]
	var im: Image = images[name_] if images.has(name_) else unpack(name_)
	textures[name_] = ImageTexture.create_from_image(im) if im else null
	return textures[name_]


var images := {}                        # unpacked on another thread (apart())

func unpack(name_: String) -> Image:
	var im: Image = null
	var raw := OS.get_user_data_dir().path_join("picture-%d-%d.raw" % [OS.get_process_id(), OS.get_thread_caller_id()])      # its own: two at once came out white
	var size: int = game.picture(res.path_join("Textures/%s.pvr" % name_), raw)
	if size:
		im = Image.create_from_data(size & 0xffff, size >> 16, false, Image.FORMAT_RGBA8, FileAccess.get_file_as_bytes(raw))
		im.generate_mipmaps()
		DirAccess.remove_absolute(raw)
	return im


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

## The light's file read by Godot: HLSL's names, and where it reads its pictures.
## Read as text and not by #include, so that a change in it is seen at once
## with the game open (fresh).
const LIGHT := "res://rooftop.gdshaderinc"
const HOLE_AT := "vec3(1.937, 4.137, -11.225)"
var hole_at := HOLE_AT
var lit_as := "roof"                   # whose light a fighter there has (fighter.gd): roof_fighter, cave_fighter
const NAMES := """
#define float2 vec2
#define float3 vec3
#define float4 vec4
#define lerp mix
#define frac fract
#define atan2 atan
#define rsqrt inversesqrt
#define ROOF_PIC(uv, gx, gy) textureGrad(tex, uv, gx, gy)
#define ROOF_SKY(uv) textureLod(red_sky_, uv, 0.0).rgb
uniform sampler2D tex : filter_linear_mipmap_anisotropic, repeat_enable;
uniform sampler2D red_sky_ : filter_linear, repeat_enable;
uniform float now_ = 0.0;
"""
## What each piece is to it, as rgl_ff.c's roof_kind has them
var kinds := {"Plane006": 6, "Rectangle001": 7, "ATST_buildingsFrontLayer": 8, "ATST_buildings2ndLayer": 9,
		"ATST_buildings3rdLayer": 10, "Plane002": 11, "ALPHA_cloud1": 12, "Circle001": 13, "Gargoyle_New": 14, "Box004": 15, "Box45": 16}
# the light's file gives colours as the screen shows them
const PIECE := """
uniform float kind = 13.0;
uniform float shown = 1.0;
varying vec3 at;
varying vec3 looks;
varying vec3 lit;
void vertex() { at = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz; looks = normalize((MODEL_MATRIX * vec4(NORMAL, 0.0)).xyz); }
void fragment() {
	vec2 gx = dFdx(UV), gy = dFdy(UV);
	vec3 px = dFdx(at), py = dFdy(at);
"""
const STONE := """
	vec4 dark = roof_look(kind, UV, gx, gy, at, px, py, looks, CAMERA_POSITION_WORLD, 0.0, 1.0, now_);
	vec4 full = roof_look(kind, UV, gx, gy, at, px, py, looks, CAMERA_POSITION_WORLD, 1.0, 1.0, now_);
	ALBEDO = vec3(1.0);
	EMISSION = pow(dark.rgb, vec3(2.2));
	lit = pow(full.rgb, vec3(2.2)) - EMISSION;
}
void light() { if (LIGHT_IS_DIRECTIONAL) DIFFUSE_LIGHT += lit * ATTENUATION; }
"""
const AIR := """
	vec4 c = roof_look(kind, UV, gx, gy, at, px, py, looks, CAMERA_POSITION_WORLD, 1.0, 1.0, now_);
	ALBEDO = pow(c.rgb, vec3(2.2));
"""
const FAR := """
	ALPHA = texture(tex, UV).a;
	ALPHA_SCISSOR_THRESHOLD = 0.5;
}"""
const HOLE := """
	ALPHA = c.a;
}"""
const SMOKE := """
	vec4 w = INV_PROJECTION_MATRIX * vec4(SCREEN_UV * 2.0 - 1.0, texture(depth, SCREEN_UV).r, 1.0);
	ALPHA = c.a * texture(tex, UV).a * shown * clamp((-w.z / w.w + VERTEX.z) / 1.6, 0.0, 1.0);
}"""

var pieces: Array = []                  # [its material, the shader before and after the light's file]
var light_time := 0
var red: ImageTexture


func shader(code: String) -> ShaderMaterial:
	var m := ShaderMaterial.new()
	var s := Shader.new()
	s.code = code
	m.shader = s
	return m


## One of the stage's pieces under that light
func piece(name_: String, picture: String) -> ShaderMaterial:
	var kind: int = kinds.get(name_, 13)
	var head := "shader_type spatial;\n"
	var tail := PIECE
	if (kind >= 13 and kind < 20) or kind == 11 or (kind >= 25 and kind < 30):
		head += "render_mode ambient_light_disabled, specular_disabled, fog_disabled, cull_disabled;\n"
		tail += STONE
	else:
		head += "render_mode unshaded, cull_disabled, shadows_disabled, fog_disabled%s;\n" % (", depth_draw_never" if kind in [7, 12] else ", depth_draw_never, blend_add" if kind == 30 else "")
		if kind == 12:
			head += "uniform sampler2D depth : hint_depth_texture, filter_nearest, repeat_disable;\n"
		tail += AIR + (HOLE if kind == 7 else SMOKE if kind == 12 else "}" if kind == 30 else FAR)
	var m := lit_by(head + NAMES, tail)
	m.set_shader_parameter("tex", texture(picture))
	m.set_shader_parameter("kind", float(kind))
	return m


func sky_shader() -> ShaderMaterial:
	return lit_by("shader_type sky;\n" + NAMES, """
void sky() {
	vec3 eye = POSITION;
	COLOR = pow(roof_shown(roof_heavens(EYEDIR, normalize(HOLE - eye), now_)), vec3(2.2));
}""".replace("HOLE", hole_at))


func lit_by(head: String, tail: String) -> ShaderMaterial:
	var m := shader(head + FileAccess.get_file_as_string(LIGHT) + tail)
	m.set_shader_parameter("red_sky_", red)
	pieces.append([m, head, tail])
	return m


## The light's file changed while the game is open: read again, seen at once
func fresh() -> void:
	var now := FileAccess.get_modified_time(LIGHT)
	if now == light_time:
		return
	if light_time:
		for p: Array in pieces:
			(p[0] as ShaderMaterial).shader.code = p[1] + FileAccess.get_file_as_string(LIGHT) + p[2]
	light_time = now


## Mortal Kombat X's red sky, from where the fights have it: MKX_FX.fx, which
## the launcher makes of the player's own copy (hdfx.js). None: a dark red
func red_sky() -> ImageTexture:
	var f := FileAccess.open(res.path_join("../mods/MKX LIGHTING/MKX_FX.fx"), FileAccess.READ)
	if f and f.get_length() > 12 and f.get_buffer(4).get_string_from_ascii() == "MKXF":
		f.get_32()
		for i in f.get_32():
			var name_ := f.get_buffer(16).get_string_from_ascii()
			var w := f.get_32()
			var h := f.get_32()
			if name_ == "SKYRED":
				return ImageTexture.create_from_image(Image.create_from_data(w, h, false, Image.FORMAT_RGBA8, f.get_buffer(w * h * 4)))
			f.seek(f.get_position() + w * h * 4)
	var im := Image.create(4, 4, false, Image.FORMAT_RGBA8)
	im.fill(Color8(66, 7, 1))
	return ImageTexture.create_from_image(im)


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


## F4: the stage as the game draws it: its pictures as they are, no light
func as_is(picture: String, clear: BaseMaterial3D.Transparency) -> StandardMaterial3D:
	var m := StandardMaterial3D.new()
	m.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
	m.albedo_texture = texture(picture)
	m.transparency = clear
	m.alpha_scissor_threshold = 0.5
	m.cull_mode = BaseMaterial3D.CULL_DISABLED
	m.disable_fog = true
	return m


## The vortex's disc without the black square it is painted on
func disc(picture: String) -> ShaderMaterial:
	var m := shader("""shader_type spatial;
render_mode unshaded, cull_disabled, depth_draw_never, shadows_disabled, fog_disabled;
uniform sampler2D tex : source_color, filter_linear_mipmap, repeat_disable;
void fragment() {
	vec3 c = texture(tex, UV).rgb;
	float r = length(UV - 0.5) * 2.0;
	ALBEDO = c;
	ALPHA = max(smoothstep(0.0, 0.16, max(c.r, max(c.g, c.b))), 1.0 - smoothstep(0.20, 0.42, r));
}""")
	m.set_shader_parameter("tex", texture(picture))
	return m


func own_light(on: bool) -> void:
	if on == own:
		return
	own = on
	for l: Array in looks:
		var o: MeshInstance3D = l[0]
		o.visible = l[2 if on else 1] != null
		o.material_override = l[2 if on else 1]
	world.environment = plain if on else here
	if sparks:
		sparks.visible = not on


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
	red = red_sky()
	var stage := Node3D.new()
	stage.name = "Stage"
	stage.scale = Vector3.ONE * S
	add_child(stage)
	var set_: Dictionary = await apart("ROOFTOP_LEVEL_SCENE.meshset")
	var sc := scene("ROOFTOP_LEVEL_SCENE.scene")
	for o: Array in sc.objects:
		await breathe()
		if o[0].begins_with("EVENT") or not set_.has(o[0]):
			continue
		var mesh: ArrayMesh = set_[o[0]][0]
		var picture: String = set_[o[0]][1]
		var where: Transform3D = sc.places[o[1][0]]
		var shade: bool = kinds.get(o[0], 0) in [11, 13, 14, 15, 16]
		var look: Material = null if o[0] == "Plane006" else piece(o[0], picture)      # the sky is all round
		var node := put(mesh, look, where, shade)
		node.visible = look != null
		looks.append([node, look, as_is(picture, BaseMaterial3D.TRANSPARENCY_DISABLED if shade or o[0] == "Plane006"
				else BaseMaterial3D.TRANSPARENCY_ALPHA_SCISSOR)])
		if o[0] == "Rectangle001":
			looks[-1][2] = disc(picture)
			var places := []
			for p in o[1]:
				places.append(sc.places[p])
			turning.append([node, places])
		if OS.has_environment("UMK3_LOG_ROOFTOP"):
			print(o[0], " ", stage.transform * node.transform * mesh.get_aabb())
	for e: Array in events("ROOFTOP_LEVEL_SCENE.events"):
		var its: Dictionary = await apart(e[0] + ".meshset")
		var sc2 := scene(e[0] + ".scene")
		for o: Array in sc2.objects:
			await breathe()
			if not its.has(o[0]):
				continue
			if e[0] == "ROOFTOP_CLOUDS":
				var places := []
				for p in o[1]:
					places.append(e[3] * sc2.places[p])
				var node := put(its[o[0]][0], piece("ALPHA_cloud1", its[o[0]][1]), places[0], false)
				looks.append([node, node.material_override, as_is(its[o[0]][1], BaseMaterial3D.TRANSPARENCY_ALPHA)])
				# they start spread out, as they are after a while of the stage
				drifting.append([node, places, e[2], places.size() * (0.42 + 0.21 * drifting.size())])
			else:
				var spot: Transform3D = e[3] * sc2.places[o[1][0]]
				var q := QuadMesh.new()
				q.size = Vector2.ONE * 95
				var g := put(q, glow_look(Color(1.0, 0.07, 0.03)), Transform3D(Basis.IDENTITY, spot.origin), false)
				glows.append(g)
				looks.append([g, g.material_override, null])
	await breathe()
	light()
	await breathe()
	embers()


func light() -> void:
	var env := Environment.new()
	env.sky = Sky.new()
	env.sky.sky_material = sky_shader()
	env.sky.process_mode = Sky.PROCESS_MODE_INCREMENTAL
	env.sky.radiance_size = Sky.RADIANCE_SIZE_128
	env.background_mode = Environment.BG_SKY
	env.ambient_light_source = Environment.AMBIENT_SOURCE_DISABLED
	env.reflected_light_source = Environment.REFLECTION_SOURCE_DISABLED
	env.tonemap_mode = Environment.TONE_MAPPER_LINEAR      # the light's file has its own
	env.glow_enabled = true
	env.glow_intensity = 0.55
	env.glow_bloom = 0.03
	env.glow_hdr_threshold = 0.9
	here = env
	plain = Environment.new()
	plain.background_mode = Environment.BG_COLOR
	plain.background_color = Color.BLACK
	world = WorldEnvironment.new()
	world.environment = env
	add_child(world)

	# where the shadows are thrown from: the vortex, behind and above
	storm = DirectionalLight3D.new()
	storm.shadow_enabled = true
	storm.shadow_blur = 1.6
	storm.directional_shadow_max_distance = 40
	add_child(storm)
	storm.look_at_from_position(Vector3(-2, 7.5, -9), Vector3.ZERO)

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
	sparks = p


# ------------------------------------------------------------------- live

## The eye: from the vortex (0) down to the roof (1), then a slow sway
const HIGH := [Vector3(2.6, 2.7, 4.6), Vector3(2.0, 9.5, -14.0), 52.0]
const ROOF := [Vector3(3.2, 1.62, 5.7), Vector3(2.85, 1.78, -8.0), 36.0]
const NEAR := [Vector3(3.05, 1.25, 4.75), Vector3(2.85, 0.17, -8.0), 36.0]      # choosing a fighter (select.gd)

var built := false
var ahead := false                      # built while something else is seen, a bit in each frame
var turn := 0

func breathe() -> void:
	if ahead and Time.get_ticks_usec() - turn > 3000:
		await get_tree().process_frame
		turn = Time.get_ticks_usec()


## meshes(), on another thread when the frames go on meanwhile
func apart(file: String) -> Dictionary:
	if not ahead:
		return meshes(file)
	var got := [{}]
	var job := WorkerThreadPool.add_task(func():
		var all := meshes(file)
		for o: Array in all.values():
			if not images.has(o[1]):
				images[o[1]] = unpack(o[1])
		got[0] = all)
	while not WorkerThreadPool.is_task_completed(job):
		await get_tree().process_frame
	WorkerThreadPool.wait_for_task_completion(job)
	turn = Time.get_ticks_usec()
	return got[0]


func _ready() -> void:
	set_process(false)
	await build()
	built = true
	set_process(visible)
	add_child(eye)
	eye.far = 400
	eye.near = 0.1
	look(0.0)


func look(down: float, near := 0.0) -> void:
	var from: Array = ROOF
	var test := OS.get_environment("UMK3_ROOFTOP_EYE").split_floats(" ", false)
	if test.size() == 7:
		from = [Vector3(test[0], test[1], test[2]), Vector3(test[3], test[4], test[5]), test[6]]
	var k := smoothstep(0.0, 1.0, down)
	if near > 0:
		var n := smoothstep(0.0, 1.0, near)
		from = [from[0].lerp(NEAR[0], n), from[1].lerp(NEAR[1], n), lerpf(from[2], NEAR[2], n)]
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
		if own:
			(o.material_override as StandardMaterial3D).albedo_color.a = clampf(gone, 0, 1)
		else:
			(o.material_override as ShaderMaterial).set_shader_parameter("shown", clampf(gone, 0, 1))
	for t: Array in turning:            # turned only in the game's own look: the other's shader winds it
		(t[0] as MeshInstance3D).transform = t[1][int(clock * TICK) % t[1].size() if own else 0]
	fresh()
	for p: Array in pieces:
		(p[0] as ShaderMaterial).set_shader_parameter("now_", clock)
	for i in glows.size():
		var g: MeshInstance3D = glows[i]
		g.scale = Vector3.ONE * (0.92 + 0.10 * sin(clock * 1.7 + i * 1.9) + 0.04 * sin(clock * 6.1 + i))
