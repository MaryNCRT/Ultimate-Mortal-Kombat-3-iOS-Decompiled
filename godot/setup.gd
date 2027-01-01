extends Control
## The first screen: the player's own .ipa, once.
##
## The library holds nothing of the game (tables.js). What it needs is taken
## here from the .ipa into the game folder: res/, and the iOS binary as
## UMK3.ios, whose tables the library reads at each start. Nothing is compiled.
## After that the game opens straight away.

signal ready_to_play(dir: String)

const READERS := 4
const MARK := "godot-setup.txt"         # written last: the folder is whole

const TEXT := {
	"es": {
		"lead": "Elige tu archivo .ipa de Ultimate Mortal Kombat 3 (versión 1.2.59).\nSolo hace falta la primera vez. También puedes soltarlo sobre esta ventana.",
		"pick": "ELEGIR .IPA", "have": "YA TENGO EL JUEGO INSTALADO", "quit": "SALIR",
		"have_title": "Carpeta del juego (la que contiene res)",
		"reading": "Leyendo el .ipa", "files": "Preparando el juego: %d de %d archivos",
		"extras": "Copiando texturas e iluminación", "done": "Listo", "opening": "Abriendo el juego…", "colours": "Creando los colores de los personajes",
		"e_zip": "No se pudo abrir ese archivo. ¿Es un .ipa completo?",
		"e_app": "Ese .ipa no es de Ultimate Mortal Kombat 3.",
		"e_version": "Ese .ipa es de otra versión del juego. Hace falta la 1.2.59.",
		"e_crypt": "Ese .ipa está cifrado por la App Store. Hace falta una copia descifrada.",
		"e_write": "No se pudo escribir en:\n%s",
		"e_folder": "Esa carpeta no contiene el juego (falta res/Info.plist).",
		"need_ipa": "Carpeta encontrada. Elige ahora el .ipa con el que se instaló.",
	},
	"en": {
		"lead": "Choose your Ultimate Mortal Kombat 3 .ipa file (version 1.2.59).\nOnly needed the first time. You can also drop it on this window.",
		"pick": "CHOOSE .IPA", "have": "I ALREADY HAVE THE GAME INSTALLED", "quit": "QUIT",
		"have_title": "The game's folder (the one with res in it)",
		"reading": "Reading the .ipa", "files": "Preparing the game: %d of %d files",
		"extras": "Copying textures and lighting", "done": "Done", "opening": "Opening the game…", "colours": "Making the fighters' colours",
		"e_zip": "That file could not be opened. Is it a complete .ipa?",
		"e_app": "That .ipa is not Ultimate Mortal Kombat 3.",
		"e_version": "That .ipa is another version of the game. 1.2.59 is needed.",
		"e_crypt": "That .ipa is encrypted by the App Store. A decrypted copy is needed.",
		"e_write": "Could not write to:\n%s",
		"e_folder": "That folder does not hold the game (res/Info.plist is missing).",
		"need_ipa": "Folder found. Now choose the .ipa it was installed from.",
	},
}

@onready var lead: Label = %Lead
@onready var status: Label = %Status
@onready var bar: ProgressBar = %Bar
@onready var pick: Button = %Pick
@onready var have: Button = %Have
@onready var leave: Button = %Leave

var dir := ""                           # where the game goes
var words: Dictionary
var worker: Thread
var counter: RefCounted = ClassDB.instantiate("UMK3Game")
var waiting := false                    # only the game's opening, nothing asked
var total := 0                          # files being taken out, else 0
var failed := false                     # what is said is an error
var quiet := false                      # it works behind the choice of version, which tells what it says (choice.gd)


func busy() -> bool:
	return worker != null


func telling() -> bool:
	return not status.text.is_empty()


static func is_ready_folder(d: String) -> bool:
	return FileAccess.file_exists(d.path_join(MARK)) \
			and FileAccess.file_exists(d.path_join("UMK3.ios")) \
			and FileAccess.file_exists(d.path_join("res/Info.plist"))


func _ready() -> void:
	words = TEXT["es" if OS.get_locale_language() == "es" else "en"]
	lead.text = words.lead
	pick.text = words.pick
	have.text = words.have
	leave.text = words.quit
	bar.visible = false
	status.text = ""
	pick.pressed.connect(ask_ipa)
	have.pressed.connect(ask_folder)
	leave.pressed.connect(func(): get_tree().quit())
	if waiting:
		return
	get_window().files_dropped.connect(on_drop)
	if not quiet:
		pick.grab_focus()
	var test := OS.get_environment("UMK3_GODOT_IPA")      # tests: no dialog
	if not test.is_empty():
		take(test)


func on_drop(files: PackedStringArray) -> void:
	if worker == null and not files.is_empty():
		take(files[0])


func ask_ipa() -> void:
	DisplayServer.file_dialog_show(words.pick, "", "", false,
			DisplayServer.FILE_DIALOG_MODE_OPEN_FILE, ["*.ipa;iOS App"],
			func(ok: bool, paths: PackedStringArray, _filter: int):
				if ok and not paths.is_empty():
					take(paths[0]))


## A folder the launcher made: its mods, profile and settings stay in use.
func ask_folder() -> void:
	DisplayServer.file_dialog_show(words.have_title, "", "", false,
			DisplayServer.FILE_DIALOG_MODE_OPEN_DIR, [],
			func(ok: bool, paths: PackedStringArray, _filter: int):
				if ok and not paths.is_empty():
					take_folder(paths[0]))


func take_folder(d: String) -> void:
	if not FileAccess.file_exists(d.path_join("res/Info.plist")):
		return say(words.e_folder, true)
	dir = d
	for line in FileAccess.get_file_as_string(d.path_join("umk3.ini")).split("\n"):
		if line.begins_with("ipa="):
			var ipa := line.substr(4).strip_edges()
			if FileAccess.file_exists(ipa):
				return take(ipa)
	say(words.need_ipa)


func take(ipa: String) -> void:
	for b in [pick, have]:
		b.disabled = true
	bar.visible = true
	bar.value = 0
	say(words.reading)
	worker = Thread.new()
	worker.start(work.bind(ipa))


func first_start(colours: bool) -> void:
	for b in [lead, pick, have, leave, bar]:
		b.visible = false
	say(words.colours if colours else words.opening)


func say(text: String, bad := false) -> void:
	status.text = text
	failed = bad
	status.modulate = Color(1, 0.45, 0.35) if bad else Color.WHITE


func progress(text: String, part: float) -> void:
	say(text)
	bar.value = part * 100.0


func _process(_delta: float) -> void:
	if total > 0:
		var n: int = counter.unzipped()
		progress(words.files % [n, total], 0.95 * n / total)


func finished(error: String) -> void:
	worker.wait_to_finish()
	worker = null
	if error.is_empty():
		progress(words.done, 1.0)
		ready_to_play.emit(dir)
		return
	for b in [pick, have]:
		b.disabled = false
	bar.visible = false
	say(error, true)
	if not quiet:
		pick.grab_focus()


# ------------------------------------------------------------- on a thread

func work(ipa: String) -> void:
	var error := unpack(ipa)
	finished.call_deferred(error)


func unpack(ipa: String) -> String:
	var zip := ZIPReader.new()
	if zip.open(ipa) != OK:
		return words.e_zip
	var names := zip.get_files()
	var app := ""
	for n in names:
		if n.begins_with("Payload/") and n.ends_with(".app/UMK3") and n.count("/") == 2:
			app = n.get_base_dir() + "/"
			break
	if app.is_empty():
		return words.e_app

	# the binary under another name until it is known to be the right one
	DirAccess.make_dir_recursive_absolute(dir)
	var trial := dir.path_join("UMK3.ios.new")
	if not write(trial, zip.read_file(app + "UMK3")):
		return words.e_write % dir
	match int(ClassDB.instantiate("UMK3Game").check(trial)):
		0: pass
		3:
			DirAccess.remove_absolute(trial)
			return words.e_crypt
		_:
			DirAccess.remove_absolute(trial)
			return words.e_version

	var todo := 0
	for n in names:
		if not n.ends_with("/") and (n.begins_with(app + "res/") or n == app + "Info.plist"):
			todo += 1
	zip.close()
	var began := Time.get_ticks_msec()
	total = todo
	var keep := int(FileAccess.file_exists(dir.path_join("umk3.ini")))     # a folder in use
	var results := []
	results.resize(READERS)
	var readers: Array[Thread] = []
	for k in READERS:
		var t := Thread.new()
		t.start(func(): return ClassDB.instantiate("UMK3Game").unzip(ipa, app, dir.path_join("res"), k, READERS, keep))
		readers.append(t)
	for k in READERS:
		results[k] = readers[k].wait_to_finish()
	total = 0
	if results.has(-2):
		return words.e_write % dir.path_join("res")
	if results.has(-1):
		return words.e_zip
	print("setup: %d files in %d ms" % [todo, Time.get_ticks_msec() - began])

	progress.call_deferred(words.extras, 0.95)
	for extra in extras():
		copy_missing(extra[0], dir.path_join(extra[1]))
	if DirAccess.rename_absolute(trial, dir.path_join("UMK3.ios")) != OK:
		return words.e_write % dir
	var ini := dir.path_join("umk3.ini")
	if not FileAccess.file_exists(ini):
		write(ini, "width=1280\nheight=720\nfullscreen=0\naspect=16:9\nhide_controls=1\nlanguage=\n".to_ascii_buffer())
	if not write(dir.path_join(MARK), "1\n".to_ascii_buffer()):
		return words.e_write % dir
	return ""


## What comes with the port, not with the .ipa: beside the exported game, or
## in the repository.
func extras() -> Array:
	var from := OS.get_executable_path().get_base_dir().path_join("extras")
	if OS.has_feature("editor"):
		from = ProjectSettings.globalize_path("res://").path_join("../launcher").simplify_path()
	var bin := ProjectSettings.globalize_path("res://bin") if OS.has_feature("editor") \
			else OS.get_executable_path().get_base_dir()
	return [
		[from.path_join("lighting"), "lighting"],
		[bin.path_join("EOSSDK-Win64-Shipping.dll"), "EOSSDK-Win64-Shipping.dll"],
		[bin.path_join("eos.ini"), "eos.ini"],
	]


func copy_missing(from: String, to: String) -> void:
	if FileAccess.file_exists(from):
		if not FileAccess.file_exists(to):
			DirAccess.make_dir_recursive_absolute(to.get_base_dir())
			DirAccess.copy_absolute(from, to)
		return
	for f in DirAccess.get_files_at(from):
		copy_missing(from.path_join(f), to.path_join(f))
	for d in DirAccess.get_directories_at(from):
		copy_missing(from.path_join(d), to.path_join(d))


func write(path: String, bytes: PackedByteArray) -> bool:
	var f := FileAccess.open(path, FileAccess.WRITE)
	if f == null:
		return false
	f.store_buffer(bytes)
	return f.get_error() == OK


func _exit_tree() -> void:
	if worker != null:
		worker.wait_to_finish()
