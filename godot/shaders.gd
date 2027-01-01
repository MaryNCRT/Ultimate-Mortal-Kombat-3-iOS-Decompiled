extends Node
## Everything Godot draws with a shader of its own (the roof, the fighters on
## it, HD and original), compiled while the first screen is up, so that nothing
## waits for one the first time it is seen. What comes out is kept in the
## game's folder, <game>/shaders, and given back to Godot's own (user://) when
## it is not there. The fights' shaders are the game's: umk3-pipelines-vk.bin.

const FLAGS := [0, 1, 2, 3, 4, 5, 6, 7]
const MARK := "ready.txt"
var game_dir := ""
var done := 0
var total := 0
var kept := false                       # the ones in the game's folder are of these shaders, this card
var busy := false
var t0 := 0


func folder() -> String:
	return game_dir.path_join("shaders")


## Before any is asked for: those the game's folder has and Godot's has not
func give() -> void:
	if FileAccess.file_exists(folder().path_join(MARK)):
		for d in ["shader_cache", "vulkan"]:
			copy(folder().path_join(d), OS.get_user_data_dir().path_join(d), false)


static func copy(from: String, to: String, newer: bool) -> void:
	DirAccess.make_dir_recursive_absolute(to)
	for f in DirAccess.get_files_at(from):
		var a := from.path_join(f)
		var b := to.path_join(f)
		if not FileAccess.file_exists(b) or (newer and FileAccess.get_modified_time(a) > FileAccess.get_modified_time(b)):
			DirAccess.copy_absolute(a, b)
	for d in DirAccess.get_directories_at(from):
		copy(from.path_join(d), to.path_join(d), newer)


func share() -> float:
	return float(done) / total if total else 0.0


## Thrown away, theirs only: Godot's own stay
func forget(menu: Control) -> void:
	for d: String in [folder(), OS.get_user_data_dir()]:
		for kind in ["SceneForwardClusteredShaderRD", "SkyShaderRD"]:
			var its := d.path_join("shader_cache").path_join(kind)
			for one in DirAccess.get_directories_at(its):
				for f in DirAccess.get_files_at(its.path_join(one)):
					if f.get_extension() == "cache":
						DirAccess.remove_absolute(its.path_join(one).path_join(f))
	menu.picker.him.shaders.clear()
	for p: Array in menu.roof.pieces:
		p[0].shader.code = p[1] + FileAccess.get_file_as_string(menu.roof.LIGHT) + p[2]


## `again`: made from nothing, asked for from the options
func make(menu: Control, again := false) -> void:
	if busy:
		return
	busy = true
	t0 = Time.get_ticks_msec()
	if again:
		forget(menu)
	var him: Node3D = menu.picker.him
	him.fresh()
	var flags := []
	for g in [0, 32, 96]:
		for f in FLAGS:
			flags.append(f | g)
	done = 0
	total = flags.size() * 2 + 30
	var codes: Array = [Engine.get_version_info().string, RenderingServer.get_video_adapter_name(), OS.get_video_adapter_driver_info()]
	for f: int in flags:
		codes.append(him.shader(f).code)      # each compiled as it is made
		done += 1
		await get_tree().process_frame
	for p: Array in menu.roof.pieces:
		codes.append(p[0].shader.code)
	var mark := str(codes).md5_text()
	var file := folder().path_join(MARK)
	kept = not again and FileAccess.file_exists(file) and FileAccess.get_file_as_string(file) == mark

	var room := SubViewport.new()
	room.size = Vector2i(64, 64)
	room.own_world_3d = true
	room.msaa_3d = Viewport.MSAA_4X     # as the roof is drawn: another would be another pipeline
	room.render_target_update_mode = SubViewport.UPDATE_ALWAYS
	add_child(room)
	var air := WorldEnvironment.new()
	air.environment = menu.roof.here
	room.add_child(air)
	var sun := DirectionalLight3D.new()
	sun.shadow_enabled = true
	room.add_child(sun)
	var eye := Camera3D.new()
	eye.far = 100000
	room.add_child(eye)

	var jobs := flags.map(func(f: int): return him.sample(f))
	var seen := {}
	for l: Array in menu.roof.looks:
		for m: Material in [l[1], l[2]]:
			if m and not seen.has(m):
				seen[m] = true
				var o := MeshInstance3D.new()
				o.mesh = l[0].mesh
				o.material_override = m
				o.cast_shadow = l[0].cast_shadow
				jobs.append(o)
	total = done + jobs.size()
	for o: MeshInstance3D in jobs:
		o.custom_aabb = AABB(Vector3(-5000, -5000, -5000), Vector3(10000, 10000, 10000))     # never left out
		room.add_child(o)
		await get_tree().process_frame
		await RenderingServer.frame_post_draw
		o.queue_free()
		done += 1
	room.queue_free()
	if OS.has_environment("UMK3_LOG_HITCH"):
		print("shaders: %d in %d ms, %s" % [total, Time.get_ticks_msec() - t0, "kept" if kept else "new"])
	var job := WorkerThreadPool.add_task(func():
		for d in ["shader_cache", "vulkan"]:
			copy(OS.get_user_data_dir().path_join(d), folder().path_join(d), true)
		var f := FileAccess.open(file, FileAccess.WRITE)
		if f:
			f.store_string(mark))
	while not WorkerThreadPool.is_task_completed(job):
		await get_tree().process_frame
	WorkerThreadPool.wait_for_task_completion(job)
	kept = true
	busy = false
