extends "res://letters.gd"
## What the screens after Mortal Kombat X's are made of: the pause (pause.gd) and
## the options (options.gd). Plates, gold rules, the dragon's coins, the keys' caps.

const PLAIN := {"À": "A", "Â": "A", "Ä": "A", "Ã": "A", "Ç": "C", "È": "E", "Ê": "E", "Ë": "E", "Ì": "I", "Î": "I", "Ï": "I", "Ò": "O", "Ô": "O",
		"Ö": "O", "Ù": "U", "Û": "U", "Ü": "U", "ß": "SS", "Œ": "OE", "’": " ", "&": "-"}
const RED := Color(0.62, 0.05, 0.04)
const PALE := Color(0.62, 0.59, 0.54)   # what is not chosen

var small := {}                         # pictures by file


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
