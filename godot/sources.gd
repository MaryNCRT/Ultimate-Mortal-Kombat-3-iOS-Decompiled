extends RefCounted
## The files a version needs of the player's: where their Mortal Kombat X,
## Mortal Kombat 1 and Mortal Kombat 11 are installed, and their MK Mobile
## file. The HD models come from them. Only their places are kept (sources.ini); nothing of them is
## copied or sent anywhere.

const GAMES := {
	"mkx": {"folders": ["MK10"], "inside": "Asset"},
	"mk1": {"folders": ["Mortal Kombat 1", "MK12"], "inside": "MK12/Content/Paks"},
	"mk11": {"folders": ["Mortal Kombat 11"], "inside": "Asset"},
}

var file := ""
var given := ""                         # what the game started with (main.gd)
var kept := {}                          # what -> its folder or file


func _init(where: String) -> void:
	file = where
	for line in FileAccess.get_file_as_string(file).split("\n") if FileAccess.file_exists(file) else PackedStringArray():
		var k := line.find("=")
		if k > 0:
			kept[line.left(k)] = line.substr(k + 1).strip_edges()


func path(what: String) -> String:
	var p: String = kept.get(what, "")
	if p.is_empty():
		return ""
	return p if (FileAccess.file_exists(p) if what == "apk" else good(what, p)) else ""


## What is there now, for the game (UMK3_HD_SOURCES) and to tell a change
func all() -> String:
	return ",".join(["mkx", "mk1", "mk11", "apk"].filter(func(w): return not path(w).is_empty()))


## Before the game starts: what is installed, or beside it, is found by itself
func look(beside: Array) -> void:
	for w in GAMES:
		if path(w).is_empty():
			find(w)
	for d: String in beside:
		if path("apk").is_empty() and DirAccess.dir_exists_absolute(d):
			for f in DirAccess.get_files_at(d):
				if f.get_extension().to_lower() in ["apk", "xapk"] and take_apk(d.path_join(f)):
					break


func good(what: String, dir: String) -> bool:
	return DirAccess.dir_exists_absolute(dir.path_join(GAMES[what].inside))


func keep(what: String, p: String) -> void:
	kept[what] = p
	var f := FileAccess.open(file, FileAccess.WRITE)
	if f:
		for k in kept:
			f.store_line("%s=%s" % [k, kept[k]])


## Steam's libraries, as Steam itself lists them, and the usual folders
static func libraries() -> Array:
	var out := []
	for i in DirAccess.get_drive_count():
		var d := DirAccess.get_drive_name(i)
		for s in ["/SteamLibrary", "/Program Files (x86)/Steam", "/Steam", "/Games/SteamLibrary"]:
			if DirAccess.dir_exists_absolute(d + s + "/steamapps"):
				out.append(d + s)
	for d: String in out.duplicate():
		var list := d.path_join("steamapps/libraryfolders.vdf")
		if FileAccess.file_exists(list):
			for line in FileAccess.get_file_as_string(list).split("\n"):
				if line.strip_edges().begins_with("\"path\""):
					var p := line.get_slice("\"", 3).replace("\\\\", "/")
					if not out.has(p):
						out.append(p)
	return out


## Looks for an installed game; true when it is there
func find(what: String) -> bool:
	for l: String in libraries():
		for f: String in GAMES[what].folders:
			if good(what, l.path_join("steamapps/common").path_join(f)):
				keep(what, l.path_join("steamapps/common").path_join(f))
				return true
	return false


## A folder the player chose: the game's own, or one above or below it
func take_folder(what: String, dir: String) -> bool:
	var tries := [dir, dir.get_base_dir(), dir.get_base_dir().get_base_dir(), dir.get_base_dir().get_base_dir().get_base_dir()]
	for f: String in GAMES[what].folders:
		tries.append(dir.path_join(f))
	for d: String in tries:
		if good(what, d):
			keep(what, d)
			return true
	return false


## MK Mobile's file, .apk or .xapk: known by the name in its manifest
func take_apk(p: String) -> bool:
	var zip := ZIPReader.new()
	if zip.open(p) != OK:
		return false
	var ours := false
	for n in ["manifest.json", "AndroidManifest.xml"]:
		if zip.file_exists(n):
			var b := zip.read_file(n)
			ours = ours or has_text(b, "com.wb.goog.mkx")
	zip.close()
	if ours:
		keep("apk", p)
	return ours


## The text in the bytes, one or two bytes a letter
static func has_text(b: PackedByteArray, text: String) -> bool:
	return b.hex_encode().contains(text.to_ascii_buffer().hex_encode()) \
			or b.hex_encode().contains(text.to_utf16_buffer().hex_encode())
