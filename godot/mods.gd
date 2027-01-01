extends Node
## A version's mods: the ones in its mods folder, on or off (mods.ini, as the
## launcher's MOD MANAGER and src/runtime/mods.c read it), and the MOD HUB's
## catalogue, as launcher/app/lib/hub.js reads it. Only mods published as
## releases of the hub's repository are taken, and only when their SHA-256 is
## the one the index gives.

const REPO := "MaryNCRT/UMK3-IOS-Mod-Hub"
const SOURCES := ["https://raw.githubusercontent.com/" + REPO + "/main/", "https://cdn.jsdelivr.net/gh/" + REPO + "@main/"]
const RELEASES := "https://github.com/" + REPO + "/releases/download/"

var dir := ""                           # the version's mods folder
var plain := false                      # LEGACY: no HD skins of other games
var list := []                          # {folder, name, about, on, always, cover}
var hub := []                           # {id, folder, name, about, version, url, size, sha256, thumb, cover}
var state := ""                         # "", "asking", "ready", "failed"
var changed := false                    # what is on is not what the game started with
var getting := ""                       # the id of the one coming down
var error := false                      # the last one did not come down
var request: HTTPRequest
var adding := false                     # mods are being taken out of a file of the player's
var add_said := ""                      # how that went: "", "bad", or the names of what came


## The hub's own address, or a catalogue on this computer (tests)
func test_hub() -> String:
	var t := OS.get_environment("UMK3_GODOT_HUB")
	return t if t.begins_with("http://127.0.0.1:") else ""


static func ini(path: String) -> Dictionary:
	var out := {}
	if FileAccess.file_exists(path):
		for line in FileAccess.get_file_as_string(path).split("\n"):
			var k := line.find("=")
			if k > 0 and not line.strip_edges().begins_with(";"):
				out[line.left(k).strip_edges().to_lower()] = line.substr(k + 1).strip_edges()
	return out


static func safe(n: String) -> bool:
	return not n.is_empty() and n.length() <= 100 and not n.begins_with(".") and not n.contains("..") and n.is_valid_filename()


static func other_game(n: String) -> bool:
	return n.to_upper().contains("MKX") or n.to_upper().begins_with("HD ")


static func picture(path: String) -> Texture2D:
	for n in ["cover.png", "cover.jpg", "preview.png", "preview.jpg"]:
		if FileAccess.file_exists(path.path_join(n)):
			var i := Image.load_from_file(path.path_join(n))
			if i:
				return small(i)
	return null


static func small(i: Image) -> Texture2D:
	var k := minf(1.0, 520.0 / maxi(i.get_width(), i.get_height()))
	if k < 1:
		i.resize(maxi(1, int(i.get_width() * k)), maxi(1, int(i.get_height() * k)), Image.INTERPOLATE_LANCZOS)
	return ImageTexture.create_from_image(i)


func ini_lines() -> PackedStringArray:
	var p := dir.path_join("mods.ini")
	return FileAccess.get_file_as_string(p).replace("\r", "").split("\n", false) if FileAccess.file_exists(p) else PackedStringArray()


func keep_lines(lines: PackedStringArray) -> bool:
	DirAccess.make_dir_recursive_absolute(dir)
	var f := FileAccess.open(dir.path_join("mods.ini"), FileAccess.WRITE)
	if f == null:
		return false
	f.store_string("\n".join(lines) + "\n")
	return true


## What is in the folder: mods.ini's order, then the ones it does not name (on)
func refresh() -> void:
	var before := {}
	for m in list:
		before[m.folder] = m
	list = []
	var there := DirAccess.get_directories_at(dir) if DirAccess.dir_exists_absolute(dir) else PackedStringArray()
	var order := []
	for line in ini_lines():
		for w in ["on", "off"]:
			if line.begins_with(w + "="):
				order.append([line.substr(w.length() + 1).strip_edges(), w == "on"])
	for n in there:
		if safe(n) and not order.any(func(o): return o[0] == n):
			order.append([n, true])
	for o in order:
		if not there.has(o[0]) or list.any(func(m): return m.folder == o[0]):
			continue
		var i := ini(dir.path_join(o[0]).path_join("mod.ini"))
		if plain and (i.get("hd", "") == "1" or other_game(o[0])):
			continue
		list.append({"folder": o[0], "name": i.get("name", o[0]), "about": i.get("description", ""), "version": i.get("version", ""),
				"on": o[1] or i.get("essential", "") == "1", "always": i.get("essential", "") == "1",
				"from": i.get("from", "") if i.get("hd", "") == "1" else "", "cover": before[o[0]].cover if before.has(o[0]) else picture(dir.path_join(o[0]))})


func turn(folder: String) -> void:
	for m in list:
		if m.folder == folder and not m.always:
			var lines := ini_lines()
			var found := false
			for i in lines.size():
				for w in ["on=", "off="]:
					if lines[i].begins_with(w) and lines[i].substr(w.length()).strip_edges() == folder:
						lines[i] = ("off=" if m.on else "on=") + folder
						found = true
						break
			if not found:
				lines.append(("off=" if m.on else "on=") + folder)
			if keep_lines(lines):
				m.on = not m.on
				changed = true


# ------------------------------------------------------------ the catalogue

func fetch(url: String, to := "") -> PackedByteArray:
	request = HTTPRequest.new()
	request.use_threads = true
	request.timeout = 0.0 if to else 8.0
	request.download_file = to
	add_child(request)
	var out := PackedByteArray()
	if request.request(url, ["User-Agent: UMK3-Launcher"]) == OK:
		var r: Array = await request.request_completed
		if r[0] == HTTPRequest.RESULT_SUCCESS and r[1] == 200:
			out = r[3] if to.is_empty() else PackedByteArray([1])
	request.queue_free()
	request = null
	return out


func fetch_file(rel: String) -> PackedByteArray:
	for s: String in ([test_hub()] if test_hub() else SOURCES):
		var b := await fetch(s + rel.uri_encode().replace("%2F", "/"))
		if not b.is_empty():
			return b
	return PackedByteArray()


func ask() -> void:
	if state == "asking" or state == "ready" or getting:
		return
	state = "asking"
	var text := (await fetch_file("index.json")).get_string_from_utf8()
	var j = JSON.parse_string(text) if text else null
	if not (j is Dictionary and j.get("mods") is Array):
		state = "failed"
		return
	hub = []
	var id_ok := RegEx.create_from_string("^[a-z0-9][a-z0-9-]*$")
	var sum_ok := RegEx.create_from_string("^[0-9a-f]{64}$")
	for m in j.mods:
		if not m is Dictionary:
			continue
		var e := {"id": str(m.get("id", "")).to_lower(), "folder": str(m.get("folder", m.get("name", ""))), "name": str(m.get("name", "")).left(60),
				"about": str(m.get("description", "")).left(400), "version": str(m.get("version", "")), "url": str(m.get("url", "")),
				"size": int(m.get("size", 0)), "sha256": str(m.get("sha256", "")).to_lower(), "thumb": str(m.get("thumbnail", "")), "cover": null}
		if not id_ok.search(e.id) or not sum_ok.search(e.sha256) or not safe(e.folder) or not e.url.begins_with(test_hub() if test_hub() else RELEASES):
			continue
		if plain and (other_game(e.name) or other_game(e.folder)):
			continue
		hub.append(e)
	state = "ready"
	for e in hub:                       # their pictures, one after another
		if e.thumb and not e.thumb.contains(".."):
			var b := await fetch_file(e.thumb)
			var i := Image.new()
			if b.size() > 8 and (i.load_png_from_buffer(b) if b[0] == 0x89 else i.load_jpg_from_buffer(b)) == OK:
				e.cover = small(i)


func installed() -> Dictionary:
	var p := dir.path_join("hub.json")
	var j = JSON.parse_string(FileAccess.get_file_as_string(p)) if FileAccess.file_exists(p) else null
	return j if j is Dictionary else {}


## "" not here, "here", "old" (the hub has a newer one)
func has(e: Dictionary) -> String:
	for m in list:
		if m.folder == e.folder:
			var i: Dictionary = installed().get(e.id, {})
			var v: String = i.get("version", m.version)
			return "old" if v and newer(e.version, v) else "here"
	return ""


static func newer(a: String, b: String) -> bool:
	var x := a.split(".")
	var y := b.split(".")
	for k in maxi(x.size(), y.size()):
		var p := x[k].to_int() if k < x.size() else 0
		var q := y[k].to_int() if k < y.size() else 0
		if p != q:
			return p > q
	return false


## How much of the one coming down is here, 0..100
func percent() -> int:
	for e in hub:
		if e.id == getting and request and e.size > 0:
			return clampi(int(request.get_downloaded_bytes() * 100.0 / e.size), 0, 100)
	return 0


func take(e: Dictionary) -> void:
	if getting:
		return
	getting = e.id
	error = false
	DirAccess.make_dir_recursive_absolute(dir)
	var zip := dir.path_join(".hub-%s.zip" % e.id)
	var ok: bool = not (await fetch(e.url, zip)).is_empty() and FileAccess.get_sha256(zip) == e.sha256
	if ok:
		ok = await unpack(zip, e)
	if FileAccess.file_exists(zip):
		DirAccess.remove_absolute(zip)
	getting = ""
	error = not ok
	changed = changed or ok
	refresh()


# ------------------------------------------------------- a file of the player's

## The mods of a .zip or .rar chosen on this computer: every folder in it that
## has a mod.ini. Windows' own tar reads both kinds. What a mod needs is still
## its own matter: one with from= shows nothing without that game (sources.gd).
func add_file(file: String) -> void:
	if adding or getting:
		return
	adding = true
	add_said = ""
	var job := Thread.new()
	job.start(add_work.bind(file))
	while job.is_alive():
		await get_tree().process_frame
	var came: Array = job.wait_to_finish()
	adding = false
	add_said = ", ".join(came) if came else "bad"
	changed = changed or not came.is_empty()
	refresh()


func add_work(file: String) -> Array:
	var tar := OS.get_environment("SystemRoot").path_join("System32/tar.exe")
	var out := []
	if OS.execute(tar, ["-tf", file], out) != 0 or out.is_empty():
		return []
	var inside := []                    # the folders with a mod.ini, "" when it is the file itself
	for n: String in str(out[0]).replace("\r", "").replace("\\", "/").split("\n", false):
		if n.get_file().to_lower() == "mod.ini" and not n.begins_with("__MACOSX"):
			inside.append(n.get_base_dir())
	inside = inside.filter(func(d: String): return not inside.any(func(o: String): return o != d and (o == "" or d.begins_with(o + "/"))))
	if inside.is_empty() or not inside.all(func(d: String): return d == "" or Array(d.split("/")).all(func(p: String): return safe(p))):
		return []
	var stamp := str(int(Time.get_unix_time_from_system()))
	var fresh := dir.path_join(".add-" + stamp)
	DirAccess.make_dir_recursive_absolute(fresh)
	var args := ["-xf", file, "-C", fresh]
	if inside != [""]:
		args.append_array(inside)
	var came := []
	if OS.execute(tar, args) == 0:
		for d: String in inside:
			var n := d.get_file() if d else file.get_file().get_basename()
			var place := dir.path_join(n)
			if not safe(n):
				continue
			if DirAccess.dir_exists_absolute(place):        # the one that was there is kept
				var old := dir.get_base_dir().path_join("mods-old")
				DirAccess.make_dir_recursive_absolute(old)
				if DirAccess.rename_absolute(place, old.path_join("%s %s" % [n, stamp])) != OK:
					continue
			if DirAccess.rename_absolute(fresh.path_join(d) if d else fresh, place) == OK:
				came.append(n)
	clear(fresh)
	return came


## What was left of the folder it was taken out into
static func clear(d: String) -> void:
	var at := DirAccess.open(d)
	if at == null:
		return
	at.include_hidden = true
	for f in at.get_files():
		at.remove(f)
	for s in at.get_directories():
		if at.is_link(s):
			at.remove(s)
		else:
			clear(d.path_join(s))
	DirAccess.remove_absolute(d)


## Beside its place first, then into it; one that was there is kept in
## mods-old, never thrown away
func unpack(zip: String, e: Dictionary) -> bool:
	var z := ZIPReader.new()
	if z.open(zip) != OK:
		return false
	var names := Array(z.get_files()).filter(func(n: String): return not n.ends_with("/") and not n.begins_with("__MACOSX"))
	var top: String = names[0].get_slice("/", 0) + "/" if not names.is_empty() else ""
	if not names.all(func(n: String): return n.begins_with(top)):
		top = ""
	var stamp := str(int(Time.get_unix_time_from_system()))
	var fresh := dir.path_join(".hub-%s-%s" % [e.id, stamp])
	var ok: bool = not names.is_empty()
	for n: String in names:
		var rel := n.trim_prefix(top)
		if rel.is_empty() or not Array(rel.split("/")).all(func(p: String): return p != ".." and p.is_valid_filename()):
			ok = false
			break
		var to := fresh.path_join(rel)
		DirAccess.make_dir_recursive_absolute(to.get_base_dir())
		var f := FileAccess.open(to, FileAccess.WRITE)
		if f == null or not f.store_buffer(z.read_file(n)):
			ok = false
			break
		await get_tree().process_frame
	z.close()
	if not ok:
		return false
	var place := dir.path_join(e.folder)
	if DirAccess.dir_exists_absolute(place):
		var old := dir.get_base_dir().path_join("mods-old")
		DirAccess.make_dir_recursive_absolute(old)
		if DirAccess.rename_absolute(place, old.path_join("%s %s" % [e.folder, stamp])) != OK:
			return false
	if DirAccess.rename_absolute(fresh, place) != OK:
		return false
	var lines := ini_lines()
	if not Array(lines).any(func(l: String): return l.trim_prefix("on=").trim_prefix("off=").strip_edges() == e.folder):
		var at := 0
		while at < lines.size() and lines[at].begins_with(";"):
			at += 1
		lines.insert(at, "on=" + e.folder)
		keep_lines(lines)
	var i := installed()
	i[e.id] = {"folder": e.folder, "version": e.version, "sha256": e.sha256}
	var f := FileAccess.open(dir.path_join("hub.json"), FileAccess.WRITE)
	if f:
		f.store_string(JSON.stringify(i, "  ") + "\n")
	return true
