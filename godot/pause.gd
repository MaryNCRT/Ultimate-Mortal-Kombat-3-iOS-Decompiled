extends "res://letters.gd"
## The pause of a fight: the menu, with the fighter's moves over it, and the
## whole list. It lies on the game's own picture, dark; the game stays paused
## under it and does what is picked (src/runtime/godot_pause.h).

const ON := 64                          # godot_pause.h has the same
const DO := 65
const ROWS := 66
const TRAIN_MOVES := 67
const TRAIN_INPUTS := 68
const LOOK := 69
enum { NOTHING, RESUME, EXIT, MOVES, MENU, BUTTONS_, AUDIO, VIDEO, MOVES_ON, INPUTS_ON, PHOTO, MOVES_ON_BACK }

const FACES := ["KANO", "SONYA", "JAX", "NIGHTWOLF", "SUBZERO", "STRYKER", "SINDEL", "SEKTOR", "CYRAX", "KUNGLAO", "KABAL", "SHEEVA",
		"SHANGTSUNG", "LIUKANG", "SMOKE", "KITANA", "JADE", "MILEENA", "SCORPION", "REPTILE", "ERMAC", "OLDSUBZERO", "OLDSMOKE",
		"NOOBSAIBOT", "MOTARO", "SHAOKAHN", "RAIN"]
const TEXT := {
	"en": {"key": "Key moves", "finish": "Finishers", "resume": "Resume", "moves": "Move list", "buttons": "Button setup", "audio": "Audio",
		"video": "Video", "photo": "Photo mode", "exit": "Quit fight", "cancel": "Cancel", "confirm": "Quit", "seen": "Moves on screen",
		"typed": "Inputs on screen", "off": "Off", "on": "On", "lists": ["Special moves", "Finishers", "Kombos"], "paused": "Player %d paused",
		"layout": "Player %d - %d buttons", "back": "Back", "pick": "Select", "see": "See", "none": "No moves of this kind",
		"switch": "Switch", "call": "Call partner"},
	"es": {"key": "Movimientos clave", "finish": "Remates", "resume": "Continuar", "moves": "Movimientos", "buttons": "Botones", "audio": "Audio",
		"video": "Video", "photo": "Modo foto", "exit": "Salir de la pelea", "cancel": "Cancelar", "confirm": "Salir", "seen": "Movimientos en pantalla",
		"typed": "Botones en pantalla", "off": "No", "on": "Sí", "lists": ["Especiales", "Remates", "Kombos"], "paused": "Jugador %d en pausa",
		"layout": "Jugador %d - %d botones", "back": "Volver", "pick": "Elegir", "see": "Ver a", "none": "No tiene movimientos de este tipo",
		"switch": "Cambiar", "call": "Llamar al compañero"}}
const PLAIN := {"À": "A", "Â": "A", "Ä": "A", "Ã": "A", "Ç": "C", "È": "E", "Ê": "E", "Ë": "E", "Ì": "I", "Î": "I", "Ï": "I", "Ò": "O", "Ô": "O",
		"Ö": "O", "Ù": "U", "Û": "U", "Ü": "U", "ß": "SS", "Œ": "OE", "’": " ", "'": " ", "&": "-", "/": "-"}
const RED := Color(0.62, 0.05, 0.04)
const PALE := Color(0.62, 0.59, 0.54)   # what is not chosen

var game: RefCounted
var dir := ""
var words: Dictionary = TEXT.en
var state := 0                          # the game's: 0, 1 the menu, 2 the moves, 3 its options over it
var at := 0
var sure := -1                          # leaving: 0 cancel, 1 yes
var from_menu := false                  # the list was opened from the menu
var tab := 0
var page := 0
var data := {}
var look := -1
var shown := 0.0
var glide := 0.0
var aside := 0.0                        # the menu steps aside for the question
var turned := 1.0
var want := NOTHING                     # picked, and done once the key is let go
var waited := 0.0
var over := ""
var small := {}                         # pictures by file


func _ready() -> void:
	set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	visible = false
	game.set_sel(ON, 1)


func loudness() -> int:
	return clampi(game.option(2), 0, 100)


func where() -> Array:
	return [state + (1 if sure >= 0 else 0), [at, sure, page], [tab, game.sel(TRAIN_MOVES), game.sel(TRAIN_INPUTS)], ""]


## The game's pause as it is now; called in every frame
func mind(delta: float) -> void:
	var now: int = game.sel(ON)
	if now != state:
		var was := state
		state = now
		if now == 1 or now == 2:
			pad_awake = false           # what is down now opened it
			pad_held = {}
			want = NOTHING
			sure = -1
			if was == 0:
				at = 0
				glide = 0
				tab = 0
				page = 0
				from_menu = false
				pad_style = clampi(game.option(4), 0, 5)
				pad = Input.get_connected_joypads().any(func(d: int): return Input.is_joy_button_pressed(d, JOY_BUTTON_START) or Input.is_joy_button_pressed(d, JOY_BUTTON_BACK))
			if now == 2:
				turned = 0.0
			read()
		elif now == 0:
			mouse_default_cursor_shape = CURSOR_ARROW
	if state and game.sel(LOOK) != look:        # F4 is seen at once
		read()
	var there := state == 1 or state == 2
	shown = move_toward(shown, 1.0 if there else 0.0, delta * (7.0 if there else 9.0))
	visible = shown > 0
	if not visible:
		return
	if there:
		for t: String in pad_turns(delta):
			hear(t)
	glide = lerpf(glide, at, 1 - exp(-delta * 22))
	aside = move_toward(aside, 1.0 if sure >= 0 else 0.0, delta * 6.0)
	turned = move_toward(turned, 1.0, delta * 6.0)
	if want:                            # the key is let go first: the fight would read it too
		waited += delta
		if waited > 0.6 or not (Input.is_anything_pressed() or not pads_down().is_empty()):
			game.set_sel(DO, want)
			want = NOTHING
	queue_redraw()


func read() -> void:
	look = game.sel(LOOK)
	var file := dir.path_join("godot-pause.json")
	if not game.pause(file):
		return
	var d: Variant = JSON.parse_string(FileAccess.get_file_as_string(file))
	if d is Dictionary and d.has("pages"):
		take(d)


func take(d: Dictionary) -> void:
	data = d
	spanish = int(d.es) != 0
	words = TEXT.es if spanish else TEXT.en
	page = clampi(page, 0, data.pages.size() - 1)


func items() -> Array:
	var out := [["resume", RESUME], ["moves", MOVES]]
	var more: int = game.sel(ROWS)
	if more & 1:
		out += [["seen", MOVES_ON], ["typed", INPUTS_ON]]
	if more & 2:
		out.append(["photo", PHOTO])
	return out + [["buttons", BUTTONS_], ["audio", AUDIO], ["video", VIDEO], ["exit", EXIT]]


# ------------------------------------------------------------------- input

func pads_down() -> Dictionary:
	var out := super()
	if state == 2:                      # the shoulders turn the pages
		for d in Input.get_connected_joypads():
			if Input.is_joy_button_pressed(d, JOY_BUTTON_LEFT_SHOULDER):
				out["left"] = true
			if Input.is_joy_button_pressed(d, JOY_BUTTON_RIGHT_SHOULDER):
				out["right"] = true
	return out


func _input(e: InputEvent) -> void:
	if state != 1 and state != 2 or OS.has_environment("UMK3_GODOT_DEAF"):
		return
	if e is InputEventMouseMotion:
		over = spot_at(e.position)
		if over.begins_with("row") and sure < 0:
			at = over.substr(3).to_int()
		elif over.begins_with("sure"):
			sure = over.substr(4).to_int()
		mouse_default_cursor_shape = CURSOR_POINTING_HAND if over else CURSOR_ARROW
	elif e is InputEventMouseButton and e.pressed and e.button_index == MOUSE_BUTTON_LEFT:
		pad = false
		var s := spot_at(e.position)
		if s.is_empty():
			return
		var was := where()
		if s.begins_with("row"):
			sure = -1
			at = s.substr(3).to_int()
			choose()
		elif s.begins_with("sure"):
			sure = s.substr(4).to_int()
			choose()
		elif s.begins_with("tab"):
			tab = s.substr(3).to_int()
			turned = 0.0
		else:
			turn_of(s)
		heard(was)
	elif e is InputEventKey and e.pressed:
		var t := ""
		if e.keycode == KEY_BACKSPACE:
			t = "" if e.echo else "back"
		elif e.keycode == KEY_ESCAPE:   # the game's options, over the pause
			return
		else:
			t = key_turn(e)
			if t.is_empty():
				t = {KEY_W: "up", KEY_S: "down", KEY_A: "left", KEY_D: "right", KEY_Q: "left", KEY_E: "right"}.get(e.physical_keycode, "")
		if t.is_empty() or t == "none":
			return
		pad = false
		hear(t)


func hear(t: String) -> void:
	var was := where()
	turn_of(t)
	heard(was)


func turn_of(what: String) -> void:
	if want or data.is_empty():
		return
	if state == 2:
		match what:
			"left", "right":
				tab = posmod(tab + (1 if what == "right" else -1), 3)
				turned = 0.0
			"options", "up", "down":
				page = posmod(page + (-1 if what == "up" else 1), data.pages.size())
				turned = 0.0
			"back": pick(MENU if from_menu else RESUME)
		return
	if sure >= 0:
		match what:
			"left", "right": sure = 1 - sure
			"accept": choose()
			"back": sure = -1
		return
	var rows := items()
	at = clampi(at, 0, rows.size() - 1)
	match what:
		"up", "down": at = posmod(at + (1 if what == "down" else -1), rows.size())
		"accept": choose()
		"back": pick(RESUME)
		"left", "right":
			if rows[at][1] == INPUTS_ON or rows[at][1] == MOVES_ON:
				game.set_sel(DO, INPUTS_ON if rows[at][1] == INPUTS_ON else MOVES_ON if what == "right" else MOVES_ON_BACK)


func choose() -> void:
	if want:
		return
	if sure == 0:
		sure = -1
	elif sure == 1:
		pick(EXIT)
	else:
		var what: int = items()[at][1]
		if what == EXIT:
			sure = 0
		elif what == INPUTS_ON or what == MOVES_ON:
			game.set_sel(DO, what)
		else:
			from_menu = what == MOVES
			pick(what)


func pick(what: int) -> void:
	want = what
	waited = 0.0
	if what == RESUME or (what == EXIT):
		sound("back" if what == RESUME else "accept")


# ------------------------------------------------------------------ pieces

## The game's text in the letters there are
func clean(text: String) -> String:
	var out := ""
	for c in text.strip_edges():
		var k := c.to_upper()
		out += c if c == " " or glyphs.glyphs.has(k) else str(PLAIN.get(k, ""))
	return out.strip_edges()


func fitted(text: String, h: float, room: float) -> float:
	var w := width(text, h)
	return h if w <= room else h * room / w


func small_picture(file: String) -> Texture2D:
	if not small.has(file):
		var im: Image = null
		for p: String in [folder().path_join(file), folder().get_base_dir().path_join("base/textures").path_join(file)]:
			if FileAccess.file_exists(p):
				im = Image.load_from_file(p)
				break
		if im:
			im.generate_mipmaps()
		small[file] = ImageTexture.create_from_image(im) if im else null
	return small[file]


const HEAD := [Vector2(0.50, 0.0), Vector2(0.02, -0.42), Vector2(0.02, -0.16), Vector2(-0.46, -0.16), Vector2(-0.46, 0.16), Vector2(0.02, 0.16), Vector2(0.02, 0.42)]
const LETTERS_ := {6: "HP", 7: "LP", 8: "HK", 9: "LK", 10: "B", 11: "R", 12: "S", 13: "K", 14: "P"}

## A move's inputs from `p`, `h` high; how wide they are. `a` 0 only measures.
func inputs(list: Array, p: Vector2, h: float, a: float) -> float:
	var x := p.x
	for v: Variant in list:
		var step := h * 1.12
		if v is String and v.begins_with("="):
			var t: String = v.substr(1)
			if t == "(" or t == ")":
				step = h * 0.34
				if a > 0:
					var s := 1.0 if t == "(" else -1.0
					draw_arc(Vector2(x + h * (0.17 + s * 0.38), p.y + h * 0.5), h * 0.52, PI - 0.95 if s > 0 else -0.95, PI + 0.95 if s > 0 else 0.95, 14, fade(PALE, a), h * 0.07, true)
			elif t == "/":
				step = h * 0.46
				if a > 0:
					draw_line(Vector2(x + h * 0.08, p.y + h * 0.88), Vector2(x + h * 0.34, p.y + h * 0.12), fade(PALE, a), h * 0.08, true)
			else:
				t = clean(t)
				step = width(t, h * 0.62) + h * 0.26
				if a > 0:
					say(t, Vector2(x, p.y + h * 0.19), h * 0.62, fade(BONE_TOP, a), fade(BONE_LOW, a))
		elif v is String and "/kb/" in v:
			var w := key_cap(key_name(v), Vector2(x + h * 0.07, p.y - h * 0.04), h * 1.08, a)
			step = w + h * 0.21
		elif v is String:
			var t := small_picture(v)
			if t:
				var w := h * t.get_width() / t.get_height()
				step = w + h * 0.12
				if a > 0:
					draw_texture_rect(t, Rect2(x, p.y - h * 0.04, w * 1.08, h * 1.08), false, Color(1, 1, 1, a))
		else:
			var n := int(v)
			var c := Vector2(x + h * 0.5, p.y + h * 0.5)
			if n == 15:
				step = h * 0.62
				if a > 0:
					c.x = x + h * 0.25
					draw_rect(Rect2(c - Vector2(h * 0.17, h * 0.045), Vector2(h * 0.34, h * 0.09)), fade(PALE, a))
					draw_rect(Rect2(c - Vector2(h * 0.045, h * 0.17), Vector2(h * 0.09, h * 0.34)), fade(PALE, a))
			elif n < 6:
				if a > 0:
					var turn: float = [0.0, PI, -PI * 0.5, PI * 0.5, PI * 0.25, PI * 0.75][maxi(n, 0)]
					for k in 2:
						var pts := PackedVector2Array()
						for q: Vector2 in HEAD:
							pts.append(c + (q * h * 0.92).rotated(turn) + (Vector2(0, h * 0.05) if k == 0 else Vector2.ZERO))
						draw_colored_polygon(pts, Color(0, 0, 0, 0.7 * a) if k == 0 else fade(Color(0.86, 0.83, 0.76), a))
			elif a > 0:
				say(LETTERS_.get(n, ""), Vector2(c.x, p.y + h * 0.2), h * 0.6, fade(EMBER, a), fade(GOLD, a), 1)
		x += step
	return x - p.x


const KEYS := {"BACKSPACE": ["BACK", "RETR"], "ENTER": ["ENTER", "INTRO"], "SPACE": ["SPACE", "ESPACIO"], "CRTL": ["CTRL", "CTRL"], "CAPSLOCK": ["CAPS", "MAYUS"],
		"DEL": ["DEL", "SUPR"], "HOME": ["HOME", "INICIO"], "END": ["END", "FIN"], "PAGEUP": ["PG UP", "RE PAG"], "PAGEDOWN": ["PG DN", "AV PAG"],
		"PRTSCRN": ["PRINT", "IMPR"], "NUMLOCK": ["NUM", "NUM"], "LEFT": ["<", "<"], "RIGHT": ["<>", "<>"], "UP": ["<^", "<^"], "DOWN": ["<v", "<v"]}
## The signs the letters do not have, as strokes
const SIGNS := {"PLUS": [[-1, 0, 1, 0], [0, -1, 0, 1]], "MINUS": [[-1, 0, 1, 0]], "ASTERISK": [[-0.9, -0.5, 0.9, 0.5], [-0.9, 0.5, 0.9, -0.5], [0, -1, 0, 1]],
		"SLASH": [[-0.6, 1, 0.6, -1]], "SEMICOLON": [[0, -0.6, 0, -0.3], [0.05, 0.4, -0.3, 1.1]], "QUOTATION": [[-0.35, -1, -0.35, -0.3], [0.35, -1, 0.35, -0.3]],
		"BRACKETS L": [[0.4, -1, -0.3, -1], [-0.3, -1, -0.3, 1], [-0.3, 1, 0.4, 1]], "BRACKETS R": [[-0.4, -1, 0.3, -1], [0.3, -1, 0.3, 1], [0.3, 1, -0.4, 1]],
		"TILDE": [[-1, 0.3, -0.4, -0.3], [-0.4, -0.3, 0.4, 0.3], [0.4, 0.3, 1, -0.3]]}

## What a key's cap says, from the name of its picture (T_U_Key_Vintage.png)
func key_name(file: String) -> String:
	var n := file.get_file().trim_prefix("T_").get_slice("_Key", 0).replace("_", " ").to_upper()
	return KEYS[n][1 if spanish else 0] if KEYS.has(n) else n


## The cap the menus' hints have (letters.gd, key), with any key on it
func key_cap(label: String, p: Vector2, h: float, a: float) -> float:
	var arrow_: int = ["<", "<>", "<^", "<v"].find(label)
	var t := clean(label)
	var th := h * (0.52 if t.length() < 2 else 0.42)
	var w := maxf(h * 1.02, width(t, th) + h * 0.55) if arrow_ < 0 and not SIGNS.has(label) else h * 1.02
	if a <= 0:
		return w
	var cut := h * 0.16
	for i in 2:
		var q := Rect2(p, Vector2(w, h)) if i == 0 else Rect2(p, Vector2(w, h)).grow(-h * 0.05)
		if i == 1:
			q.size.y -= h * 0.07
		draw_colored_polygon(PackedVector2Array([q.position + Vector2(cut, 0), Vector2(q.end.x - cut, q.position.y), Vector2(q.end.x, q.position.y + cut),
				Vector2(q.end.x, q.end.y - cut), Vector2(q.end.x - cut, q.end.y), Vector2(q.position.x + cut, q.end.y),
				Vector2(q.position.x, q.end.y - cut), Vector2(q.position.x, q.position.y + cut)]), fade(Color(0.56, 0.52, 0.45) if i == 0 else Color(0.10, 0.085, 0.075), a))
	var c := p + Vector2(w * 0.5, h * 0.465)
	if arrow_ >= 0:
		var d: Vector2 = [Vector2.LEFT, Vector2.RIGHT, Vector2.UP, Vector2.DOWN][arrow_]
		var n := d.orthogonal() * h * 0.17
		draw_colored_polygon([c + d * h * 0.20, c - d * h * 0.12 - n, c - d * h * 0.12 + n], fade(BONE_TOP, a))
	elif SIGNS.has(label):
		for l: Array in SIGNS[label]:
			draw_line(c + Vector2(l[0], l[1]) * h * 0.19, c + Vector2(l[2], l[3]) * h * 0.19, fade(BONE_TOP, a), h * 0.075, true)
	else:
		say(t, c - Vector2(0, th * 0.5), th, fade(BONE_TOP, a), fade(BONE_TOP, a), 1)
	return w


## A gold line that thins to its ends, a diamond in its middle
func rule(c: Vector2, half: float, a: float, u: float, mark := true) -> void:
	for s: float in [-1.0, 1.0]:
		draw_polygon([c + Vector2(0, -1.6 * u), c + Vector2(s * half, 0), c + Vector2(0, 1.6 * u)], [fade(GOLD, a), Color(GOLD, 0), fade(GOLD, a)])
	if mark:
		draw_colored_polygon([c + Vector2(-9, 0) * u, c + Vector2(0, -6) * u, c + Vector2(9, 0) * u, c + Vector2(0, 6) * u], fade(EMBER, a))


## A thin line that fades to both sides
func hair(y: float, x0: float, x1: float, a: float, u: float) -> void:
	var m := (x0 + x1) * 0.5
	var c := Color(0.75, 0.62, 0.45, 0.30 * a)
	var h := maxf(1.0, 1.3 * u)
	draw_polygon([Vector2(x0, y), Vector2(m, y), Vector2(m, y + h), Vector2(x0, y + h)], [Color(c, 0), c, c, Color(c, 0)])
	draw_polygon([Vector2(m, y), Vector2(x1, y), Vector2(x1, y + h), Vector2(m, y + h)], [c, Color(c, 0), Color(c, 0), c])


## The plate of a name: dark, its ends cut to a point, gold round it
func plate(r: Rect2, a: float, u: float) -> void:
	var k := r.size.y * 0.42
	var pts := PackedVector2Array([r.position + Vector2(k, 0), Vector2(r.end.x - k, r.position.y), Vector2(r.end.x, r.get_center().y),
			Vector2(r.end.x - k, r.end.y), Vector2(r.position.x + k, r.end.y), Vector2(r.position.x, r.get_center().y)])
	var top := fade(Color(0.26, 0.035, 0.03, 0.94), a)
	var low := fade(Color(0.07, 0.01, 0.01, 0.94), a)
	var mid := top.lerp(low, 0.5)
	draw_polygon(pts, [top, top, mid, low, low, mid])
	pts.append(pts[0])
	draw_polyline(pts, Color(0, 0, 0, 0.6 * a), 5 * u, true)
	draw_polyline_colors(pts, [fade(EMBER, a), fade(EMBER, a), fade(GOLD, a), fade(GOLD.darkened(0.4), a), fade(GOLD.darkened(0.4), a), fade(GOLD, a), fade(EMBER, a)], 2.2 * u, true)


## The dragon's coin (the one of a round won) beside what is chosen
func coin(c: Vector2, d: float, a: float) -> void:
	var t := small_picture("ui/hud_coin.png")
	if t:
		draw_texture_rect(t, Rect2(c - Vector2(d, d) * 0.5, Vector2(d, d)), false, Color(1, 1, 1, a))


## A foot's hint, its right end at `x`; where the next one ends
func hint(what: String, text: String, x: float, y: float, a: float, u: float) -> float:
	var h := 36 * u
	var label := width(text, 24 * u)
	var cap_w := h if pad else width(cap(what), h * 0.42) + h * 0.55
	x -= label
	say(text, Vector2(x, y + 6 * u), 24 * u, fade(BONE_TOP, a), fade(BONE_LOW, a))
	x -= cap_w + 12 * u
	if a > 0.6:
		key(what, Vector2(x, y), h)
	spots.append([Rect2(x, y - 6 * u, cap_w + 12 * u + label, h + 12 * u), "accept" if what == "pick" else what])
	return x - 40 * u


func cap(what: String) -> String:       # Esc is the game's options here
	return ("RETROCESO" if spanish else "BACKSPACE") if what == "back" else ("ARRIBA" if spanish else "UP") if what == "options" else super(what)


func portrait(p: Dictionary) -> Texture2D:
	var id: String = FACES[clampi(int(p.who), 0, FACES.size() - 1)]
	var names := []
	if p.picture:
		names += [p.picture.get_basename() + "_C%d.png" % int(p.palette), p.picture]
	var base := "portraits/%s.png" if int(p.hd) else "portraits/original/%s.png"
	for b: String in [base, "portraits/%s.png"]:
		if int(p.palette) >= 2 and int(p.palette) <= 6:
			names.append(b.replace(".png", "_C%d.png" % int(p.palette)) % id)
		names.append(b % id)
	for n: String in names:
		var t := small_picture(n)
		if t:
			return t
	return null


# -------------------------------------------------------------------- drawn

func _draw() -> void:
	spots.clear()
	if data.is_empty() or shown <= 0:
		return
	var w := size
	var u := minf(w.y / 1080.0, w.x / 1440.0)
	var a := smoothstep(0.0, 1.0, shown)
	# the fight behind, dark, and darker at its top and foot
	draw_rect(Rect2(Vector2.ZERO, w), Color(0.012, 0.004, 0.004, (0.86 if state == 2 else 0.74) * a))
	var ends := Color(0, 0, 0, 0.85 * a)
	var clear := Color(0, 0, 0, 0)
	draw_polygon([Vector2.ZERO, Vector2(w.x, 0), Vector2(w.x, w.y * 0.22), Vector2(0, w.y * 0.22)], [ends, ends, clear, clear])
	draw_polygon([Vector2(0, w.y * 0.70), Vector2(w.x, w.y * 0.70), w, Vector2(0, w.y)], [clear, clear, ends, ends])
	if state == 2 or (state != 1 and tab_drawn):
		draw_list(w, u, a)
	else:
		draw_menu(w, u, a)
	tab_drawn = state == 2 if state in [1, 2] else tab_drawn

var tab_drawn := false                  # what is going away is what was there


func draw_menu(w: Vector2, u: float, a: float) -> void:
	var me: Dictionary = data.pages[0]
	var c := w.x * 0.5
	var quiet := 1.0 - 0.75 * aside
	# his moves, at a glance
	var b := a * quiet
	say(words.key, Vector2(c, 54 * u), 46 * u, fade(BONE_TOP, b), fade(BONE_LOW, b), 1)
	rule(Vector2(c, 122 * u), 430 * u, b, u)
	plate(Rect2(c - 300 * u, 142 * u, 600 * u, 50 * u), b, u)
	say(clean(me.name), Vector2(c, 154 * u), 26 * u, fade(EMBER, b), fade(GOLD, b), 1)
	var y := 206 * u
	for part in 2:
		var list: Array = me.lists[part]
		if list.is_empty():
			continue
		if part == 1:
			say(words.finish, Vector2(c, y + 12 * u), 23 * u, fade(Color(0.86, 0.20, 0.14), b), fade(RED, b), 1)
			y += 48 * u
		for r: Array in list.slice(0, 5 if part == 0 else 2):
			short_row(r, y, c, b, u, part == 1)
			y += 42 * u
	# the menu
	var rows := items()
	at = clampi(at, 0, rows.size() - 1)
	var gap := minf(56.0, 404.0 / rows.size()) * u
	var first := 994 * u - gap * rows.size()
	var x := c - 220 * u * smoothstep(0.0, 1.0, aside)
	hair(first - 16 * u, c - 420 * u, c + 420 * u, a, u)
	for i in rows.size():
		var on := i == at
		var near := clampf(1.0 - absf(glide - i), 0.0, 1.0)
		var h := 27.0 * u                # its size and colours are two, not every one between: each is a mesh (letters.gd)
		var grown := lerpf(1.0, 1.22, near)
		var lit := a * (1.0 if on else lerpf(1.0, 0.35, aside))
		var said: String = words[rows[i][0]]
		if rows[i][1] == MOVES_ON:
			said += ": " + ([words.off] + words.lists)[clampi(game.sel(TRAIN_MOVES), 0, 3)]
		elif rows[i][1] == INPUTS_ON:
			said += ": " + (words.on if game.sel(TRAIN_INPUTS) else words.off)
		var mid := first + gap * (i + 0.5)
		var wide := width(said, h) * grown
		if near > 0.01:
			var g := Color(RED, 0.55 * near * lit)
			draw_polygon([Vector2(x - 380 * u, mid - gap * 0.46), Vector2(x, mid - gap * 0.46), Vector2(x, mid + gap * 0.46), Vector2(x - 380 * u, mid + gap * 0.46)], [Color(g, 0), g, g, Color(g, 0)])
			draw_polygon([Vector2(x, mid - gap * 0.46), Vector2(x + 380 * u, mid - gap * 0.46), Vector2(x + 380 * u, mid + gap * 0.46), Vector2(x, mid + gap * 0.46)], [g, Color(g, 0), Color(g, 0), g])
			for s: float in [-1.0, 1.0]:
				coin(Vector2(x + s * (wide * 0.5 + 34 * u), mid), 34 * u, near * lit)
		draw_set_transform(Vector2(x, mid), 0, Vector2(grown, grown))
		say(said, Vector2(0, -h * 0.5), h, fade(BONE_TOP if on else PALE, lit), fade(EMBER if on else PALE.darkened(0.3), lit), 1)
		draw_set_transform(Vector2.ZERO)
		if sure < 0:
			spots.append([Rect2(x - 380 * u, mid - gap * 0.5, 760 * u, gap), "row%d" % i])
		if on and aside > 0.01:
			var q := x + maxf(wide * 0.5 + 90 * u, 250 * u)
			for k in 2:
				var t: String = [words.cancel, words.confirm][k]
				var here := sure == k
				var tw := width(t, 28 * u)
				say(t, Vector2(q, mid - 14 * u), 28 * u, fade(BONE_TOP if here else PALE, aside * a), fade((EMBER if k == 0 else Color(0.95, 0.25, 0.16)) if here else PALE.darkened(0.3), aside * a))
				if here:
					draw_rect(Rect2(q, mid + 21 * u, tw, 3 * u), fade(EMBER if k == 0 else Color(0.90, 0.16, 0.10), aside * a))
				spots.append([Rect2(q - 24 * u, mid - gap * 0.5, tw + 48 * u, gap), "sure%d" % k])
				q += tw + 62 * u
	foot(w, u, a)
	hint("back", words.back if sure >= 0 else words.resume, hint("pick", words.pick, w.x - 60 * u, 1018 * u, a, u), 1018 * u, a, u)


func foot(w: Vector2, u: float, a: float) -> void:
	say(words.paused % (int(data.pages[0].side) + 1), Vector2(60 * u, 1024 * u), 25 * u, fade(BONE_TOP, a), fade(BONE_LOW, a))
	if data.mode:
		say(data.mode, Vector2(60 * u, 990 * u), 20 * u, fade(EMBER, a), fade(GOLD, a))


func short_row(r: Array, y: float, c: float, a: float, u: float, blood: bool) -> void:
	hair(y - 3 * u, c - 330 * u, c + 330 * u, a, u)
	var said := clean(r[0])
	var iw := inputs(r[2], Vector2.ZERO, 30 * u, 0)
	var k := minf(1.0, 290 * u / maxf(iw, 1.0))
	var h := fitted(said, 23 * u, 300 * u)
	draw_colored_polygon([Vector2(c - 318 * u, y + 18 * u), Vector2(c - 310 * u, y + 10 * u), Vector2(c - 302 * u, y + 18 * u), Vector2(c - 310 * u, y + 26 * u)],
			fade(Color(0.80, 0.12, 0.08) if blood else GOLD, a))
	say(said, Vector2(c - 286 * u, y + 18 * u - h * 0.5), h, fade(BONE_TOP, a), fade(BONE_LOW, a))
	inputs(r[2], Vector2(c + 40 * u, y + 18 * u - 15 * u * k), 30 * u * k, a)


func draw_list(w: Vector2, u: float, a: float) -> void:
	var p: Dictionary = data.pages[page]
	var c := w.x * 0.5
	var half := minf(w.x * 0.5 - 60 * u, 860 * u)
	var x0 := c - half
	var in_ := smoothstep(0.0, 1.0, turned)
	say(words.moves + ": " + clean(p.name), Vector2(c, 48 * u), fitted(words.moves + ": " + clean(p.name), 52 * u, half * 1.8), fade(BONE_TOP, a), fade(BONE_LOW, a), 1)
	rule(Vector2(c, 122 * u), half, a, u)
	for i in 3:
		var x := c + (i - 1) * half * 0.62
		var on := i == tab
		var tw := width(words.lists[i], 30 * u)
		say(words.lists[i], Vector2(x, 146 * u), 30 * u, fade(BONE_TOP if on else PALE, a), fade(EMBER if on else PALE.darkened(0.35), a), 1)
		if on:
			draw_rect(Rect2(x - tw * 0.5, 186 * u, tw, 3 * u), fade(Color(0.86, 0.14, 0.08), a))
		spots.append([Rect2(x - half * 0.3, 134 * u, half * 0.6, 64 * u), "tab%d" % i])
	for s: float in [-1.0, 1.0]:
		arrow(Vector2(c + s * half * 0.985, 162 * u), s, fade(EMBER, a), u)
		spots.append([Rect2(c + s * half * 0.985 - 30 * u, 132 * u, 60 * u, 60 * u), "left" if s < 0 else "right"])

	# who he is
	var side := Rect2(c + half - 400 * u, 236 * u, 400 * u, 500 * u)
	var t := portrait(p)
	if t:
		var part := Vector2(t.get_width(), t.get_height())
		var box := side.size.x / side.size.y
		var cut := Rect2((part.x - part.y * box) * 0.5, 0, part.y * box, part.y) if part.x / part.y > box else Rect2(0, 0, part.x, part.x / box)
		draw_rect(side, Color(0.05, 0.01, 0.01, a))
		draw_texture_rect_region(t, side, cut, Color(0.92, 0.90, 0.88, a * in_))
	var low := Rect2(side.position + Vector2(0, side.size.y * 0.72), Vector2(side.size.x, side.size.y * 0.28))
	draw_polygon([low.position, Vector2(low.end.x, low.position.y), low.end, Vector2(low.position.x, low.end.y)], [Color(0, 0, 0, 0), Color(0, 0, 0, 0), Color(0, 0, 0, 0.85 * a), Color(0, 0, 0, 0.85 * a)])
	draw_rect(side.grow(2 * u), Color(0, 0, 0, 0.7 * a), false, 5 * u)
	draw_rect(side, fade(GOLD, a), false, 2.2 * u)
	plate(Rect2(side.position + Vector2(-14 * u, side.size.y - 28 * u), Vector2(side.size.x + 28 * u, 56 * u)), a, u)
	var named := clean(p.name)
	var h := fitted(named, 28 * u, 330 * u)
	say(named, Vector2(side.get_center().x, side.end.y - h * 0.5), h, fade(EMBER, a), fade(GOLD, a), 1)
	say(words.layout % [int(p.side) + 1, int(p.buttons)], Vector2(side.get_center().x, side.end.y + 46 * u), 21 * u, fade(BONE_TOP, a), fade(BONE_LOW, a), 1)

	# his moves
	var rows: Array = p.lists[tab]
	var end := side.position.x - 60 * u
	var gap := minf(62.0, 740.0 / maxi(rows.size(), 1)) * u
	var y := 236 * u
	var slip := (1.0 - in_) * 26 * u
	var b := a * in_
	if rows.is_empty():
		say(words.none, Vector2(x0, y + 10 * u), 27 * u, fade(PALE, b), fade(PALE, b))
	var col := x0 + (end - x0) * (0.27 if tab == 2 else 0.54)
	for r: Array in rows:
		var name_ := clean(r[0])
		var note := clean(r[1])
		var nh := fitted(name_, minf(27 * u, gap * 0.5), col - x0 - 40 * u)
		var up := nh * 0.46 if note else 0.0
		say(name_, Vector2(x0 + 12 * u + slip, y + gap * 0.5 - nh * 0.5 - up), nh, fade(BONE_TOP, b), fade(BONE_LOW, b))
		if note:
			var kh := fitted(note, minf(18 * u, gap * 0.32), col - x0 - 40 * u)
			say(note, Vector2(x0 + 12 * u + slip, y + gap * 0.5 + nh * 0.5 - up + 8 * u), kh, fade(GOLD, b), fade(GOLD, b))
		var ih := minf(38 * u, gap * 0.70)
		var iw := inputs(r[2], Vector2.ZERO, ih, 0)
		ih *= minf(1.0, (end - col) / maxf(iw, 1.0))
		inputs(r[2], Vector2(col + slip, y + (gap - ih) * 0.5), ih, b)
		y += gap
		hair(y, x0, end, b, u)
	if data.has("tag"):                 # the mode's own buttons
		var x := x0
		for k in 2:
			var said: String = [words["switch"], words.call][k]
			say(said, Vector2(x, 984 * u), 22 * u, fade(PALE, a), fade(PALE, a))
			x += width(said, 22 * u) + 16 * u
			x += inputs(data.tag[k], Vector2(x, 980 * u), 30 * u, a) + 40 * u
	else:
		foot(w, u, a)
	var next: Dictionary = data.pages[(page + 1) % data.pages.size()]
	hint("options", words.see + " " + clean(next.name), hint("back", words.back, w.x - 60 * u, 1018 * u, a, u), 1018 * u, a, u)
