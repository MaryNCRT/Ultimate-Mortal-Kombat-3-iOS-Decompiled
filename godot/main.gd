extends Control
## The game's frame and window, inside Godot.
##
## The library (UMK3Game, src/runtime/platform/godot_host.c) is the whole game.
## Each frame it runs here once, draws into an image on Godot's own graphics
## device, and that image is the Picture node's texture.

const Cabinet := preload("res://cabinet.gd")
const Setup := preload("res://setup.gd")
const Choice := preload("res://choice.gd")
const Menu := preload("res://menu.gd")
const Shaders := preload("res://shaders.gd")
const Tower := preload("res://tower.gd")
const Pause := preload("res://pause.gd")
const Over := preload("res://over.gd")
const Drill := preload("res://drill.gd")
const Photo := preload("res://photo.gd")

@onready var picture: TextureRect = $Picture

var game: RefCounted
var rd: RenderingDevice
var textures := {}                      # the game's images (two in turn), as Godot's
var serial := -1
var folder := ""
var setup: Control
var choice: Control                     # the first screen, while it is up
var shaders := Shaders.new()
var bc7 := preload("res://bc7.gd").new()     # the HD pictures, compressed
var menu: Control                       # the main menu (menu.gd): over the game while it is at its own
var menu_at := "start"                  # where it opens next
var menu_up := false
var tower: Control                      # the arcade's towers (tower.gd): over the game's own
var tower_up := false
var pause: Control                      # a fight's pause (pause.gd): over the game's picture
var photo: Control                      # the photo mode's panel (photo.gd)
var drill: Control                      # a practice's panels (drill.gd)
var over: Control                       # CONTINUE or GAME OVER (over.gd): over the game's picture
var over_look: Material                 # the game's picture as it is, and added to the towers
var added_look: Material
var own_menu := OS.get_environment("UMK3_GODOT_MENU") != "none" and OS.get_environment("UMK3_FIGHT").is_empty()
var game_held := false
var resting := false                    # the first screen again, from MORE GAMES: the game waits
var taken := {}                        # tests: the pictures, by when
var shots := Array(OS.get_environment("UMK3_GODOT_SHOTS").split(",", false)).map(func(t): return float(t))


func _ready() -> void:
	rd = RenderingServer.get_rendering_device()
	if rd == null or RenderingServer.get_current_rendering_driver_name() != "vulkan":
		return stop("The game needs Godot's Vulkan driver.")
	if not ClassDB.class_exists("UMK3Game"):
		return stop("bin/umk3-godot.dll is missing: run  node godot/build.js <ipa>  first.")
	var dir := game_dir()
	if Setup.is_ready_folder(dir):
		play(dir)
	elif OS.get_environment("UMK3_FIGHT").is_empty() and OS.get_environment("UMK3_GODOT_CHOICE") != "none":
		open_choice()                   # it needs nothing of the .ipa: that is asked for from there
		choice.has_ipa = false
	else:
		first_time(dir)


const LEGACY_EXE := "umk3-game64.exe"

## LEGACY is another program, built from its own code (the `legacy` branch,
## from 0.8.6), in its own folder with its own settings, mods and saves.
## Only the .ipa is the same for both. This one closes for it, whole, and is
## opened again when it ends or its MORE GAMES asks for the versions.
func play_legacy() -> void:
	var dir := home().path_join("legacy")
	var res := (folder if folder else game_dir()).path_join("res")
	choice.settle_legacy()
	if not DirAccess.dir_exists_absolute(dir.path_join("res")):
		# its own copy: what the new version adds to its files never shows here
		var copy := OS.create_process("robocopy.exe", [res.replace("/", "\\"), dir.path_join("res").replace("/", "\\"), "/E", "/MT:8", "/NFL", "/NDL", "/NP", "/XF", ".colours"])
		while copy > 0 and OS.is_process_running(copy):
			await get_tree().process_frame
	var run := FileAccess.open(dir.path_join("play.cmd"), FileAccess.WRITE)
	if run == null or not DirAccess.dir_exists_absolute(dir.path_join("res")):
		choice.refused = 1.0
		return
	var back := "\"%s\"" % OS.get_executable_path().replace("/", "\\")
	if OS.has_feature("editor"):
		back += " --path \"%s\"" % home().trim_suffix("/").replace("/", "\\")
	run.store_string("\r\n".join(["@echo off", "chcp 65001 >nul", "cd /d \"%~dp0\"", "set UMK3_FIRST_SCREEN=first-screen", "set UMK3_OPENED=opened",
			".\\" + LEGACY_EXE + " > legacy.log 2>&1",        # it looks for res/ where it is run
			"if exist first-screen del first-screen", "if exist opened del opened", "set UMK3_FIRST_SCREEN=", "set UMK3_OPENED=", "set UMK3_GODOT_CHOICE=",
			"start \"\" " + back.replace("%", "%%"), ""]))
	run.close()
	var said := dir.path_join("opened")
	if FileAccess.file_exists(said):
		DirAccess.remove_absolute(said)
	var job := OS.create_process("cmd.exe", ["/c", dir.path_join("play.cmd").replace("/", "\\")])
	if job <= 0:
		choice.refused = 1.0
		return
	# LEGACY loads with its window not shown yet, and this screen stays: the
	# one is changed for the other with no loading and no fade between them
	choice.opening = true
	while not FileAccess.file_exists(said) and OS.is_process_running(job):
		await get_tree().create_timer(0.03).timeout
	choice.quit_wanted.emit()


## The .ipa asked for from a version's menu (choice.gd), which stays up and
## tells how it goes. With the game running it is left for the next start.
func add_ipa() -> void:
	if setup == null:
		setup = load("res://setup.tscn").instantiate()
		setup.quiet = true
		setup.visible = false
		setup.dir = game_dir()
		add_child(setup)
		setup.words = Setup.TEXT["es" if choice.words == Choice.TEXT.es else "en"]
		choice.progress = setup
		setup.ready_to_play.connect(func(chosen: String):
			choice.has_ipa = true
			if Cabinet.make(ClassDB.instantiate("UMK3Game"), chosen.path_join("res"), home().path_join("base/ui")):
				choice.dress()
			if game == null:
				play(chosen))
	if OS.get_environment("UMK3_GODOT_IPA").is_empty():
		setup.ask_ipa()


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
	shaders.game_dir = dir
	if shaders.get_parent() == null:
		add_child(shaders)
		shaders.give()
	var colours := not FileAccess.file_exists(dir.path_join("res/.colours"))
	if colours and setup == null:
		setup = load("res://setup.tscn").instantiate()
		setup.waiting = true
		add_child(setup)
	if colours:
		setup.first_start(true)
	elif setup:
		close_setup()
	game_held = OS.get_environment("UMK3_FIGHT").is_empty() and OS.get_environment("UMK3_GODOT_CHOICE") != "none"
	if game_held and not colours and choice == null:
		open_choice()
	for i in 12 if choice else 3:       # shown before the game takes the thread
		await get_tree().process_frame
	sources.look([home(), dir])
	sources.given = sources.all()       # the HD models of the games that are there
	OS.set_environment("UMK3_HD_SOURCES", OS.get_environment("UMK3_TEST_SOURCES") if OS.has_environment("UMK3_TEST_SOURCES") else sources.given)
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
		close_setup()
	if game != null and game_held and choice == null:
		open_choice()


func close_setup() -> void:
	if choice:
		choice.progress = null
	setup.queue_free()
	setup = null


func open_choice() -> void:
	var own := folder if folder else game_dir()
	if Setup.is_ready_folder(own):
		Cabinet.make(ClassDB.instantiate("UMK3Game"), own.path_join("res"), home().path_join("base/ui"))
	picture.visible = false             # the room is 3D: behind every Control
	if menu and menu.built:
		menu.rest()
		menu_up = false
	get_viewport().disable_3d = false
	get_viewport().msaa_3d = Viewport.MSAA_4X
	RenderingServer.viewport_set_measure_render_time(get_viewport().get_viewport_rid(), OS.has_environment("UMK3_LOG_PACE"))
	choice = Choice.new()
	DisplayServer.window_set_mode(DisplayServer.WINDOW_MODE_FULLSCREEN)
	choice.game = game
	choice.sources = sources
	choice.shaders = shaders
	choice.shaders_wanted.connect(func():
		if menu and menu.built:
			shaders.make(menu, true))
	for v in [Choice.LEGACY, Choice.ULTIMATE]:      # each version has its own mods
		var n := Choice.Mods.new()
		n.dir = home().path_join("legacy/mods") if v == Choice.LEGACY else (folder if folder else game_dir()).path_join("mods")
		n.plain = v == Choice.LEGACY
		choice.mods[v] = n
		choice.add_child(n)
	choice.own_ini = home().path_join("choice.ini")
	choice.legacy_ini = home().path_join("legacy/umk3.ini")
	choice.has_ipa = Setup.is_ready_folder(folder if folder else game_dir())
	add_child(choice)
	choice.ipa_wanted.connect(add_ipa)
	choice.has_legacy = FileAccess.file_exists(home().path_join("legacy").path_join(LEGACY_EXE))
	choice.legacy_wanted.connect(play_legacy)
	choice.quit_wanted.connect(func():
		if game == null:
			get_tree().quit()
		else:
			resting = false             # it leaves by itself, and has to run for that
			game.close())
	await choice.chosen
	var ours: Node = choice.mods[Choice.ULTIMATE]
	while ours.adding:                  # models being taken out of the player's file
		await get_tree().process_frame
	if game != null and (sources.all() != sources.given or ours.changed):
		# the models are indexed once, when the game starts: it opens again
		# with the ones of the game just added, and goes straight in
		OS.set_environment("UMK3_GODOT_CHOICE", "none")
		var args := OS.get_cmdline_args()
		if OS.has_feature("editor") and not args.has("--path"):
			args = PackedStringArray(["--path", ProjectSettings.globalize_path("res://")]) + args
		OS.set_restart_on_exit(true, args)
		choice.quit_wanted.emit()
		return
	while game == null or game.booted() == 0 or Input.is_anything_pressed():
		await get_tree().process_frame  # loaded, and the key let go: the game reads it too
	choice.queue_free()
	choice = null
	window_request(window_asked)
	get_viewport().msaa_3d = Viewport.MSAA_DISABLED
	get_viewport().disable_3d = true
	picture.visible = past_logos()
	resting = false
	game.hold(0)
	menu_at = "start"


## The game's first frame is the publisher's logo, and it stayed up while the
## menus loaded: nothing of the game is shown until that is over.
func past_logos() -> bool:
	return game.booted() == 2


## Where this is: the exported exe's folder, or the project's.
func home() -> String:
	return ProjectSettings.globalize_path("res://") if OS.has_feature("editor") \
			else OS.get_executable_path().get_base_dir()


## The games the HD models come from (sources.gd)
@onready var sources := Choice.Sources.new(home().path_join("sources.ini"))


## UMK3_GAME_DIR, else the folder chosen on the first screen, else game/ here.
func game_dir() -> String:
	var dir := OS.get_environment("UMK3_GAME_DIR")
	var kept := home().path_join("game_dir.txt")
	if dir.is_empty() and FileAccess.file_exists(kept):
		dir = FileAccess.get_file_as_string(kept).strip_edges()
	return dir if not dir.is_empty() else home().path_join("game")


var hitches := OS.has_environment("UMK3_LOG_HITCH")     # tests: every frame that took over 25 ms
var last_frame := 0

func _process(delta: float) -> void:
	if game == null:
		test_shots()
		return
	if resting:
		choice.live = true
		return
	var size_now := DisplayServer.window_get_size()
	var t0 := Time.get_ticks_usec()
	var on: bool = game.tick(size_now.x, size_now.y)
	if hitches:
		var now := Time.get_ticks_usec()
		if now - last_frame > 25000:
			print("hitch at %.2f: %.0f ms, the game %.0f" % [now / 1e6, (now - last_frame) / 1000.0, (now - t0) / 1000.0])
		last_frame = now
	if choice and OS.has_environment("UMK3_LOG_PACE"):
		print("choice: frame %.1f ms, game %.1f, script %.1f, gpu %.1f" % [delta * 1000, (Time.get_ticks_usec() - t0) / 1000.0,
				Performance.get_monitor(Performance.TIME_PROCESS) * 1000, RenderingServer.viewport_get_measured_render_time_gpu(get_viewport().get_viewport_rid())])
	if not on:
		game = null
		get_tree().quit()
		return
	if choice:
		choice.take_game(game)
		if game.booted() > 0:
			choice.live = true
	if game.image() != 0:
		take_image()
	picture.visible = past_logos() and not menu_up and choice == null
	if menu_up:
		menu.take(picture.texture)
	if own_menu:
		if tower_up and not game.sel(Tower.HERE):
			show_tower(false)
		mind_menu()
		if tower and tower.built and not tower_up and not menu_up and choice == null and game.sel(Tower.HERE):
			show_tower(true)
		mind_pause(delta)
	window_request(game.window_request())
	if game.choose() and choice == null:    # MORE GAMES, in the main menu
		resting = true
		open_choice()
	test_shots()


## The main menu is Godot's (menu.gd): up while the game is at its own, which
## then draws nothing and leaves the keys alone (FrontEnd.c, PortGodotMenu).
func make_menu() -> void:
	menu = Menu.new()
	menu.ahead = choice != null
	menu.game = game
	menu.dir = folder
	menu.res = folder.path_join("res")
	add_child(menu)
	tower = Tower.new()
	tower.ahead = true
	tower.game = game
	tower.dir = folder
	tower.res = menu.res
	tower.pictures = menu.pictures
	add_child(tower)
	move_child(tower, 0)                # under the game's picture
	menu.arcade_wanted.connect(func(how: int): game.go(how))
	menu.back_wanted.connect(func():
		resting = true
		menu_at = "start"
		open_choice())


## The towers are Godot's while the game is at its own, which then paints
## itself black: its picture is added to them, for what it says over them.
func show_tower(on: bool) -> void:
	if added_look == null:
		over_look = picture.material
		var s := Shader.new()
		s.code = "shader_type canvas_item;\nrender_mode blend_add, unshaded;\nvoid fragment() { COLOR = vec4(texture(TEXTURE, UV).rgb, 1.0); }"
		added_look = ShaderMaterial.new()
		added_look.shader = s
	tower_up = on
	game.set_sel(Tower.HERE, int(on))
	picture.material = added_look if on else over_look
	if on:
		if menu:
			menu.fit()
			tower.glyphs = menu.glyphs
		tower.enter(menu.roof.red if menu else null)
	else:
		tower.rest()


## Made with the menu's letters once they are there, and it looks after itself
func mind_pause(delta: float) -> void:
	if pause == null and menu and menu.built:
		pause = Pause.new()
		pause.game = game
		pause.dir = folder
		pause.pictures = menu.pictures
		pause.glyphs = menu.glyphs
		add_child(pause)
		over = Over.new()
		over.game = game
		over.dir = folder
		over.pictures = menu.pictures
		over.glyphs = menu.glyphs
		add_child(over)
		drill = Drill.new()
		drill.game = game
		drill.dir = folder
		drill.pictures = menu.pictures
		drill.glyphs = menu.glyphs
		add_child(drill)
		move_child(drill, pause.get_index())
		photo = Photo.new()
		photo.game = game
		photo.dir = folder
		photo.pictures = menu.pictures
		photo.glyphs = menu.glyphs
		add_child(photo)
	if pause:
		drill.mind(delta)
		photo.mind(delta)
		pause.mind(delta)
		over.mind(delta)


func mind_menu() -> void:
	if menu and menu.built and choice and shaders.total == 0 and not shaders.busy:
		shaders.make(menu)
	bc7.hold = not choice and not menu_up   # a fight has the machine to itself
	if shaders.total and not shaders.busy and bc7.thread == null:
		bc7.game_dir = folder
		bc7.start()
	if menu == null and choice and game.booted():       # made meanwhile, so it is there at once
		make_menu()
	var here: int = game.menu(2 if menu_up else 1)
	if choice or (here != 0) == menu_up:
		return
	if here:
		if menu == null:
			make_menu()
		if not menu.built:
			picture.visible = false
			return
		game.menu(2)
		var test := OS.get_environment("UMK3_GODOT_MENU")   # tests: the page it opens at
		var on := test.trim_suffix("!").get_slice(" ", 0)    # "options", "menu 2!": that page, on that row
		menu.enter("select" if here == 2 else on if on in ["start", "menu", "arcade", "versus", "extras", "options"] else menu_at)
		menu.at = test.get_slice(" ", 1).to_int() if test.contains(" ") else menu.at
		if test.ends_with("!"):         # and picks what is under the cursor, every 3 s until a game opens
			OS.set_environment("UMK3_GODOT_MENU", "")
			pick_alone()
		menu_at = "menu"                # from a game, straight to its entries
	else:
		menu.rest()
	menu_up = here != 0
	picture.visible = not menu_up


func pick_alone() -> void:
	await get_tree().create_timer(3.0).timeout
	while menu_up and menu.leaving < 0:
		menu.choose()
		await get_tree().create_timer(3.0).timeout


## Tests: UMK3_GODOT_SHOTS="8,20" saves what Godot shows at those seconds (8.25 too)
## (godot-8.png in the game folder) and closes after the last. With
## UMK3_GODOT_TICKS=1 they are the game's ticks, as UMK3_KEYS counts them. All
## are written at the end: a PNG takes longer than the frames between two.
func test_shots() -> void:
	if shots.is_empty():
		return
	if OS.has_environment("UMK3_GODOT_TICKS"):
		if game == null or game.ticks() < shots[0]:
			return
	elif Time.get_ticks_msec() < shots[0] * 1000:
		return
	var n := str(shots.pop_front()).trim_suffix(".0")
	await RenderingServer.frame_post_draw
	taken[n] = get_viewport().get_texture().get_image()
	print("shot %s: tick %d, %d fps, window mode %d" % [n, game.ticks() if game else 0, Engine.get_frames_per_second(), DisplayServer.window_get_mode()])
	if shots.is_empty():
		for k in taken:
			taken[k].save_png((folder if folder else home()).path_join("godot-%s.png" % k))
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
	bc7.finish()
	picture.texture = null
	free_textures(textures.values())


var window_asked := -1                  # the game's, kept while the first screen is up

## The game's own window settings (umk3.ini, OPTIONS), done by Godot. The first
## screen is always the whole screen, without borders: it wears them after.
func window_request(r: int) -> void:
	if r < 0:
		return
	window_asked = r
	if choice:
		return
	if OS.has_environment("UMK3_GODOT_DEAF"):     # tests: small, in a corner, and never what the keyboard goes to
		DisplayServer.window_set_flag(DisplayServer.WINDOW_FLAG_NO_FOCUS, true)
		DisplayServer.window_set_mode(DisplayServer.WINDOW_MODE_WINDOWED)
		DisplayServer.window_set_size(Vector2i(1280, 720))
		var at := DisplayServer.screen_get_usable_rect(DisplayServer.window_get_current_screen())
		DisplayServer.window_set_position(at.end - Vector2i(1290, 730))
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
	if what == NOTIFICATION_WM_CLOSE_REQUEST:
		resting = false
		if game == null:
			get_tree().quit()


func stop(why: String) -> void:
	push_error(why)
	OS.alert(why, "Ultimate Mortal Kombat 3")
	get_tree().quit(1)
