extends "res://plates.gd"
## The practice of the finishers, set up: which one and with what help, after the
## fighters and the stage are chosen in the character select (select.gd), both of
## them on the roof at its sides. What he has and its inputs come from the game
## (src/runtime/godot_trainer.h); the options of the old screen are all here.

signal fight

const Options := preload("res://options.gd")
enum {MOVE = 113, UNLIMITED, DISTANCE, ONE, INPUT, WHO}    # godot_trainer.h
const SETS := 66                        # godot_pause.h's: not used here, the options are a page over this one
const TEXT := {
	"es": {"title": "Práctica de fatality", "help": "Ayudas", "none": "Este luchador no tiene fatalities", "fight": "Pelear", "back": "Volver", "pick": "Pelear", "turn": "Cambiar", "open": "Abrir",
		"on": "Sí", "off": "No", "done": "Hecho", "controls": "Controles",
		"time": "Tiempo ilimitado", "far": "Marcar la distancia", "one": "Fatality con un botón", "input": "Mostrar lo que pulsas",
		"about": ["El tiempo del finish him no se acaba.", "El suelo marca dónde ponerte y una barra, cuánto te falta.", "Un solo botón hace la fatality: se ve, pero no cuenta como hecho.", "Lo que pulsas sale a un lado, como lo pulsas.",
			"Cambia teclas y botones antes de pelear."],
		"move": "Los que ya has hecho a mano llevan una marca. En la pelea puedes pasar al siguiente."},
	"en": {"title": "Fatality practice", "help": "Help", "none": "This fighter has no finishers", "fight": "Fight", "back": "Back", "pick": "Fight", "turn": "Change", "open": "Open",
		"on": "On", "off": "Off", "done": "Done", "controls": "Controls",
		"time": "Unlimited time", "far": "Show the distance", "one": "One button fatality", "input": "Show what you press",
		"about": ["The time of finish him does not run out.", "The floor shows where to stand and a bar how far you are.", "A single button does the fatality: you see it, but it does not count as done.", "What you press is shown at the side, as you press it.",
			"Change keys and buttons before the fight."],
		"move": "The ones you have done by hand carry a mark. In the fight you can go on to the next."},
}
const WIDE := 760.0

var game: RefCounted
var dir := ""
var words: Dictionary = TEXT.es
var list: Array = []
var who := -1
var names: Array = []
var stage := ""
var at := 0                             # the row: his finishers, the four switches, the controls, FIGHT
var chosen := 0
var sets := [1, 1, 0, 1]
var up := false
var shown := 0.0
var glide := 0.0
var flick := [1.0, 1.0, 0.0, 1.0]       # the switches on their way
var over := ""
var settings: Options                   # the options over this page
var inside := false
var serial := -1


func _ready() -> void:
	set_anchors_and_offsets_preset(PRESET_FULL_RECT)
	mouse_filter = MOUSE_FILTER_IGNORE
	texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR_WITH_MIPMAPS
	visible = false
	settings = Options.new()
	settings.over_fight = true
	settings.game = game
	settings.dir = dir
	settings.pictures = pictures
	settings.glyphs = glyphs
	settings.changed = read
	add_child(settings)
	settings.left.connect(func():
		inside = false
		settings.rest()
		settings.visible = true
		read())


func enter(who_: int, names_: Array, stage_: String) -> void:
	var same := who == who_
	who = who_
	names = names_
	stage = stage_
	game.set_sel(WHO, who)
	read()
	chosen = clampi(game.sel(MOVE), 0, maxi(list.size() - 1, 0)) if same else 0
	at = chosen
	glide = at
	for i in 4:
		sets[i] = int(game.sel(UNLIMITED + i) != 0)
		flick[i] = sets[i]
	visible = true


func read() -> void:
	words = TEXT.es if spanish else TEXT.en
	var file := dir.path_join("godot-trainer.json")
	if game.trainer(file):
		var d: Variant = JSON.parse_string(FileAccess.get_file_as_string(file))
		if d is Dictionary:
			list = d.finishers


func rest() -> void:
	up = false
	visible = false
	shown = 0.0
	if inside:
		inside = false
		settings.rest()


func rows() -> int:
	return list.size() + 6


func step(side: int, fall: int) -> void:
	if fall:
		at = posmod(at + fall, rows())
		if at < list.size():
			chosen = at
	elif side and at >= list.size() and at < list.size() + 4:
		turn(at - list.size())


func turn(i: int) -> void:
	sets[i] = 1 - sets[i]
	game.set_sel(UNLIMITED + i, sets[i])


func accept() -> void:
	var k := at - list.size()
	if k >= 0 and k < 4:
		turn(k)
	elif k == 4:
		inside = true
		settings.enter("controls")
		settings.visible = true
	else:
		start()


func start() -> void:
	if list.is_empty():
		return
	game.set_sel(MOVE, chosen)
	fight.emit()


## 1: nothing of its own to leave
func back() -> bool:
	return true


func where() -> Array:
	return [at, sets.duplicate()]


func clicked(p: Vector2, press: bool) -> void:
	over = spot_at(p)
	if not over.begins_with("row"):
		if press and over == "accept":
			start()
		return
	at = over.substr(3).to_int()
	if press:
		if at < list.size():
			chosen = at
		else:
			accept()


func tick(delta: float) -> void:
	if not visible:
		return
	shown = move_toward(shown, 1.0 if up else 0.0, delta * 3.4)
	if shown <= 0 and not up:
		visible = false
	glide = lerpf(glide, at, 1 - exp(-delta * 22))
	for i in 4:
		flick[i] = move_toward(flick[i], sets[i], delta * 7.0)
	settings.shown = move_toward(settings.shown, 1.0 if inside else 0.0, delta * 6.0)
	settings.visible = settings.shown > 0
	if settings.visible:
		settings.pad = pad
		settings.pad_style = pad_style
		settings.pad_auto = pad_auto
		settings.tick(delta)
	self_modulate.a = 1.0 - smoothstep(0.0, 0.7, settings.shown)
	queue_redraw()


func row_lit(i: int) -> float:
	return clampf(1.0 - absf(glide - i), 0.0, 1.0)


func _draw() -> void:
	var u := minf(size.y / 1080.0, size.x / 1840.0)
	var a := smoothstep(0.0, 1.0, shown)
	var c := size.x / 2
	spots = []
	var half := WIDE * 0.5 * u
	# the dark under it goes out into the roof at both sides
	var k := Color(0.02, 0.006, 0.008, 0.78 * a)
	draw_rect(Rect2(c - half, 0, half * 2, size.y), k)
	for s: float in [-1.0, 1.0]:
		draw_polygon([Vector2(c + s * half, 0), Vector2(c + s * (half + 130 * u), 0), Vector2(c + s * (half + 130 * u), size.y), Vector2(c + s * half, size.y)], [k, fade(k, 0), fade(k, 0), k])
	say(words.title, Vector2(c, 44 * u), fitted(words.title, 52 * u, half * 1.9), fade(Color(1.0, 0.86, 0.52), a), fade(Color(0.72, 0.43, 0.12), a), 1, 0.14)
	rule(Vector2(c, 122 * u), half, a, u)
	say(clean(stage), Vector2(c, 138 * u), 23 * u, fade(PALE, a), fade(PALE, a), 1, 0.12)

	var x0 := c - half + 20 * u
	var x1 := c + half - 20 * u
	var y := 190 * u
	var n := list.size()
	var gap := minf(60.0, 340.0 / maxi(n, 1)) * u
	if n == 0:
		say(words.none, Vector2(c, y + 20 * u), 28 * u, fade(PALE, a), fade(PALE, a), 1)
		y += 90 * u
	for i in n:
		var r := Rect2(x0, y, x1 - x0, gap)
		finisher_row(i, r, a, u)
		spots.append([r, "row%d" % i])
		y += gap
	y += 22 * u
	say(words.help, Vector2(x0 + 8 * u, y), 23 * u, fade(Color(0.90, 0.22, 0.15), a), fade(Color(0.66, 0.07, 0.05), a))
	hair(y + 34 * u, x0, x1, a, u)
	y += 40 * u
	for i in 5:
		var r := Rect2(x0, y, x1 - x0, 44 * u)
		switch_row(i, r, a, u)
		spots.append([r, "row%d" % (n + i)])
		y += r.size.y
	y += 14 * u
	var go := Rect2(c - 190 * u, y, 380 * u, 62 * u)
	var lit := row_lit(n + 5)
	draw_set_transform(go.get_center(), 0, Vector2.ONE * (1 + 0.06 * lit))
	plate(Rect2(-go.size / 2, go.size), a * (1.0 if n else 0.4), u)
	say(words.fight, Vector2(0, -18 * u), 36 * u, fade(Color(1.0, 0.93, 0.76).lerp(EMBER, 1 - lit), a), fade(EMBER.lerp(GOLD, 1 - lit), a), 1, 0.14)
	draw_set_transform(Vector2.ZERO)
	for s: float in [-1.0, 1.0]:
		coin(Vector2(c + s * (go.size.x * 0.5 + 40 * u), go.get_center().y), 42 * u, a * lit)
	spots.append([go, "row%d" % (n + 5)])

	var t: String = words.move if at < n else words.about[at - n] if at < n + 5 else ""
	var h := 21 * u
	var ys := 926 * u
	for l: String in wrapped(t, h, half * 1.8):
		say(l, Vector2(c, ys), h, fade(BONE_LOW, a), fade(PALE, a), 1)
		ys += 30 * u
	var b := 1020 * u
	var x := c + (hint_width("back", words.back, u) + hint_width("pick", pick_text(), u) + 40 * u) / 2
	hint("pick", pick_text(), hint("back", words.back, x, b, a, u), b, a, u)


func pick_text() -> String:
	var k := at - list.size()
	return words.turn if k >= 0 and k < 4 else words.open if k == 4 else words.pick


func hint_width(what: String, text: String, u: float) -> float:
	var h := 36 * u
	return width(text, 24 * u) + (h if pad else width(cap(what), h * 0.42) + h * 0.55) + 12 * u


func finisher_row(i: int, r: Rect2, a: float, u: float) -> void:
	var f: Dictionary = list[i]
	var on := i == chosen
	var lit := row_lit(i)
	var mid := r.get_center().y
	if lit > 0.01:
		band(r.position.x, r.end.x, r.position.y + 3 * u, r.size.y - 6 * u, a * lit)
	elif on:
		band(r.position.x, r.end.x, r.position.y + 3 * u, r.size.y - 6 * u, a * 0.35)
	if i:
		hair(r.position.y, r.position.x, r.end.x, a * 0.8, u)
	if on:
		coin(Vector2(r.position.x + 22 * u, mid), 34 * u, a)
	var name_ := clean(f.name)
	var h := fitted(name_, 28 * u, r.size.x * 0.40)
	say(name_, Vector2(r.position.x + 52 * u, mid - h * 0.5), h, fade(BONE_TOP if on else PALE.lightened(0.25), a), fade(EMBER if on else PALE, a))
	if int(f.done):
		var c := Vector2(r.position.x + 52 * u + width(name_, h) + 24 * u, mid)
		draw_polyline([c + Vector2(-8, 0) * u, c + Vector2(-2, 7) * u, c + Vector2(10, -8) * u], fade(Color(0.55, 0.86, 0.42), a), 3.4 * u, true)
	var ih := minf(36 * u, r.size.y * 0.66)
	var iw := inputs(f.inputs, Vector2.ZERO, ih, 0)
	ih *= minf(1.0, r.size.x * 0.46 / maxf(iw, 1.0))
	iw = inputs(f.inputs, Vector2.ZERO, ih, 0)
	inputs(f.inputs, Vector2(r.end.x - 14 * u - iw, mid - ih * 0.5), ih, a * (1.0 if on else 0.62))


func switch_row(i: int, r: Rect2, a: float, u: float) -> void:
	var lit := row_lit(list.size() + i)
	var on := at == list.size() + i
	var mid := r.get_center().y
	if lit > 0.01:
		band(r.position.x, r.end.x, r.position.y + 2 * u, r.size.y - 4 * u, a * lit)
		coin(Vector2(r.position.x + 22 * u, mid), 30 * u, a * lit)
	hair(r.end.y, r.position.x, r.end.x, a * 0.7, u)
	var t: String = [words.time, words.far, words.one, words.input, words.controls][i]
	say(t, Vector2(r.position.x + 52 * u, mid - 13 * u), 26 * u, fade(BONE_TOP if on else PALE.lightened(0.25), a), fade(BONE_LOW if on else PALE, a))
	if i == 4:
		arrow(Vector2(r.end.x - 34 * u, mid), 1.0, fade(EMBER if on else GOLD.darkened(0.25), a), u)
		return
	# a switch of iron: its bolt slides, and lit it is red under gold
	var k: float = flick[i]
	var box := Rect2(r.end.x - 86 * u, mid - 13 * u, 66 * u, 26 * u)
	draw_rect(box.grow(2 * u), fade(Color(0.42, 0.33, 0.20).lerp(GOLD, k), a))
	draw_rect(box, fade(Color(0.03, 0.015, 0.015).lerp(Color(0.50, 0.05, 0.03), k), a))
	var b := Rect2(box.position + Vector2(3 * u + k * 34 * u, 3 * u), Vector2(26, 20) * u)
	draw_polygon([b.position, Vector2(b.end.x, b.position.y), b.end, Vector2(b.position.x, b.end.y)],
			[fade(BONE_TOP, a), fade(BONE_TOP, a), fade(Color(0.50, 0.45, 0.38), a), fade(Color(0.50, 0.45, 0.38), a)])
	var said: String = words.on if sets[i] else words.off
	say(said, Vector2(box.position.x - 16 * u - width(said, 23 * u), mid - 11 * u), 23 * u, fade(EMBER if sets[i] else PALE, a), fade(GOLD if sets[i] else PALE, a))
