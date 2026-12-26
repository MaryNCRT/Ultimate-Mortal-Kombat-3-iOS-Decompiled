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
signal legacy_wanted                    # LEGACY's own game, another program (main.gd)
signal ipa_wanted                       # the player's .ipa asked for (main.gd, setup.gd)

const BONE_TOP := Color(0.98, 0.95, 0.86)
const BONE_LOW := Color(0.66, 0.61, 0.52)
const GOLD := Color(0.95, 0.66, 0.22)
const EMBER := Color(1.0, 0.77, 0.42)

const TEXT := {
	"es": {"title": "Elige tu versión", "ultimate": "Lista para jugar", "legacy": "Aún no disponible",
		"about": [["La versión original con mejoras de calidad de vida, paletas nuevas y creador de paletas.",
				"Sin personajes nuevos ni cambios en el gameplay."],
			["La nueva versión del juego, con personajes nuevos, modelos HD,", "online y muchos cambios más."]],
		"open": "Abriendo", "move": "Cambiar", "play": "Jugar", "quit": "Salir", "options": "Opciones", "back": "Volver", "pick": "Seleccionar",
		"page": "Menú del juego", "sound": "Idioma y volumen",
		"screen": "Pantalla", "about_screen": "Cómo se ve el juego y qué muestra encima de la pelea.",
		"game": "Juego", "about_game": "Cómo empieza y cómo se comporta.",
		"graphics": "Gráficos", "about_graphics": "Mejoras de imagen sobre los modelos originales.",
		"mods": "Mods", "about_mods": "Los mods que tienes en esta versión. Marca los que quieras usar.",
		"hub": "Catálogo de mods", "about_hub": "Mods publicados en el Mod Hub, para descargarlos aquí mismo.",
		"no_mods": "Todavía no hay mods en esta versión.", "asking": "Buscando mods...", "no_hub": "El catálogo no responde. Entra otra vez para reintentar.",
		"empty_hub": "No hay mods para esta versión.", "get": "Descargar", "update": "Actualizar", "here": "Instalado", "always": "Siempre",
		"bad_get": "La descarga no se completó. Inténtalo otra vez.", "gives": "Sus luchadores HD:", "restart": "Al jugar, el juego se abre de nuevo con estos modelos.",
		"files": "Archivos necesarios", "about_files": "El archivo que hace falta para jugar. Es el mismo para las dos versiones.",
		"extra": "Modelos HD", "about_extra": "En la pelea, F4 cambia a todos entre HD y original. Salen de estos archivos, que son opcionales: sin ellos se juega con los modelos originales.", "optional": "Opcional",
		"found": "Encontrado", "missing": "Falta", "ready": "Listo", "bad": "Ahí no está ese juego.", "bad_apk": "Ese archivo no es de MK Mobile.",
		"mkx": "Mortal Kombat X", "mk1": "Mortal Kombat 1", "apk": "MK Mobile .apk", "ipa": "UMK3 iOS .ipa",
		"about_mkx": "Opcional: sin él se juega igual, pero sin sus modelos HD. Se busca solo en Steam. Si está en otro lugar, elige su carpeta.",
		"about_mk1": "Opcional: sin él se juega igual, pero sin sus modelos HD. Se busca solo en Steam. Si está en otro lugar, elige su carpeta.",
		"about_apk": "Opcional: sin él se juega igual, pero sin los modelos HD de MK Mobile. Elige tu archivo .apk o .xapk.",
		"about_sound": "El idioma de los textos y el volumen de la música y los efectos, solo de esta versión.",
		"about_add": "Elige tu archivo .ipa de Ultimate Mortal Kombat 3, versión 1.2.59. Hace falta una sola vez para las dos versiones. También puedes soltarlo sobre esta ventana.",
		"about_added": "El juego ya está preparado. Elige otro .ipa si quieres prepararlo de nuevo.",
		"need": "Falta tu archivo .ipa: elígelo para jugar.",
		"rows": ["Idioma", "Volumen de la música", "Volumen de los efectos"], "language": "Español"},
	"en": {"title": "Choose your version", "ultimate": "Ready to play", "legacy": "Not available yet",
		"about": [["The original version with quality of life improvements, new palettes and a palette creator.",
				"No new characters, no gameplay changes."],
			["The new version of the game, with new characters, HD models,", "online play and many more changes."]],
		"open": "Opening", "move": "Change", "play": "Play", "quit": "Quit", "options": "Options", "back": "Back", "pick": "Select",
		"page": "Game menu", "sound": "Language and volume",
		"screen": "Screen", "about_screen": "How the game looks and what it shows over a fight.",
		"game": "Game", "about_game": "How it starts and how it behaves.",
		"graphics": "Graphics", "about_graphics": "Picture improvements over the original models.",
		"mods": "Mods", "about_mods": "The mods you have in this version. Check the ones to use.",
		"hub": "Mod catalogue", "about_hub": "Mods published in the Mod Hub, to download right here.",
		"no_mods": "There are no mods in this version yet.", "asking": "Looking for mods...", "no_hub": "The catalogue does not answer. Open it again to retry.",
		"empty_hub": "There are no mods for this version.", "get": "Download", "update": "Update", "here": "Installed", "always": "Always",
		"bad_get": "The download did not finish. Try again.", "gives": "Its HD fighters:", "restart": "On Play, the game opens again with these models.",
		"files": "Needed files", "about_files": "The file needed to play. It is the same one for both versions.",
		"extra": "HD models", "about_extra": "In a fight, F4 changes everyone between HD and original. They come from these files, which are optional: without them you play with the original models.", "optional": "Optional",
		"found": "Found", "missing": "Missing", "ready": "Ready", "bad": "That game is not there.", "bad_apk": "That file is not MK Mobile.",
		"mkx": "Mortal Kombat X", "mk1": "Mortal Kombat 1", "apk": "MK Mobile .apk", "ipa": "UMK3 iOS .ipa",
		"about_mkx": "Optional: the game plays without it, but not with its HD models. Steam is searched for it. If it is somewhere else, choose its folder.",
		"about_mk1": "Optional: the game plays without it, but not with its HD models. Steam is searched for it. If it is somewhere else, choose its folder.",
		"about_apk": "Optional: the game plays without it, but not with the HD models of MK Mobile. Choose your .apk or .xapk file.",
		"about_sound": "The language of the text, and the volume of music and effects, of this version only.",
		"about_add": "Choose your Ultimate Mortal Kombat 3 .ipa file, version 1.2.59. It is needed only once, for both versions. You can also drop it on this window.",
		"about_added": "The game is ready. Choose another .ipa to prepare it again.",
		"need": "Your .ipa file is missing: choose it to play.",
		"rows": ["Language", "Music volume", "Effects volume"], "language": "English"},
}
const NAMES := ["Ultimate Mortal Kombat 3 iOS Legacy", "Ultimate Mortal Kombat 3"]
## LEGACY's own switches: its umk3.ini key, what it is on and off, how it
## starts, its name and what it does. The new version has none: there no
## fighter nor feature can be taken out. No HD models of other games: it is the original.
const SWITCHES := [
	["skip_intro", "1", "0", false, ["Saltar intros", "Entra directo al menú, sin los logos del principio."],
			["Skip intros", "Goes straight to the menu, without the opening logos."]],
	["fullscreen", "1", "0", true, ["Pantalla completa", "Usa toda la pantalla. Sin marcar, el juego va en una ventana."],
			["Full screen", "Uses the whole screen. Unchecked, the game runs in a window."]],
	["hide_controls", "0", "1", false, ["Controles en pantalla", "Muestra la palanca y los botones táctiles del juego original."],
			["On-screen controls", "Shows the stick and touch buttons of the original game."]],
	["corner_buttons", "1", "0", true, ["Botones de las esquinas", "Muestra los botones de pausa y movimientos durante la pelea."],
			["Corner buttons", "Shows the pause and moves buttons during a fight."]],
	["ui_size", "ipad", "iphone", false, ["Interfaz de iPad", "Barras y textos más pequeños, como en el iPad. Sin marcar, como en el iPhone."],
			["iPad interface", "Smaller bars and text, as on the iPad. Unchecked, as on the iPhone."]],
	["smooth_anims", "1", "0", false, ["Animaciones suaves", "Rellena los cuadros entre poses. Solo cambia lo que se ve, no la pelea."],
			["Smooth animation", "Fills in the frames between poses. Only the picture changes, not the fight."]],
	["smooth_models", "2", "0", false, ["Modelos suaves", "Redondea las aristas de los luchadores originales."],
			["Smooth models", "Rounds off the edges of the original fighters."]],
	["rt_shadows", "1", "0", false, ["Iluminación mejorada", "Sombras en tiempo real y relieve en las texturas. Pide más a la tarjeta gráfica."],
			["Enhanced lighting", "Real-time shadows and texture relief. Asks more of the graphics card."]],
	["tonemap", "1", "0", false, ["Mapeo de tonos", "Suaviza las luces más fuertes de la pelea."],
			["Tone mapping", "Softens the strongest lights of the fight."]],
	["vsync", "1", "0", true, ["Sincronización vertical", "Evita que la imagen se corte al moverse."],
			["Vertical sync", "Keeps the picture from tearing as it moves."]],
	["human_smoke_cell", "1", "0", true, ["Smoke humano con casilla", "Le da su casilla en la selección. Sin marcar, es el secreto del original."],
			["Human Smoke has a cell", "Gives him a cell on the select screen. Unchecked, he is the secret of the original."]],
	["kombo_slide", "1", "0", true, ["Deslizamiento en kombos", "El rival se separa un poco con cada golpe del kombo, como en el juego original."],
			["Kombo slide", "The opponent slides back a little with each hit of a kombo, as in the original."]],
	["replays", "1", "0", true, ["Guardar repeticiones", "Guarda cada pelea para verla después."],
			["Save replays", "Keeps each fight to watch it later."]],
]
const SCREEN := ["fullscreen", "hide_controls", "corner_buttons", "ui_size"]
const GRAPHICS := ["smooth_models", "smooth_anims", "rt_shadows", "tonemap", "vsync"]
const GAME := ["skip_intro", "human_smoke_cell", "kombo_slide", "replays"]
const NAMED := {"KUNGLAO": "Kung Lao", "LIUKANG": "Liu Kang", "NOOBSAIBOT": "Noob Saibot", "OLDSMOKE": "Human Smoke", "OLDSUBZERO": "Classic Sub-Zero",
		"SHANGTSUNG": "Shang Tsung", "SHAOKAHN": "Shao Kahn", "SUBZERO": "Sub-Zero"}
const SEEN := 5                         # rows of a group on screen at once
const Mods := preload("res://mods.gd")
const Sources := preload("res://sources.gd")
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
var game: RefCounted                    # UMK3Game: it keeps the options (main.gd)
var page := -1                          # the version whose own menu is open, or -1
var paged := 0.0                        # and how far it has come in, 0..1
var shown := ULTIMATE                   # the one drawn while it goes out
var item := 0
var item_glide := 0.0
var inside := false                     # in the rows of the group under the light, on the other side
var sub := 0
var sub_glide := 0.0
var sources: RefCounted                 # sources.gd: the games the HD models come from (main.gd)
var from_row := 0                       # the first row of the group on screen
var mods := {}                          # each version's mods.gd (main.gd)
var wrong := ""                         # what was chosen is not it: said until something else is
var has_legacy := false                 # LEGACY's own game is here (main.gd)
var has_ipa := true                     # the game folder is whole (main.gd)
var progress: Control                   # setup.gd at work: its line and its bar are told here
var legacy_ini := ""                    # LEGACY's own settings (main.gd)
var legacy := {}
var own_ini := ""                       # this screen's language (main.gd)
var own_language := -1
var later := {}                         # options chosen with no game to take them yet
var need := 0.0                         # PLAY without the .ipa: said for a while
var options := false                    # the options are open
var opened := 0.0                       # and how far they have come in, 0..1
var row := 0
var row_glide := 0.0


static func folder() -> String:
	return ProjectSettings.globalize_path("res://ui") if OS.has_feature("editor") \
			else OS.get_executable_path().get_base_dir().path_join("ui")


func _ready() -> void:
	set_anchors_and_offsets_preset(PRESET_FULL_RECT)
	speak()
	texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR_WITH_MIPMAPS
	load_pictures()
	build_room()
	focus_mode = FOCUS_ALL
	grab_focus()
	var test := OS.get_environment("UMK3_GODOT_CHOICE")   # tests: "legacy", or ULTIMATE after n seconds
	read_legacy()
	if test == "legacy":
		at = LEGACY
	elif test.begins_with("page"):      # "page 0", "page 1 3": that version's menu, on that row
		at = test.get_slice(" ", 1).to_int()
		glide = at
		open_page(at)
		item = test.get_slice(" ", 2).to_int() if test.get_slice_count(" ") > 2 else 0
		if test.contains("in"):         # "page 0 1 in": in that group's rows
			if items(page)[item][0] == "hub":
				mods[page].ask()
			await get_tree().create_timer(3).timeout
			enter(maxi(1, test.get_slice(" ", 4).to_int() if test.get_slice_count(" ") > 4 else 1))
			if test.contains("into"):   # and the row picked
				choose_sub(items(page)[item][3][sub])
			if test.contains("play"):   # and PLAY after it
				await get_tree().create_timer(1).timeout
				item = 0
				choose_item()
		elif test.get_slice_count(" ") > 3:       # and, that many seconds later, picked
			get_tree().create_timer(test.get_slice(" ", 3).to_float()).timeout.connect(choose_item)
	elif test.begins_with("options"):   # "options 6": from second 6 its rows are changed as a player would
		options = true
		if test.contains(" "):
			get_tree().create_timer(test.get_slice(" ", 1).to_float()).timeout.connect(func():
				change(1)
				row = 1
				for i in 7:
					change(1))
	elif test.is_valid_float():
		get_tree().create_timer(test.to_float()).timeout.connect(accept)


# ---------------------------------------------------------------- options

## This screen's own language (choice.ini); at first the game's, else the computer's
func speak() -> void:
	var kept := own_language
	if kept < 0 and FileAccess.file_exists(own_ini):
		kept = 1 if FileAccess.get_file_as_string(own_ini).strip_edges() == "language=ES" else 0
	if kept < 0 and game:
		kept = game.option(0)
	words = TEXT.es if (kept == 1 if kept >= 0 else OS.get_locale_language() == "es") else TEXT.en


const OPTION_KEYS := ["language", "music_volume", "sfx_volume"]

## Row `k` of the options: 0 the language (1 Spanish), 1 and 2 the volumes.
## Each version keeps its own; opened from this screen they are for both.
func option(k: int) -> int:
	if page < 0 and k == 0:
		return int(words == TEXT.es)
	if page == LEGACY:
		var v: String = legacy.get(OPTION_KEYS[k], "")
		return int(words == TEXT.es) if v.is_empty() and k == 0 else 100 if v.is_empty() else int(v == "ES") if k == 0 else v.to_int()
	var now: int = later.get(k, game.option(k) if game else -1)
	return now if now >= 0 else int(words == TEXT.es) if k == 0 else 100


func set_option(k: int, v: int) -> void:
	if page != ULTIMATE:
		legacy[OPTION_KEYS[k]] = ("ES" if v else "EN") if k == 0 else str(v)
		keep_legacy()
	if page != LEGACY:
		if game:
			game.set_option(k, v)
		else:
			later[k] = v                # the game is not there yet (no .ipa)
	if page < 0 and k == 0:
		own_language = v
		var f := FileAccess.open(own_ini, FileAccess.WRITE)
		if f:
			f.store_line("language=ES" if v else "language=EN")
		speak()


## main.gd: the game is there; what was chosen before it was
func take_game(g: RefCounted) -> void:
	if game == g or g == null:
		return
	game = g
	for k in later:
		game.set_option(k, later[k])
	later.clear()


func volume(i: int) -> int:
	return clampi(option(i), 0, 100)


## Row `row` one step to a side: English or Spanish, or ten points of volume
func change(way: int) -> void:
	set_option(row, 1 - option(0) if row == 0 else clampi(roundi(volume(row) / 10.0) * 10 + way * 10, 0, 100))


func show_options(on: bool) -> void:
	if leaving < 0:
		options = on


## Everything LEGACY's page shows, said to its game, which has its own ideas
## of what a switch not named is
func settle_legacy() -> void:
	for s: Array in SWITCHES:
		if not legacy.has(s[0]):
			legacy[s[0]] = s[1] if s[3] else s[2]
	for k in 3:
		legacy[OPTION_KEYS[k]] = legacy.get(OPTION_KEYS[k], ("ES" if words == TEXT.es else "EN") if k == 0 else "100")
	for d in [["width", "1440"], ["height", "960"]]:
		legacy[d[0]] = legacy.get(d[0], d[1])
	keep_legacy()


func keep_legacy() -> void:
	DirAccess.make_dir_recursive_absolute(legacy_ini.get_base_dir())
	var f := FileAccess.open(legacy_ini, FileAccess.WRITE)
	if f:
		for k in legacy:
			f.store_line("%s=%s" % [k, legacy[k]])


# ------------------------------------------------------- a version's menu

func read_legacy() -> void:
	for line in FileAccess.get_file_as_string(legacy_ini).split("\n") if FileAccess.file_exists(legacy_ini) else PackedStringArray():
		var k := line.find("=")
		if k > 0:
			legacy[line.left(k).strip_edges()] = line.substr(k + 1).strip_edges()


## Its rows: [what, name, what it is, its own rows on the other side]
func items(which: int) -> Array:
	var list := [["play", words.play, " ".join(words.about[which]), []]]
	if which == LEGACY:
		for g: Array in [["game", GAME], ["screen", SCREEN], ["graphics", GRAPHICS]]:
			var rows := []
			for s: Array in SWITCHES:
				if s[0] in g[1]:
					var t: Array = s[4] if words == TEXT.es else s[5]
					rows.append(["switch", t[0], t[1], s])
			list.append([g[0], words[g[0]], words["about_" + g[0]], rows])
	var sound := []
	for k in 3:
		sound.append(["option", words.rows[k], words.about_sound, k])
	list.append(["sound", words.sound, words.about_sound, sound])
	if which == LEGACY and mods.has(which):     # in the new one they are kept for later
		var m: Node = mods[which]
		var mine := []
		for d: Dictionary in m.list:
			mine.append(["mod", d.name, d.about if d.about else d.name, d.folder, words.always if d.always else "", d.on, d.cover])
		list.append(["mods", words.mods, words.about_mods if mine else words.no_mods, mine])
		var hub := []
		for d: Dictionary in m.hub:
			var h: String = m.has(d)
			hub.append(["hub", d.name, d.about, d, str(m.percent()) + "%" if m.getting == d.id else {"": words.get, "old": words.update, "here": words.here}[h], h == "here", d.cover])
		var tells: String = words.asking if m.state == "asking" else words.no_hub if m.state == "failed" else words.empty_hub if m.state == "ready" and hub.is_empty() else words.about_hub
		list.append(["hub", words.hub, tells, hub])
	for g: Array in ([] if which == LEGACY else [["extra", ["mkx", "mk1", "apk"]]]) + [["files", ["ipa"]]]:
		var files := []
		for f: String in g[1]:
			var there := has(f)
			files.append(["file", words[f], (words.about_added if there else words.about_add) if f == "ipa" else words["about_" + f] if not there else given_by(f), f,
					(words.ready if there else words.missing) if f == "ipa" else words.found if there else words.optional, there])
		list.append([g[0], words[g[0]], words["about_" + g[0]], files])
	return list


## The fighters a game gives, by name
func given_by(f: String) -> String:
	var who := []
	for d: Dictionary in mods[ULTIMATE].list if mods.has(ULTIMATE) else []:
		if d.from == f:
			var n: String = d.folder.trim_prefix("HD ")
			who.append(NAMED.get(n, n.capitalize()))
	return words.gives + " " + ", ".join(who) + "." if who else words["about_" + f]


func has(f: String) -> bool:
	return has_ipa if f == "ipa" else sources != null and not sources.path(f).is_empty()


func ask_ipa() -> void:
	if progress == null or not progress.busy():
		ipa_wanted.emit()


## A game the HD models come from: looked for, and asked for when it is not there
func ask_source(f: String) -> void:
	wrong = ""
	if f == "apk":
		DisplayServer.file_dialog_show(words.apk, "", "", false, DisplayServer.FILE_DIALOG_MODE_OPEN_FILE, ["*.apk,*.xapk;MK Mobile"],
				func(ok: bool, paths: PackedStringArray, _filter: int):
					if ok and not paths.is_empty() and not sources.take_apk(paths[0]):
						wrong = words.bad_apk)
	elif has(f) or not sources.find(f):
		DisplayServer.file_dialog_show(words[f], sources.path(f), "", false, DisplayServer.FILE_DIALOG_MODE_OPEN_DIR, [],
				func(ok: bool, paths: PackedStringArray, _filter: int):
					if ok and not paths.is_empty() and not sources.take_folder(f, paths[0]):
						wrong = words.bad)


func switched(s: Array) -> bool:
	return legacy[s[0]] == s[1] if legacy.has(s[0]) else s[3]


func open_page(which: int) -> void:
	page = which
	shown = which
	item = 0
	item_glide = 0.0
	inside = false
	if mods.has(which):
		mods[which].refresh()
	if which == ULTIMATE and sources:   # what is installed is found by itself
		for f in ["mkx", "mk1"]:
			if not has(f):
				sources.find(f)


func choose_item() -> void:
	var it: Array = items(page)[item]
	if it[0] != "play":
		if inside:
			choose_sub(it[3][sub])
		else:
			enter(0)
	elif page == LEGACY and not has_legacy:
		refused = 1.0
	elif not has_ipa:
		need = 4.0
		ask_ipa()
	elif page == LEGACY:
		legacy_wanted.emit()
	else:
		leaving = 0.0


func enter(k: int) -> void:
	var it: Array = items(page)[item]
	if it[0] == "hub":
		mods[page].ask()
	if it[3].is_empty():
		return
	if not inside:
		from_row = 0
	inside = true
	sub = k
	sub_glide = k
	wrong = ""


func choose_sub(r: Array) -> void:
	match r[0]:
		"switch":
			var s: Array = r[3]
			legacy[s[0]] = s[2] if switched(s) else s[1]
			keep_legacy()
		"option":
			if r[3] == 0:
				set_option(0, 1 - option(0))
		"mod":
			mods[page].turn(r[3])
		"hub":
			if not r[5]:
				mods[page].take(r[3])
		"file":
			if r[3] == "ipa":
				ask_ipa()
			else:
				ask_source(r[3])


## Left and right in a version's menu: into the group, out of it, or its value
func across(way: int) -> void:
	var it: Array = items(page)[item]
	if not inside:
		if way > 0 and it[0] != "play":
			enter(0)
	elif it[3][sub][0] == "option":
		var k: int = it[3][sub][3]
		set_option(k, 1 - option(0) if k == 0 else clampi(roundi(volume(k) / 10.0) * 10 + way * 10, 0, 100))
	elif way < 0:
		inside = false


func step(way: int) -> void:
	if inside:
		sub = posmod(sub + way, items(page)[item][3].size())
		wrong = ""
	else:
		item = posmod(item + way, items(page).size())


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
		o.position = Vector3(off * (2.5 + 4.5 * smoothstep(0.0, 1.0, paged)), 0, -0.9 * side + 0.15)    # a page has one alone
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
	if options:
		change(way)
		return
	if page >= 0:
		across(way)
		return
	at = clampi(at + way, 0, things.size() - 1)


func accept() -> void:
	if leaving >= 0:
		return
	if options:
		if row == 0:
			change(1)
	elif page >= 0:
		choose_item()
	else:
		open_page(at)


func leave() -> void:
	if options:
		show_options(false)
	elif leaving >= 0:
		return
	elif inside:
		inside = false
	elif page >= 0:
		page = -1
	else:
		quit_wanted.emit()


func _input(e: InputEvent) -> void:
	if OS.has_environment("UMK3_GODOT_DEAF"):     # tests: whoever is at the computer is not playing
		return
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
	elif options and e.is_action_pressed("ui_up"):
		row = posmod(row - 1, 3)
	elif options and e.is_action_pressed("ui_down"):
		row = posmod(row + 1, 3)
	elif page >= 0 and leaving < 0 and e.is_action_pressed("ui_up", true):
		step(-1)
	elif page >= 0 and leaving < 0 and e.is_action_pressed("ui_down", true):
		step(1)
	elif (e is InputEventKey and e.pressed and not e.echo and e.keycode == KEY_O) \
			or (e is InputEventJoypadButton and e.pressed and e.button_index == JOY_BUTTON_Y):
		show_options(not options)
	elif e is InputEventMouseMotion:
		over_spot = spot_at(e.position)
		if over_spot.begins_with("row"):
			row = over_spot.substr(3, 1).to_int()
		elif over_spot.begins_with("item") and not inside:
			item = over_spot.substr(4).to_int()
		elif over_spot.begins_with("sub") and inside:
			sub = over_spot.substr(3, 2).to_int()
		mouse_default_cursor_shape = CURSOR_POINTING_HAND if over_spot else CURSOR_ARROW
		return
	elif inside and e is InputEventMouseButton and e.pressed and e.button_index in [MOUSE_BUTTON_WHEEL_UP, MOUSE_BUTTON_WHEEL_DOWN]:
		sub = clampi(sub + (1 if e.button_index == MOUSE_BUTTON_WHEEL_DOWN else -1), 0, items(page)[item][3].size() - 1)
	elif e is InputEventMouseButton and e.pressed and e.button_index == MOUSE_BUTTON_LEFT:
		pad = false
		var spot := spot_at(e.position)
		if spot.begins_with("row"):     # a row, one of its arrows or a place on its bar
			row = spot.substr(3, 1).to_int()
			var part := spot.substr(4)
			if part.is_valid_int():
				set_option(row, part.to_int() * 10)
			elif part == "<" or part == ">" or row == 0:
				change(-1 if part == "<" else 1)
		elif spot.begins_with("item") and leaving < 0:
			item = spot.substr(4).to_int()
			inside = false
			choose_item()
		elif spot.begins_with("sub") and leaving < 0:
			enter(spot.substr(3, 2).to_int())
			var part := spot.substr(5)
			var it: Array = items(page)[item][3][sub]
			if part.is_valid_int():
				set_option(it[3], part.to_int() * 10)
			else:
				choose_sub(it)
		match spot:
			"options": show_options(true)
			"back": show_options(false)
			"pick": accept()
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
	paged = move_toward(paged, 1.0 if page >= 0 else 0.0, delta * 3.2)
	item_glide = lerpf(item_glide, item, 1 - exp(-delta * 20))
	sub_glide = lerpf(sub_glide, sub, 1 - exp(-delta * 20))
	need = maxf(need - delta, 0)
	opened = move_toward(opened, 1.0 if options else 0.0, delta * 4.5)
	row_glide = lerpf(row_glide, row, 1 - exp(-delta * 18))
	var eye := get_viewport().get_camera_3d()
	if eye:                             # the room makes way for the options
		eye.h_offset = -1.25 * smoothstep(0.0, 1.0, opened) + 0.42 * smoothstep(0.0, 1.0, paged)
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
	if lines[id].get_surface_count():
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


func cap(what: String) -> String:
	return {"pick": "INTRO" if words == TEXT.es else "ENTER", "quit": "ESC", "back": "ESC", "options": "O", "move": ""}[what]


## a key's cap or a pad's button, `h` high from `p`; its width
func key(what: String, p: Vector2, h: float) -> float:
	if pad and what != "move":
		var c := p + Vector2(h * 0.5, h * 0.5)
		draw_circle(c, h * 0.52, Color(0.05, 0.05, 0.055), true, -1, true)
		draw_circle(c, h * 0.46, Color(0.55, 0.53, 0.50), false, h * 0.05, true)
		var tint: Color = {"pick": Color(0.55, 0.85, 0.30), "options": Color(0.98, 0.80, 0.25)}.get(what, Color(0.92, 0.25, 0.20))
		say({"pick": "A", "options": "Y"}.get(what, "B"), c - Vector2(0, h * 0.27), h * 0.54, tint, tint, 1)
		return h
	var label := cap(what)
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

	if paged > 0:
		draw_page(u)
	if opened > 0:
		draw_options(u)

	# the strip along the top
	var strip := maxf(size.x, 1920 * u)
	picture("header", Rect2(mid - strip / 2, 0, strip, 192 * u))
	picture("knot", Rect2(mid - 45 * u, 79 * u, 90 * u, 90 * u))
	picture("emblem", Rect2(34 * u, 8 * u, 104 * u, 104 * u))
	say(words.options if options else words.page if page >= 0 else words.title, Vector2(152 * u, 34 * u), 54 * u, BONE_TOP, BONE_LOW)

	# its hints, right to left; each one can be clicked
	var x := size.x - 30 * u
	for what: String in (["back", "move"] if options else ["back", "pick"] if page >= 0 else ["quit", "options", "pick", "move"]):
		var h := 34 * u
		var off := false
		var kw := h * 1.5 if what == "move" else h if pad else width(cap(what), h * 0.42) + h * 0.55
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
	var a := clear * (1 - smoothstep(0.0, 0.4, leaving)) * (1 - smoothstep(0.0, 0.5, maxf(opened, paged)))
	var low := size.y - 232 * u
	say(NAMES[near], Vector2(mid + (near - glide) * 260 * u, low), 72 * u, fade(BONE_TOP, a), fade(BONE_LOW, a), 1)
	var line: String = words.ultimate if near == ULTIMATE or has_legacy else words.legacy
	var shake := sin(refused * 34) * refused * 13 * u
	var tint := GOLD if near == ULTIMATE or has_legacy else GOLD.lerp(Color(1, 0.30, 0.16), minf(refused * 2, 1)) if refused > 0 else Color(0.62, 0.64, 0.64)
	say(line, Vector2(mid + shake, low + 92 * u), 32 * u, fade(tint.lightened(0.15), a), fade(tint, a), 1)

	for i in 2:
		say(words.about[near][i], Vector2(mid, low + (142 + i * 36) * u), 25 * u, fade(BONE_TOP, a * 0.9), fade(BONE_LOW.lightened(0.25), a * 0.9), 1, 0.12)

	# what a click on the things themselves reaches
	var eye := get_viewport().get_camera_3d()
	if eye and not options and page < 0:
		for i in things.size():
			var c := eye.unproject_position(things[i].global_position + Vector3(0, 0.95 if i == LEGACY else 0.0, 0))
			spots.append([Rect2(c - Vector2(210, 300) * u, Vector2(420, 600) * u), str(i)])

	if leaving > 0.25:                  # out: the room goes dark
		draw_rect(Rect2(Vector2.ZERO, size), Color(0, 0, 0, smoothstep(0.25, 0.6, leaving)))


## The options: a slab of the room's own stone come in from the left, under the
## strip, each row its name and what it is set to. The chosen one is under the
## light, as the versions are.
func draw_options(u: float) -> void:
	var come := smoothstep(0.0, 1.0, opened)
	var w := 900 * u
	var left := (come - 1) * w
	var top := 128 * u                  # behind the strip's torn edge
	if pictures.has("wall"):
		var tile := 1024 * u
		var y := top
		while y < size.y:
			var h := minf(tile, size.y - y)
			var wide := minf(w, tile)
			draw_texture_rect_region(pictures.wall, Rect2(left, y, wide, h), Rect2(0, 0, wide / tile * 1024, h / tile * 1024), Color(0.80, 0.66, 0.57))
			y += h
	var dark := Color(0, 0, 0, 0.55)
	draw_polygon([Vector2(left, top), Vector2(left + w, top), Vector2(left + w, size.y), Vector2(left, size.y)],
			[Color(0, 0, 0, 0.15), dark, dark, Color(0, 0, 0, 0.45)])
	draw_polygon([Vector2(left + w, top), Vector2(left + w + 70 * u, top), Vector2(left + w + 70 * u, size.y), Vector2(left + w, size.y)],
			[Color(0, 0, 0, 0.6), Color(0, 0, 0, 0), Color(0, 0, 0, 0), Color(0, 0, 0, 0.6)])
	for e: Array in [[8.0, 2.5, 0.85], [15.0, 1.5, 0.40]]:       # its edge: the strip's two gold lines
		draw_rect(Rect2(left + w - e[0] * u, top, e[1] * u, size.y - top), Color(GOLD, e[2] * 0.7))

	var first := 268 * u
	var step := 118 * u
	var here := first + row_glide * step
	draw_polygon([Vector2(left, here), Vector2(left + w - 24 * u, here), Vector2(left + w - 24 * u, here + 84 * u), Vector2(left, here + 84 * u)],
			[Color(GOLD, 0.34), Color(GOLD, 0.03), Color(GOLD, 0.03), Color(GOLD, 0.34)])
	draw_rect(Rect2(left, here, 6 * u, 84 * u), EMBER)
	for i in 3:
		var y := first + i * step
		var on := i == row
		var hot := BONE_TOP if on else Color(0.78, 0.74, 0.66)
		var cold := EMBER if on else BONE_LOW
		var r := Rect2(left, y, w - 24 * u, 84 * u)
		say(words.rows[i], Vector2(left + 48 * u, y + 25 * u), 34 * u, hot, cold)
		var end := left + w - 64 * u
		var spots_ := []
		if i == 0:
			var mid := end - 150 * u
			say(TEXT.es.language if option(0) else TEXT.en.language, Vector2(mid, y + 26 * u), 32 * u, hot, cold, 1)
			for s: float in [-1.0, 1.0]:
				var c := Vector2(mid + s * 130 * u, y + 42 * u)
				draw_colored_polygon([c + Vector2(s * 11 * u, 0), c + Vector2(-s * 7 * u, -12 * u), c + Vector2(-s * 7 * u, 12 * u)], Color(EMBER, 1.0 if on else 0.35))
				spots_.append([Rect2(c - Vector2(26, 34) * u, Vector2(52, 68) * u), "row0" + ("<" if s < 0 else ">")])
		else:
			var v := volume(i)
			say(str(v), Vector2(end - width(str(v), 30 * u), y + 27 * u), 30 * u, hot, cold)
			var x0 := end - 366 * u
			for n in 10:                # ten slanted strokes, as the strip's edge is cut
				var x := x0 + n * 28 * u
				var full := v >= (n + 1) * 10 - 5
				var hgt := 30 * u
				var p := PackedVector2Array([Vector2(x + 7 * u, y + 27 * u), Vector2(x + 25 * u, y + 27 * u), Vector2(x + 18 * u, y + 27 * u + hgt), Vector2(x, y + 27 * u + hgt)])
				if full:
					draw_polygon(p, [EMBER, EMBER, GOLD.darkened(0.25), GOLD.darkened(0.25)] if on else [BONE_LOW, BONE_LOW, BONE_LOW.darkened(0.35), BONE_LOW.darkened(0.35)])
				else:
					draw_colored_polygon(p, Color(0, 0, 0, 0.55))
				spots_.append([Rect2(x, y + 10 * u, 28 * u, 64 * u), "row%d%d" % [i, n + 1]])
			spots_.append([Rect2(x0 - 44 * u, y + 10 * u, 44 * u, 64 * u), "row%d0" % i])
		if options:
			spots.append_array(spots_)
			spots.append([r, "row%d" % i])
		if i < 2:
			draw_rect(Rect2(left + 48 * u, y + 101 * u, w - 112 * u, 1.5 * u), Color(GOLD, 0.16))


func wrapped(text: String, h: float, wide: float) -> Array:
	var out := []
	var line := ""
	for word in text.split(" "):
		var more := word if line.is_empty() else line + " " + word
		if width(more, h, 0.12) > wide and not line.is_empty():
			out.append(line)
			line = word
		else:
			line = more
	out.append(line)
	return out


## A version's own menu: a few groups on the left, the version itself beside
## them, and on the other side what the group under the light holds.
func draw_page(u: float) -> void:
	var come := smoothstep(0.0, 1.0, paged)
	var a := come * (1 - smoothstep(0.0, 0.4, leaving)) * (1 - smoothstep(0.0, 0.6, opened))
	var list := items(shown)
	var top := 150 * u
	var wide := 470 * u
	var left := (come - 1) * 90 * u
	var col := size.x - 800 * u
	var veil := Color(0.02, 0.016, 0.014, 0.88 * a)
	draw_polygon([Vector2(0, top), Vector2(wide, top), Vector2(wide, size.y), Vector2(0, size.y)], [veil, fade(veil, 0.6), fade(veil, 0.6), veil])
	draw_polygon([Vector2(wide, top), Vector2(wide + 90 * u, top), Vector2(wide + 90 * u, size.y), Vector2(wide, size.y)],
			[fade(veil, 0.6), fade(veil, 0), fade(veil, 0), fade(veil, 0.6)])
	draw_polygon([Vector2(col - 190 * u, top), Vector2(col, top), Vector2(col, size.y), Vector2(col - 190 * u, size.y)],
			[fade(veil, 0), fade(veil, 0.8), fade(veil, 0.8), fade(veil, 0)])
	draw_polygon([Vector2(col, top), Vector2(size.x, top), Vector2(size.x, size.y), Vector2(col, size.y)], [fade(veil, 0.8), veil, veil, fade(veil, 0.8)])
	draw_rect(Rect2(wide, top, 1.5 * u, size.y - top), Color(GOLD, 0.45 * a))

	var step_ := 92 * u
	var first := (262 if list.size() < 7 else 206) * u
	glow_row(Rect2(0, first + item_glide * step_, wide, 72 * u), a * (0.45 if inside else 1.0), u)
	for i in list.size():
		var it: Array = list[i]
		var y := first + i * step_
		var on := i == item
		var k := a * (0.45 if it[0] == "play" and shown == LEGACY and not has_legacy else 1.0)
		say(it[1], Vector2(left + 48 * u, y + 17 * u), 38 * u, fade(BONE_TOP if on else Color(0.80, 0.76, 0.68), k), fade(EMBER if on else BONE_LOW, k))
		if it[0] != "play":
			arrow(Vector2(wide - 40 * u, y + 36 * u), 1, fade(EMBER, k * (1.0 if on else 0.3)), u)
		if i < list.size() - 1:
			draw_rect(Rect2(left + 48 * u, y + 81 * u, wide - 96 * u, 1.5 * u), Color(GOLD, 0.14 * a))
		if page >= 0 and not options and leaving < 0:
			spots.append([Rect2(0, y, wide, step_), "item%d" % i])

	var it: Array = list[mini(item, list.size() - 1)]
	var w := 730 * u
	var x := col + (1 - come) * 90 * u
	if it[0] == "play":
		about_version(x, w, a, u)
	else:
		draw_group(it, x, w, a, u)


func glow_row(r: Rect2, a: float, u: float) -> void:
	draw_polygon([r.position, Vector2(r.end.x, r.position.y), r.end, Vector2(r.position.x, r.end.y)],
			[Color(GOLD, 0.36 * a), Color(GOLD, 0.02 * a), Color(GOLD, 0.02 * a), Color(GOLD, 0.36 * a)])
	draw_rect(Rect2(r.position, Vector2(6 * u, r.size.y)), fade(EMBER, a))


func arrow(c: Vector2, s: float, colour: Color, u: float) -> void:
	if colour.a > 0.01:
		draw_colored_polygon([c + Vector2(s * 10 * u, 0), c + Vector2(-s * 7 * u, -11 * u), c + Vector2(-s * 7 * u, 11 * u)], colour)


func about_version(x: float, w: float, a: float, u: float) -> void:
	var y := 262 * u
	for line: String in ["Ultimate", "Mortal Kombat 3"] + (["iOS Legacy"] if shown == LEGACY else []):
		say(line, Vector2(x, y), 62 * u, fade(BONE_TOP, a), fade(BONE_LOW, a))
		y += 74 * u
	var state: String = words.ultimate if shown == ULTIMATE or has_legacy else words.legacy
	var tint := GOLD if shown == ULTIMATE or has_legacy else GOLD.lerp(Color(1, 0.30, 0.16), minf(refused * 2, 1)) if refused > 0 else Color(0.66, 0.68, 0.68)
	if (shown == ULTIMATE or has_legacy) and not has_ipa:
		state = words.need
		tint = Color(1, 0.42, 0.22) if need > 0 else GOLD
	say(state, Vector2(x + sin(refused * 34) * refused * 13 * u, y + 12 * u), 30 * u, fade(tint, a), fade(tint, a))
	y += 74 * u
	draw_rect(Rect2(x, y, w, 1.5 * u), Color(GOLD, 0.4 * a))
	y = tell(" ".join(words.about[shown]), x, y + 34 * u, w, a, u)
	tell_progress(x, y + 26 * u, w, a, u)


func tell(text: String, x: float, y: float, w: float, a: float, u: float) -> float:
	for line: String in wrapped(text, 30 * u, w):
		say(line, Vector2(x, y), 30 * u, fade(BONE_TOP, a), fade(BONE_LOW.lightened(0.3), a), 0, 0.12)
		y += 44 * u
	return y


func tell_progress(x: float, y: float, w: float, a: float, u: float) -> void:
	if progress == null or not progress.telling():
		return
	for line: String in progress.status.text.split("\n"):
		for l: String in wrapped(line, 27 * u, w):
			var c: Color = Color(1, 0.45, 0.30) if progress.failed else EMBER
			say(l, Vector2(x, y), 27 * u, fade(c, a), fade(c, a))
			y += 38 * u
	if progress.busy():
		draw_rect(Rect2(x, y + 8 * u, w, 10 * u), Color(0, 0, 0, 0.6 * a))
		draw_rect(Rect2(x, y + 8 * u, w * progress.bar.value / 100.0, 10 * u), fade(GOLD, a))


## The group's own rows, and under them what the one under the light does
func draw_group(g: Array, x: float, w: float, a: float, u: float) -> void:
	say(g[1], Vector2(x, 232 * u), 52 * u, fade(EMBER, a), fade(GOLD, a))
	draw_rect(Rect2(x, 306 * u, w, 1.5 * u), Color(GOLD, 0.4 * a))
	var rows: Array = g[3]
	var step_ := 78 * u
	var first := 332 * u
	var seen := mini(rows.size(), SEEN)
	sub = clampi(sub, 0, maxi(rows.size() - 1, 0))
	from_row = clampi(from_row, maxi(sub - SEEN + 1, 0), sub) if inside else 0
	if inside:
		glow_row(Rect2(x - 24 * u, first + clampf(sub_glide - from_row, 0, SEEN - 1) * step_, w + 24 * u, 64 * u), a, u)
	for i in range(from_row, from_row + seen):
		var r: Array = rows[i]
		var y := first + (i - from_row) * step_
		var on := inside and i == sub
		var k := a * (1.0 if inside else 0.72)
		var hot := fade(BONE_TOP if on else Color(0.84, 0.80, 0.72), k)
		var low := fade(EMBER if on else BONE_LOW, k)
		var end := x + w - 18 * u
		var reach := []
		say(short(r[1], 32 * u, w - 230 * u if r[0] in ["mod", "hub"] else w), Vector2(x + 6 * u, y + 16 * u), 32 * u, hot, low)
		match r[0]:
			"switch", "mod" when r[0] == "switch" or r[4].is_empty():
				var b := Rect2(end - 32 * u, y + 16 * u, 32 * u, 32 * u)
				draw_rect(b, Color(0, 0, 0, 0.6 * k))
				draw_rect(b, low, false, 2 * u)
				if switched(r[3]) if r[0] == "switch" else r[5]:
					draw_polyline([b.position + Vector2(6, 16) * u, b.position + Vector2(13, 25) * u, b.position + Vector2(27, 6) * u], fade(EMBER, k), 5 * u, true)
			"file", "hub", "mod":
				var c := fade(EMBER if r[5] else Color(0.70, 0.66, 0.60), k)
				say(r[4], Vector2(end - width(r[4], 28 * u), y + 18 * u), 28 * u, c, c)
			"option":
				if r[3] == 0:
					var mid := end - 130 * u
					say(TEXT.es.language if option(0) else TEXT.en.language, Vector2(mid, y + 17 * u), 30 * u, hot, low, 1)
					for s: float in [-1.0, 1.0]:
						arrow(Vector2(mid + s * 118 * u, y + 32 * u), s, fade(EMBER, k * (1.0 if on else 0.3)), u)
				else:
					var v := volume(r[3])
					say(str(v), Vector2(end - width(str(v), 28 * u), y + 18 * u), 28 * u, hot, low)
					var x0 := end - 322 * u
					strokes(Vector2(x0, y + 18 * u), v, on, k, u)
					for n in 10:
						reach.append([Rect2(x0 + n * 25 * u, y, 25 * u, 64 * u), "sub%02d%d" % [i, n + 1]])
					reach.append([Rect2(x0 - 36 * u, y, 36 * u, 64 * u), "sub%02d0" % i])
		if page >= 0 and not options and leaving < 0:
			spots.append_array(reach)
			spots.append([Rect2(x - 24 * u, y, w + 24 * u, step_), "sub%02d" % i])
		if i < from_row + seen - 1:
			draw_rect(Rect2(x, y + 70 * u, w, 1.5 * u), Color(GOLD, 0.12 * a))
	if rows.size() > SEEN:              # where in the list this is
		var long := SEEN * step_ - 14 * u
		draw_rect(Rect2(x + w + 12 * u, first, 4 * u, long), Color(0, 0, 0, 0.6 * a))
		draw_rect(Rect2(x + w + 12 * u, first + long * from_row / rows.size(), 4 * u, long * SEEN / rows.size()), fade(GOLD, a))
	var y := first + seen * step_ + 14 * u
	draw_rect(Rect2(x, y, w, 1.5 * u), Color(GOLD, 0.4 * a))
	var cover: Texture2D = rows[sub][6] if inside and rows[sub].size() > 6 else null
	var beside := 0.0
	if cover:
		var k := minf(250 * u / cover.get_width(), 230 * u / cover.get_height())
		var c := Rect2(Vector2(x, y + 30 * u), cover.get_size() * k)
		draw_texture_rect(cover, c, false, Color(1, 1, 1, a))
		draw_rect(c, Color(GOLD, 0.5 * a), false, 1.5 * u)
		beside = c.size.x + 28 * u
	y = tell(rows[sub][2] if inside else g[2], x + beside, y + 30 * u, w - beside, a, u)
	if g[0] in ["mods", "hub"]:
		var m: Node = mods[shown]
		var note: String = words.bad_get if m.error and g[0] == "hub" else ""
		if note:
			var tint := Color(1, 0.45, 0.30) if m.error and g[0] == "hub" else EMBER
			for line: String in wrapped(note, 26 * u, w - beside):
				say(line, Vector2(x + beside, y + 12 * u), 26 * u, fade(tint, a), fade(tint, a))
				y += 36 * u
	if g[0] == "extra" and sources and game and sources.all() != sources.given:
		say(words.restart, Vector2(x, y + 12 * u), 26 * u, fade(EMBER, a), fade(EMBER, a))
		y += 40 * u
	if not wrong.is_empty() and g[0] in ["files", "extra"]:
		say(wrong, Vector2(x, y + 14 * u), 28 * u, fade(Color(1, 0.45, 0.30), a), fade(Color(1, 0.45, 0.30), a))
	elif g[0] == "files":
		tell_progress(x, y + 20 * u, w, a, u)


## A volume: ten slanted strokes, as the strip's edge is cut
func strokes(p: Vector2, v: int, on: bool, a: float, u: float) -> void:
	for n in 10:
		var q := p + Vector2(n * 25 * u, 0)
		var pts := PackedVector2Array([q + Vector2(6, 0) * u, q + Vector2(22, 0) * u, q + Vector2(16, 28) * u, q + Vector2(0, 28) * u])
		if v >= (n + 1) * 10 - 5:
			var c := EMBER if on else BONE_LOW
			draw_polygon(pts, [fade(c, a), fade(c, a), fade(c.darkened(0.35), a), fade(c.darkened(0.35), a)])
		else:
			draw_colored_polygon(pts, Color(0, 0, 0, 0.55 * a))


## Cut to fit, with an ellipsis
func short(text: String, h: float, wide: float) -> String:
	if width(text, h) <= wide:
		return text
	while text.length() > 1 and width(text + "...", h) > wide:
		text = text.left(-1)
	return text.strip_edges() + "..."
