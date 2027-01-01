extends "res://plates.gd"
## The rules of a duel, over whose pad is whose (hold.gd): rounds, fights in a
## series, the clock, the push apart in a kombo, and the game's own kodes, as
## many as wanted. They are the port's rules (src/runtime/debug_menu.c,
## vs_rules_put), kept as each one changes; "original" puts the game's back.

const OF := 101                         # set_sel: rounds, fights, time, slide, the kodes' bits, in force
const IN_FORCE := 5
const VALUES := [[1, 3, 5], [1, 3, 5], [30, 60, 99, 0], [1, 0]]
const TEXT := {
	"es": {"title": "Reglas de la pelea", "rows": ["Rounds", "Peleas", "Tiempo", "Separación en kombos"], "one": ["Un solo round", "Una pelea"], "best": "El mejor de %d", "secs": "%d segundos", "free": "Sin límite",
		"yes": "Sí", "no": "No", "kodes": "Kodes", "orig": "Reglas originales", "back": "Listo", "pick": "Cambiar", "brief": ["%d rounds", "%d peleas", "%d s"], "ones": ["1 round", "", "sin límite de tiempo"], "slide": "sin separación", "kode": ["1 kode", "%d kodes"], "game": "las originales",
		"names": {0: "Sin bloqueo", 1: "Dark kombat", 2: "Correr sin límite", 13: "Jugador 1 a media vida", 14: "Jugador 1 a un cuarto de vida", 15: "Jugador 2 a media vida", 16: "Jugador 2 a un cuarto de vida", 17: "Barras de vida ocultas", 18: "Sin agarres"}},
	"en": {"title": "Fight rules", "rows": ["Rounds", "Fights", "Time", "Kombo push back"], "one": ["A single round", "One fight"], "best": "Best of %d", "secs": "%d seconds", "free": "No limit",
		"yes": "Yes", "no": "No", "kodes": "Kodes", "orig": "Original rules", "back": "Done", "pick": "Change", "brief": ["%d rounds", "%d fights", "%d s"], "ones": ["1 round", "", "no time limit"], "slide": "no push back", "kode": ["1 kode", "%d kodes"], "game": "the original ones",
		"names": {0: "No blocking", 1: "Dark kombat", 2: "Unlimited run", 13: "Player 1 half energy", 14: "Player 1 quarter energy", 15: "Player 2 half energy", 16: "Player 2 quarter energy", 17: "Energy bars hidden", 18: "No throwing"}},
}
const KODES := [0, 1, 2, 13, 14, 15, 16, 17, 18]
const AGAINST := {13: 14, 14: 13, 15: 16, 16: 15}      # a player's two handicaps exclude each other

var game: RefCounted
var words: Dictionary = TEXT.es
var now: Array = [3, 1, 99, 1, 0, 0]
var at := 0                             # 0..3 the rows, 4 original, 5.. the kodes
var up := false
var shown := 0.0
var over := ""


func _ready() -> void:
	set_anchors_and_offsets_preset(PRESET_FULL_RECT)
	mouse_filter = MOUSE_FILTER_IGNORE
	visible = false


func look() -> void:
	words = TEXT.es if spanish else TEXT.en
	for i in 6:
		now[i] = game.sel(OF + i)


func enter() -> void:
	look()
	at = 0
	up = true
	visible = true


func rest() -> void:
	up = false


## The rules in a few words, for the page under this
func brief() -> String:
	if not now[IN_FORCE] or now == [3, 1, 99, 1, 0, 1]:
		return words.game
	var out: Array = []
	for i in 3:
		out.append(words.ones[i] if (now[i] == 1 if i < 2 else now[i] == 0) else words.brief[i] % now[i])
	if not now[3]:
		out.append(words.slide)
	var n: int = KODES.filter(func(k: int): return now[4] >> k & 1).size()
	if n:
		out.append(words.kode[0] if n == 1 else words.kode[1] % n)
	return ", ".join(out.filter(func(t: String): return t != ""))


func said(i: int) -> String:
	var v: int = now[i]
	match i:
		0, 1: return words.one[i] if v == 1 else words.best % v
		2: return words.secs % v if v else words.free
	return words.yes if v else words.no


func change(i: int, way: int) -> void:
	if i < 4:
		var l: Array = VALUES[i]
		put(i, l[posmod(l.find(now[i]) + way, l.size())])
	elif i == 4:
		put(IN_FORCE, 0)
	else:
		var k: int = KODES[i - 5]
		var bits: int = now[4] ^ 1 << k
		if bits >> k & 1 and AGAINST.has(k):
			bits &= ~(1 << AGAINST[k])
		put(4, bits)


func put(i: int, v: int) -> void:
	game.set_sel(OF + i, v)
	look()


func turn_of(what: String) -> void:
	match what:
		"up", "down":
			var way := 1 if what == "down" else -1
			at = posmod(at + way, 5) if at < 5 else 5 + posmod(at - 5 + way, KODES.size())
		"left", "right":
			var way := 1 if what == "right" else -1
			if at < 4:
				change(at, way)
			elif at == 4 and way > 0:
				at = 5 + 7
			elif at >= 5 and way < 0:
				at = mini(at - 5, 4)
		"accept":
			if at < 4:                  # past the values, to the kodes at the other side
				change(at, 1)
			else:
				change(at, 1)
		"kodes":
			at = 5
		"back", "start":
			up = false


func where() -> Array:
	return [at, now.duplicate(), ""]


func clicked(p: Vector2, press: bool) -> void:
	over = spot_at(p)
	if over.begins_with("row"):
		at = over.substr(3).to_int()
		if press:
			var r := Rect2()
			for s: Array in spots:
				if s[1] == over:
					r = s[0]
			change(at, -1 if at < 4 and p.x < r.position.x + r.size.x * 0.62 and p.x > r.position.x + r.size.x * 0.42 else 1)
	elif press and over:
		turn_of(over)


func tick(delta: float) -> void:
	shown = move_toward(shown, 1.0 if up else 0.0, delta * 6.0)
	visible = shown > 0
	if visible:
		queue_redraw()


func _draw() -> void:
	var u := minf(size.y / 1080.0, size.x / 1840.0)
	var a := smoothstep(0.0, 1.0, shown)
	var c := size.x / 2
	spots = []
	draw_rect(Rect2(Vector2.ZERO, size), Color(0.012, 0.005, 0.007, 0.55 * a))
	say(words.title, Vector2(c, 100 * u), 54 * u, fade(Color(1.0, 0.86, 0.52), a), fade(Color(0.72, 0.43, 0.12), a), 1, 0.14)
	rule(Vector2(c, 182 * u), 520 * u, a, u)
	var x := c - 760 * u
	var w := 720 * u
	for i in 5:
		var y := (270 + i * 104 + (40 if i == 4 else 0)) * u
		var on := i == at
		if on:
			band(x, x + w, y - 22 * u, 78 * u, a)
		var mid := x + w * 0.72
		if i < 4:
			say(words.rows[i], Vector2(x + 30 * u, y), fitted(words.rows[i], 31 * u, w * 0.40), fade(BONE_TOP if on else PALE, a), fade(BONE_LOW if on else PALE, a))
			say(said(i), Vector2(mid, y), fitted(said(i), 29 * u, w * 0.36), fade(EMBER, a), fade(GOLD, a), 1)
			for s: float in [-1.0, 1.0]:
				arrow(Vector2(mid + s * 172 * u, y + 15 * u), s, fade(EMBER if on else GOLD.darkened(0.4), a), u)
		else:
			var plain: bool = not now[IN_FORCE]
			say(words.orig, Vector2(x + 30 * u, y), 31 * u, fade(EMBER if on else GOLD, a * (0.45 if plain else 1.0)), fade(GOLD, a * (0.45 if plain else 1.0)))
		if i < 3:
			hair(y + 68 * u, x, x + w, a, u)
		spots.append([Rect2(x, y - 22 * u, w, 78 * u), "row%d" % i])
	x = c + 90 * u
	w = 670 * u
	say(words.kodes, Vector2(x + 30 * u, 262 * u), 33 * u, fade(EMBER, a), fade(GOLD, a))
	for i in KODES.size():
		var y := (332 + i * 62) * u
		var on := i + 5 == at
		var has: bool = now[4] >> KODES[i] & 1
		if on:
			band(x, x + w, y - 16 * u, 58 * u, a)
		var q := Rect2(x + 30 * u, y - 2 * u, 28 * u, 28 * u)
		draw_rect(q, fade(Color(0.07, 0.03, 0.03), a))
		draw_rect(q, fade(EMBER if has or on else Color(0.45, 0.37, 0.28), a), false, 2 * u)
		if has:
			draw_polyline([q.position + Vector2(6, 15) * u, q.position + Vector2(12, 22) * u, q.position + Vector2(23, 6) * u], fade(EMBER, a), 4 * u, true)
		say(words.names[KODES[i]], Vector2(x + 78 * u, y), 27 * u, fade(BONE_TOP if on or has else PALE, a), fade(BONE_LOW if on or has else PALE, a))
		spots.append([Rect2(x, y - 16 * u, w, 58 * u), "row%d" % (i + 5)])
	var e := size.x - 74 * u
	for h: Array in [["back", words.back], ["pick", words.pick]]:
		e = hint(h[0], h[1], e, 1012 * u, a, u)
