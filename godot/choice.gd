extends Control
## The first screen: which version to play. ULTIMATE is this one; LEGACY has
## its place and waits. The game loads behind it (main.gd, UMK3Game.hold).
##
## A stone room in 3D with the two versions in it, the chosen one under the
## light. Letters, stone and models are the project's own (tools/godot_ui),
## read as plain files from ui/; the covers are the original art, made from the
## player's copy into base/ui (make_covers.py) and never part of the project.

signal chosen
signal quit_wanted

const BONE_TOP := Color(0.98, 0.95, 0.86)
const BONE_LOW := Color(0.66, 0.61, 0.52)
const GOLD := Color(0.95, 0.66, 0.22)
const EMBER := Color(1.0, 0.77, 0.42)

const TEXT := {
	"es": {"title": "Elige tu versión", "ultimate": "Lista para jugar", "legacy": "Aún no disponible",
		"about": [["La versión original con mejoras de calidad de vida, paletas nuevas y creador de paletas.",
				"Sin personajes nuevos ni cambios en el gameplay."],
			["La nueva versión del juego, con personajes nuevos, modelos HD,", "online y muchos cambios más."]],
		"open": "Abriendo", "move": "Cambiar", "play": "Jugar", "quit": "Salir"},
	"en": {"title": "Choose your version", "ultimate": "Ready to play", "legacy": "Not available yet",
		"about": [["The original version with quality of life improvements, new palettes and a palette creator.",
				"No new characters, no gameplay changes."],
			["The new version of the game, with new characters, HD models,", "online play and many more changes."]],
		"open": "Opening", "move": "Change", "play": "Play", "quit": "Quit"},
}
const NAMES := ["Ultimate Mortal Kombat 3 iOS Legacy", "Ultimate Mortal Kombat 3"]
const LEGACY := 0
const ULTIMATE := 1

var words: Dictionary
var at := ULTIMATE                      # which is under the light
var glide := float(ULTIMATE)            # and where the room is on its way there
var clock := 0.0
var motion := 0.0                       # how much the room moves, 0..1
var refused := 0.0                      # LEGACY asked for: its line answers
var leaving := -1.0                     # ULTIMATE asked for: seconds since
var pad := false                        # the last thing touched was a pad
var pictures := {}
var glyphs: Dictionary
var room: Node3D
var things: Array[Node3D] = []
var lamp: SpotLight3D
var shaft: ShaderMaterial
var spots: Array = []                   # what a click reaches: [Rect2, what]
var over_spot := ""
var lines := {}                         # each line of letters drawn, as a mesh
var widths := {}
var live := false                       # the game behind has loaded: until then the room stands still
var dust: CPUParticles3D


static func folder() -> String:
	return ProjectSettings.globalize_path("res://ui") if OS.has_feature("editor") \
			else OS.get_executable_path().get_base_dir().path_join("ui")


func _ready() -> void:
	set_anchors_and_offsets_preset(PRESET_FULL_RECT)
	words = TEXT["es" if OS.get_locale_language() == "es" else "en"]
	texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR_WITH_MIPMAPS
	load_pictures()
	build_room()
	focus_mode = FOCUS_ALL
	grab_focus()
	var test := OS.get_environment("UMK3_GODOT_CHOICE")   # tests: "legacy", or ULTIMATE after n seconds
	if test == "legacy":
		at = LEGACY
	elif test.is_valid_float():
		get_tree().create_timer(test.to_float()).timeout.connect(accept)


# ------------------------------------------------------------------ files

func load_pictures() -> void:
	var names: Array[String] = []
	for d: String in [folder(), folder().get_base_dir().path_join("base/ui")]:
		if DirAccess.dir_exists_absolute(d):
			for f in DirAccess.get_files_at(d):
				if f.get_extension() in ["png", "jpg"]:
					names.append(d.path_join(f))
	var images := []
	images.resize(names.size())
	var job := WorkerThreadPool.add_group_task(func(i: int):
		var im := Image.load_from_file(names[i])
		im.generate_mipmaps()
		images[i] = im, names.size())
	WorkerThreadPool.wait_for_group_task_completion(job)
	for i in names.size():
		pictures[names[i].get_file().get_basename()] = ImageTexture.create_from_image(images[i])
	glyphs = JSON.parse_string(FileAccess.get_file_as_string(folder().path_join("font.json")))


# ------------------------------------------------------------------- room

func stuff(picture := "", colour := Color.WHITE, rough := 0.6, metal := 0.0) -> StandardMaterial3D:
	var m := StandardMaterial3D.new()
	m.albedo_color = colour
	m.roughness = rough
	m.metallic = metal
	m.texture_filter = BaseMaterial3D.TEXTURE_FILTER_LINEAR_WITH_MIPMAPS_ANISOTROPIC
	if pictures.has(picture):
		m.albedo_texture = pictures[picture]
	return m


## a picture with its own light behind: the machine's screen and marquee
func lit(picture: String, power: float) -> StandardMaterial3D:
	var m := stuff(picture, Color(0.5, 0.5, 0.5), 0.2)
	if pictures.has(picture):
		m.emission_enabled = true
		m.emission_texture = pictures[picture]
		m.emission_energy_multiplier = power
	return m


func slab(size_of: Vector2, picture: String, tiles: Vector2, where: Transform3D, rough: float) -> void:
	var mesh := QuadMesh.new()
	mesh.size = size_of
	var m := stuff(picture, Color.WHITE, rough)
	m.normal_enabled = true
	m.normal_texture = pictures[picture + "_n"]
	m.normal_scale = 1.1
	m.uv1_scale = Vector3(tiles.x, tiles.y, 1)
	if pictures.has(picture + "_r"):
		m.roughness_texture = pictures[picture + "_r"]
	var o := MeshInstance3D.new()
	o.mesh = mesh
	o.material_override = m
	o.transform = where
	room.add_child(o)


func model(file: String, looks: Dictionary) -> Node3D:
	var doc := GLTFDocument.new()
	var state := GLTFState.new()
	if doc.append_from_file(folder().path_join(file), state) != OK:
		return Node3D.new()
	var o := doc.generate_scene(state)
	for part: MeshInstance3D in o.find_children("*", "MeshInstance3D", true, false):
		for i in part.mesh.get_surface_count():
			var was := part.mesh.surface_get_material(i)
			if was and looks.has(was.resource_name):
				part.set_surface_override_material(i, looks[was.resource_name])
	return o


func light(kind: Light3D, colour: Color, energy: float, where: Vector3, to: Vector3) -> Light3D:
	kind.light_color = colour
	kind.light_energy = energy
	room.add_child(kind)
	kind.look_at_from_position(where, to, Vector3.FORWARD if absf(where.x - to.x) + absf(where.z - to.z) < 0.5 else Vector3.UP)
	return kind


func build_room() -> void:
	room = Node3D.new()
	add_child(room)

	var env := Environment.new()
	env.background_mode = Environment.BG_COLOR
	env.background_color = Color(0.004, 0.006, 0.01)
	env.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
	env.ambient_light_color = Color(0.42, 0.60, 0.80)
	env.ambient_light_energy = 0.16
	env.tonemap_mode = Environment.TONE_MAPPER_FILMIC
	env.tonemap_exposure = 1.05
	env.ssao_enabled = true
	env.ssao_intensity = 2.5
	env.glow_enabled = true
	env.glow_intensity = 0.5
	env.glow_bloom = 0.04
	env.fog_enabled = true
	env.fog_light_color = Color(0.03, 0.045, 0.065)
	env.fog_density = 0.028
	var sky := WorldEnvironment.new()
	sky.environment = env
	room.add_child(sky)

	var eye := Camera3D.new()
	eye.fov = 30
	eye.position = Vector3(0, 1.62, 7.6)
	room.add_child(eye)
	eye.look_at(Vector3(0, 0.90, 0))
	eye.make_current()

	slab(Vector2(22, 7), "wall", Vector2(5.5, 1.75), Transform3D(Basis.IDENTITY, Vector3(0, 3.5, -2.7)), 0.8)
	slab(Vector2(22, 12), "floor", Vector2(6.6, 3.6), Transform3D(Basis(Vector3.RIGHT, -PI / 2), Vector3(0, 0, 3.3)), 0.75)

	lamp = SpotLight3D.new()
	light(lamp, Color(1.0, 0.92, 0.80), 13.0, Vector3(0, 5.6, 1.3), Vector3(0, 0, 0.0))
	lamp.spot_range = 9
	lamp.spot_angle = 21
	lamp.spot_angle_attenuation = 0.55
	lamp.shadow_enabled = true
	lamp.shadow_blur = 2.2
	lamp.light_size = 0.12
	# a soft one from the front, so that the covers are read
	var face := SpotLight3D.new()
	light(face, Color(1.0, 0.90, 0.78), 5.0, Vector3(0.9, 2.5, 6.5), Vector3(0, 1.0, 0))
	face.spot_range = 11
	face.spot_angle = 15
	face.spot_angle_attenuation = 0.8
	# the cold of the room, over the wall and the one that waits
	for x: float in [-3.6, 3.6]:
		var cold := SpotLight3D.new()
		light(cold, Color(0.36, 0.60, 0.92), 3.4, Vector3(x, 4.6, 2.4), Vector3(x * 0.85, 0.7, -2.2))
		cold.spot_range = 9
		cold.spot_angle = 38
		cold.spot_angle_attenuation = 0.7
	# embers, from behind and below
	var warm := OmniLight3D.new()
	light(warm, Color(1.0, 0.42, 0.12), 0.7, Vector3(0, 0.5, -1.7), Vector3.ZERO)
	warm.omni_range = 3.5

	things = [
		model("cabinet.glb", {
			"side": stuff("legacy_side", Color.WHITE, 0.4), "black": stuff("", Color(0.03, 0.03, 0.033), 0.55),
			"mould": stuff("", Color(0.62, 0.05, 0.035), 0.3), "trim": stuff("", Color(0.10, 0.10, 0.105), 0.35, 0.6),
			"metal": stuff("", Color(0.6, 0.6, 0.6), 0.25, 1.0), "desk": lit("legacy_desk", 0.22),
			"bezel": stuff("", Color(0.02, 0.02, 0.022), 0.4), "door": stuff("", Color(0.07, 0.07, 0.075), 0.4, 0.5),
			"marquee": lit("legacy_marquee", 0.75), "screen": lit("legacy_screen", 1.0),
			"red": stuff("", Color(0.70, 0.05, 0.04), 0.25), "blue": stuff("", Color(0.08, 0.16, 0.62), 0.25)}),
		model("box.glb", {"cover": stuff("ultimate", Color.WHITE, 0.34), "spine": stuff("ultimate_spine", Color.WHITE, 0.4),
			"edge": stuff("", Color(0.05, 0.012, 0.014), 0.5)}),
	]
	for o in things:
		room.add_child(o)
	things[LEGACY].scale = Vector3.ONE * 1.14

	# the light's shaft
	var beam := MeshInstance3D.new()
	var quad := QuadMesh.new()
	quad.size = Vector2(4.6, 5.6)
	beam.mesh = quad
	beam.position = Vector3(0, 2.8, -0.9)
	shaft = ShaderMaterial.new()
	shaft.shader = Shader.new()
	shaft.shader.code = """shader_type spatial;
render_mode unshaded, blend_add, depth_draw_never, shadows_disabled, fog_disabled;
uniform float power = 1.0;
void fragment() {
	float down = UV.y;
	float half_w = mix(0.10, 0.46, down);
	float x = abs(UV.x - 0.5) / half_w;
	float a = exp(-x * x * 2.6) * mix(1.0, 0.25, down) * smoothstep(0.0, 0.1, down) * smoothstep(1.0, 0.72, down);
	ALBEDO = vec3(0.80, 0.77, 0.66) * a * 0.105 * power;
}"""
	beam.material_override = shaft
	room.add_child(beam)

	# dust in it
	dust = CPUParticles3D.new()
	dust.speed_scale = 0
	dust.amount = 46
	dust.lifetime = 9
	dust.preprocess = 9
	dust.emission_shape = CPUParticles3D.EMISSION_SHAPE_BOX
	dust.emission_box_extents = Vector3(1.0, 1.5, 0.8)
	dust.position = Vector3(0, 1.8, 0.5)
	dust.gravity = Vector3(0, -0.012, 0)
	dust.direction = Vector3(1, 0.2, 0)
	dust.spread = 180
	dust.initial_velocity_min = 0.01
	dust.initial_velocity_max = 0.06
	var mote := QuadMesh.new()
	mote.size = Vector2(0.016, 0.016)
	var spark := StandardMaterial3D.new()
	spark.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
	spark.billboard_mode = BaseMaterial3D.BILLBOARD_ENABLED
	spark.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
	spark.albedo_color = Color(1, 0.86, 0.62, 0.35)
	var soft := GradientTexture2D.new()
	soft.gradient = Gradient.new()
	soft.gradient.set_color(0, Color.WHITE)
	soft.gradient.set_color(1, Color(1, 1, 1, 0))
	soft.fill = GradientTexture2D.FILL_RADIAL
	soft.fill_from = Vector2(0.5, 0.5)
	soft.fill_to = Vector2(1.0, 0.5)
	spark.albedo_texture = soft
	mote.material = spark
	dust.mesh = mote
	room.add_child(dust)
	place(0.0)


func place(delta: float) -> void:
	for i in things.size():
		var off := i - glide
		var side := clampf(absf(off), 0, 1)
		var o := things[i]
		o.position = Vector3(off * 2.5, 0, -0.9 * side + 0.15)
		var sway := sin(clock * 0.55 + i) * 0.10 * (1 - side * 0.7)
		if i == ULTIMATE:
			o.position.y = 1.12 + sin(clock * 0.9) * 0.018
			o.rotation.y = lerpf(-0.30, -signf(off) * 0.42, side) + sway
			if leaving >= 0:
				var k := smoothstep(0.0, 0.55, leaving)
				o.rotation.y = lerpf(o.rotation.y, 0.0, k)
				o.position.z += k * 1.6
				o.position.y += k * 0.16
		else:
			o.rotation.y = lerpf(0.55, -signf(off) * 0.62 if off else 0.55, side) + sway * 0.6
	var on := (1.0 if at == ULTIMATE else 0.72) * (1 + maxf(leaving, 0) * 1.5)
	lamp.light_energy = lerpf(lamp.light_energy, 13.0 * on, 1 - exp(-delta * 7))
	shaft.set_shader_parameter("power", lamp.light_energy / 13.0)


# ------------------------------------------------------------------ input

func move(way: int) -> void:
	if leaving >= 0:
		return
	at = clampi(at + way, 0, things.size() - 1)


func accept() -> void:
	if leaving >= 0:
		return
	if at != ULTIMATE:
		refused = 1.0
		return
	leaving = 0.0


func leave() -> void:
	if leaving < 0:
		quit_wanted.emit()


func _input(e: InputEvent) -> void:
	if e is InputEventJoypadButton or (e is InputEventJoypadMotion and absf(e.axis_value) > 0.5):
		pad = true
	elif e is InputEventKey:
		pad = false
	if e.is_action_pressed("ui_left"):
		move(-1)
	elif e.is_action_pressed("ui_right"):
		move(1)
	elif e.is_action_pressed("ui_accept"):
		accept()
	elif e.is_action_pressed("ui_cancel"):
		leave()
	elif e is InputEventMouseMotion:
		over_spot = spot_at(e.position)
		mouse_default_cursor_shape = CURSOR_POINTING_HAND if over_spot else CURSOR_ARROW
		return
	elif e is InputEventMouseButton and e.pressed and e.button_index == MOUSE_BUTTON_LEFT:
		pad = false
		match spot_at(e.position):
			"play": accept()
			"quit": leave()
			"move": at = 1 - at if leaving < 0 else at
			"0": pick(0)
			"1": pick(1)
	else:
		return
	get_viewport().set_input_as_handled()


func pick(i: int) -> void:
	if at == i:
		accept()
	elif leaving < 0:
		at = i


func spot_at(p: Vector2) -> String:
	for s in spots:
		if (s[0] as Rect2).has_point(p):
			return s[1]
	return ""


func _process(delta: float) -> void:
	delta = minf(delta, 1.0 / 30)       # the game's load behind may hold a frame
	if live:                            # a still picture shows no hitches; then it comes to life
		motion = minf(motion + delta * 0.8, 1)
		dust.speed_scale = motion
	clock += delta * motion
	refused = maxf(refused - delta * 1.4, 0)
	glide = lerpf(glide, at, 1 - exp(-delta * 7.5))
	if leaving >= 0:
		var was := leaving
		leaving += delta
		if was < 0.62 and leaving >= 0.62:
			chosen.emit()
	place(delta)
	queue_redraw()


# --------------------------------------------------------------- lettering

func glyph(c: String) -> Array:
	return glyphs.glyphs.get(c, [])


## `text` in small capitals, `h` high; how wide it is
func width(text: String, h: float, gap := 0.10) -> float:
	var id := [text, gap]
	if not widths.has(id):
		widths[id] = width_of(text, 1.0, gap)
	return widths[id] * h


func width_of(text: String, h: float, gap: float) -> float:
	var x := 0.0
	for c in text:
		var u := c.to_upper()
		var k := h * (1.0 if u == c else 0.80)
		var g := glyph(u)
		x += h * 0.30 if g.is_empty() else (g[4] / 100.0 * k + h * gap)
	return x - h * gap


func say(text: String, p: Vector2, h: float, top: Color, low: Color, align := 0, gap := 0.10) -> float:
	var w := width(text, h, gap)
	var id := [text, h, gap, Color(top, 1), Color(low, 1)]
	if not lines.has(id):
		if lines.size() > 200:          # a window being resized: every height is a new one
			lines.clear()
		lines[id] = line_mesh(text, h, Color(top, 1), Color(low, 1), gap)
	draw_mesh(lines[id], pictures.font, Transform2D(0, Vector2(p.x - w * 0.5 * align, p.y)), Color(1, 1, 1, top.a))
	return w


## The line's letters and their shadow, made once: drawing them one by one
## took more than all the rest of the screen.
func line_mesh(text: String, h: float, top: Color, low: Color, gap: float) -> ArrayMesh:
	var points := PackedVector2Array()
	var uvs := PackedVector2Array()
	var colours := PackedColorArray()
	var sheet: Vector2 = pictures.font.get_size()
	var unit: float = glyphs.unit
	for pass_ in 2:
		var x := 0.0
		var d := h * 0.045 if pass_ == 0 else 0.0
		var a := Color(0, 0, 0, 0.75) if pass_ == 0 else top
		var b := Color(0, 0, 0, 0.75) if pass_ == 0 else low
		for c in text:
			var u := c.to_upper()
			var g := glyph(u)
			if g.is_empty():
				x += h * 0.30
				continue
			var k := h * (1.0 if u == c else 0.80) / 100.0      # screen pixels a unit
			var q := Rect2(x - glyphs.pad[0] * k, h - (100 + glyphs.pad[1]) * k + d, g[2] / unit * k, g[3] / unit * k)
			var uv := Rect2(Vector2(g[0], g[1]) / sheet, Vector2(g[2], g[3]) / sheet)
			for v: Vector2 in [Vector2(0, 0), Vector2(1, 0), Vector2(1, 1), Vector2(0, 0), Vector2(1, 1), Vector2(0, 1)]:
				points.append(q.position + q.size * v)
				uvs.append(uv.position + uv.size * v)
				colours.append(a if v.y == 0 else b)
			x += g[4] * k + h * gap
	var mesh := ArrayMesh.new()
	if points.is_empty():
		return mesh
	var all := []
	all.resize(Mesh.ARRAY_MAX)
	all[Mesh.ARRAY_VERTEX] = points
	all[Mesh.ARRAY_TEX_UV] = uvs
	all[Mesh.ARRAY_COLOR] = colours
	mesh.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES, all, [], {}, Mesh.ARRAY_FLAG_USE_2D_VERTICES)
	return mesh


func picture(name_: String, r: Rect2, colour := Color.WHITE) -> void:
	if pictures.has(name_):
		draw_texture_rect(pictures[name_], r, false, colour)


## a key's cap or a pad's button, `h` high from `p`; its width
func key(what: String, p: Vector2, h: float) -> float:
	if pad and what != "move":
		var c := p + Vector2(h * 0.5, h * 0.5)
		draw_circle(c, h * 0.52, Color(0.05, 0.05, 0.055), true, -1, true)
		draw_circle(c, h * 0.46, Color(0.55, 0.53, 0.50), false, h * 0.05, true)
		var tint := Color(0.55, 0.85, 0.30) if what == "play" else Color(0.92, 0.25, 0.20)
		say("A" if what == "play" else "B", c - Vector2(0, h * 0.27), h * 0.54, tint, tint, 1)
		return h
	var label: String = {"play": "INTRO" if words == TEXT.es else "ENTER", "quit": "ESC", "move": ""}[what]
	var w := h * 1.5 if what == "move" else width(label, h * 0.42) + h * 0.55
	var r := Rect2(p, Vector2(w, h))
	var cut := h * 0.16
	for i in 2:
		var q := r if i == 0 else r.grow(-h * 0.05)
		if i == 1:
			q.size.y -= h * 0.07
		var pts := PackedVector2Array([q.position + Vector2(cut, 0), Vector2(q.end.x - cut, q.position.y), Vector2(q.end.x, q.position.y + cut),
				Vector2(q.end.x, q.end.y - cut), Vector2(q.end.x - cut, q.end.y), Vector2(q.position.x + cut, q.end.y),
				Vector2(q.position.x, q.end.y - cut), Vector2(q.position.x, q.position.y + cut)])
		draw_colored_polygon(pts, Color(0.56, 0.52, 0.45) if i == 0 else Color(0.10, 0.085, 0.075))
	if what == "move":
		for s: float in [-1.0, 1.0]:
			var c := r.get_center() + Vector2(s * h * 0.36, -h * 0.03)
			draw_colored_polygon([c + Vector2(s * h * 0.17, 0), c + Vector2(-s * h * 0.10, -h * 0.19), c + Vector2(-s * h * 0.10, h * 0.19)], BONE_TOP)
	else:
		say(label, r.get_center() - Vector2(0, h * 0.24), h * 0.42, BONE_TOP, BONE_TOP, 1)
	return w


func fade(c: Color, a: float) -> Color:
	return Color(c, c.a * a)


func _draw() -> void:
	var u := minf(size.y / 1080.0, size.x / 1700.0)              # the screen is drawn for 1080 lines
	var mid := size.x * 0.5
	spots = []

	# the strip along the top
	var strip := maxf(size.x, 1920 * u)
	picture("header", Rect2(mid - strip / 2, 0, strip, 192 * u))
	picture("knot", Rect2(mid - 45 * u, 79 * u, 90 * u, 90 * u))
	picture("emblem", Rect2(34 * u, 8 * u, 104 * u, 104 * u))
	say(words.title, Vector2(152 * u, 34 * u), 54 * u, BONE_TOP, BONE_LOW)

	# its hints, right to left; each one can be clicked
	var x := size.x - 30 * u
	for what: String in ["quit", "play", "move"]:
		var h := 34 * u
		var off := what == "play" and at != ULTIMATE
		var kw := h * 1.5 if what == "move" else h if pad else width({"play": "INTRO" if words == TEXT.es else "ENTER", "quit": "ESC"}[what], h * 0.42) + h * 0.55
		var tw := width(words[what], 28 * u)
		var w := kw + tw + 50 * u
		var r := Rect2(x - w, 33 * u, w, 56 * u)
		var lit := over_spot == what
		picture("plate", r, Color(1.7, 1.5, 1.3) if lit else Color(1, 1, 1, 0.45 if off else 1.0))
		key(what, r.position + Vector2(18 * u, 11 * u), h)
		var a := 0.35 if off else 1.0
		say(words[what], r.position + Vector2(kw + 32 * u, 13 * u), 28 * u, fade(EMBER, a), fade(GOLD, a))
		spots.append([r, what])
		x -= w + 10 * u

	# the name of the one under the light: the other's crosses with it
	var near := roundi(glide)
	var clear := 1 - smoothstep(0.12, 0.42, absf(glide - near))
	var a := clear * (1 - smoothstep(0.0, 0.4, leaving))
	var low := size.y - 232 * u
	say(NAMES[near], Vector2(mid + (near - glide) * 260 * u, low), 72 * u, fade(BONE_TOP, a), fade(BONE_LOW, a), 1)
	var line: String = words.ultimate if near == ULTIMATE else words.legacy
	var shake := sin(refused * 34) * refused * 13 * u
	var tint := GOLD if near == ULTIMATE else GOLD.lerp(Color(1, 0.30, 0.16), minf(refused * 2, 1)) if refused > 0 else Color(0.62, 0.64, 0.64)
	say(line, Vector2(mid + shake, low + 92 * u), 32 * u, fade(tint.lightened(0.15), a), fade(tint, a), 1)

	for i in 2:
		say(words.about[near][i], Vector2(mid, low + (142 + i * 36) * u), 25 * u, fade(BONE_TOP, a * 0.9), fade(BONE_LOW.lightened(0.25), a * 0.9), 1, 0.12)

	# what a click on the things themselves reaches
	var eye := get_viewport().get_camera_3d()
	if eye:
		for i in things.size():
			var c := eye.unproject_position(things[i].global_position + Vector3(0, 0.95 if i == LEGACY else 0.0, 0))
			spots.append([Rect2(c - Vector2(210, 300) * u, Vector2(420, 600) * u), str(i)])

	if leaving > 0.25:                  # out: the room goes dark
		draw_rect(Rect2(Vector2.ZERO, size), Color(0, 0, 0, smoothstep(0.25, 0.6, leaving)))
