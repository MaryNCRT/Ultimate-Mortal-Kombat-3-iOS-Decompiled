extends "res://rooftop.gd"
## THE STREET in Godot's own 3D, empty, behind the options (options.gd): the
## stage's own meshes and all that moves in it, read as THE ROOFTOP's are, and
## under the same light: rooftop.gdshaderinc, the one its fight has with HD
## MODELS (render/rgl_ff.c, roof_kind).

const FROM := [Vector3(0.0, 1.55, 6.6), Vector3(0.0, 2.55, -10.0), 42.0]

var papers: Array = []                  # [node, places, speed, first frame]


func _init() -> void:
	kinds = {"Plane005": 20, "ALPHA_background": 22, "ALPHA_background001": 21, "ALPHA_background002": 21, "ALPHA_2": 23, "ALPHA_3": 24,
			"road": 25, "backroad001": 26, "Object027": 27, "Plane030": 28}
	hole_at = "vec3(-9.0, 21.0, -60.0)"


func build() -> void:
	if red == null:
		red = red_sky()
	var stage := Node3D.new()
	stage.name = "Stage"
	stage.scale = Vector3.ONE * S
	add_child(stage)
	var set_: Dictionary = await apart("STREET_LEVEL_SCENE.meshset")
	var sc: Dictionary = await moves("STREET_LEVEL_SCENE.scene")
	for o: Array in sc.objects:
		await breathe()
		if o[0].begins_with("EVENT") or not set_.has(o[0]):
			continue
		var mesh: ArrayMesh = set_[o[0]][0]
		var pic: String = set_[o[0]][1]
		if pic.begins_with("NEWSPAPER"):
			paper(mesh, pic, o[1], sc.places, Transform3D.IDENTITY, 1.0)
			continue
		var air: bool = o[0].begins_with("ADDITIVE")
		if air:
			kinds[o[0]] = 30
		var kind: int = kinds.get(o[0], 25)
		var stone := kind >= 25 and kind < 30
		var look_: Material = null if kind == 20 else piece(o[0], pic)
		var node := put(mesh, look_, sc.places[o[1][0]], kind == 25)      # the bank's own shadow would black the street out
		node.visible = look_ != null
		var plain_ := as_is(pic, BaseMaterial3D.TRANSPARENCY_ALPHA if air else BaseMaterial3D.TRANSPARENCY_DISABLED if stone or kind == 20
				else BaseMaterial3D.TRANSPARENCY_ALPHA_SCISSOR)
		if air:
			plain_.blend_mode = BaseMaterial3D.BLEND_MODE_ADD
		looks.append([node, look_, plain_])
	for e: Array in events("STREET_LEVEL_SCENE.events"):
		var its: Dictionary = await apart(e[0] + ".meshset")
		var sc2: Dictionary = await moves(e[0] + ".scene")
		for o: Array in sc2.objects:
			await breathe()
			if its.has(o[0]):
				paper(its[o[0]][0], its[o[0]][1], o[1], sc2.places, e[3], e[2])
	await breathe()
	light()
	remove_child(world)
	eye.environment = world.environment


func _exit_tree() -> void:
	if world and not world.is_inside_tree():
		world.queue_free()


var read := {}                          # a scene is read once: twenty papers share one

func moves(file: String) -> Dictionary:
	if not read.has(file):
		var got := [{}]
		var job := WorkerThreadPool.add_task(func(): got[0] = scene(file))
		while ahead and not WorkerThreadPool.is_task_completed(job):
			await get_tree().process_frame
		WorkerThreadPool.wait_for_task_completion(job)
		read[file] = got[0]
	return read[file]


func apart(file: String) -> Dictionary:
	if not read.has(file):
		read[file] = await super(file)
	return read[file]


func paper(mesh: Mesh, pic: String, which: PackedInt32Array, places: Array, from: Transform3D, speed: float) -> void:
	kinds["paper"] = 29
	var node := put(mesh, piece("paper", pic), from * places[which[0]])
	looks.append([node, node.material_override, as_is(pic, BaseMaterial3D.TRANSPARENCY_DISABLED)])
	papers.append([node, which, places, from, speed])


## Its sky is its own camera's: the scene already has THE ROOFTOP's
func own_light(on: bool) -> void:
	super(on)
	eye.environment = world.environment


func look(_down: float, _near := 0.0) -> void:
	var from: Array = FROM
	var test := OS.get_environment("UMK3_STREET_EYE").split_floats(" ", false)
	if test.size() == 7:
		from = [Vector3(test[0], test[1], test[2]), Vector3(test[3], test[4], test[5]), test[6]]
	var sway := Vector3(sin(clock * 0.11) * 0.22, sin(clock * 0.17 + 1.0) * 0.04, 0)
	eye.fov = from[2]
	eye.look_at_from_position(from[0] + sway, from[1] + sway * 0.35)


func _process(delta: float) -> void:
	super(delta)
	look(1.0)
	for p: Array in papers:
		var n: int = p[1].size()
		var f := fposmod(clock * TICK * p[4], n)
		var i := int(f)
		var a: Transform3D = p[2][p[1][i]]
		(p[0] as MeshInstance3D).transform = p[3] * (a.interpolate_with(p[2][p[1][i + 1]], f - i) if i + 1 < n else a)
