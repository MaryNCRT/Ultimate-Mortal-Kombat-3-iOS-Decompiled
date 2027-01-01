extends "res://plates.gd"
## What a practice shows over its fight, after Mortal Kombat X's: his moves at the
## left, with how far into each kombo the player is; what is pressed at the right;
## the last kombo's hits and damage, and the best one. And for the finishers, the
## one asked for and how far he has to stand. It is all the game's own numbers
## (src/runtime/godot_trainer.h), which stops drawing its panels meanwhile.

enum {ON = 112, MOVE, UNLIMITED, DISTANCE, ONE, INPUT, WHO, SERIAL, D, LO, HI, FLAGS, LOGS, HITS, DAMAGE, HELD, FACING, LOG = 140, FRAMES = 160}
enum {ANYWHERE = 1, INSIDE = 2, NOW = 4, WINDOW = 8, MERCY = 16, AFTER_MERCY = 32, THERE = 64}
const TRAIN_MOVES := 67                 # godot_pause.h
const TRAIN_INPUTS := 68
const TEXT := {
	"es": {"lists": ["Golpes especiales", "Fatalities", "Kombos"], "hits": "Golpes", "damage": "Daño", "best": "Mejor", "wait": "Preparando el finish him", "step": "Paso %d de 2",
		"again": "Reiniciar", "next": "Siguiente fatality", "one": "Un botón", "none": "Este luchador no tiene fatalities",
		"close": "Muy cerca: aléjate %d", "far": "Muy lejos: acércate %d", "good": "Distancia perfecta: hazlo", "any": "Desde cualquier distancia", "mercy": "Haz el mercy", "mercy_first": "Primero haz mercy",
		"await": "Espera el finish him", "no": "El juego no lo permite ahora", "nearly": "En su sitio: espera", "mercy_far": "Aléjate para el mercy"},
	"en": {"lists": ["Special moves", "Finishers", "Kombos"], "hits": "Hits", "damage": "Damage", "best": "Best", "wait": "Setting up finish him", "step": "Step %d of 2",
		"again": "Restart", "next": "Next fatality", "one": "One button", "none": "This fighter has no finishers",
		"close": "Too close: step back %d", "far": "Too far: step in %d", "good": "Perfect distance: do it", "any": "From any distance", "mercy": "Do the mercy", "mercy_first": "Do a mercy first",
		"await": "Wait for finish him", "no": "The game does not allow it now", "nearly": "In place: wait", "mercy_far": "Step back for the mercy"},
}
const GREEN := Color(0.52, 0.90, 0.40)
const LOST := 0.9                       # seconds without the next button, and the kombo starts again

var game: RefCounted
var dir := ""
var words: Dictionary = TEXT.es
var data := {}
var state := 0
var serial := -1
var shown := 0.0
var clock := 0.0
var held := 0
var steps: Array = []                   # each kombo's buttons: [file, the way held with it or -1]
var got: Array = []                     # how many of them he has done
var since: Array = []
var done: Array = []                    # seconds since it was finished, for its light
var hits := 0
var damage := 0
var best := 0
var seen := 0.0                         # the kombo's numbers, going away after a while
var section := -1


func _ready() -> void:
	set_anchors_and_offsets_preset(PRESET_FULL_RECT)
	mouse_filter = MOUSE_FILTER_IGNORE
	texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR_WITH_MIPMAPS
	visible = false
	game.set_sel(ON, 1)


func read() -> void:
	var file := dir.path_join("godot-trainer.json")
	if not game.trainer(file):
		return
	var d: Variant = JSON.parse_string(FileAccess.get_file_as_string(file))
	if not d is Dictionary:
		return
	data = d
	spanish = int(d.es) != 0
	words = TEXT.es if spanish else TEXT.en
	steps = []
	for r: Array in d.page.lists[2]:
		steps.append(buttons_of(r[2]))
	got = []
	since = []
	done = []
	for i in steps.size():
		got.append(0)
		since.append(0.0)
		done.append(9.0)


## A kombo's inputs as buttons to press, each with the way it is held with
func buttons_of(list: Array) -> Array:
	var out := []
	var way := -1
	for v: Variant in list:
		if v is String and v.begins_with("="):
			continue
		if v is String:
			out.append([v, way])
			way = -1
		elif int(v) < 6:
			way = int(v)
	return out


func mind(delta: float) -> void:
	var now: int = game.sel(ON)
	if now and now != state and state == 0:
		best = 0
		seen = 0.0
	state = now
	shown = move_toward(shown, 1.0 if state else 0.0, delta * 8.0)
	visible = shown > 0
	if not visible or state == 0:
		return
	clock += delta
	var s: int = game.sel(SERIAL)
	if s != serial:
		serial = s
		read()
	if data.is_empty():
		return
	pad_style = clampi(game.option(4), 0, 5)
	section = game.sel(TRAIN_MOVES) - 1
	mind_kombos(delta)
	var n: int = game.sel(HITS)
	if n > 1:
		hits = n
		damage = game.sel(DAMAGE)
		best = maxi(best, damage)
		seen = 4.0
	seen = move_toward(seen, 0.0, delta)
	queue_redraw()


## The buttons newly down against the next one of each kombo
func mind_kombos(delta: float) -> void:
	var now: int = game.sel(HELD)
	var fresh := now & ~held
	held = now
	var files := []
	for i in data.buttons.size():
		if fresh >> (4 + i) & 1 and data.buttons[i]:
			files.append(data.buttons[i])
	var left: bool = game.sel(FACING) == 1
	for k in steps.size():
		done[k] += delta
		since[k] += delta
		if got[k] and since[k] > LOST:
			got[k] = 0
		for f: String in files:
			if steps[k].is_empty():
				break
			var want: Array = steps[k][got[k]]
			if f == want[0] and with_way(now, want[1], left):
				got[k] += 1
				since[k] = 0.0
				if got[k] >= steps[k].size():
					got[k] = 0
					done[k] = 0.0
			else:
				got[k] = 1 if f == steps[k][0][0] and with_way(now, steps[k][0][1], left) else 0
				since[k] = 0.0


func with_way(now: int, way: int, left: bool) -> bool:
	if way < 0:
		return true
	var ahead := 4 if left else 8
	var behind := 8 if left else 4
	var need: int = [ahead, behind, 1, 2, 2 | ahead, 2 | behind][way]
	return now & need == need


func _draw() -> void:
	var u := minf(size.y / 1080.0, size.x / 1840.0)
	var a := smoothstep(0.0, 1.0, shown)
	if data.is_empty():
		return
	match state:
		1:
			if section >= 0 and section < 3:
				draw_moves(a, u)
			if game.sel(TRAIN_INPUTS):
				draw_inputs(a, u)
			draw_kombo(a, u)
		2:
			draw_finisher(a, u)
			if game.sel(INPUT):
				draw_inputs(a, u)
		3:                              # on the way to FINISH HIM, fast and unseen
			draw_rect(Rect2(Vector2.ZERO, size), Color(0, 0, 0, 1))
			say(words.wait, size / 2 - Vector2(0, 24 * u), 36 * u, fade(BONE_TOP, 1), fade(BONE_LOW, 1), 1, 0.14)
			rule(size / 2 + Vector2(0, 42 * u), (220 + 60 * sin(clock * 3)) * u, 1, u)


## A strip that goes out to one side, for what is written over the fight
func veil(r: Rect2, out: float, a: float) -> void:
	var c := Color(0.02, 0.008, 0.01, 0.74 * a)
	var x := r.position.x if out > 0 else r.end.x
	var m := r.position.x + r.size.x * (0.62 if out > 0 else 0.38)
	var e := r.end.x if out > 0 else r.position.x
	draw_polygon([Vector2(x, r.position.y), Vector2(m, r.position.y), Vector2(m, r.end.y), Vector2(x, r.end.y)], [c, c, c, c])
	draw_polygon([Vector2(m, r.position.y), Vector2(e, r.position.y), Vector2(e, r.end.y), Vector2(m, r.end.y)], [c, fade(c, 0), fade(c, 0), c])


func draw_moves(a: float, u: float) -> void:
	var rows: Array = data.page.lists[section]
	var w := 400 * u
	var x := 24 * u
	var y := 236 * u
	var gap := minf(72.0, 620.0 / maxi(rows.size(), 1)) * u
	veil(Rect2(0, y - 14 * u, w + 70 * u, 58 * u + gap * rows.size() + 14 * u), 1.0, a)
	say(words.lists[section], Vector2(x, y), 27 * u, fade(EMBER, a), fade(GOLD, a), 0, 0.12)
	draw_polygon([Vector2(0, y + 36 * u), Vector2(w, y + 37 * u), Vector2(0, y + 38.5 * u)], [fade(GOLD, a), Color(GOLD, 0), fade(GOLD, a)])
	y += 46 * u
	for i in rows.size():
		var r: Array = rows[i]
		var kombo := section == 2
		var lit: float = clampf(1.0 - done[i] / 0.9, 0.0, 1.0) if kombo and i < done.size() else 0.0
		if lit > 0:
			draw_polygon([Vector2(0, y), Vector2(w, y), Vector2(w, y + gap), Vector2(0, y + gap)], [Color(GREEN, 0.40 * lit * a), Color(GREEN, 0), Color(GREEN, 0), Color(GREEN, 0.40 * lit * a)])
		var nh := minf(23 * u, gap * 0.32)
		var name_ := clean(r[0])
		say(name_, Vector2(x, y + gap * 0.06), fitted(name_, nh, w), fade(BONE_TOP.lerp(GREEN, lit), a), fade(BONE_LOW.lerp(GREEN, lit), a))
		var ih := minf(33 * u, gap * 0.47)
		ih *= minf(1.0, w / maxf(inputs(r[2], Vector2.ZERO, ih, 0), 1.0))
		var p := Vector2(x, y + gap * 0.46)
		if kombo and i < got.size() and got[i] > 0:     # what is done of it, lit
			var n := 0
			var k := 0
			while n < r[2].size() and k < got[i]:
				k += int(r[2][n] is String and not r[2][n].begins_with("="))
				n += 1
			var far := inputs(r[2].slice(0, n), Vector2.ZERO, ih, 0)
			draw_rect(Rect2(p.x - 3 * u, p.y - 2 * u, far + 3 * u, ih + 5 * u), Color(GREEN, 0.22 * a))
			draw_rect(Rect2(p.x - 3 * u, p.y + ih + 2 * u, far + 3 * u, 2.5 * u), Color(GREEN, 0.95 * a))
		inputs(r[2], p, ih, a)
		y += gap


func draw_inputs(a: float, u: float) -> void:
	var n := mini(game.sel(LOGS), 11)
	if n <= 0:
		return
	var w := 190 * u
	var x := size.x - w
	var y := 236 * u
	var h := 40 * u
	veil(Rect2(x - 50 * u, y - 10 * u, w + 50 * u, n * h + 20 * u), -1.0, a)
	for i in n:
		var v: int = game.sel(LOG + i)
		var b := a * (1.0 - 0.055 * i)
		var list := []
		if v & 2 and v & 8: list.append(4)
		elif v & 2 and v & 4: list.append(5)
		elif v & 2: list.append(3)
		else:
			if v & 1: list.append(2)
			if v & 8: list.append(0)
			elif v & 4: list.append(1)
		for k in data.buttons.size():
			if v >> (4 + k) & 1 and data.buttons[k]:
				list.append(data.buttons[k])
		var t := str(mini(game.sel(FRAMES + i), 99))
		var at := Vector2(x, y + i * h)
		say(t, Vector2(at.x + 34 * u - width(t, 19 * u), at.y + 10 * u), 19 * u, fade(PALE, b), fade(PALE, b))
		var ih := 30 * u
		ih *= minf(1.0, (w - 62 * u) / maxf(inputs(list, Vector2.ZERO, ih, 0), 1.0))
		inputs(list, Vector2(at.x + 50 * u, at.y + 5 * u), ih, b)


## The last kombo: how many, how much, and the best so far
func draw_kombo(a: float, u: float) -> void:
	if best <= 0:
		return
	var c := size.x / 2
	var y := 962 * u
	var w := 640 * u
	var k := Color(0.02, 0.008, 0.01, 0.74 * a)
	draw_polygon([Vector2(c - w / 2, y), Vector2(c, y), Vector2(c, y + 84 * u), Vector2(c - w / 2, y + 84 * u)], [fade(k, 0), k, k, fade(k, 0)])
	draw_polygon([Vector2(c, y), Vector2(c + w / 2, y), Vector2(c + w / 2, y + 84 * u), Vector2(c, y + 84 * u)], [k, fade(k, 0), fade(k, 0), k])
	rule(Vector2(c, y), w / 2, a, u, false)
	var on := clampf(seen, 0.0, 1.0)
	var all := [[words.hits, str(hits)], [words.damage, "%d%%" % damage], [words.best, "%d%%" % best]]
	for i in 3:
		var x := c + (i - 1) * 190 * u
		var b := a * (1.0 if i == 2 else 0.45 + 0.55 * on)
		say(all[i][1], Vector2(x, y + 12 * u), 38 * u, fade(Color(1.0, 0.90, 0.62), b), fade(EMBER if i < 2 else GOLD, b), 1)
		say(all[i][0], Vector2(x, y + 56 * u), 18 * u, fade(PALE, b), fade(PALE, b), 1, 0.12)


func draw_finisher(a: float, u: float) -> void:
	var list: Array = data.finishers
	var c := size.x / 2
	var y := 214 * u
	var w := 760 * u
	var k := Color(0.02, 0.008, 0.01, 0.80 * a)
	var f: int = game.sel(FLAGS)
	var tall := (158.0 if game.sel(DISTANCE) and f & THERE else 74.0) * u
	for s: float in [-1.0, 1.0]:
		draw_polygon([Vector2(c, y), Vector2(c + s * w * 0.36, y), Vector2(c + s * w * 0.36, y + tall), Vector2(c, y + tall)], [k, k, k, k])
		draw_polygon([Vector2(c + s * w * 0.36, y), Vector2(c + s * w * 0.58, y), Vector2(c + s * w * 0.58, y + tall), Vector2(c + s * w * 0.36, y + tall)], [k, fade(k, 0), fade(k, 0), k])
	rule(Vector2(c, y), w * 0.58, a, u, false)
	if list.is_empty():
		say(words.none, Vector2(c, y + 24 * u), 27 * u, fade(PALE, a), fade(PALE, a), 1)
		return
	var m: Dictionary = list[clampi(game.sel(MOVE), 0, list.size() - 1)]
	var two: bool = int(m.kind) == 3    # an animality comes after a mercy
	var first := two and f & AFTER_MERCY != 0
	var name_ := clean("Mercy" if first else m.name)
	var seq: Array = data.mercy if first else m.inputs
	var nh := 32 * u
	var ih := 40 * u
	var gap := 34 * u
	var nw := width(name_, nh)
	var iw := inputs(seq, Vector2.ZERO, ih, 0)
	var fit := minf(1.0, w * 0.96 / (nw + gap + iw))
	nh *= fit
	ih *= fit
	nw = width(name_, nh)
	iw = inputs(seq, Vector2.ZERO, ih, 0)
	var x := c - (nw + gap + iw) / 2
	var mid := y + 38 * u
	say(name_, Vector2(x, mid - nh / 2), nh, fade(EMBER, a), fade(GOLD, a))
	inputs(facing(seq), Vector2(x + nw + gap, mid - ih / 2), ih, a)
	if two:
		var t: String = words.step % (1 if first else 2)
		say(t, Vector2(c, y - 32 * u), 21 * u, fade(BONE_TOP, a), fade(BONE_LOW, a), 1, 0.12)
	if game.sel(DISTANCE) and f & THERE:
		draw_far(c, y + 78 * u, a, u, f, first, two)
	draw_keys(a, u)


## The arrows as he looks: his forward is to the left when he faces there
func facing(seq: Array) -> Array:
	if game.sel(FACING) != 1:
		return seq
	return seq.map(func(v: Variant) -> Variant: return v if v is String or int(v) > 5 else [1, 0, 2, 3, 5, 4][int(v)])


func draw_far(c: float, y: float, a: float, u: float, f: int, first: bool, two: bool) -> void:
	var d: int = game.sel(D)
	var lo: int = game.sel(LO)
	var hi: int = game.sel(HI)          # -1 no end
	var t := ""
	var tone := Color(1.0, 0.45, 0.30)
	if f & NOW and (f & INSIDE or lo < 0):
		t = words.mercy if first else words.good
		tone = GREEN
	elif not f & WINDOW:
		t = words.await
		tone = PALE
	elif lo < 0:
		t = words.mercy_first if two and not f & MERCY else words.no
	elif d < lo:
		t = words.mercy_far if first else words.close % (lo - d)
	elif hi >= 0 and d > hi:
		t = words.far % (d - hi)
	else:
		t = words.nearly
		tone = PALE
	say(t, Vector2(c, y), 25 * u, fade(tone.lightened(0.25), a), fade(tone, a), 1)
	if first:
		return
	# the way between the two: where it can be done in green, and him on it
	var half := 290 * u
	var bar := Rect2(c - half, y + 46 * u, half * 2, 9 * u)
	draw_rect(bar.grow(2.5 * u), fade(Color(0.42, 0.33, 0.20), a))
	draw_rect(bar, fade(Color(0.05, 0.025, 0.025), a))
	var end := maxf(maxi(d, (lo if hi < 0 else hi) if lo >= 0 else d) * 1.25 + 8, 1)
	if lo >= 0:
		var p := bar.position.x + bar.size.x * lo / end
		var q := bar.end.x if hi < 0 else bar.position.x + bar.size.x * hi / end
		draw_rect(Rect2(p, bar.position.y, maxf(q - p, 4 * u), bar.size.y), fade(GREEN.darkened(0.15), a))
	var at := Vector2(bar.position.x + bar.size.x * minf(d / end, 1.0), bar.get_center().y)
	draw_colored_polygon([at + Vector2(0, -15) * u, at + Vector2(9, 0) * u, at + Vector2(0, 15) * u, at + Vector2(-9, 0) * u], fade(Color(0, 0, 0), a))
	draw_colored_polygon([at + Vector2(0, -12) * u, at + Vector2(7, 0) * u, at + Vector2(0, 12) * u, at + Vector2(-7, 0) * u], fade(BONE_TOP, a))


func draw_keys(a: float, u: float) -> void:
	var all := [[data["keys"][0], words.again], [data["keys"][1], words.next]] + ([[data["keys"][2], words.one]] if game.sel(ONE) else [])
	var h := 34 * u
	var w := -44 * u
	for k: Array in all:
		w += inputs([k[0]], Vector2.ZERO, h, 0) + 10 * u + width(k[1], 23 * u) + 44 * u
	var y := 1012 * u
	var d := Color(0.02, 0.008, 0.01, 0.74 * a)
	var c := size.x / 2
	for s: float in [-1.0, 1.0]:
		draw_polygon([Vector2(c, y - 12 * u), Vector2(c + s * (w * 0.5 + 120 * u), y - 12 * u), Vector2(c + s * (w * 0.5 + 120 * u), y + 46 * u), Vector2(c, y + 46 * u)], [d, fade(d, 0), fade(d, 0), d])
	var x := c - w / 2
	for k: Array in all:
		x += inputs([k[0]], Vector2(x, y), h, a) + 10 * u
		x += say(k[1], Vector2(x, y + 6 * u), 23 * u, fade(BONE_TOP, a), fade(BONE_LOW, a)) + 44 * u
