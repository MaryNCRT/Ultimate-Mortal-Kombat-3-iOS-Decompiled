extends "res://letters.gd"
## The Godot version's own towers: grey stone against a red vortex, as Ultimate
## Mortal Kombat 3 had them in the arcades, in 3D. The game's FE_Task_Tower goes
## on under them (runtime/godot_tower.h): the opponents, the times, what is
## touched and the way the camera goes are its own. Two lights: with the HD look,
## the one of Mortal Kombat X; with the game's own (F4), the stone as it was
## painted, no lamps nor shadows.
##
## Its models come from tools/art/towers.py (Blender), its stone from
## tools/art/towers_painter.py (Substance 3D Painter). One metre is ten of the
## game's units: a block is 2 wide and 1 high, a tower every 3.

enum {HERE = 32, CAM, STAGE = 36, DESTINY, PICK, UP, STATE, STARTED, FADE, LOOK, OPTIONS, PAD}     # godot_tower.h
const TEXT := {
	"es": {"title": "Elige tu destino", "back": "Volver", "names": ["Novato", "Guerrero", "Maestro", "Maestro II"]},
	"en": {"title": "Choose your destiny", "back": "Back", "names": ["Novice", "Warrior", "Master", "Master II"]},
}
const FACES := ["KANO", "SONYA", "JAX", "NIGHTWOLF", "SUBZERO", "STRYKER", "SINDEL", "SEKTOR", "CYRAX", "KUNGLAO", "KABAL", "SHEEVA", "SHANGTSUNG",
		"LIUKANG", "SMOKE", "KITANA", "JADE", "MILEENA", "SCORPION", "REPTILE", "ERMAC", "OLDSUBZERO", "OLDSMOKE", "NOOBSAIBOT", "MOTARO", "SHAOKAHN", "RAIN"]
const PIECES := ["block0", "block1", "block2", "base", "plaque", "spike0", "spike1", "spike2", "spike3", "crag0", "crag1", "crag2", "crag3", "ground"]
const FACE := Vector2(0.607, 0.708)     # a window
const FACE_X := 0.4835                  # where it is on a block
const PLAQUE_X := -0.489
const VIEW := 31.4                      # degrees, the game's
const MOON := Vector3(-0.352, 0.172, -1.0)

var game: RefCounted
var dir := ""                           # the game folder
var res := ""
var ahead := false
var built := false
var clock := 0.0
var own := false                        # the game's own look (F4)
var look := -9
var stage := Node3D.new()
var eye := Camera3D.new()
var plaque: MeshInstance3D
var plaque_face: MeshInstance3D
var faces := {}                         # by file -> its material
var cells: Array = []                   # [node, column, row]
var models := {}
var stones: Array = []                  # [node, its look in the light, the painted one]
var lamp: OmniLight3D                   # on the tower that is looked at
var lit := 0.0
var coals: Array = []
var mists: Array = []
var skies: Array = []                   # both
var here: Environment
var plain: Environment
var sparks: CPUParticles3D
var picked := -1
var glows := [0.0, 0.0, 0.0, 0.0]
var options := 0.0
var words: Dictionary = TEXT.en


func place() -> String:
	return ProjectSettings.globalize_path("res://tower") if OS.has_feature("editor") \
			else OS.get_executable_path().get_base_dir().path_join("tower")


func _ready() -> void:
	set_anchors_and_offsets_preset(PRESET_FULL_RECT)
	texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR_WITH_MIPMAPS
	mouse_filter = MOUSE_FILTER_IGNORE
	set_process(false)
	visible = false
	stage.visible = false
	add_child(stage)
	await build()
	built = true


# ------------------------------------------------------------------ build

func build() -> void:
	var files: Array[String] = ["moon.jpg"]
	for n: String in PIECES:
		for s: String in ["", "_n", "_o"]:
			files.append(n + s + ".jpg")
	var pics := []
	pics.resize(files.size())
	var from := place()
	var job := WorkerThreadPool.add_group_task(func(i: int):
		var im := Image.load_from_file(from.path_join(files[i]))
		if im:
			im.generate_mipmaps(files[i].ends_with("_n.jpg"))
		pics[i] = im, files.size())
	while ahead and not WorkerThreadPool.is_group_task_completed(job):
		await get_tree().process_frame
	WorkerThreadPool.wait_for_group_task_completion(job)
	var art_ := {}
	for i in files.size():
		if ahead:
			await get_tree().process_frame
		art_[files[i].get_basename()] = ImageTexture.create_from_image(pics[i]) if pics[i] else null
	var looks := {}
	for n: String in PIECES:
		if ahead:
			await get_tree().process_frame
		models[n] = model(n)
		looks[n] = [stone(n, art_), painted(n, art_)]
	set_stage(looks)
	air(art_["moon"])
	stage.add_child(eye)
	eye.fov = VIEW
	eye.near = 0.2
	eye.far = 600


func model(n: String) -> Mesh:
	var doc := GLTFDocument.new()
	var state := GLTFState.new()
	if doc.append_from_file(place().path_join(n + ".glb"), state) != OK:
		return BoxMesh.new()
	var o := doc.generate_scene(state)
	var part: MeshInstance3D = o.find_children("*", "MeshInstance3D", true, false)[0]
	var mesh: Mesh = part.mesh
	o.queue_free()
	return mesh


func stone(n: String, a: Dictionary) -> StandardMaterial3D:
	var m := StandardMaterial3D.new()
	m.albedo_texture = a[n]
	m.normal_enabled = true
	m.normal_scale = 0.30 if n == "ground" else 1.0
	m.normal_texture = a[n + "_n"]
	m.ao_enabled = true
	m.ao_texture = a[n + "_o"]
	m.ao_texture_channel = BaseMaterial3D.TEXTURE_CHANNEL_RED
	m.ao_light_affect = 0.75
	m.roughness_texture = a[n + "_o"]
	m.roughness_texture_channel = BaseMaterial3D.TEXTURE_CHANNEL_GREEN
	m.metallic_specular = 0.0 if n == "ground" else 0.3
	m.vertex_color_use_as_albedo = true
	m.texture_filter = BaseMaterial3D.TEXTURE_FILTER_LINEAR_WITH_MIPMAPS_ANISOTROPIC
	return m


## The game's own look: a picture of stone, its light painted on it once
func painted(n: String, a: Dictionary) -> ShaderMaterial:
	var m := paint("""shader_type spatial;
render_mode unshaded, fog_disabled, shadows_disabled;
uniform sampler2D tex : source_color, filter_linear_mipmap_anisotropic;
uniform sampler2D open_ : filter_linear_mipmap_anisotropic;
varying vec3 n;
varying float tall;
void vertex() { tall = (MODEL_MATRIX * vec4(VERTEX, 1.0)).y; n = normalize((MODEL_MATRIX * vec4(NORMAL, 0.0)).xyz); }
void fragment() {
	float up = max(dot(n, normalize(vec3(-0.45, 0.62, 0.65))), 0.0);
	float warm = max(dot(n, normalize(vec3(0.85, -0.1, -0.35))), 0.0);
	float low = 1.0 - smoothstep(-1.2, 1.6, tall);      // painted too: red from the rock, darker towards the foot
	vec3 light = (vec3(0.30, 0.27, 0.29) + vec3(1.02, 1.12, 1.26) * up) * mix(0.62, 1.12, smoothstep(-1.0, 9.0, tall)) + vec3(2.4, 0.22, 0.12) * warm + vec3(0.85, 0.07, 0.04) * low * low;
	ALBEDO = texture(tex, UV).rgb * light * mix(0.35, 1.0, texture(open_, UV).r) * COLOR.rgb * 1.35;
}""")
	m.set_shader_parameter("tex", a[n])
	m.set_shader_parameter("open_", a[n + "_o"])
	return m


func paint(code: String) -> ShaderMaterial:
	var s := Shader.new()
	s.code = code
	var m := ShaderMaterial.new()
	m.shader = s
	return m


## Many of a piece, drawn at once: [where, its tone]
func many(n: String, list: Array, looks: Dictionary, shade := true) -> void:
	var g := MultiMesh.new()
	g.transform_format = MultiMesh.TRANSFORM_3D
	g.use_colors = true
	g.mesh = models[n]
	g.instance_count = list.size()
	for i in list.size():
		g.set_instance_transform(i, list[i][0])
		g.set_instance_color(i, list[i][1])
	var o := MultiMeshInstance3D.new()
	o.multimesh = g
	o.material_override = looks[n][0]
	if not shade:
		o.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	stage.add_child(o)
	if n == "ground":
		o.layers = 2                    # its light from behind is softer: it glittered on its grain
	stones.append([o, looks[n][0], looks[n][1]])


static func turned(angle: float, size_: float, where: Vector3, lean := 0.0) -> Transform3D:
	return Transform3D((Basis(Vector3.BACK, deg_to_rad(-lean)) * Basis(Vector3.UP, deg_to_rad(angle))).scaled(Vector3.ONE * size_), where)


func set_stage(looks: Dictionary) -> void:
	var lists := {}
	for n: String in PIECES:
		lists[n] = []
	var dice := RandomNumberGenerator.new()
	dice.seed = 3
	for c in 4:
		var x := -6.0 + 3.0 * c
		lists.base.append([Transform3D(Basis.IDENTITY, Vector3(x, -1, 0)), Color(0.15, 0.15, 0.15)])
		lists["crag%d" % c].append([Transform3D(Basis.IDENTITY, Vector3(x, -1, 0)), Color(0.40, 0.285, 0.225)])      # torn rock against it
		for r in 8 + c:
			var t := dice.randf_range(0.19, 0.24)
			lists["block%d" % ((r * 2 + c) % 3)].append([Transform3D(Basis.IDENTITY, Vector3(x, r, 0)), Color(t, t, t)])
			var f := face_node()
			f.position = Vector3(x + FACE_X, r + 0.5, -0.10)
			cells.append([f, c, r])
	# the rock at their feet: [which, x, towards who looks, y, size, turned]
	for s: Array in [[0, -7.9, 0.55, -1.35, 1.0, 0], [1, -4.75, -1.6, -1.5, 1.25, 40], [3, -4.2, 1.5, -1.65, 0.45, 120], [0, -1.7, 1.7, -1.75, 0.6, 250],
			[3, 1.35, -1.2, -1.4, 0.8, 15], [2, 1.75, 1.3, -1.6, 0.4, 200], [2, 5.3, 0.4, -1.4, 1.1, -20], [0, 4.6, 1.6, -1.7, 0.5, 140],
			[1, 6.9, -1.0, -1.4, 1.5, 80], [2, -10.4, -1.5, -1.4, 1.5, 100], [0, 10.6, -2.5, -1.6, 1.6, 30], [3, -13.5, -3.0, -1.6, 1.8, 10]]:
		lists["spike%d" % s[0]].append([turned(s[5], s[4], Vector3(s[1], s[3], s[2])), Color(0.27, 0.21, 0.20)])
	# older towers, far, fallen to a side
	for s: Array in [[-11.5, 24, -7, 1.0, 7, 0.80], [1.55, 27, 6, 1.1, 9, 0.85], [10.5, 22, -4, 1.15, 8, 0.80], [-3.3, 40, -11, 1.0, 6, 0.6], [16, 36, 6, 1.1, 9, 0.6],
			[-19, 46, 9, 1.2, 8, 0.5]]:
		for r: int in s[4]:
			var lean := deg_to_rad(s[2])
			lists["block%d" % (r % 3)].append([turned(-32.0 if s[0] < 0 else 32.0, s[3], Vector3(s[0] + sin(lean) * r * s[3], -1.8 + cos(lean) * r * s[3], -s[1]), s[2]),
					Color(0.26, 0.17, 0.16) * s[5]])
	var wide := Transform3D(Basis.from_scale(Vector3(1, 0.62, 1)), Vector3(-1.5, -1.3, 0))
	lists.ground.append([wide, Color(0.075, 0.062, 0.066)])
	for n: String in PIECES:
		if not lists[n].is_empty():
			many(n, lists[n], looks, n != "ground")
	plaque = MeshInstance3D.new()
	plaque.mesh = models.plaque
	plaque.material_override = looks.plaque[0]
	stage.add_child(plaque)
	stones.append([plaque, looks.plaque[0], looks.plaque[1]])
	plaque_face = face_node()
	stage.remove_child(plaque_face)
	plaque.add_child(plaque_face)
	plaque_face.position = Vector3(0, 0, 0.02)


func face_node() -> MeshInstance3D:
	var q := QuadMesh.new()
	q.size = FACE
	var o := MeshInstance3D.new()
	o.mesh = q
	o.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	stage.add_child(o)
	return o


# ------------------------------------------------------------- sky, light

## The red sky winds round a hole. `mkx`: Mortal Kombat X's own clouds in it
const SKY := """shader_type sky;
render_mode use_half_res_pass;
uniform sampler2D clouds : filter_linear, repeat_enable;
uniform sampler2D moon : source_color, filter_linear_mipmap, repeat_disable;
uniform vec3 moon_at;
uniform float mkx = 0.0;
uniform float now_ = 0.0;
float roll(vec3 p) { p = fract(p * 0.3183099 + 0.1); p *= 17.0; return fract(p.x * p.y * p.z * (p.x + p.y + p.z)); }
float noise(vec3 x) {
	vec3 i = floor(x), f = fract(x);
	f = f * f * (3.0 - 2.0 * f);
	return mix(mix(mix(roll(i), roll(i + vec3(1, 0, 0)), f.x), mix(roll(i + vec3(0, 1, 0)), roll(i + vec3(1, 1, 0)), f.x), f.y),
			mix(mix(roll(i + vec3(0, 0, 1)), roll(i + vec3(1, 0, 1)), f.x), mix(roll(i + vec3(0, 1, 1)), roll(i + vec3(1, 1, 1)), f.x), f.y), f.z);
}
float smoke(vec3 p) { return noise(p) * 0.50 + noise(p * 2.03 + 7.1) * 0.26 + noise(p * 4.1 + 3.3) * 0.14 + noise(p * 8.2) * 0.07 + noise(p * 16.7) * 0.035; }
float flash(float t) {                  // a storm far inside: two beats, now and then
	float k = floor(t / 5.5), f = fract(t / 5.5) * 5.5, w = roll(vec3(k, 3.7, 9.1)) * 3.5;
	return step(0.35, roll(vec3(k, 1.3, 5.9))) * (exp(-max(f - w, 0.0) * 9.0) * step(w, f) + 0.7 * exp(-max(f - w - 0.22, 0.0) * 5.0) * step(w + 0.22, f));
}
// a ridge of far hills: how high it stands there
float ridge(float x, float n) { return noise(vec3(x * 5.0, n, 0.0)) * 0.055 + noise(vec3(x * 14.0, n, 4.0)) * 0.024 + noise(vec3(x * 41.0, n, 8.0)) * 0.007; }
// heaped cloud: round crests, dark folds between
float heap(vec2 p, float t) {
	float h = 0.0, w = 0.54;
	for (int i = 0; i < 5; i++) {
		h += w * abs(noise(vec3(p, t)) * 2.0 - 1.0);
		p = mat2(vec2(1.6, 1.2), vec2(-1.2, 1.6)) * p + 3.7;
		w *= 0.52;
	}
	return 1.0 - h;
}
// the clouds and the hole are soft: drawn at half the size
vec3 storm(vec2 q, float bolt) {
	vec2 p = (q - vec2(0.022, 0.085)) * vec2(1.45, 1.0);     // taller than wide, as in the arcade
	float r = length(p) + 0.0001;
	float lr = log(r);
	float turn = atan(p.y, p.x) + lr * 1.7;
	// two depths of cloud: the one behind slower and burning, the one before it dark
	float a = turn - now_ * 0.040;
	vec3 at = vec3(cos(a) * 2.2, sin(a) * 2.2, lr * 2.4 - now_ * 0.045);
	vec3 bend = vec3(noise(at * 1.3 + 11.0), noise(at * 1.3 + 23.0), noise(at * 1.3 + 37.0)) - 0.5;
	float s = smoke(at + bend * 1.5);
	float lit = smoke(at + bend * 1.5 + vec3(-0.10, 0.16, -0.22));     // towards the hole's glow: its thick edge catches it
	float body = smoothstep(0.33, 0.72, s);
	float edge = clamp((s - lit) * 5.0 + 0.35, 0.0, 1.0);
	float b = turn * 1.0 - now_ * 0.085 + 1.9;
	vec3 near_at = vec3(cos(b) * 3.1, sin(b) * 3.1, lr * 3.4 - now_ * 0.11);
	float veil = smoothstep(0.46, 0.74, smoke(near_at + bend * 0.9 + 5.0));
	float ring = exp(-pow((r - 0.165) / 0.075, 2.0));
	float glow_ = exp(-r * 2.6);
	float wide = exp(-r * 0.9);
	vec3 c = mix(vec3(0.050, 0.002, 0.002), vec3(0.46, 0.003, 0.004), body) * (0.25 + 1.0 * wide);
	c += vec3(0.85, 0.010, 0.008) * body * edge * (0.25 + 1.5 * glow_);
	c += vec3(1.25, 0.035, 0.016) * ring * pow(body, 1.5) * (0.35 + edge) * 0.95;
	float rim = r + (s - 0.5) * 0.022;            // what falls in burns white, as over the Rooftop
	c += (vec3(1.35, 0.34, 0.09) * exp(-pow((rim - 0.142) / 0.011, 2.0)) + vec3(1.3, 0.12, 0.04) * exp(-pow((rim - 0.158) / 0.026, 2.0))) * (0.35 + 1.1 * body);
	c += vec3(1.0, 0.08, 0.07) * bolt * (0.12 + edge * body) * glow_ * 1.5;
	if (mkx > 0.5) {                    // Mortal Kombat X's own clouds, wound the same way
		vec3 k = texture(clouds, vec2(0.27 + 0.11 * sin(a) + lr * 0.05, 0.36 + 0.10 * cos(a) - 0.05 * lr)).rgb;
		k = pow(k, vec3(2.2));
		c *= mix(0.60, 1.65, smoothstep(0.01, 0.16, dot(k, vec3(0.5, 0.4, 0.1))));
		c += k * vec3(1.0, 0.10, 0.12) * 0.55;
	}
	// banks of cloud that drift round it, lit from the hole's side; threads the pull has combed out of them
	vec2 in_to = -p / r, bank = q * vec2(5.5, 10.5) + bend.xy * 1.3 + vec2(now_ * 0.030, 0.0);
	float h0 = heap(bank, now_ * 0.035), h1 = heap(bank + in_to * 0.16, now_ * 0.035);
	float away = smoothstep(0.13, 0.42, r);
	float comb = noise(vec3(cos(a) * 15.0, sin(a) * 15.0, lr * 2.6 - now_ * 0.10) + bend * 2.0) * 0.6 + noise(vec3(cos(a) * 34.0, sin(a) * 34.0, lr * 4.2 - now_ * 0.14) + bend * 3.0) * 0.4;
	c *= mix(1.0, mix(0.16, 1.75, smoothstep(0.50, 0.90, h0)), 0.85 * away) * mix(0.55, 1.45, smoothstep(0.28, 0.72, comb));
	c += vec3(0.75, 0.030, 0.014) * clamp((h0 - h1) * 4.0, 0.0, 1.0) * away * (0.12 + 1.3 * glow_) * (0.3 + body);
	c *= 1.0 - veil * mix(0.80, 0.45, glow_);
	c += vec3(0.42, 0.006, 0.006) * veil * (1.0 - veil) * 1.6 * glow_;       // the dark one's rims
	// the hole: nothing, and a few cold threads drawn into it
	float hole = smoothstep(0.045, 0.140, r + (s - 0.5) * 0.05);
	c *= hole;
	float thread = smoothstep(0.54, 0.80, smoke(vec3(cos(b * 1.0 + lr), sin(b + lr), lr * 0.7) * vec3(5.0, 5.0, 2.2) + vec3(0.0, 0.0, now_ * 0.16)));
	c += vec3(0.03, 0.08, 0.50) * thread * smoothstep(0.02, 0.07, r) * (1.0 - smoothstep(0.075, 0.150, r)) * (0.75 + 2.0 * bolt);
	// black above, with the red thinning into it
	float high = q.y + (s - 0.5) * 0.24 - 0.05 * exp(-q.x * q.x * 14.0);
	c *= mix(1.0, 0.025, smoothstep(0.06, 0.27, high));
	float air_ = 0.35 + 1.0 * exp(-q.x * q.x * 7.0);
	c = c * mix(0.30, 0.78, exp(-r * 2.4)) ;      // it burns at its heart and dies away
	return c + vec3(0.13, 0.003, 0.003) * exp(-max(q.y + 0.03, 0.0) * 13.0) * air_ * hole;
}
void sky() {
	if (AT_CUBEMAP_PASS) {              // nothing here is lit by it
		COLOR = vec3(0.0);
	} else {
	vec3 d = EYEDIR;
	vec2 q = d.xy / max(-d.z, 0.02);
	float bolt = flash(now_);
	if (AT_HALF_RES_PASS) {
		COLOR = storm(q, bolt);
	} else {
	vec3 c = HALF_RES_COLOR.rgb;
	// a few cold stars where the clouds let the black through
	vec2 far_ = q * 72.0, star = floor(far_);
	float die = roll(vec3(star, 4.0));
	vec2 e = fract(far_) - 0.5 - (vec2(roll(vec3(star, 6.0)), roll(vec3(star, 9.0))) - 0.5) * 0.7;
	c += vec3(0.75, 0.72, 0.85) * step(0.86, die) * smoothstep(0.075, 0.015, length(e)) * (0.35 + 0.65 * roll(vec3(star, 12.0))) * (0.7 + 0.3 * sin(now_ * 1.7 + die * 90.0))
			* smoothstep(0.12, 0.26, q.y) * smoothstep(0.030, 0.004, c.r);
	// the last hills, one behind another, each a little clearer: their air is lit by the vortex
	float air_ = 0.35 + 1.0 * exp(-q.x * q.x * 7.0);
	for (int i = 0; i < 3; i++) {
		float n = float(i), top_ = -0.030 - 0.016 * n + ridge(q.x + n * 3.7, 2.0 + n * 9.0) * (1.0 - 0.12 * n);
		float in_ = smoothstep(0.0012, -0.0012, q.y - top_);
		vec3 hill = vec3(0.026, 0.001, 0.0015) * air_ * pow(0.42, n) * (0.55 + 0.45 * smoothstep(-0.06, 0.0, q.y - top_));
		c = mix(c, hill * (1.0 + 0.8 * bolt), in_);
	}
	vec3 m = normalize(moon_at), side = normalize(cross(m, vec3(0, 1, 0))), top = cross(side, m);
	vec2 u = vec2(dot(d, side), dot(d, top)) / 0.064;
	float o = length(u);
	if (dot(d, m) > 0.0 && o < 1.6) {
		float ball = sqrt(max(1.0 - o * o, 0.0));
		vec3 rock = texture(moon, vec2(u.x, -u.y) * mix(0.44, 0.49, o) + 0.5).rgb * vec3(0.95, 0.50, 0.34);
		rock *= mix(0.66, 1.08, smoothstep(0.0, 0.75, ball)) * mix(0.72, 1.06, smoothstep(-0.9, 0.7, u.x * 0.6 + u.y * 0.7));
		rock *= 0.72 + 0.62 * smoothstep(0.30, 0.70, noise(vec3(u * 3.2, 4.0)) * 0.6 + noise(vec3(u * 9.0, 7.0)) * 0.4);      // seas and highlands
		float over_ = smoothstep(0.52, 0.80, smoke(vec3(u * vec2(1.1, 2.6) + vec2(now_ * 0.018, 0.0), 2.0))) * 0.80;    // thin cloud across it
		// its rim melts into the red air before it: no line round it
		c += vec3(0.80, 0.06, 0.02) * exp(-max(o - 0.95, 0.0) * 4.5) * 0.24 * smoothstep(1.6, 1.15, o);
		c = mix(c, rock * 0.62 * (1.0 - over_) + vec3(0.07, 0.002, 0.002) * over_, 1.0 - smoothstep(0.945, 1.012, o));
	}
	COLOR = c;
	}
	}
}"""


func air(moon: Texture2D) -> void:
	for i in 2:
		var m := paint(SKY)
		m.set_shader_parameter("moon", moon)
		m.set_shader_parameter("moon_at", MOON)
		m.set_shader_parameter("mkx", 0.0)
		skies.append(m)
		var e := Environment.new()
		e.sky = Sky.new()
		e.sky.sky_material = m
		e.sky.process_mode = Sky.PROCESS_MODE_INCREMENTAL
		e.sky.radiance_size = Sky.RADIANCE_SIZE_32
		e.background_mode = Environment.BG_SKY
		e.reflected_light_source = Environment.REFLECTION_SOURCE_DISABLED
		e.ambient_light_source = Environment.AMBIENT_SOURCE_DISABLED
		if i == 0:
			e.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
			e.ambient_light_color = Color(0.36, 0.33, 0.40)
			e.ambient_light_energy = 0.30
			e.ssao_enabled = true       # the joints and the windows sink
			e.ssao_radius = 0.7
			e.ssao_intensity = 2.6
			e.ssao_light_affect = 0.25
			e.volumetric_fog_enabled = true     # the vortex's rays between the towers
			e.volumetric_fog_density = 0.0013
			e.volumetric_fog_albedo = Color(0.55, 0.36, 0.34)
			e.volumetric_fog_anisotropy = 0.55
			e.volumetric_fog_length = 60
			e.volumetric_fog_ambient_inject = 0.0
			e.volumetric_fog_sky_affect = 0.0
			e.tonemap_mode = Environment.TONE_MAPPER_FILMIC
			e.tonemap_white = 3.0
			e.glow_enabled = true
			e.glow_intensity = 0.45
			e.glow_bloom = 0.02
			e.glow_hdr_threshold = 0.95
			e.fog_enabled = true        # the farther, the darker: nothing whitens
			e.fog_light_color = Color(0.016, 0.002, 0.002)
			e.fog_density = 0.012
			e.fog_sky_affect = 0.0
			here = e
		else:
			plain = e
	# one that throws the shadows, high at the left as the moon is, and the vortex behind
	lamp_at(Color(0.78, 0.87, 1.0), 2.3, Vector3(-9, 8.0, 7.5), true, 3, 0.05)
	lamp_at(Color(1.0, 0.09, 0.05), 7.5, Vector3(5, 3.4, -10), true, 1, 0.22)
	lamp_at(Color(1.0, 0.08, 0.05), 3.0, Vector3(-9, 2.0, -7), false, 1, 0.0)
	lamp_at(Color(1.0, 0.08, 0.05), 2.2, Vector3(2, 4.2, -9), false, 2, 0.0)       # the ground's own, from the vortex
	for x: float in [-7.6, -1.4, 5.2]:                  # what burns under the rock, at their feet
		var low := OmniLight3D.new()
		low.light_color = Color(1.0, 0.13, 0.05)
		low.light_energy = 0.9
		low.omni_range = 5.5
		low.position = Vector3(x, -0.7, 2.1)
		low.light_volumetric_fog_energy = 0.25
		stage.add_child(low)
		coals.append(low)
	lamp = OmniLight3D.new()
	lamp.light_color = Color(1.0, 0.50, 0.20)
	lamp.omni_range = 13
	lamp.omni_attenuation = 1.1
	stage.add_child(lamp)
	embers()
	mist()


func lamp_at(colour: Color, energy: float, from: Vector3, shade: bool, on_what: int, rays: float) -> void:
	var l := DirectionalLight3D.new()
	l.light_color = colour
	l.light_energy = energy
	l.shadow_enabled = shade
	l.shadow_blur = 1.4
	l.directional_shadow_max_distance = 60
	l.directional_shadow_mode = DirectionalLight3D.SHADOW_PARALLEL_2_SPLITS
	l.sky_mode = DirectionalLight3D.SKY_MODE_LIGHT_ONLY
	l.transform = Transform3D(Basis.looking_at(-from), Vector3.ZERO)
	l.light_volumetric_fog_energy = rays
	if not shade or on_what == 1:
		l.light_cull_mask = on_what
	stage.add_child(l)


## Low smoke between the hills and at the towers' feet: it drifts, thins upwards
## and at its ends, and lets go of what stands in it
func mist() -> void:
	for m: Array in [[-3.2, 34.0, 3.2, 0.30, 0.0], [-11.0, 60.0, 5.5, 0.42, 3.0], [-22.0, 90.0, 8.0, 0.55, 7.0], [-36.0, 130.0, 10.0, 0.60, 11.0], [3.4, 24.0, 1.7, 0.22, 17.0]]:
		var look_ := paint("""shader_type spatial;
render_mode unshaded, depth_draw_never, shadows_disabled, fog_disabled, cull_disabled;
uniform sampler2D depth : hint_depth_texture, filter_nearest, repeat_disable;
uniform float thick; uniform float seed; uniform float now_ = 0.0; uniform vec2 big;
float roll(vec2 p) { p = fract(p * vec2(0.1031, 0.1030)); p += dot(p, p.yx + 33.33); return fract((p.x + p.y) * p.x); }
float noise(vec2 x) { vec2 i = floor(x), f = fract(x); f = f * f * (3.0 - 2.0 * f);
	return mix(mix(roll(i), roll(i + vec2(1, 0)), f.x), mix(roll(i + vec2(0, 1)), roll(i + vec2(1, 1)), f.x), f.y); }
void fragment() {
	vec2 p = UV * big * vec2(0.22, 0.42) + vec2(seed * 7.0 + now_ * 0.055, 0.0);
	float n = noise(p + now_ * 0.02) * 0.5 + noise(p * 2.1 + vec2(now_ * 0.05, 3.0)) * 0.3 + noise(p * 4.3 + 9.0) * 0.2;
	float up = 1.0 - UV.y;
	float a = smoothstep(0.30, 0.75, n + (0.45 - up) * 0.55) * smoothstep(1.0, 0.35, up) * smoothstep(0.0, 0.18, up) * smoothstep(0.0, 0.2, UV.x) * smoothstep(1.0, 0.8, UV.x);
	vec4 v = INV_PROJECTION_MATRIX * vec4(SCREEN_UV * 2.0 - 1.0, texture(depth, SCREEN_UV).r, 1.0);
	a *= clamp((VERTEX.z - v.z / v.w) / 2.2, 0.0, 1.0);
	float mid = exp(-pow((UV.x - 0.5) * 2.6, 2.0));
	ALBEDO = mix(vec3(0.030, 0.006, 0.006), vec3(0.115, 0.007, 0.007), mid * n * 1.2);
	ALPHA = a * thick * 0.75;
}""")
		look_.set_shader_parameter("thick", m[3])
		look_.set_shader_parameter("seed", m[4])
		look_.set_shader_parameter("big", Vector2(m[1], m[2]))
		var q := QuadMesh.new()
		q.size = Vector2(m[1], m[2])
		var o := MeshInstance3D.new()
		o.mesh = q
		o.material_override = look_
		o.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		o.position = Vector3(-1.5, -1.5 + m[2] * 0.42, m[0])
		stage.add_child(o)
		mists.append(look_)


func embers() -> void:
	var p := CPUParticles3D.new()
	p.amount = 90
	p.lifetime = 9
	p.preprocess = 9
	p.emission_shape = CPUParticles3D.EMISSION_SHAPE_BOX
	p.emission_box_extents = Vector3(12, 1.0, 3)
	p.position = Vector3(-1.5, -0.5, 1.5)
	p.gravity = Vector3(0.03, 0.05, 0)
	p.direction = Vector3(0.4, 1, 0)
	p.spread = 40
	p.initial_velocity_min = 0.25
	p.initial_velocity_max = 0.9
	p.scale_amount_min = 0.4
	p.scale_amount_max = 1.2
	var m := paint("""shader_type spatial;
render_mode unshaded, blend_add, depth_draw_never, shadows_disabled, fog_disabled;
void vertex() { MODELVIEW_MATRIX = VIEW_MATRIX * mat4(INV_VIEW_MATRIX[0] * length(MODEL_MATRIX[0].xyz), INV_VIEW_MATRIX[1] * length(MODEL_MATRIX[1].xyz), INV_VIEW_MATRIX[2], MODEL_MATRIX[3]); }
void fragment() { float r = length(UV - 0.5) * 2.0; ALBEDO = vec3(1.0, 0.33, 0.08) * 2.0; ALPHA = pow(max(1.0 - r, 0.0), 2.0) * COLOR.a; }""")
	var q := QuadMesh.new()
	q.size = Vector2(0.05, 0.05)
	q.material = m
	var ramp := Gradient.new()
	ramp.set_color(0, Color(1, 1, 1, 0))
	ramp.set_color(1, Color(1, 1, 1, 0))
	ramp.add_point(0.2, Color(1, 1, 1, 0.9))
	ramp.add_point(0.7, Color(1, 1, 1, 0.5))
	p.color_ramp = ramp
	p.mesh = q
	stage.add_child(p)
	sparks = p


# ------------------------------------------------------------------ faces

## A portrait's material by the first of `names` there is; the game's own sheet if none
func face(names: Array, sheet := "") -> ShaderMaterial:
	var id := str(names, own)
	if faces.has(id):
		return faces[id]
	var t: Texture2D = null
	var part := Vector2.ONE
	for n: String in names:
		var file := folder().get_base_dir().path_join("base/textures").path_join(n)
		if FileAccess.file_exists(file):
			var im := Image.load_from_file(file)
			if im:
				im.generate_mipmaps()
				t = ImageTexture.create_from_image(im)
				# its middle, as tall as the window
				part.x = minf(1.0, FACE.x / FACE.y * im.get_height() / im.get_width())
				break
	var from := Vector2((1.0 - part.x) * 0.5, 0.0)
	if t == null and game and sheet:    # the face is in the sheet's corner
		var raw := OS.get_user_data_dir().path_join("picture-%d-%d.raw" % [OS.get_process_id(), OS.get_thread_caller_id()])      # its own: two at once came out white
		var size_: int = game.picture(res.path_join("Textures/%s.pvr" % sheet), raw)
		if size_:
			var im := Image.create_from_data(size_ & 0xffff, size_ >> 16, false, Image.FORMAT_RGBA8, FileAccess.get_file_as_bytes(raw))
			im.generate_mipmaps()
			DirAccess.remove_absolute(raw)
			t = ImageTexture.create_from_image(im)
			part = Vector2(48.0, 59.0) / 64.0
			from = Vector2.ZERO
	var m := paint("""shader_type spatial;
render_mode %s;
uniform sampler2D tex : source_color, filter_linear_mipmap_anisotropic, repeat_disable;
uniform vec2 from_;
uniform vec2 part;
void fragment() {
	vec3 c = texture(tex, from_ + UV * part).rgb;
	vec2 e = min(UV, 1.0 - UV) * vec2(%f, %f);
	c *= mix(0.35, 1.0, smoothstep(0.0, 0.07, min(e.x, e.y)));    // sunk in the stone
	%s
}""" % (["unshaded, fog_disabled, shadows_disabled", FACE.x, FACE.y, "ALBEDO = c * 0.82;"] if own
			else ["specular_disabled, fog_disabled", FACE.x, FACE.y, "ALBEDO = c * 0.42; EMISSION = c * 0.40;"]))
	m.set_shader_parameter("tex", t)
	m.set_shader_parameter("from_", from)
	m.set_shader_parameter("part", part)
	faces[id] = m
	return m


static func in_colour(file: String, colour: int) -> String:
	return file.get_basename() + "_C%d.png" % colour if colour >= 2 and colour <= 6 else file


## Who is in each window, as the game has it now
func fill() -> void:
	var file := dir.path_join("godot-tower.json")
	game.tower(file)
	var d: Variant = JSON.parse_string(FileAccess.get_file_as_string(file))
	if d is Dictionary:
		seat(d)


func seat(d: Dictionary) -> void:
	var who := {}
	for c: Array in d.cells:
		who[Vector2i(int(c[0]), int(c[1]))] = [int(c[2]), int(c[3])]
	for c: Array in cells:
		var one: Array = who.get(Vector2i(c[1], c[2]), [0, 0])
		var id: String = FACES[clampi(one[0], 0, FACES.size() - 1)]
		(c[0] as MeshInstance3D).material_override = face([], "IPADENDURANCEPORTRAIT") if one[1] \
				else face((["portraits/original/%s.png" % id] if own else []) + ["portraits/%s.png" % id], "IPAD%sPORTRAIT" % id)
	var me: String = FACES[clampi(int(d.who), 0, FACES.size() - 1)]
	var colour := int(d.palette)
	var names := []
	if d.picture and not (own and "@HD_" in d.picture):
		names += [in_colour(d.picture, colour), d.picture]
	if own:
		names += [in_colour("portraits/original/%s.png" % me, colour), "portraits/original/%s.png" % me]
	names += [in_colour("portraits/%s.png" % me, colour), "portraits/%s.png" % me]
	plaque_face.material_override = face(names, "IPAD%sPORTRAIT" % me)


# ------------------------------------------------------------------- live

func own_light(on: bool) -> void:
	own = on
	for s: Array in stones:
		s[0].material_override = s[2 if on else 1]
	for l in stage.get_children():
		if l is Light3D:
			l.visible = not on
	sparks.visible = not on
	eye.environment = plain if on else here


## `red`: the roof's, Mortal Kombat X's sky when the player has it
func enter(red: Texture2D) -> void:
	if red and red.get_width() > 8:
		skies[0].set_shader_parameter("clouds", red)
		skies[0].set_shader_parameter("mkx", 1.0)
	spanish = game.option(0) == 1
	words = TEXT.es if spanish else TEXT.en
	pad_style = clampi(game.option(4), 0, 5)
	look = -9
	options = 0.0
	picked = -1
	glows = [0.0, 0.0, 0.0, 0.0]
	lit = 0.0
	visible = true
	stage.visible = true
	eye.make_current()
	get_viewport().disable_3d = false
	get_viewport().msaa_3d = Viewport.MSAA_4X
	set_process(true)
	_process(0.0)


func rest() -> void:
	visible = false
	stage.visible = false
	set_process(false)
	get_viewport().scaling_3d_scale = 1.0
	get_viewport().disable_3d = true
	get_viewport().msaa_3d = Viewport.MSAA_DISABLED


func _process(delta: float) -> void:
	clock += delta
	if game.sel(LOOK) != look:          # F4 is seen at once
		look = game.sel(LOOK)
		own_light(look == 0)
		fill()
	for m: ShaderMaterial in mists + [skies[1 if own else 0]]:
		m.set_shader_parameter("now_", clock)
	for i in coals.size():
		coals[i].light_energy = 0.9 + 0.25 * sin(clock * 2.3 + i * 2.1) + 0.18 * sin(clock * 7.1 + i * 4.0)
	var state: int = game.sel(STATE)
	var pick: int = game.sel(PICK) if state <= 0 and not game.sel(STARTED) else -1
	var destiny: int = game.sel(DESTINY)
	if pick >= 0:
		picked = pick
	for i in 4:
		glows[i] = move_toward(glows[i], 1.0 if i == pick else 0.0, delta * 5.0)
	# the way the game's camera goes; at its farthest, a little more, for the ground and the sky
	var at := Vector3(game.sel(CAM), game.sel(CAM + 2), -game.sel(CAM + 1)) / 10000.0
	var back := clampf((at.z - 7.64) / 14.75, 0.0, 1.2)
	eye.position = Vector3(at.x, at.y - 0.95 * back, at.z + 4.61 * back)
	eye.rotation = Vector3.ZERO
	# the player's plaque climbs
	var row: int = game.sel(STAGE)
	var up: float = game.sel(UP) / 10000.0
	plaque.visible = destiny >= 0 and destiny < 4 and (game.sel(STARTED) != 0 or state > 1)
	plaque.position = Vector3(-6.0 + 3.0 * destiny + PLAQUE_X, (row - 1 + up if row else 0.0) + 0.5, 0.01)
	# the light goes with who is looked at: the tower under the cursor, then the player
	var there := Vector3(-6.0 + 3.0 * maxi(picked, 0), 4.5, 4.2) if pick >= 0 else Vector3(plaque.position.x + 0.4, plaque.position.y + 0.6, 2.4)
	var want := 1.0 if pick >= 0 or plaque.visible else 0.0
	lit = move_toward(lit, want, delta * 2.0)
	lamp.position = there if lit < 0.05 or delta == 0.0 else lamp.position.lerp(there, 1.0 - exp(-delta * 7.0))
	lamp.light_energy = lit * (1.9 if pick >= 0 else 0.7) * (1.0 + 0.07 * sin(clock * 9.0) + 0.05 * sin(clock * 23.0))
	options = move_toward(options, 1.0 if game.sel(OPTIONS) else 0.0, delta * 6.0)
	pad = game.sel(PAD) != 0
	queue_redraw()


func cap(what: String) -> String:       # here the game's own keys answer
	return ("RETROCESO" if spanish else "BACKSPACE") if what == "back" else super(what)


func _draw() -> void:
	var w := size
	var u := w.y / 1080.0
	spots.clear()
	if game.sel(STATE) <= 0 and not game.sel(STARTED):
		draw_polygon([Vector2.ZERO, Vector2(w.x, 0), Vector2(w.x, 190 * u), Vector2(0, 190 * u)],
				[Color(0, 0, 0, 0.6), Color(0, 0, 0, 0.6), Color(0, 0, 0, 0), Color(0, 0, 0, 0)])
		say(words.title, Vector2(w.x * 0.5, 34 * u), 58 * u, BONE_TOP, BONE_LOW, 1)
		# each tower's name at its foot
		var foot := w.y * 0.5 + (eye.position.y + 1.0) / (tan(deg_to_rad(VIEW * 0.5)) * (eye.position.z)) * w.y * 0.5
		draw_polygon([Vector2(0, foot - 60 * u), Vector2(w.x, foot - 60 * u), w, Vector2(0, w.y)],
				[Color(0, 0, 0, 0), Color(0, 0, 0, 0), Color(0, 0, 0, 0.8), Color(0, 0, 0, 0.8)])
		for i in 4:
			var on: float = glows[i]
			var x := w.x * 0.5 + (-6.0 + 3.0 * i - eye.position.x) / (tan(deg_to_rad(VIEW * 0.5)) * eye.position.z) * w.y * 0.5
			var h := lerpf(27.0, 34.0, on) * u
			var y := minf(foot + 34 * u, w.y - 84 * u)
			say(words.names[i], Vector2(x, y + (30 * u - h) * 0.5), h, BONE_LOW.lerp(EMBER, on), BONE_LOW.darkened(0.25).lerp(GOLD, on), 1)
			if on > 0:
				var half := width(words.names[i], h) * 0.5 * on
				draw_rect(Rect2(x - half, y + 42 * u, half * 2, 4 * u), Color(EMBER, on))
		# where the game's own button is
		var k := 38 * u
		var label := width(words.back, 27 * u)
		var c := Vector2(w.x * 0.5 + (w.x * 0.5) * 0.7625, w.y * 0.943)
		var cap_w := k if pad else width(cap("back"), k * 0.42) + k * 0.55
		var x0 := minf(c.x - (cap_w + 14 * u + label) * 0.5, w.x - (cap_w + 14 * u + label) - 40 * u)
		key("back", Vector2(x0, c.y - k * 0.5), k)
		say(words.back, Vector2(x0 + cap_w + 14 * u, c.y - 13 * u), 27 * u, BONE_TOP, BONE_LOW)
	var dark := 1.0 - (1.0 - 0.72 * options) * clampf(game.sel(FADE) / 1000.0, 0.0, 1.0)
	if dark > 0.001:
		draw_rect(Rect2(Vector2.ZERO, w), Color(0, 0, 0, dark))
