extends "res://plates.gd"
## Before a duel, whose each pad is: every one connected and the keyboard lie in
## the middle, and each goes to the side of who will play with it, moved by
## itself. The pads are the options' own models (pads3d.gd). The game is told
## which each player holds (src/runtime/game_main.c, godot_pads_set), for these
## fights only: the options keep what they say. Player two may be the computer,
## with its difficulty in his panel, and the fight's rules are at the foot
## (rules.gd).

signal ready_
signal left

const Pads3D := preload("res://pads3d.gd")
const Rules := preload("res://rules.gd")
const CPU := -3
const LEVEL := 100                     # player two: 0 a person, 1..10 the computer and how hard; told back below 0 with a person
const OF := 96                          # set_sel: 96 and 97 a player's, 99 player two has the first keys
const TEXT := {
	"es": {"title": "Elige tu mando", "one": "Jugador 1", "two": "Jugador 2", "keys": "Teclado", "keys2": "Teclado numérico", "empty": "Mueve aquí tu mando", "back": "Volver", "pick": "Listo", "roam": "Mover",
		"lack": "Falta un jugador: mueve un mando a cada lado", "how": "Mueve cada mando a su jugador, o la CPU al segundo", "main": "Las teclas principales", "pad": "Flechas y teclado numérico",
		"cpu": "CPU", "level": "Dificultad", "of": "%d de 10", "open": "Cambiar", "rules": "Reglas"},
	"en": {"title": "Choose your controller", "one": "Player 1", "two": "Player 2", "keys": "Keyboard", "keys2": "Number pad", "empty": "Move your controller here", "back": "Back", "pick": "Ready", "roam": "Move",
		"lack": "A player is missing: move a controller to each side", "how": "Move each controller to its player, or the CPU to the second", "main": "The main keys", "pad": "Arrows and number pad",
		"cpu": "CPU", "level": "Difficulty", "of": "%d of 10", "open": "Change", "rules": "Rules"},
}

var game: RefCounted
var words: Dictionary = TEXT.es
var all: Array = []                     # {"id": a pad's, -1 and -2 the keyboard's two sets, "name", "kind", "style", "side": -1 0 1, "x": where it is on its way}
var at := 0                             # the one the keyboard moves
var up := false
var shown := 0.0
var clock := 0.0
var shake := 0.0
var awake := {}
var held := {}
var over := ""
var boxes := [Rect2(), Rect2()]
var models: Array = []
var level := 5
var sheet: Control                      # the rules, over all this
var row_y := {}                         # where the computer's and the rules' rows are drawn


func _ready() -> void:
	set_anchors_and_offsets_preset(PRESET_FULL_RECT)
	mouse_filter = MOUSE_FILTER_IGNORE
	visible = false
	for i in 2:
		models.append(Pads3D.new())
		add_child(models[i])
	sheet = Rules.new()
	sheet.game = game
	sheet.pictures = pictures
	sheet.glyphs = glyphs
	add_child(sheet)


func style_of(d: int) -> int:
	var info := Input.get_joy_info(d)
	var v := int(info.get("vendor_id", 0))
	var p := int(info.get("product_id", 0))
	var n := Input.get_joy_name(d).to_lower()
	if v == 0x054c or n.contains("dualsense") or n.contains("dualshock") or n.contains("ps5") or n.contains("ps4"):
		return 4 if p in [0x05c4, 0x09cc, 0x0ba0] or n.contains("dualshock") or n.contains("ps4") else 2
	return 3 if v == 0x057e or n.contains("nintendo") or n.contains("switch") else 1


## What the game calls it (godot_pads_set)
func code(d: Dictionary) -> int:
	if int(d.id) < 0:
		return 1
	var info := Input.get_joy_info(d.id)
	if info.has("xinput_index") and int(info.xinput_index) >= 0:
		return 0x10 + int(info.xinput_index)
	var v := int(info.get("vendor_id", 0))
	if v == 0 or v == 0x045e:           # an Xbox one, by its turn among them
		var n := 0
		for e: Dictionary in all:
			if int(e.id) >= 0 and int(e.id) < int(d.id) and int(Input.get_joy_info(e.id).get("vendor_id", 0)) in [0, 0x045e]:
				n += 1
		return 0x10 + mini(n, 3)
	return v << 16 | int(info.get("product_id", 0))


func look() -> void:
	var was := all
	all = []
	for d in Input.get_connected_joypads():
		all.append({"id": d, "name": clean(Input.get_joy_name(d)), "style": style_of(d)})
	all.append({"id": -1, "name": words.keys, "style": 0})
	all.append({"id": -2, "name": words.keys2, "style": 0})
	all.append({"id": CPU, "name": words.cpu, "style": 0})
	for e: Dictionary in all:
		e.side = -1
		e.x = 0.0
		for o: Dictionary in was:
			if o.id == e.id:
				e.side = o.side
				e.x = o.x
	at = clampi(at, 0, all.size() + 1)


## The rows after the devices: the computer's difficulty, while it plays, and the rules
func row() -> String:
	return "" if at < all.size() else "level" if at == all.size() else "rules"


func cpu() -> bool:
	return holder(1) != null and int(holder(1).id) == CPU


## The next row up or down. A pad steps over the other devices: each moves itself.
func step(way: int) -> void:
	for i in all.size() + 2:
		at = posmod(at + way, all.size() + 2)
		if at == all.size() and not cpu():
			continue
		if pad and at < all.size() and int(all[at].id) != CPU and at != 0:
			continue
		break


func set_level(way: int) -> void:
	level = clampi(level + way, 1, 10)
	sound("change")


func enter() -> void:
	words = TEXT.es if spanish else TEXT.en
	look()
	sheet.spanish = spanish
	sheet.look()
	level = clampi(absi(game.sel(LEVEL)), 1, 10)
	if not (holder(0) and holder(1)):   # as most will have it: whoever is there, in turn
		for e: Dictionary in all:
			e.side = -1
		var pads := all.filter(func(e: Dictionary): return e.id >= 0)
		if pads.size() >= 2:
			pads[0].side = 0
			pads[1].side = 1
		elif pads.size() == 1:
			pads[0].side = 1
			all[pads.size()].side = 0
		else:
			all[0].side = 0
			all[1].side = 1
		if game.sel(LEVEL) > 0:          # as it was left
			var one: Variant = holder(1) if pads.size() == 1 else holder(0)
			for e: Dictionary in all:
				e.side = -1
			one.side = 0
			all[-1].side = 1
	at = 0
	up = true
	awake = {}
	visible = true


func rest() -> void:
	up = false
	sheet.rest()


func holder(s: int) -> Variant:
	for e: Dictionary in all:
		if e.side == s:
			return e
	return null


## One of them goes a step to a side; whoever was there comes back to the middle
func move(i: int, way: int) -> void:
	var e: Dictionary = all[i]
	var to: int = clampi([0, -1, 1][int(e.side) + 1] + way, 0 if int(e.id) == CPU else -1, 1)
	var s: int = -1 if to == 0 else 0 if to < 0 else 1
	if s == e.side:
		return
	if s >= 0 and holder(s):
		holder(s).side = -1
	e.side = s
	sound("change")


func turn_of(what: String) -> void:
	if sheet.up:
		sheet.turn_of(what)
		return
	match what:
		"up", "down": step(1 if what == "down" else -1)
		"left", "right":
			if row() == "level":
				set_level(1 if what == "right" else -1)
			elif row() == "":
				move(at, 1 if what == "right" else -1)
		"rules": open_rules()
		"less", "more":
			at = all.size()
			set_level(1 if what == "more" else -1)
		"accept" when row() == "rules": open_rules()
		"accept", "start": accept()
		"back": left.emit()


func open_rules() -> void:
	sheet.enter()


func accept() -> void:
	if not (holder(0) and holder(1)):
		shake = 1.0
		return
	# the one keyboard there is against a pad has the keys everyone knows
	game.set_sel(98, 0)
	for s in 2:
		game.set_sel(OF + s, code(holder(s)))
	game.set_sel(LEVEL, level if cpu() else 0)
	game.set_sel(99, int(int(holder(1).id) == -1 or int(holder(0).id) == -2))
	ready_.emit()


## The pad of each, for the select: -1 the keyboard. The first picks for the computer.
func pads() -> Array:
	if cpu():
		return [maxi(int(holder(0).id), -1), maxi(int(holder(0).id), -1)] if holder(0) else [-1, -1]
	return [0, 1].map(func(s: int): return maxi(int(holder(s).id), -1) if holder(s) else -1)


func where() -> Array:
	return [at, 0, ""] if not sheet.up else sheet.where()


func clicked(p: Vector2, press: bool) -> void:
	if sheet.up:
		sheet.clicked(p, press)
		over = sheet.over
		return
	over = spot_at(p)
	if over.begins_with("dev"):
		at = over.substr(3).to_int()
		if press:
			var box := 0
			for s: Array in spots:
				if s[1] == over and s[0].has_point(p):
					box = 1 if p.x > s[0].get_center().x else -1
			move(at, box)
	elif over == "rules" and not press:
		at = all.size() + 1
	elif press and over:
		turn_of(over)


func tick(delta: float) -> void:
	if not visible:
		return
	clock += delta
	shown = move_toward(shown, 1.0 if up else 0.0, delta * 4.0)
	shake = move_toward(shake, 0.0, delta * 0.45)
	sheet.pad = pad
	sheet.pad_style = pad_style
	sheet.pad_auto = pad_auto
	sheet.tick(delta)
	if shown <= 0 and not up:
		visible = false
		return
	var now := Input.get_connected_joypads()
	if now.size() != all.filter(func(e: Dictionary): return e.id >= 0).size():
		look()
	for i in all.size():
		var e: Dictionary = all[i]
		e.x = lerpf(e.x, [0.0, -1.0, 1.0][int(e.side) + 1], 1 - exp(-delta * 14))
		if e.id >= 0 and up and not OS.has_environment("UMK3_GODOT_DEAF") and get_window().has_focus():
			mind_pad(i, e.id)
	for s in 2:
		var h: Variant = holder(s)
		if h and h.style:
			models[s].show_kind(Pads3D.KINDS[h.style])
			models[s].tick(delta, boxes[s].size)
	queue_redraw()


## A pad's own stick or d-pad moves only it; the rest of its buttons are the menu's
func mind_pad(i: int, d: int) -> void:
	var x := Input.get_joy_axis(d, JOY_AXIS_LEFT_X)
	var way := -1 if x < -0.55 or Input.is_joy_button_pressed(d, JOY_BUTTON_DPAD_LEFT) else 1 if x > 0.55 or Input.is_joy_button_pressed(d, JOY_BUTTON_DPAD_RIGHT) else 0
	if way and awake.get(d, false) and held.get(d, 0) != way and not sheet.up:
		pad = true
		if row() == "level":
			set_level(way)
		elif row() == "":
			if int(all[at].id) != CPU:
				at = 0
			move(i if at == 0 else at, way)
	held[d] = way
	if way == 0:
		awake[d] = true


func _draw() -> void:
	var u := minf(size.y / 1080.0, size.x / 1840.0)
	var a := smoothstep(0.0, 1.0, shown)
	var c := size.x / 2
	spots = []
	draw_rect(Rect2(Vector2.ZERO, size), Color(0.015, 0.006, 0.008, 0.66 * a))
	a *= 1.0 - sheet.shown
	if a <= 0:
		return
	say(words.title, Vector2(c, 70 * u), 58 * u, fade(Color(1.0, 0.86, 0.52), a), fade(Color(0.72, 0.43, 0.12), a), 1, 0.14)
	rule(Vector2(c, 156 * u), 560 * u, a, u)
	say(words.how, Vector2(c, 176 * u), 24 * u, fade(PALE, a), fade(PALE, a), 1)
	for s in 2:
		side_box(s, c, a, u)
	var n := all.size()
	var gap := minf(104.0, 560.0 / n) * u
	var y := 560 * u - gap * n / 2
	for i in n:
		device(i, c, y + gap * (i + 0.5), gap, a, u)
	rules_row(c, 888 * u, a, u)
	var t: String = words.lack if shake > 0 else ""
	if t:
		say(t, Vector2(c + sin(clock * 46) * 7 * u * maxf(shake - 0.7, 0) * 3, 952 * u), 27 * u, fade(Color(1.0, 0.42, 0.28), a), fade(Color(0.80, 0.14, 0.08), a), 1)
	var x := size.x - 74 * u
	for h: Array in [["back", words.back], ["pick", words.open if row() == "rules" else words.pick]]:
		x = hint(h[0], h[1], x, 1012 * u, a, u)


func side_box(s: int, c: float, a: float, u: float) -> void:
	var w := 480 * u
	var x := c + (400 * u if s else -400 * u - w)
	x = clampf(x, 30 * u, size.x - 30 * u - w)
	var r := Rect2(x, 270 * u, w, 560 * u)
	var h: Variant = holder(s)
	var lit := 1.0 if h else 0.0
	var top := Color(0.20, 0.02, 0.02, 0.62 * a).lerp(Color(0.05, 0.02, 0.02, 0.5 * a), 1 - lit)
	var low := Color(0.03, 0.01, 0.012, 0.80 * a)
	draw_polygon([r.position, Vector2(r.end.x, r.position.y), r.end, Vector2(r.position.x, r.end.y)], [top, top, low, low])
	draw_rect(r.grow(2 * u), Color(0, 0, 0, 0.6 * a), false, 5 * u)
	draw_rect(r, fade(GOLD if h else Color(0.40, 0.33, 0.26), a), false, 2.2 * u)
	plate(Rect2(r.get_center().x - 170 * u, r.position.y - 32 * u, 340 * u, 64 * u), a, u)
	say(words.two if s else words.one, Vector2(r.get_center().x, r.position.y - 16 * u), 31 * u, fade(EMBER, a), fade(GOLD, a), 1, 0.12)
	boxes[s] = Rect2(r.position + Vector2(20, 60) * u, Vector2(w - 40 * u, 360 * u))
	if h == null:
		say(words.empty, Vector2(r.get_center().x, r.get_center().y - 14 * u), 25 * u, fade(PALE, a * (0.6 + 0.3 * sin(clock * 3))), fade(PALE, a * 0.7), 1)
		return
	if h.style and models[s].there():
		draw_texture_rect(models[s].room.get_texture(), boxes[s], false, Color(1, 1, 1, a))
	elif int(h.id) == CPU:
		machine(boxes[s].get_center() - Vector2(0, 10 * u), 230 * u, a)
		level_row(r, a, u)
		return
	elif not h.style:
		keyboard(boxes[s].get_center(), 1.0, a, u, int(h.id) == -2)
	var name_: String = h.name
	say(name_, Vector2(r.get_center().x, r.end.y - 118 * u), fitted(name_, 30 * u, w - 50 * u), fade(BONE_TOP, a), fade(BONE_LOW, a), 1)
	if not h.style:
		say(words.pad if int(h.id) == -2 and not int(holder(1 - s).id if holder(1 - s) else 0) >= 0 else words.main, Vector2(r.get_center().x, r.end.y - 70 * u), 21 * u, fade(PALE, a), fade(PALE, a), 1)


## One of them: its line from side to side, and it where it is on it
func device(i: int, c: float, y: float, gap: float, a: float, u: float) -> void:
	var e: Dictionary = all[i]
	var half := 330 * u
	var on := i == at and (not pad or int(e.id) == CPU)
	if on:
		band(c - half, c + half, y - gap * 0.44, gap * 0.88, a)
	var l := Color(0.75, 0.62, 0.45, 0.30 * a)
	draw_rect(Rect2(c - half * 0.86, y - u, half * 1.72, 2 * u), l)
	for k: float in [-1.0, 0.0, 1.0] if int(e.id) != CPU else [0.0, 1.0]:
		draw_circle(Vector2(c + k * half * 0.86, y), 4 * u, l, true, -1, true)
	var x: float = c + e.x * half * 0.86
	for s: float in [-1.0, 1.0] if int(e.id) != CPU or e.x > 0.5 else [1.0]:
		arrow(Vector2(x + s * 66 * u, y), s, fade(EMBER if on else GOLD.darkened(0.3), a * (0.25 if signf(e.x) == s and absf(e.x) > 0.5 else 1.0)), u)
	if e.style:
		sign_pad(Vector2(x, y), minf(gap * 0.52, 50 * u), a, int(e.side) >= 0)
	elif int(e.id) == CPU:
		machine(Vector2(x, y - 3 * u), minf(gap * 0.50, 46 * u), a)
	else:
		keyboard(Vector2(x, y), 0.19, a, u, int(e.id) == -2)
	var h := minf(20 * u, gap * 0.24)
	say(e.name, Vector2(x, y + gap * 0.27), fitted(e.name, h, 190 * u), fade(BONE_TOP if on else PALE, a), fade(BONE_LOW if on else PALE, a), 1)
	spots.append([Rect2(c - half, y - gap * 0.5, half * 2, gap), "dev%d" % i])


## The computer: a chip with its legs, and its name on it
func machine(c: Vector2, h: float, a: float) -> void:
	var g := fade(GOLD, a)
	var r := Rect2(c - Vector2(h, h) * 0.36, Vector2(h, h) * 0.72)
	for i in 4:
		var t := lerpf(-0.24, 0.24, i / 3.0) * h
		for s: float in [-1.0, 1.0]:
			draw_rect(Rect2(c + Vector2(t - h * 0.028, s * h * 0.43 - h * 0.07), Vector2(h * 0.056, h * 0.14)), g)
			draw_rect(Rect2(c + Vector2(s * h * 0.43 - h * 0.07, t - h * 0.028), Vector2(h * 0.14, h * 0.056)), g)
	draw_rect(r, g)
	draw_rect(r.grow(-h * 0.035), fade(Color(0.09, 0.02, 0.018), a))
	if h > 90:
		draw_rect(r.grow(-h * 0.085), fade(Color(0.55, 0.38, 0.16), a * 0.7), false, h * 0.008)
		say("CPU", c - Vector2(0, h * 0.095), h * 0.19, fade(BONE_TOP, a), fade(BONE_LOW, a), 1)
	else:
		draw_rect(r.grow(-h * 0.20), fade(EMBER, a))


## How hard the computer is, at the foot of its panel
func level_row(r: Rect2, a: float, u: float) -> void:
	var on := row() == "level"
	var y := r.end.y - 128 * u
	var c := r.get_center().x
	if on:
		band(r.position.x + 6 * u, r.end.x - 6 * u, y - 12 * u, 112 * u, a)
	say(words.level, Vector2(c, y), 28 * u, fade(BONE_TOP, a), fade(BONE_LOW, a), 1)
	var w := 27 * u
	for i in 10:
		var q := Rect2(c + (i - 5) * w + 3 * u, y + 46 * u, w - 6 * u, 20 * u)
		draw_rect(q, fade(Color(0.10, 0.06, 0.05), a))
		draw_rect(q, fade((EMBER if on else GOLD) if i < level else Color(0.40, 0.33, 0.26), a), i < level, -1.0 if i < level else 1.4 * u)
	say(words.of % level, Vector2(c, y + 78 * u), 20 * u, fade(PALE, a), fade(PALE, a), 1)
	for s: float in [-1.0, 1.0]:
		arrow(Vector2(c + s * 176 * u, y + 56 * u), s, fade(EMBER if on else GOLD.darkened(0.3), a * (0.25 if level == (10 if s > 0 else 1) else 1.0)), u)
		spots.append([Rect2(c + s * 176 * u - 34 * u, y + 24 * u, 68 * u, 64 * u), "more" if s > 0 else "less"])


## The fight's rules, in a few words; chosen, they open
func rules_row(c: float, y: float, a: float, u: float) -> void:
	var on := row() == "rules"
	var t: String = sheet.brief()
	var h := fitted(t, 24 * u, 720 * u)
	var w := width(words.rules, 28 * u) + 26 * u + width(t, h)
	if on:
		band(c - maxf(w * 0.5 + 60 * u, 330 * u), c + maxf(w * 0.5 + 60 * u, 330 * u), y - 16 * u, 60 * u, a)
	var x := c - w / 2
	say(words.rules, Vector2(x, y), 28 * u, fade(EMBER if on else GOLD, a), fade(GOLD, a))
	say(t, Vector2(x + w - width(t, h), y + 2 * u), h, fade(BONE_TOP if on else PALE, a), fade(BONE_LOW if on else PALE, a))
	spots.append([Rect2(c - w / 2 - 30 * u, y - 16 * u, w + 60 * u, 60 * u), "rules"])


## A pad, in a few strokes
func sign_pad(c: Vector2, h: float, a: float, taken: bool) -> void:
	var t := Color(0.94, 0.90, 0.80, a) if not taken else Color(EMBER, a)
	var pts := PackedVector2Array()
	for q: Array in [[-0.50, -0.42], [-0.22, -0.48], [-0.14, -0.36], [0.14, -0.36], [0.22, -0.48], [0.50, -0.42], [0.72, -0.10], [0.86, 0.42], [0.74, 0.58], [0.56, 0.50], [0.34, 0.18], [-0.34, 0.18], [-0.56, 0.50], [-0.74, 0.58], [-0.86, 0.42], [-0.72, -0.10]]:
		pts.append(c + Vector2(q[0], q[1]) * h)
	draw_colored_polygon(pts, t)
	var d := Color(0.05, 0.02, 0.02, a)
	draw_rect(Rect2(c + Vector2(-0.56, -0.16) * h, Vector2(0.26, 0.08) * h), d)
	draw_rect(Rect2(c + Vector2(-0.47, -0.25) * h, Vector2(0.08, 0.26) * h), d)
	for q: Array in [[0.43, -0.24], [0.43, 0.0], [0.31, -0.12], [0.55, -0.12]]:
		draw_circle(c + Vector2(q[0], q[1]) * h, h * 0.055, d, true, -1, true)


## A keyboard of our own caps: the main keys, or only the number pad's
func keyboard(c: Vector2, k: float, a: float, u: float, number: bool) -> void:
	var s := 38 * u * k
	var rows := [[15, 0.0], [14, 0.25], [13, 0.5]] if not number else [[4, 0.0], [4, 0.0], [4, 0.0], [4, 0.0]]
	var n: float = 15.0 if not number else 4.0
	var w := minf(n * s, 11.2 * s) if not number else n * s * 1.6
	s = w / n
	var tall := (rows.size() + (1 if not number else 0)) * s
	var r := Rect2(c - Vector2(w, tall) / 2, Vector2(w, tall))
	draw_rect(r.grow(s * 0.5), fade(Color(0.42, 0.33, 0.20), a))
	draw_rect(r.grow(s * 0.42), fade(Color(0.055, 0.04, 0.038), a))
	var wasd := [[1, 2], [2, 1], [2, 2], [2, 3]]
	for y in rows.size():
		var off: float = rows[y][1]
		for x in int(rows[y][0]):
			var q := Rect2(r.position + Vector2(x + off, y) * s, Vector2(s, s)).grow(-s * 0.09)
			var hot := not number and [y, x] in wasd
			draw_rect(q, fade(EMBER if hot else Color(0.56, 0.52, 0.45), a))
			if k > 0.5:
				draw_rect(q.grow(-s * 0.06), fade(Color(0.34, 0.05, 0.03) if hot else Color(0.10, 0.085, 0.075), a))
	if not number:
		var q := Rect2(r.position + Vector2(4.2, 3) * s, Vector2(6.2, 1) * s).grow(-s * 0.09)
		draw_rect(q, fade(Color(0.56, 0.52, 0.45), a))
		if k > 0.5:
			draw_rect(q.grow(-s * 0.06), fade(Color(0.10, 0.085, 0.075), a))
