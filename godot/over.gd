extends "res://plates.gd"
## CONTINUE or GAME OVER, after a fight lost in the arcade: the red bones of the
## start screen, the one who fell in a gold frame, the seconds left and two
## plates. The countdown and what each answer does are the game's
## (src/runtime/godot_over.h); this says which was picked.
##
## A run that was left asks the same way, without a clock: go on, or drop it for
## a new one, which is asked twice.

const ON := 48                          # godot_over.h has the same
const DO := 49
const TIME := 50
const FADE := 51
const LOOK := 52
const ES := 53
const WHO := 54                         # a survival's fighter; -1 the run's own
const STAGE := 55                       # the fight he was at; under 0, how many a survival has won
const ALL := 20.0                       # seconds it starts with
const FACES := ["KANO", "SONYA", "JAX", "NIGHTWOLF", "SUBZERO", "STRYKER", "SINDEL", "SEKTOR", "CYRAX", "KUNGLAO", "KABAL", "SHEEVA", "SHANGTSUNG",
		"LIUKANG", "SMOKE", "KITANA", "JADE", "MILEENA", "SCORPION", "REPTILE", "ERMAC", "OLDSUBZERO", "OLDSMOKE", "NOOBSAIBOT", "MOTARO", "SHAOKAHN", "RAIN"]
const TEXT := {
	"en": {"ask": "CONTINUE?", "yes": "CONTINUE", "no": "GAME OVER", "pick": "SELECT", "back": "BACK",
		"saved": "RUN IN PROGRESS", "new": "NEW GAME", "sure": "START OVER?", "lose": "YOU WILL LOSE THIS RUN", "keep": "CANCEL", "drop": "START OVER",
		"fight": "FIGHT", "won": "WINS"},
	"es": {"ask": "¿CONTINUAR?", "yes": "CONTINUAR", "no": "FIN DEL JUEGO", "pick": "ACEPTAR", "back": "VOLVER",
		"saved": "PARTIDA EN CURSO", "new": "NUEVA PARTIDA", "sure": "¿EMPEZAR DE NUEVO?", "lose": "PERDERÁS ESTA PARTIDA", "keep": "CANCELAR", "drop": "EMPEZAR",
		"fight": "COMBATE", "won": "VICTORIAS"},
}

var game: RefCounted
var dir := ""
var words: Dictionary = TEXT.en
var state := 0                          # the game's: 0, 1 a fight lost, 2 a run that was left, 3 its options over it
var asking := false                     # a new run over it: sure?
var at := 0                             # 0 continue, 1 game over
var glide := 0.0
var left := ALL
var last := 99                          # the second that is shown
var beat := 0.0                         # 1 when it changes, and down to 0
var since := 0.0
var want := 0
var waited := 0.0
var sent := false
var look := -1
var face_: Texture2D
var wall: ColorRect
var fallen: ColorRect


func _ready() -> void:
	set_anchors_and_offsets_preset(PRESET_FULL_RECT)
	mouse_filter = MOUSE_FILTER_IGNORE
	texture_filter = TEXTURE_FILTER_LINEAR_WITH_MIPMAPS
	visible = false
	wall = sheet(WALL)
	wall.set_anchors_and_offsets_preset(PRESET_FULL_RECT)
	fallen = sheet(FALLEN)


func sheet(code: String) -> ColorRect:
	var r := ColorRect.new()
	var m := ShaderMaterial.new()
	m.shader = Shader.new()
	m.shader.code = code
	r.material = m
	r.mouse_filter = MOUSE_FILTER_IGNORE
	r.show_behind_parent = true
	add_child(r)
	return r


func loudness() -> int:
	return clampi(game.option(2), 0, 100)


func where() -> Array:
	return [1 if want in [1, 2] else -1 if want else int(asking), at, 0, ""]


## The game's screen as it is now; called in every frame
func mind(delta: float) -> void:
	game.set_sel(ON, 1)                 # it draws nothing of its own there
	var now: int = game.sel(ON)
	if now != state:
		var was := state
		state = now
		pad_awake = false               # what is down now was for something else
		pad_held = {}
		if was == 0:
			enter()
	visible = here()
	if not visible:
		return
	if game.sel(LOOK) != look:          # F4 is seen at once
		read()
	since += delta
	left = game.sel(TIME) / 1000.0 if state == 1 else ALL
	var second := int(left) + 1 if left > 0 else 0
	if state == 2:
		last = absi(game.sel(STAGE))
	elif second != last:
		if last < 99 and second < last and second <= 5:
			sound("move")
		last = second
		beat = 1.0
	beat = move_toward(beat, 0.0, delta * 2.6)
	for t: String in pad_turns(delta):
		hear("accept" if t == "start" else t)
	glide = lerpf(glide, at, 1 - exp(-delta * 18))
	if want:                            # the key is let go first: what follows would read it too
		waited += delta
		if waited > 0.6 or not (Input.is_anything_pressed() or not pads_down().is_empty()):
			if not sent:
				sent = true
				game.set_sel(DO, want)
	modulate = Color(Color.WHITE * clampf(game.sel(FADE) / 1000.0, 0.0, 1.0), 1.0)
	queue_redraw()


func here() -> bool:
	return state == 1 or state == 2


func enter() -> void:
	at = 0
	asking = false
	glide = 0.0
	want = 0
	waited = 0.0
	since = 0.0
	last = 99
	pad_style = clampi(game.option(4), 0, 5)
	spanish = game.sel(ES) != 0
	words = TEXT.es if spanish else TEXT.en
	(wall.material as ShaderMaterial).set_shader_parameter("bones", pictures.get("start_skulls"))
	read()


## Who fell, as he was seen in the fight
func read() -> void:
	look = game.sel(LOOK)
	var file := dir.path_join("godot-over.json")
	if game.tower(file):
		var d: Variant = JSON.parse_string(FileAccess.get_file_as_string(file))
		if d is Dictionary:
			seat(d)


func seat(d: Dictionary) -> void:
	var other: int = game.sel(WHO) if state == 2 else -1
	var id: String = FACES[clampi(other if other >= 0 else int(d.who), 0, FACES.size() - 1)]
	var colour := int(d.palette)
	var hd := look != 0
	var names := []
	if d.picture and other < 0 and (hd or not "@HD_" in d.picture):
		names += [d.picture.get_basename() + "_C%d.png" % colour, d.picture]
	for b: String in (["portraits/%s.png"] if hd else ["portraits/original/%s.png", "portraits/%s.png"]):
		if colour >= 2 and colour <= 6:
			names.append(b.replace(".png", "_C%d.png" % colour) % id)
		names.append(b % id)
	face_ = null
	for n: String in names:
		face_ = small_picture(n)
		if face_:
			break
	(fallen.material as ShaderMaterial).set_shader_parameter("tex", face_)


# ------------------------------------------------------------------- input

func _input(e: InputEvent) -> void:
	if not here() or OS.has_environment("UMK3_GODOT_DEAF"):
		return
	if e is InputEventMouseMotion:
		var over := spot_at(e.position)
		if over in ["0", "1"] and not want:
			var was := where()
			at = over.to_int()
			heard(was)
		mouse_default_cursor_shape = CURSOR_POINTING_HAND if over else CURSOR_ARROW
	elif e is InputEventMouseButton and e.pressed and e.button_index == MOUSE_BUTTON_LEFT:
		pad = false
		var s := spot_at(e.position)
		if s in ["0", "1"]:
			at = s.to_int()
			hear("accept")
		elif s:
			hear(s)
	elif e is InputEventKey and e.pressed:
		if e.keycode == KEY_ESCAPE:     # the game's options
			return
		var t := "back" if e.keycode == KEY_BACKSPACE else key_turn(e)
		if t.is_empty():
			t = {KEY_A: "left", KEY_D: "right"}.get(e.physical_keycode, "")
		if t.is_empty() or t == "none":
			return
		pad = false
		hear(t)


func hear(t: String) -> void:
	var was := where()
	turn_of(t)
	heard(was)


func turn_of(what: String) -> void:
	if want:
		return
	match what:
		"left", "up": at = 0
		"right", "down": at = 1
		"back":
			if state == 1:
				at = 1                  # it asks for the way out, and does not take it
			elif asking:
				asking = false
				at = 1
			else:
				pick(3)
		"accept":
			if since < 0.7:             # not with the last blow of the fight
				return
			if asking and at == 0:
				asking = false
				at = 1
			elif state == 2 and at == 1 and not asking:
				asking = true
				at = 0                  # the one that loses nothing
			else:
				pick(at + 1)


## 1 go on, 2 the end or a new run, 3 back
func pick(what: int) -> void:
	want = what
	waited = 0.0
	sent = false


# ------------------------------------------------------------------- drawn

func _draw() -> void:
	spots.clear()
	if not here():
		return
	var w := size
	var u := minf(w.y / 1080.0, w.x / 1440.0)
	var c := w.x * 0.5
	var a := smoothstep(0.0, 0.5, since)
	var top := (w.y - 1080 * u) * 0.5
	var spent := 1.0 - clampf(left / ALL, 0.0, 1.0)
	var m := wall.material as ShaderMaterial
	m.set_shader_parameter("size", w)
	m.set_shader_parameter("spent", spent)
	m.set_shader_parameter("beat", 0.0 if state == 2 else beat if last <= 5 else beat * 0.35)

	say(words.sure if asking else words.saved if state == 2 else words.ask, Vector2(c, top + 92 * u), 92 * u, fade(BONE_TOP, a), fade(BONE_LOW, a), 1)
	rule(Vector2(c, top + 226 * u), 520 * u, a, u)

	# the one who fell
	var s := 420 * u
	var r := Rect2(c - 470 * u, top + 286 * u, s, s)
	var cut := 34 * u
	fallen.visible = face_ != null
	fallen.position = r.position
	fallen.size = r.size
	m = fallen.material
	m.set_shader_parameter("spent", spent)
	m.set_shader_parameter("shown", a)
	m.set_shader_parameter("cut", cut / s)
	var pts := PackedVector2Array([r.position + Vector2(cut, 0), Vector2(r.end.x - cut, r.position.y), Vector2(r.end.x, r.position.y + cut), Vector2(r.end.x, r.end.y - cut),
			Vector2(r.end.x - cut, r.end.y), Vector2(r.position.x + cut, r.end.y), Vector2(r.position.x, r.end.y - cut), Vector2(r.position.x, r.position.y + cut)])
	pts.append(pts[0])
	draw_polyline(pts, Color(0, 0, 0, 0.75 * a), 11 * u, true)
	draw_polyline_colors(pts, [fade(EMBER, a), fade(EMBER, a), fade(GOLD, a), fade(GOLD.darkened(0.45), a), fade(GOLD.darkened(0.55), a), fade(GOLD.darkened(0.55), a),
			fade(GOLD.darkened(0.45), a), fade(GOLD, a), fade(EMBER, a)], 4 * u, true)

	# the seconds, in the clock's own gold
	var here := Vector2(c + 260 * u, r.get_center().y)
	var sheet_ := small_picture("ui/hud_digits.png")
	if sheet_:
		var text := str(last if last < 99 else int(ALL))
		if state == 2:                  # which fight he was at, or how many he has won
			say(words.won if game.sel(STAGE) < 0 else words.fight, Vector2(here.x, r.position.y + 26 * u), 40 * u, fade(EMBER, a), fade(GOLD, a), 1)
			here.y += 40 * u
		var h := (260 if state == 2 else 330) * u * (1.0 + 0.10 * beat * beat)
		var cell := Vector2(sheet_.get_width() / 10.0, sheet_.get_height())
		var wide := h * cell.x / cell.y
		var step_ := wide * 0.84
		var x := here.x - (wide + step_ * (text.length() - 1)) * 0.5
		var warm := Color.WHITE.lerp(Color(1.0, 0.46, 0.34), clampf((6 - last) / 3.0, 0.0, 1.0) if state == 1 else 0.0)
		for k in text:
			draw_texture_rect_region(sheet_, Rect2(x, here.y - h * 0.5, wide, h), Rect2(Vector2(k.to_int() * cell.x, 0), cell), fade(warm, a))
			x += step_

	# the two answers, one at each side
	for i in 2:
		var near := clampf(1.0 - absf(glide - i), 0.0, 1.0)
		var on := i == at
		var box := Rect2(c + (-490 if i == 0 else 30) * u, top + 790 * u, 460 * u, 104 * u)
		if near > 0.01:
			halo(box, 46 * u, Color(1.0, 0.11, 0.05, 0.50 * near * a))
		plate(box, a * lerpf(0.62, 1.0, near), u)
		var said: String = [words.keep, words.drop][i] if asking else [words.yes, words.new if state == 2 else words.no][i]
		var h := 40 * u
		say(said, box.get_center() - Vector2(0, h * 0.5), h, fade(BONE_TOP if on else PALE, a), fade(EMBER if on else PALE.darkened(0.3), a), 1)
		if near > 0.01:
			for k: float in [-1.0, 1.0]:
				coin(box.get_center() + Vector2(k * (width(said, h) * 0.5 + 40 * u), 0), 42 * u, near * a)
		spots.append([box, str(i)])

	if asking:
		say(words.lose, Vector2(c, top + 926 * u), 26 * u, fade(Color(0.95, 0.30, 0.20), a), fade(Color(0.72, 0.14, 0.09), a), 1)
	var x1 := hint("pick", words.pick, w.x - 60 * u, w.y - 62 * u, a, u)
	if state == 2:
		hint("back", words.back, x1, w.y - 62 * u, a, u)


## Escape is the game's options here
func cap(what: String) -> String:
	return ("RETROCESO" if spanish else "BACKSPACE") if what == "back" else super(what)


## The light a plate gives round it, in its own shape, dying outwards
func halo(r: Rect2, wide: float, colour: Color) -> void:
	var k := r.size.y * 0.42
	var pts := [r.position + Vector2(k, 0), Vector2(r.end.x - k, r.position.y), Vector2(r.end.x, r.get_center().y),
			Vector2(r.end.x - k, r.end.y), Vector2(r.position.x + k, r.end.y), Vector2(r.position.x, r.get_center().y)]
	var out := [Vector2(-0.45, -1), Vector2(0.45, -1), Vector2(1.15, 0), Vector2(0.45, 1), Vector2(-0.45, 1), Vector2(-1.15, 0)]
	for ring in 3:                      # it falls faster at first
		var from: float = [0.0, 0.25, 0.55][ring]
		var to: float = [0.25, 0.55, 1.0][ring]
		var c0 := Color(colour, colour.a * pow(1.0 - from, 2.0))
		var c1 := Color(colour, colour.a * pow(1.0 - to, 2.0))
		for i in 6:
			var j := (i + 1) % 6
			draw_polygon([pts[i] + out[i] * wide * from, pts[j] + out[j] * wide * from, pts[j] + out[j] * wide * to, pts[i] + out[i] * wide * to], [c0, c0, c1, c1])


# ----------------------------------------------------------------- shaders

const NOISE := """
float hash(vec2 p) { uvec2 q = uvec2(ivec2(floor(p))) * uvec2(1597334673u, 3812015801u); uint n = (q.x ^ q.y) * 1597334673u; return float(n >> 8u) / 16777215.0; }
float noise(vec2 p) {
	vec2 i = floor(p), f = fract(p); f = f * f * (3.0 - 2.0 * f);
	return mix(mix(hash(i), hash(i + vec2(1, 0)), f.x), mix(hash(i + vec2(0, 1)), hash(i + vec2(1, 1)), f.x), f.y);
}
float fbm(vec2 p) { float s = 0.0, a = 0.5; for (int i = 0; i < 5; i++) { s += a * noise(p); p = mat2(vec2(1.6, 1.2), vec2(-1.2, 1.6)) * p + 7.3; a *= 0.5; } return s; }
"""

## The start screen's bones, nearly dark, lit from below; the fire goes down
## with the seconds. Embers rise before them.
const WALL := "shader_type canvas_item;" + """
uniform sampler2D bones : source_color, filter_linear_mipmap, repeat_enable, hint_default_black;
uniform vec2 size = vec2(1920.0, 1080.0);
uniform float spent = 0.0;
uniform float beat = 0.0;
""" + NOISE + """
void fragment() {
	float wide = size.x / size.y;
	vec2 p = (UV - 0.5) * vec2(wide, 1.0);
	float t = TIME;
	vec3 near = textureLod(bones, vec2(p.x * 0.40 + 0.25, p.y * 0.55 + 0.30 - t * 0.0016), 0.6).rgb;
	vec3 deep = textureLod(bones, vec2(p.x * 0.62 - 0.05, p.y * 0.85 + 0.66 - t * 0.0009), 2.6).rgb;
	float ln = dot(near, vec3(0.35, 0.4, 0.25)), lf = dot(deep, vec3(0.35, 0.4, 0.25));
	float seen = smoothstep(0.38, 0.66, fbm(p * vec2(1.5, 2.1) + vec2(t * 0.020, 3.0)));
	float l = mix(lf * 0.8, pow(ln, 1.3) * 2.6, seen);
	float live = 0.80 + 0.30 * noise(vec2(t * 1.4, 2.0)) + beat * 0.25;
	float fire = mix(1.0, 0.45, spent) * live;
	float low = smoothstep(-0.55, 0.62, p.y);               // from below
	vec3 c = mix(vec3(0.10, 0.004, 0.004), vec3(1.0, 0.22, 0.13), clamp(l * 1.2, 0.0, 1.0)) * l * mix(0.10, 0.62, low * low) * fire;
	float smoke = fbm(vec2(p.x * 1.7 + t * 0.03, p.y * 2.4 + t * 0.09));
	c += vec3(0.30, 0.022, 0.010) * smoothstep(0.42, 0.82, smoke) * low * low * 0.55 * fire;
	// quiet where the words and the face are
	c *= mix(0.30, 1.0, smoothstep(0.30, 0.95, length(p / vec2(0.72, 0.62))));
	c *= 1.0 - smoothstep(0.55, 1.15, length(p / vec2(wide * 0.5, 0.5) * vec2(0.92, 0.85)));
	for (int i = 0; i < 3; i++) {                           // embers
		float s = 9.0 + 5.0 * float(i);
		vec2 q = vec2(p.x * s + sin(t * 0.5 + p.y * 3.0 + float(i) * 2.0) * 0.4, p.y * s + t * (0.55 + 0.22 * float(i)));
		vec2 cell = floor(q);
		float h = hash(cell + float(i) * 57.0);
		vec2 o = vec2(hash(cell + 11.0), hash(cell + 23.0)) * 0.7 + 0.15;
		float d = length(fract(q) - o);
		c += vec3(1.0, 0.34, 0.09) * step(0.90, h) * smoothstep(0.075, 0.0, d) * low * (0.6 + 0.4 * sin(t * 5.0 + h * 90.0)) * fire * 0.9;
	}
	c += (hash(floor(UV * size) + floor(fract(t) * 91.0) * 37.0) - 0.5) * 0.014;
	COLOR = vec4(max(c, 0.0), 1.0) * COLOR;
}"""

## His portrait: its colour goes with the seconds, blood on its foot
const FALLEN := "shader_type canvas_item;" + """
uniform sampler2D tex : source_color, filter_linear_mipmap, repeat_disable, hint_default_black;
uniform float spent = 0.0;
uniform float shown = 1.0;
uniform float cut = 0.08;
""" + NOISE + """
void fragment() {
	vec4 s = texture(tex, UV);
	vec3 c = mix(vec3(0.02, 0.006, 0.006), s.rgb, s.a);
	float g = dot(c, vec3(0.299, 0.587, 0.114));
	c = mix(c, vec3(g) * vec3(1.02, 0.86, 0.82), mix(0.35, 1.0, spent));
	c *= mix(0.92, 0.52, spent);
	float rise = mix(0.10, 0.60, spent) + (fbm(UV * vec2(5.0, 3.0)) - 0.5) * 0.35;
	c = mix(c, vec3(0.42, 0.018, 0.012) * (0.25 + g * 1.5), smoothstep(-0.10, 0.22, UV.y - 1.0 + rise) * 0.85);
	c *= 1.0 - 0.75 * smoothstep(0.42, 0.78, length(UV - 0.5));
	vec2 e = min(UV, 1.0 - UV);
	COLOR = vec4(c, step(cut, e.x + e.y) * shown);
}"""
