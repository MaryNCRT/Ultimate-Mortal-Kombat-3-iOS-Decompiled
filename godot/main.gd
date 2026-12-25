extends Control
## The game's frame and window, inside Godot.
##
## The library (UMK3Game, src/runtime/platform/godot_host.c) is the whole game.
## Each frame it runs here once, draws into an image on Godot's own graphics
## device, and that image is the Picture node's texture.

const Setup := preload("res://setup.gd")
const Choice := preload("res://choice.gd")

@onready var picture: TextureRect = $Picture

var game: RefCounted
var rd: RenderingDevice
var textures := {}                      # the game's images (two in turn), as Godot's
var serial := -1
var folder := ""
var setup: Control
var choice: Control                     # the first screen, while it is up
var game_held := false
var shots := Array(OS.get_environment("UMK3_GODOT_SHOTS").split(",", false)).map(func(t): return int(t))


func _ready() -> void:
	rd = RenderingServer.get_rendering_device()
	if rd == null or RenderingServer.get_current_rendering_driver_name() != "vulkan":
		return stop("The game needs Godot's Vulkan driver.")
	if not ClassDB.class_exists("UMK3Game"):
		return stop("bin/umk3-godot.dll is missing: run  node godot/build.js <ipa>  first.")
	var dir := game_dir()
	if Setup.is_ready_folder(dir):
		play(dir)
	else:
		first_time(dir)


## The first screen (setup.gd): from the player's .ipa to a game folder.
func first_time(dir: String) -> void:
	setup = load("res://setup.tscn").instantiate()
	setup.dir = dir
	add_child(setup)
	var chosen: String = await setup.ready_to_play
	if chosen != dir:
		var f := FileAccess.open(home().path_join("game_dir.txt"), FileAccess.WRITE)
		if f:
			f.store_string(chosen + "\n")
	play(chosen)


## The first screen (choice.gd), and the game loading behind it: it is held
## before its logos until ULTIMATE is chosen, so nothing loads after that.
## Making the fighters' colours, once, takes longer and is said (setup.gd).
func play(dir: String) -> void:
	folder = dir
	var colours := not FileAccess.file_exists(dir.path_join("res/.colours"))
	if colours and setup == null:
		setup = load("res://setup.tscn").instantiate()
		setup.waiting = true
		add_child(setup)
	if colours:
		setup.first_start(true)
	elif setup:
		setup.queue_free()
		setup = null
	game_held = OS.get_environment("UMK3_FIGHT").is_empty() and OS.get_environment("UMK3_GODOT_CHOICE") != "none"
	if game_held and not colours:
		open_choice()
	for i in 12 if choice else 3:       # shown before the game takes the thread
		await get_tree().process_frame
	game = ClassDB.instantiate("UMK3Game")
	game.hold(1 if game_held else 0)
	var size_now := DisplayServer.window_get_size()
	if not game.start(dir,
			DisplayServer.window_get_native_handle(DisplayServer.WINDOW_HANDLE),
			rd.get_driver_resource(RenderingDevice.DRIVER_RESOURCE_TOPMOST_OBJECT, RID(), 0),
			rd.get_driver_resource(RenderingDevice.DRIVER_RESOURCE_PHYSICAL_DEVICE, RID(), 0),
			rd.get_driver_resource(RenderingDevice.DRIVER_RESOURCE_LOGICAL_DEVICE, RID(), 0),
			rd.get_driver_resource(RenderingDevice.DRIVER_RESOURCE_COMMAND_QUEUE, RID(), 0),
			rd.get_driver_resource(RenderingDevice.DRIVER_RESOURCE_QUEUE_FAMILY, RID(), 0),
			size_now.x, size_now.y):
		game = null
		return stop("The game did not start.")
	while game != null and (game.image() == 0 or (colours and game_held and game.booted() == 0)):
		await get_tree().process_frame
	if setup:
		setup.queue_free()
		setup = null
	if game != null and game_held and choice == null:
		open_choice()


func open_choice() -> void:
	picture.visible = false             # the room is 3D: behind every Control
	get_viewport().msaa_3d = Viewport.MSAA_4X
	RenderingServer.viewport_set_measure_render_time(get_viewport().get_viewport_rid(), OS.has_environment("UMK3_LOG_PACE"))
	choice = Choice.new()
	add_child(choice)
	choice.quit_wanted.connect(func():
		if game == null:
			get_tree().quit()
		else:
			game.close())
	await choice.chosen
	while game == null or game.booted() == 0 or Input.is_anything_pressed():
		await get_tree().process_frame  # loaded, and the key let go: the game reads it too
	choice.queue_free()
	choice = null
	get_viewport().msaa_3d = Viewport.MSAA_DISABLED
	picture.visible = true
	game.hold(0)


## Where this is: the exported exe's folder, or the project's.
func home() -> String:
	return ProjectSettings.globalize_path("res://") if OS.has_feature("editor") \
			else OS.get_executable_path().get_base_dir()


## UMK3_GAME_DIR, else the folder chosen on the first screen, else game/ here.
func game_dir() -> String:
	var dir := OS.get_environment("UMK3_GAME_DIR")
	var kept := home().path_join("game_dir.txt")
	if dir.is_empty() and FileAccess.file_exists(kept):
		dir = FileAccess.get_file_as_string(kept).strip_edges()
	return dir if not dir.is_empty() else home().path_join("game")


func _process(delta: float) -> void:
	if game == null:
		test_shots()
		return
	var size_now := DisplayServer.window_get_size()
	var t0 := Time.get_ticks_usec()
	var on: bool = game.tick(size_now.x, size_now.y)
	if choice and OS.has_environment("UMK3_LOG_PACE"):
		print("choice: frame %.1f ms, game %.1f, script %.1f, gpu %.1f" % [delta * 1000, (Time.get_ticks_usec() - t0) / 1000.0,
				Performance.get_monitor(Performance.TIME_PROCESS) * 1000, RenderingServer.viewport_get_measured_render_time_gpu(get_viewport().get_viewport_rid())])
	if not on:
		game = null
		get_tree().quit()
		return
	if choice and game.booted() > 0:
		choice.live = true
	if game.image() != 0:
		take_image()
	window_request(game.window_request())
	test_shots()


## Tests: UMK3_GODOT_SHOTS="8,20" saves what Godot shows at those seconds
## (godot-8.png in the game folder) and closes after the last.
func test_shots() -> void:
	if shots.is_empty():
		return
	if Time.get_ticks_msec() < shots[0] * 1000:
		return
	var n: int = shots.pop_front()
	await RenderingServer.frame_post_draw
	get_viewport().get_texture().get_image().save_png((folder if folder else home()).path_join("godot-%d.png" % n))
	print("shot %d: %d fps, window mode %d" % [n, Engine.get_frames_per_second(), DisplayServer.window_get_mode()])
	if shots.is_empty():
		get_tree().quit()


## The image the game drew last. It draws in two, in turn, so that the one
## shown is whole; both are new when the window's size changes.
func take_image() -> void:
	var old := []
	if game.image_serial() != serial:
		serial = game.image_serial()
		old = textures.values()
		textures = {}
	var image: int = game.image()
	if not textures.has(image):
		var t := Texture2DRD.new()
		t.texture_rd_rid = rd.texture_create_from_extension(
				RenderingDevice.TEXTURE_TYPE_2D, RenderingDevice.DATA_FORMAT_R8G8B8A8_UNORM,
				RenderingDevice.TEXTURE_SAMPLES_1, RenderingDevice.TEXTURE_USAGE_SAMPLING_BIT,
				image, game.image_width(), game.image_height(), 1, 1)
		textures[image] = t
	picture.texture = textures[image]
	free_textures(old)


func free_textures(list: Array) -> void:
	for t: Texture2DRD in list:
		var rid := t.texture_rd_rid
		t.texture_rd_rid = RID()
		rd.free_rid(rid)


func _exit_tree() -> void:
	picture.texture = null
	free_textures(textures.values())


## The game's own window settings (umk3.ini, OPTIONS), done by Godot.
func window_request(r: int) -> void:
	if r < 0:
		return
	match r & 15:
		0:
			DisplayServer.window_set_mode(DisplayServer.WINDOW_MODE_WINDOWED)
			var want := Vector2i((r >> 4) & 0xffff, (r >> 20) & 0xffff)
			var screen := DisplayServer.screen_get_usable_rect(DisplayServer.window_get_current_screen())
			DisplayServer.window_set_size(want)
			DisplayServer.window_set_position(screen.position + (screen.size - want) / 2)
		1:
			DisplayServer.window_set_mode(DisplayServer.WINDOW_MODE_FULLSCREEN)
		2:
			DisplayServer.window_set_mode(DisplayServer.WINDOW_MODE_EXCLUSIVE_FULLSCREEN)


## The window's X: the game sees it too and leaves by itself (its lobby, its
## saves); without a game there is nothing to wait for.
func _notification(what: int) -> void:
	if what == NOTIFICATION_WM_CLOSE_REQUEST and game == null:
		get_tree().quit()


func stop(why: String) -> void:
	push_error(why)
	OS.alert(why, "Ultimate Mortal Kombat 3")
	get_tree().quit(1)
