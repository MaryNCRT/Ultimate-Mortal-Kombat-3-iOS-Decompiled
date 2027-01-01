extends Node
## The pad of the controls' page (options.gd) in three dimensions: the one the
## player holds, turned with the mouse or the right stick, with the button of
## the action chosen lit on it. ui/pads/<kind>.glb, 1 unit = 100 mm, its front to
## +z; pads.json says where each button is. It has a world of its own and is seen
## through a picture, so it is there over a menu and over a fight alike.

const KINDS := ["", "xb", "ps", "ns", "p4", "dc"]      # letters.gd's PADS
const REST := Vector2(0.0, 0.16)        # seen a little from above

var room: SubViewport
var eye: Camera3D
var held: Node3D
var models := {}
var places := {}
var kind := ""
var turn := REST                        # round, and up and down
var to := REST
var free := 0.0                         # seconds the hand has it: it does not turn by itself
var lit: Array = []                     # the buttons lit
var making := {}                        # models being read, on a thread of their own
var warm := 0.0
var glow: ShaderMaterial
var clock := 0.0
var lamps: Array = []

const GLOW := """
shader_type spatial;
render_mode unshaded, blend_mix, depth_draw_never, shadows_disabled;
uniform vec4 spot;
uniform vec4 spot2;
uniform float much;
varying vec3 at;
void vertex() { at = VERTEX; }
void fragment() {
	float d = min(length(at - spot.xyz) / max(spot.w, 0.001), length(at - spot2.xyz) / max(spot2.w, 0.001));
	float ring = smoothstep(0.24, 0.0, abs(d - 1.18));
	float fill = smoothstep(1.2, 0.2, d) * 0.45;
	ALBEDO = vec3(1.0, 0.16, 0.02);
	ALPHA = clamp(ring + fill, 0.0, 1.0) * much;
}
"""


func _ready() -> void:
	room = SubViewport.new()
	room.own_world_3d = true
	room.transparent_bg = true
	room.msaa_3d = Viewport.MSAA_4X
	room.size = Vector2i(16, 16)
	room.render_target_update_mode = SubViewport.UPDATE_DISABLED
	add_child(room)
	var air := WorldEnvironment.new()
	var e := Environment.new()
	e.background_mode = Environment.BG_COLOR
	e.background_color = Color(0, 0, 0, 0)
	e.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
	e.ambient_light_color = Color(0.62, 0.58, 0.60)
	e.ambient_light_energy = 0.42
	e.tonemap_mode = Environment.TONE_MAPPER_ACES
	air.environment = e
	room.add_child(air)
	# a warm key from above, and red from behind on both sides: a black pad needs its edges
	for l: Array in [[Vector3(-0.5, 1.1, 1.3), Color(1.0, 0.95, 0.88), 1.25], [Vector3(-1.6, 0.6, -0.7), Color(1.0, 0.30, 0.18), 2.4],
			[Vector3(1.6, 0.5, -0.7), Color(1.0, 0.34, 0.20), 2.4], [Vector3(0.9, -0.6, 1.0), Color(0.75, 0.80, 1.0), 0.28]]:
		var s := DirectionalLight3D.new()
		s.light_color = l[1]
		s.light_energy = l[2]
		room.add_child(s)
		lamps.append(s)
		s.look_at_from_position(l[0], Vector3.ZERO)
	eye = Camera3D.new()
	eye.fov = 24
	room.add_child(eye)
	held = Node3D.new()
	room.add_child(held)
	glow = ShaderMaterial.new()
	glow.shader = Shader.new()
	glow.shader.code = GLOW


func folder() -> String:
	return ProjectSettings.globalize_path("res://ui/pads") if OS.has_feature("editor") \
			else OS.get_executable_path().get_base_dir().path_join("ui/pads")


func show_kind(k: String) -> void:
	if k == kind:
		return
	kind = k
	if places.is_empty():
		var d: Variant = JSON.parse_string(FileAccess.get_file_as_string(folder().path_join("pads.json")))
		places = d if d is Dictionary else {}
	if not models.has(k):               # half a second of reading: the page does not wait for it
		models[k] = null
		making[k] = WorkerThreadPool.add_task(read.bind(k))
	for m: String in models:
		if models[m]:
			models[m].visible = m == k
	var black := k == "dc" or k == "p4" or k == "ns"      # a white one needs less of everything
	for i in lamps.size():
		lamps[i].light_energy = [1.25, 2.4, 2.4, 0.28][i] * (1.0 if black else [0.62, 0.30, 0.30, 0.8][i])
	turn = REST + Vector2(-0.5, 0)
	to = REST
	free = 0.0
	lit = []


## On a thread
func read(k: String) -> void:
	var doc := GLTFDocument.new()
	var state := GLTFState.new()
	if doc.append_from_file(folder().path_join(k + ".glb"), state) != OK:
		return
	var n: Node = doc.generate_scene(state)
	for m: Node in n.find_children("*", "MeshInstance3D", true, false):
		for i in m.mesh.get_surface_count():
			var stuff: Material = m.mesh.surface_get_material(i)
			if stuff:
				stuff.next_pass = glow
	models[k] = n


func collect() -> void:
	for k: String in making.keys():
		if WorkerThreadPool.is_task_completed(making[k]):
			WorkerThreadPool.wait_for_task_completion(making[k])
			making.erase(k)
			if models[k]:
				held.add_child(models[k])
				models[k].visible = k == kind
				turn = REST + Vector2(-0.5, 0)


func _exit_tree() -> void:
	for k: String in making:
		WorkerThreadPool.wait_for_task_completion(making[k])
		if models[k]:
			models[k].free()
	making = {}


func rest() -> void:
	free = 0.0
	to = REST
	lit = []


func there() -> bool:
	return kind != "" and models.get(kind) != null and not making.has(kind)


## Where a button is, or null
func place(n: String) -> Variant:
	var p: Variant = places.get(kind, {}).get(n)
	return Vector4(p[0], p[1], p[2], p[3]) if p else null


## Where it is as the pad rests, seen from the front
func lies(n: String) -> Vector2:
	var p: Vector4 = place(n)
	var v := Basis(Vector3.RIGHT, REST.y) * Vector3(p.x, p.y, p.z)
	return Vector2(v.x, v.y)


func light_up(list: Array) -> void:
	var now := list.map(place).filter(func(p: Variant): return p != null)
	if now != lit:
		lit = now
		warm = 0.0
	# the ones on top and behind are shown by turning it
	if free <= 0:
		to = REST
		if lit:
			var p: Vector4 = lit[0]
			to = REST + Vector2(-p.x * 0.35, 0)
			if list[0] in ["b4", "b5", "b6", "b7"]:
				to = Vector2(-p.x * 0.35, 0.80)


func drag(by: Vector2) -> void:
	turn += by
	turn.y = clampf(turn.y, -1.35, 1.45)
	to = turn
	free = 6.0


func tick(delta: float, picture: Vector2) -> void:
	clock += delta
	collect()
	free = maxf(free - delta, 0.0)
	if free <= 0:
		turn.x = wrapf(turn.x - to.x, -PI, PI) + to.x
		turn = turn.lerp(to, 1 - exp(-delta * 5))
	warm = move_toward(warm, 1.0, delta * 4)
	glow.set_shader_parameter("spot", lit[0] if lit else Vector4(0, 0, 99, 0.01))
	glow.set_shader_parameter("spot2", lit[1] if lit.size() > 1 else Vector4(0, 0, 99, 0.01))
	glow.set_shader_parameter("much", (0.75 + 0.25 * sin(clock * 4.0)) * warm if lit else 0.0)
	held.basis = Basis(Vector3.RIGHT, turn.y) * Basis(Vector3.UP, turn.x)
	# the same size in the picture, whatever its shape is
	var far := (0.98 if kind == "dc" else 0.80) / tan(deg_to_rad(eye.fov * 0.5)) * maxf(0.86, 1.02 * picture.y / maxf(picture.x, 1.0))
	eye.position = Vector3(0, -0.01, far)
	var s := Vector2i(picture)
	if s.x > 8 and s.y > 8:
		room.size = s
		room.render_target_update_mode = SubViewport.UPDATE_ONCE


## Where a button is in the picture, 0..1 each way
func seen(n: String) -> Variant:
	var p: Variant = place(n)
	if p == null:
		return null
	return eye.unproject_position(held.basis * Vector3(p.x, p.y, p.z)) / Vector2(room.size)
