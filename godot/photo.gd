extends "res://plates.gd"
## The photo mode's panel, slim at the left so the picture is what is seen. What
## it says and does is all the game's (src/runtime/photo_mode.c): the keys and
## the pad go to it, and what is clicked here too (godot_photo.h). The camera,
## the frozen fight and the picture that is kept are its own.

enum {UP = 200, SERIAL, OVER, ACT}
enum {ROW = 1, CATEGORY, STEP, HIDE, SLIDE}
const Options := preload("res://options.gd")
const TEXT := {
	"es": {"cats": ["Cámara", "Imagen", "Efectos", "Personajes", "Escena", "Captura"], "turn": "Girar", "move": "Mover", "far": "Acercar", "shot": "Foto", "hide": "Ocultar", "out": "Salir", "show": "Mostrar el panel"},
	"en": {"cats": ["Camera", "Image", "Effects", "Fighters", "Scene", "Capture"], "turn": "Turn", "move": "Move", "far": "Closer", "shot": "Photo", "hide": "Hide", "out": "Leave", "show": "Show the panel"},
}

var game: RefCounted
var dir := ""
var words: Dictionary = TEXT.es
var data := {}
var serial := -1
var up := false
var shown := 0.0
var gone := 0.0                         # the panel put away, to see it all
var since := 0.0                        # since it was put away
var clock := 0.0
var toast := ""
var toast_on := 0.0
var drag := false
var over := ""
var speller: Control
var tests: PackedStringArray = OS.get_environment("UMK3_GODOT_PHOTO").split(" ", false)


func _ready() -> void:
	set_anchors_and_offsets_preset(PRESET_FULL_RECT)
	mouse_filter = MOUSE_FILTER_IGNORE
	texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR_WITH_MIPMAPS
	visible = false
	speller = Options.new()             # the game's capitals as they are written
	game.set_sel(UP, 1)


func _exit_tree() -> void:
	speller.free()


func read() -> void:
	var file := dir.path_join("godot-photo.json")
	if not game.photo(file):
		return
	var d: Variant = JSON.parse_string(FileAccess.get_file_as_string(file))
	if not d is Dictionary:
		return
	data = d
	spanish = int(d.es) != 0
	speller.spanish = spanish
	words = TEXT.es if spanish else TEXT.en
	pad = int(d.pad) != 0


func mind(delta: float) -> void:
	var now: bool = game.sel(UP) != 0
	if now and not up:
		serial = -1
		gone = 0.0
	if up and not now:
		game.set_sel(OVER, 0)
		drag = false
	up = now
	shown = move_toward(shown, 1.0 if up else 0.0, delta * 6.0)
	visible = shown > 0 and not data.is_empty() or up
	if not visible:
		return
	clock += delta
	while tests.size() and up and clock >= tests[0].get_slice(":", 0).to_float():   # UMK3_GODOT_PHOTO="2:cat3 4:row2 5:more2 6:hide"
		over = tests[0].get_slice(":", 1)
		click(Vector2.ZERO)
		tests.remove_at(0)
	var s: int = game.sel(SERIAL)
	if up and s != serial:
		serial = s
		read()
	if data.is_empty():
		return
	var away: bool = int(data.hidden) != 0
	since = since + delta if away else 0.0
	gone = move_toward(gone, 1.0 if away else 0.0, delta * 6.0)
	if data.toast:
		toast = data.toast
	toast_on = move_toward(toast_on, 1.0 if data.toast and up else 0.0, delta * 5.0)
	queue_redraw()


func ask(what: int, v := 0) -> void:
	game.set_sel(ACT, what << 24 | v)


## The mouse: on the panel it is the panel's, elsewhere the camera's
func _input(e: InputEvent) -> void:
	if not up or data.is_empty() or not (e is InputEventMouse):
		return
	over = spot_at(e.position)
	if e is InputEventMouseButton and e.button_index == MOUSE_BUTTON_LEFT:
		drag = e.pressed and over.begins_with("slide")
		if e.pressed and over:
			click(e.position)
	elif e is InputEventMouseButton and e.pressed and e.button_index in [MOUSE_BUTTON_WHEEL_UP, MOUSE_BUTTON_WHEEL_DOWN] and over:
		ask(STEP, 2 if e.button_index == MOUSE_BUTTON_WHEEL_UP else 0)
	elif e is InputEventMouseMotion:
		if drag:
			slide(e.position)
		elif over.begins_with("row") or over.begins_with("slide"):
			var r := over.trim_prefix("row").trim_prefix("slide").to_int()
			if r != int(data.row):
				ask(ROW, r)
	game.set_sel(OVER, int(over != "" or drag))


func click(p: Vector2) -> void:
	if over.begins_with("cat"):
		ask(CATEGORY, over.substr(3).to_int())
	elif over == "prev" or over == "next":
		ask(CATEGORY, posmod(int(data.cat) + (1 if over == "next" else -1), words.cats.size()))
	elif over == "hide":
		ask(HIDE)
	elif over.begins_with("slide"):
		ask(ROW, over.substr(5).to_int())
		slide(p)
	elif over.begins_with("row") or over.begins_with("less") or over.begins_with("more"):
		ask(ROW, over.substr(4 if not over.begins_with("row") else 3).to_int())
		ask(STEP, 0 if over.begins_with("less") else 2 if over.begins_with("more") else 1)


func slide(p: Vector2) -> void:
	var u := unit()
	ask(SLIDE, int(clampf((p.x - 70 * u) / (400 * u), 0.0, 1.0) * 1000))


func unit() -> float:
	return minf(size.y / 1080.0, size.x / 1840.0)


func _draw() -> void:
	var u := unit()
	spots = []
	var a := shown * (1.0 - gone)
	if a > 0:
		panel(a, u)
		foot(a, u)
	elif since < 3.0 and shown > 0:     # put away: how it comes back
		hints([["show", hint_of("hide")]], shown * clampf(3.0 - since, 0.0, 1.0), u)
	if toast_on > 0:
		var t := said(toast.get_slice("photos/", 0).strip_edges().trim_suffix(":"))   # the file's name is long, and the font has no _
		var h := fitted(t, 28 * u, size.x * 0.6)
		var w := width(t, h) + 90 * u
		plate(Rect2(size.x / 2 - w / 2, 850 * u, w, 62 * u), toast_on * shown, u)
		say(t, Vector2(size.x / 2, 881 * u - h / 2), h, fade(BONE_TOP, toast_on * shown), fade(BONE_LOW, toast_on * shown), 1)


## The words of the photo mode that options.gd does not know: the game's font has no accents
const ACCENTS := {"vineta": "viñeta", "aberracion": "aberración", "cromatica": "cromática", "exposicion": "exposición", "saturacion": "saturación",
		"inclinacion": "inclinación", "cuadricula": "cuadrícula", "camara": "cámara", "dramatico": "dramático", "calido": "cálido", "frio": "frío",
		"perdida": "pérdida", "resolucion": "resolución", "menu": "menú", "mio": "mío", "png": "PNG"}


func said(t: String) -> String:
	var out := PackedStringArray()
	for part: String in speller.nice(t).split(" "):
		var w := part
		var k := w.to_lower()
		if k == "png" or spanish and ACCENTS.has(k):
			var n: String = ACCENTS[k]
			w = n if w.left(1) == k.left(1) else n[0].to_upper() + n.substr(1)
		out.append(w)
	return clean(" ".join(out))


func panel(a: float, u: float) -> void:
	var x0 := 70 * u
	var w := 400 * u
	var far := 640 * u
	draw_polygon([Vector2.ZERO, Vector2(470 * u, 0), Vector2(470 * u, size.y), Vector2(0, size.y)], [Color(0.02, 0.006, 0.008, 0.90 * a), Color(0.02, 0.006, 0.008, 0.66 * a), Color(0.02, 0.006, 0.008, 0.66 * a), Color(0.02, 0.006, 0.008, 0.90 * a)])
	draw_polygon([Vector2(470 * u, 0), Vector2(far, 0), Vector2(far, size.y), Vector2(470 * u, size.y)], [Color(0.02, 0.006, 0.008, 0.66 * a), Color(0.02, 0.006, 0.008, 0), Color(0.02, 0.006, 0.008, 0), Color(0.02, 0.006, 0.008, 0.66 * a)])
	# what is being changed, and how to turn to the next
	var c := x0 + w / 2
	var cat := int(data.cat)
	var name_: String = words.cats[cat]
	say(name_, Vector2(c, 74 * u), 46 * u, fade(Color(1.0, 0.86, 0.52), a), fade(Color(0.72, 0.43, 0.12), a), 1, 0.14)
	var tabs: Array = data.tabs[0][1]
	if tabs.size() > 1:
		inputs([tabs[0]], Vector2(x0, 76 * u), 40 * u, a)
		inputs([tabs[1]], Vector2(x0 + w - inputs([tabs[1]], Vector2.ZERO, 40 * u, 0), 76 * u), 40 * u, a)
	else:
		for s: float in [-1.0, 1.0]:
			arrow(Vector2(c + s * 180 * u, 97 * u), s, fade(GOLD, a), u * 1.3)
	spots.append([Rect2(x0 - 10 * u, 60 * u, 76 * u, 76 * u), "prev"])
	spots.append([Rect2(x0 + w - 66 * u, 60 * u, 76 * u, 76 * u), "next"])
	var n: int = words.cats.size()
	for i in n:
		var p := Vector2(c + (i - (n - 1) / 2.0) * 34 * u, 146 * u)
		var k := 8 * u if i == cat else 5 * u
		draw_colored_polygon([p + Vector2(-k, 0), p + Vector2(0, -k), p + Vector2(k, 0), p + Vector2(0, k)], fade(EMBER if i == cat else Color(0.50, 0.40, 0.28), a))
		spots.append([Rect2(p - Vector2(17, 16) * u, Vector2(34, 32) * u), "cat%d" % i])
	for i in data.rows.size():
		line(i, x0, w, (196 + i * 66) * u, a, u)


func line(i: int, x: float, w: float, y: float, a: float, u: float) -> void:
	var r: Array = data.rows[i]
	var on := i == int(data.row)
	var at: float = r[2]
	if on:
		band(x - 44 * u, x + w + 44 * u, y - 4 * u, 60 * u, a)
	var t := said(r[0])
	var v := said(r[1])
	var deed := v == ""                 # something to do, not to set
	var ty := y + (6 if at >= 0 else 14) * u
	var vh := fitted(v, 24 * u, w * 0.46)
	var vw := width(v, vh)
	var room := w if deed else w - vw - (26 if at >= 0 else 70) * u
	say(t, Vector2(x, ty), fitted(t, 26 * u, room), fade(EMBER if deed else BONE_TOP if on else PALE, a), fade(GOLD if deed else BONE_LOW if on else PALE, a))
	spots.push_front([Rect2(x - 44 * u, y - 4 * u, w + 88 * u, 60 * u), "row%d" % i])
	if at >= 0:
		say(v, Vector2(x + w - vw, ty + 1 * u), vh, fade(EMBER, a), fade(GOLD, a))
		var q := Rect2(x, y + 42 * u, w, 4 * u)
		draw_rect(q, fade(Color(0.42, 0.34, 0.25), a * 0.7))
		var from: float = r[3]
		draw_rect(Rect2(x + w * minf(from, at), q.position.y, w * absf(at - from), q.size.y), fade(EMBER if on else GOLD, a))
		var p := Vector2(x + w * at, q.get_center().y)
		var k := (9 if on else 6) * u
		draw_colored_polygon([p + Vector2(-k, 0), p + Vector2(0, -k), p + Vector2(k, 0), p + Vector2(0, k)], fade(BONE_TOP if on else GOLD, a))
		spots.push_front([Rect2(x - 12 * u, y + 30 * u, w + 24 * u, 26 * u), "slide%d" % i])
	elif not deed:
		var e := x + w - 24 * u
		say(v, Vector2(e - vw, ty + 1 * u), vh, fade(EMBER, a), fade(GOLD, a))
		for s: float in [-1.0, 1.0]:
			var p := Vector2(e + 16 * u if s > 0 else e - vw - 16 * u, ty + 13 * u)
			arrow(p, s, fade(EMBER if on else GOLD.darkened(0.45), a), u)
			spots.push_front([Rect2(p - Vector2(22, 30) * u, Vector2(44, 60) * u), ("more%d" if s > 0 else "less%d") % i])


func hint_of(what: String) -> Array:
	for h: Array in data.hints:
		if h[0] == what:
			return h[1]
	return []


## The buttons, in one line at the foot, out of the panel's way
func foot(a: float, u: float) -> void:
	var l := []
	for h: Array in data.hints:
		l.append([h[0], h[1]])
	hints(l, a, u)


func hints(l: Array, a: float, u: float) -> void:
	var h := 34 * u
	var x := size.x - 60 * u
	for i in range(l.size() - 1, -1, -1):
		var t: String = words[l[i][0]]
		var list: Array = l[i][1].map(func(s: String): return mouse_word(s) if s.begins_with("=") else s)
		var tw := width(t, 23 * u)
		var w := inputs(list, Vector2.ZERO, h, 0)
		x -= tw
		say(t, Vector2(x, 1014 * u), 23 * u, fade(BONE_TOP, a), fade(BONE_LOW, a))
		x -= w + 6 * u
		inputs(list, Vector2(x, 1009 * u), h, a)
		if l[i][0] in ["hide", "show"]:
			spots.append([Rect2(x - 6 * u, 1000 * u, w + tw + 18 * u, 54 * u), "hide"])
		x -= 34 * u


func mouse_word(s: String) -> String:
	return {"=mouse": "=Ratón" if spanish else "=Mouse", "=wheel": "=Rueda" if spanish else "=Wheel"}.get(s, s)
