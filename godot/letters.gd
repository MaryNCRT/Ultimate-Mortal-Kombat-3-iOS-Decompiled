extends Control
## What the project's own screens share (choice.gd, menu.gd): the letters, drawn
## from ui/font.png, the keys' caps, and the marks of a row that is chosen.

const BONE_TOP := Color(0.98, 0.95, 0.86)
const BONE_LOW := Color(0.66, 0.61, 0.52)
const GOLD := Color(0.95, 0.66, 0.22)
const EMBER := Color(1.0, 0.77, 0.42)

var spanish := false
var pictures := {}
var glyphs: Dictionary
var pad := false                        # the last thing touched was a pad
var spots: Array = []                   # what a click reaches: [Rect2, what]
var lines := {}                         # each line of letters drawn, as a mesh
var lines_old := {}                     # the ones before: some are still being drawn when they are let go
var widths := {}

## The pad's buttons as the game's option has them (godot_host.c, option 4)
const PADS := ["Auto", "Xbox", "PlayStation 5", "Nintendo", "PlayStation 4", "Dreamcast"]
const PAD_ORDER := [0, 1, 2, 4, 3, 5]   # as they follow one another in the options
const PAD_INI := ["auto", "xbox", "ps5", "nintendo", "ps4", "dreamcast"]
const PAD_ART := [["", "", ""], ["xb/T_X_A_Color_Retro", "xb/T_X_B_Color_Retro", "xb/T_X_Y_Color_Retro"],
		["ps/T_P5_Cross_Color_Retro", "ps/T_P5_Circle_Color_Retro", "ps/T_P5_Triangle_Color_Retro"], ["ns/T_S_B", "ns/T_S_A", "ns/T_S_X"],
		["p4/T_P4_Cross_Color_Stylized", "p4/T_P4_Circle_Color_Stylized", "p4/T_P4_Triangle_Color_Stylized"],
		["dc/Dc-Button-A", "dc/Dc-Button-B", "dc/Dc-Button-Y"]]
var pad_style := 0                      # one of PADS
var pad_auto := 1                       # what "Auto" is with the pad that is there
var art := {}


static func folder() -> String:
	return ProjectSettings.globalize_path("res://ui") if OS.has_feature("editor") \
			else OS.get_executable_path().get_base_dir().path_join("ui")


## `ahead`: while something else is seen, which goes on meanwhile
func load_pictures(ahead := false) -> void:
	var names: Array[String] = []
	for d: String in [folder(), folder().get_base_dir().path_join("base/ui")]:
		if DirAccess.dir_exists_absolute(d):
			for f in DirAccess.get_files_at(d):
				if f.get_extension() in ["png", "jpg"]:
					names.append(d.path_join(f))
	var images := []
	images.resize(names.size())
	var job := WorkerThreadPool.add_group_task(func(i: int):
		var im := Image.load_from_file(names[i])
		im.generate_mipmaps()
		images[i] = im, names.size())
	while ahead and not WorkerThreadPool.is_group_task_completed(job):
		await get_tree().process_frame
	WorkerThreadPool.wait_for_group_task_completion(job)
	for i in names.size():
		if ahead:
			await get_tree().process_frame
		pictures[names[i].get_file().get_basename()] = ImageTexture.create_from_image(images[i])
	glyphs = JSON.parse_string(FileAccess.get_file_as_string(folder().path_join("font.json")))


func glyph(c: String) -> Array:
	return glyphs.glyphs.get(c, [])


## `text` in small capitals, `h` high; how wide it is
func width(text: String, h: float, gap := 0.10) -> float:
	var id := [text, gap]
	if not widths.has(id):
		widths[id] = width_of(text, 1.0, gap)
	return widths[id] * h


func width_of(text: String, h: float, gap: float) -> float:
	var x := 0.0
	for c in text:
		var u := c.to_upper()
		var k := h * (1.0 if u == c else 0.80)
		var g := glyph(u)
		x += h * 0.30 if g.is_empty() else (g[4] / 100.0 * k + h * gap)
	return x - h * gap


func say(text: String, p: Vector2, h: float, top: Color, low: Color, align := 0, gap := 0.10) -> float:
	var w := width(text, h, gap)
	var id := [text, h, gap, Color(top, 1), Color(low, 1)]
	if not lines.has(id):
		if lines.size() > 200:          # a window being resized: every height is a new one
			lines_old = lines
			lines = {}
		lines[id] = line_mesh(text, h, Color(top, 1), Color(low, 1), gap)
	if lines[id].get_surface_count():
		draw_mesh(lines[id], pictures.font, Transform2D(0, Vector2(p.x - w * 0.5 * align, p.y)), Color(1, 1, 1, top.a))
	return w


## The line's letters and their shadow, made once: drawing them one by one
## took more than all the rest of the screen.
func line_mesh(text: String, h: float, top: Color, low: Color, gap: float) -> ArrayMesh:
	var points := PackedVector2Array()
	var uvs := PackedVector2Array()
	var colours := PackedColorArray()
	var sheet: Vector2 = pictures.font.get_size()
	var unit: float = glyphs.unit
	for pass_ in 2:
		var x := 0.0
		var d := h * 0.045 if pass_ == 0 else 0.0
		var a := Color(0, 0, 0, 0.75) if pass_ == 0 else top
		var b := Color(0, 0, 0, 0.75) if pass_ == 0 else low
		for c in text:
			var u := c.to_upper()
			var g := glyph(u)
			if g.is_empty():
				x += h * 0.30
				continue
			var k := h * (1.0 if u == c else 0.80) / 100.0      # screen pixels a unit
			var q := Rect2(x - glyphs.pad[0] * k, h - (100 + glyphs.pad[1]) * k + d, g[2] / unit * k, g[3] / unit * k)
			var uv := Rect2(Vector2(g[0], g[1]) / sheet, Vector2(g[2], g[3]) / sheet)
			for v: Vector2 in [Vector2(0, 0), Vector2(1, 0), Vector2(1, 1), Vector2(0, 0), Vector2(1, 1), Vector2(0, 1)]:
				points.append(q.position + q.size * v)
				uvs.append(uv.position + uv.size * v)
				colours.append(a if v.y == 0 else b)
			x += g[4] * k + h * gap
	var mesh := ArrayMesh.new()
	if points.is_empty():
		return mesh
	var all := []
	all.resize(Mesh.ARRAY_MAX)
	all[Mesh.ARRAY_VERTEX] = points
	all[Mesh.ARRAY_TEX_UV] = uvs
	all[Mesh.ARRAY_COLOR] = colours
	mesh.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES, all, [], {}, Mesh.ARRAY_FLAG_USE_2D_VERTICES)
	return mesh


func picture(name_: String, r: Rect2, colour := Color.WHITE) -> void:
	if pictures.has(name_):
		draw_texture_rect(pictures[name_], r, false, colour)


func cap(what: String) -> String:
	return {"pick": "INTRO" if spanish else "ENTER", "quit": "ESC", "back": "ESC", "options": "O", "move": ""}[what]


## a key's cap or a pad's button, `h` high from `p`; its width
func key(what: String, p: Vector2, h: float) -> float:
	if pad and what != "move" and what != "roam":
		var face := pad_picture({"pick": 0, "options": 2}.get(what, 1))
		if face:
			draw_texture_rect(face, Rect2(p - Vector2(h, h) * 0.09, Vector2(h, h) * 1.18), false)
			return h
		var c := p + Vector2(h * 0.5, h * 0.5)
		draw_circle(c, h * 0.52, Color(0.05, 0.05, 0.055), true, -1, true)
		draw_circle(c, h * 0.46, Color(0.55, 0.53, 0.50), false, h * 0.05, true)
		var tint: Color = {"pick": Color(0.55, 0.85, 0.30), "options": Color(0.98, 0.80, 0.25)}.get(what, Color(0.92, 0.25, 0.20))
		say({"pick": "A", "options": "Y"}.get(what, "B"), c - Vector2(0, h * 0.27), h * 0.54, tint, tint, 1)
		return h
	var label := "" if what == "roam" else cap(what)
	var w := h * 1.5 if what == "move" else h if what == "roam" else width(label, h * 0.42) + h * 0.55
	var r := Rect2(p, Vector2(w, h))
	var cut := h * 0.16
	for i in 2:
		var q := r if i == 0 else r.grow(-h * 0.05)
		if i == 1:
			q.size.y -= h * 0.07
		var pts := PackedVector2Array([q.position + Vector2(cut, 0), Vector2(q.end.x - cut, q.position.y), Vector2(q.end.x, q.position.y + cut),
				Vector2(q.end.x, q.end.y - cut), Vector2(q.end.x - cut, q.end.y), Vector2(q.position.x + cut, q.end.y),
				Vector2(q.position.x, q.end.y - cut), Vector2(q.position.x, q.position.y + cut)])
		draw_colored_polygon(pts, Color(0.56, 0.52, 0.45) if i == 0 else Color(0.10, 0.085, 0.075))
	if what == "move":
		for s: float in [-1.0, 1.0]:
			var c := r.get_center() + Vector2(s * h * 0.36, -h * 0.03)
			draw_colored_polygon([c + Vector2(s * h * 0.17, 0), c + Vector2(-s * h * 0.10, -h * 0.19), c + Vector2(-s * h * 0.10, h * 0.19)], BONE_TOP)
	elif what == "roam":                # the four ways
		for d: Vector2 in [Vector2.LEFT, Vector2.RIGHT, Vector2.UP, Vector2.DOWN]:
			var c := r.get_center() + d * h * 0.22 - Vector2(0, h * 0.03)
			var n := d.orthogonal() * h * 0.11
			draw_colored_polygon([c + d * h * 0.11, c - d * h * 0.06 - n, c - d * h * 0.06 + n], BONE_TOP)
	else:
		say(label, r.get_center() - Vector2(0, h * 0.24), h * 0.42, BONE_TOP, BONE_TOP, 1)
	return w


func fade(c: Color, a: float) -> Color:
	return Color(c, c.a * a)


func spot_at(p: Vector2) -> String:
	for s in spots:
		if (s[0] as Rect2).has_point(p):
			return s[1]
	return ""


func wrapped(text: String, h: float, wide: float) -> Array:
	var out := []
	var line := ""
	for word in text.split(" "):
		var more := word if line.is_empty() else line + " " + word
		if width(more, h, 0.12) > wide and not line.is_empty():
			out.append(line)
			line = word
		else:
			line = more
	out.append(line)
	return out


func glow_row(r: Rect2, a: float, u: float) -> void:
	draw_polygon([r.position, Vector2(r.end.x, r.position.y), r.end, Vector2(r.position.x, r.end.y)],
			[Color(GOLD, 0.36 * a), Color(GOLD, 0.02 * a), Color(GOLD, 0.02 * a), Color(GOLD, 0.36 * a)])
	draw_rect(Rect2(r.position, Vector2(6 * u, r.size.y)), fade(EMBER, a))


func arrow(c: Vector2, s: float, colour: Color, u: float) -> void:
	if colour.a > 0.01:
		draw_colored_polygon([c + Vector2(s * 10 * u, 0), c + Vector2(-s * 7 * u, -11 * u), c + Vector2(-s * 7 * u, 11 * u)], colour)


## A volume: ten slanted strokes, as the strip's edge is cut
func strokes(p: Vector2, v: int, on: bool, a: float, u: float) -> void:
	for n in 10:
		var q := p + Vector2(n * 25 * u, 0)
		var pts := PackedVector2Array([q + Vector2(6, 0) * u, q + Vector2(22, 0) * u, q + Vector2(16, 28) * u, q + Vector2(0, 28) * u])
		if v >= (n + 1) * 10 - 5:
			var c := EMBER if on else BONE_LOW
			draw_polygon(pts, [fade(c, a), fade(c, a), fade(c.darkened(0.35), a), fade(c.darkened(0.35), a)])
		else:
			draw_colored_polygon(pts, Color(0, 0, 0, 0.55 * a))


# --------------------------------------------------------------------- pad

## A button's picture in the style in use: 0 the one that accepts, 1 back, 2 options
func pad_picture(k: int) -> Texture2D:
	var n: String = PAD_ART[pad_style if pad_style else pad_auto][k]
	if not art.has(n):
		var file := folder().path_join("glyphs/%s.png" % n)     # this version's own (tools/godot/glyphs.py)
		if not FileAccess.file_exists(file):
			file = folder().get_base_dir().path_join("base/textures/glyphs/%s.png" % n)
		var im := Image.load_from_file(file) if FileAccess.file_exists(file) else null
		if im:
			im.generate_mipmaps()
		art[n] = ImageTexture.create_from_image(im) if im else null
	return art[n]


func next_style(way: int) -> int:
	return PAD_ORDER[posmod(PAD_ORDER.find(pad_style) + way, PAD_ORDER.size())]


## The pads are read here, all as one, and never through Godot's events: a pad
## that is there twice (a DualSense and the Xbox one Steam makes of it) pressed
## everything twice, and a stick held over said it moved with every tremble.
const BUTTONS := {"up": JOY_BUTTON_DPAD_UP, "down": JOY_BUTTON_DPAD_DOWN, "left": JOY_BUTTON_DPAD_LEFT, "right": JOY_BUTTON_DPAD_RIGHT,
		"accept": JOY_BUTTON_A, "back": JOY_BUTTON_B, "options": JOY_BUTTON_Y, "start": JOY_BUTTON_START}
const WAYS := ["up", "down", "left", "right"]
const HOLD := 0.38                      # held this long, a direction repeats
const AGAIN := 0.10
const ANY := -1
var only := ANY                         # the one pad listened to: VERSUS, the one of whose turn it is
var pad_held := {}                      # what is down -> seconds left to its next turn
var pad_awake := false                  # false: what is down now was down before this screen
var pad_since := 9.0                    # seconds since a pad was touched
var key_since := {}                     # a key's turn -> when it came
var pretend := []                       # tests: UMK3_GODOT_PADS="3:down 3.5:accept 5:right:1.2"

func pads_down() -> Dictionary:
	var out := {}
	var lean := Vector2.ZERO
	for d in Input.get_connected_joypads():
		if only != ANY and d != only:
			continue
		for b: String in BUTTONS:
			if Input.is_joy_button_pressed(d, BUTTONS[b]):
				out[b] = true
		var v := Vector2(Input.get_joy_axis(d, JOY_AXIS_LEFT_X), Input.get_joy_axis(d, JOY_AXIS_LEFT_Y))
		if v.length() > lean.length():
			lean = v
	var far := 0.55 if not WAYS.any(func(w: String): return pad_held.has(w)) else 0.35
	if lean.length() > far:             # one way at a time, the one it leans to most
		out[("left" if lean.x < 0 else "right") if absf(lean.x) > absf(lean.y) else "up" if lean.y < 0 else "down"] = true
	var now := Time.get_ticks_msec() / 1000.0
	for t: PackedStringArray in pretend:
		var from := t[0].to_float()
		if now >= from and now < from + (t[2].to_float() if t.size() > 2 else 0.12):
			out[t[1]] = true
	return out


## What the pad asks for in this frame, each press once
func pad_turns(delta: float) -> Array:
	if pretend.is_empty() and OS.has_environment("UMK3_GODOT_PADS"):
		for t in OS.get_environment("UMK3_GODOT_PADS").split(" ", false):
			pretend.append(t.split(":"))
	pad_since += delta
	var turns := []
	if pretend.is_empty() and (OS.has_environment("UMK3_GODOT_DEAF") or not get_window().has_focus()):
		pad_awake = false
		pad_held = {}
		return turns
	var down := pads_down()
	if not down.is_empty():
		pad_since = 0.0
		pad = true
	for b: String in pad_held.keys():
		if not down.has(b):
			pad_held.erase(b)
	for b: String in down:
		if not pad_held.has(b):
			pad_held[b] = HOLD
			if pad_awake and Time.get_ticks_msec() - key_since.get(b, -1000) > 150:
				turns.append(b)
		elif b in WAYS:
			pad_held[b] -= delta
			if pad_held[b] <= 0 and pad_awake:
				pad_held[b] = AGAIN
				turns.append(b)
	if not pad_awake:
		pad_awake = down.is_empty()     # let go first
	for d in Input.get_connected_joypads():
		var info := Input.get_joy_info(d)
		var id := [int(info.get("vendor_id", 0)), int(info.get("product_id", 0))]
		var name_ := Input.get_joy_name(d).to_lower()
		pad_auto = 1
		if id[0] == 0x054c or name_.contains("dualsense") or name_.contains("dualshock") or name_.contains("ps5") or name_.contains("ps4"):
			pad_auto = 4 if id[1] in [0x05c4, 0x09cc, 0x0ba0] or name_.contains("dualshock") or name_.contains("ps4") else 2
			break                       # the real one, whatever another says it is
		if id[0] == 0x057e or name_.contains("nintendo") or name_.contains("switch"):
			pad_auto = 3
			break
	return turns


## The keyboard's turn in an event, "" when it is none. A key that comes with
## a pad's button is the same press: Steam's desktop layout types them.
func key_turn(e: InputEvent) -> String:
	if not e is InputEventKey or not e.pressed:
		return ""
	var turn_ := ""
	for t: Array in [["ui_up", "up"], ["ui_down", "down"], ["ui_left", "left"], ["ui_right", "right"], ["ui_accept", "accept"], ["ui_cancel", "back"]]:
		if e.is_action_pressed(t[0], t[1] in WAYS):
			turn_ = t[1]
	if turn_.is_empty() and e.keycode == KEY_O and not e.echo:
		turn_ = "options"
	if turn_ and (pad_since < 0.15 or not pad_held.is_empty()):
		return "none"
	pad = false
	if turn_:
		key_since[turn_] = Time.get_ticks_msec()
	return turn_


# ------------------------------------------------------------------ sounds

## The game's own, by what they are for; they are the player's (base/ui/sound,
## not in the repository) and a missing one is silence.
const SOUNDS := {"move": "mk3-01090", "change": "mk3-01085", "accept": "mk3-01060", "back": "mk3-01100", "no": "mk3-01030",
		"start": "mk3-01040", "play": "mk3-01115"}
static var voices := {}                 # they outlive the screen that asked

func loudness() -> int:
	return 100

func sound(what: String) -> void:
	if not voices.has(what):
		var file := folder().get_base_dir().path_join("base/ui/sound/%s.mp3" % SOUNDS[what])
		var v: AudioStreamPlayer = null
		if FileAccess.file_exists(file):
			v = AudioStreamPlayer.new()
			v.stream = AudioStreamMP3.new()
			v.stream.data = FileAccess.get_file_as_bytes(file)
			v.max_polyphony = 3
			get_tree().root.add_child(v)
		voices[what] = v
	if OS.has_environment("UMK3_LOG_SOUND"):
		print("sound: %s %s at %d%%" % [what, SOUNDS[what] if voices[what] else "missing", loudness()])
	if voices[what] and loudness() > 0:
		voices[what].volume_db = linear_to_db(loudness() / 100.0)
		voices[what].play()


## Where the screen is: [how deep, the row, what is set, "" or its own sound].
## Whatever was touched, the sound says what came of it: heard().
func where() -> Array:
	return [0, 0, 0, ""]

func heard(was: Array) -> void:
	var now := where()
	if now[3] != was[3] and now[3]:
		sound(now[3])
	elif now[0] != was[0]:
		sound("accept" if now[0] > was[0] else "back")
	elif now[2] != was[2]:
		sound("change")
	elif now[1] != was[1]:
		sound("move")
