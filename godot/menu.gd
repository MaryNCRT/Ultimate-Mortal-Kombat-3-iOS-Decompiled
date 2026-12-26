extends "res://letters.gd"
## The Godot version's own main menu: a START screen, then THE ROOFTOP in 3D
## (rooftop.gd) with a banner of cloth hanging at the left, as Mortal Kombat 1
## lays its menu out. The game runs under it, at its own main menu, for the
## music and what a menu resets (FrontEnd.c, PortGodotMenu); main.gd shows one
## or the other.
##
## Its entries grow from here, one at a time: items().

signal back_wanted                      # the versions again: START left, or asked for
signal arcade_wanted(how: int)          # 1 from the start, 2 go on

const Rooftop := preload("res://rooftop.gd")
const Select := preload("res://select.gd")
const TEXT := {
	"es": {"arcade": "Arcade", "options": "Opciones", "back": "Volver", "pick": "Seleccionar", "change": "Cambiar", "games": "Selección de juegos",
		"go_on": "Continuar", "new": "Nueva partida",
		"about_arcade": "Sube la torre combate a combate hasta llegar a Shao Kahn.",
		"about_options": "Idioma, sonido, pantalla y mando.",
		"about_games": "Vuelve a elegir entre Ultimate y Legacy.",
		"about_go_on": "Sigue en el combate %d de tu torre.",
		"about_new": "Empieza otra torre. La que tienes a medias se pierde.",
		"language": "Idioma", "music": "Música", "sfx": "Efectos", "screen": "Pantalla", "full": "Completa", "window": "Ventana", "tongue": "Español",
		"about_language": "El idioma de los menús y de los textos del juego.", "about_music": "El volumen de la música.",
		"about_sfx": "El volumen de los golpes, las voces y el público.", "about_screen": "El juego en toda la pantalla o en una ventana.",
		"size": "Resolución", "about_size": "A qué tamaño se dibuja el juego. Automática usa el de tu pantalla.", "auto": "Automática",
		"pad": "Botones", "about_pad": "Los botones que se ven: los de tu mando. Auto los elige por él."},
	"en": {"arcade": "Arcade", "options": "Options", "back": "Back", "pick": "Select", "change": "Change", "games": "Game selection",
		"go_on": "Continue", "new": "New game",
		"about_arcade": "Climb the tower fight by fight, up to Shao Kahn.",
		"about_options": "Language, sound, screen and controller.",
		"about_games": "Go back and choose between Ultimate and Legacy.",
		"about_go_on": "Pick up your tower at fight %d.",
		"about_new": "Start another tower. The one you have halfway is lost.",
		"language": "Language", "music": "Music", "sfx": "Effects", "screen": "Screen", "full": "Full", "window": "Window", "tongue": "English",
		"about_language": "The language of the menus and of the game text.", "about_music": "The volume of the music.",
		"about_sfx": "The volume of hits, voices and crowd.", "about_screen": "The game on the whole screen or in a window.",
		"size": "Resolution", "about_size": "How large the game is drawn. Automatic uses the size of your screen.", "auto": "Automatic",
		"pad": "Buttons", "about_pad": "The buttons shown on screen, as on your controller. Auto picks them by itself."},
}
## a profile's picture, by its number (runtime/profiles.c, k_pal)
const FACES := ["KANO", "SONYA", "JAX", "NIGHTWOLF", "SUBZERO", "STRYKER", "SINDEL", "SEKTOR", "CYRAX", "KUNGLAO", "KABAL", "SHEEVA", "SHANGTSUNG",
		"LIUKANG", "SMOKE", "KITANA", "JADE", "MILEENA", "SCORPION", "REPTILE", "ERMAC", "OLDSUBZERO", "OLDSMOKE", "NOOBSAIBOT"]
const SLIM := 430.0                     # the banner's width, and with the options in it
const WIDE := 760.0
const TOP := 196.0                      # where it hangs from
const STEP := 88.0

var game: RefCounted
var res := ""
var dir := ""                           # the game folder: the player's profile
var words: Dictionary = TEXT.en
var page := "start"                     # "start", "menu", "arcade", "options"
var at := 0
var kept := {"menu": 0}                 # where each page was left
var glide := 0.0
var clock := 0.0                        # since the screen came
var down := 0.0                         # 0 START, 1 the roof
var hung := 0.0                         # how far the banner has fallen
var wide := SLIM
var tall := 300.0
var turned := 1.0                       # a page's rows coming in
var leaving := -1.0
var going := -1                         # what follows: 0 the versions, 1 a new game, 2 the one kept
var flare := 0.0                        # START pressed
var roof: Node3D
var ahead := false                      # made while the first screen is up: a bit in each frame
var built := false
var title: ColorRect
var title_look: ShaderMaterial
var cloth: ColorRect
var cloth_look: ShaderMaterial
var over := ""
var player := {}
var picker: Control                     # the character select (select.gd), one more page
var near := 0.0                         # the camera closer, for it
var look := -1                          # F4: 1 the HD look, 0 the game's own, -1 there is no HD


func _ready() -> void:
	set_anchors_and_offsets_preset(PRESET_FULL_RECT)
	texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR_WITH_MIPMAPS
	set_process(false)
	visible = false
	await load_pictures(ahead)
	roof = Rooftop.new()
	roof.ahead = ahead
	roof.game = game
	roof.res = res
	roof.visible = false
	add_child(roof)
	while not roof.built:
		await get_tree().process_frame
	title = sheet(TITLE)
	title_look = title.material
	title_look.set_shader_parameter("bones", pictures.get("start_skulls"))
	cloth = sheet(CLOTH)
	cloth_look = cloth.material
	cloth_look.set_shader_parameter("weave", pictures.get("wall"))
	picker = Select.new()
	picker.game = game
	picker.roof = roof
	picker.dir = dir
	picker.pictures = pictures
	picker.glyphs = glyphs
	picker.visible = false
	add_child(picker)
	picker.left.connect(func():
		page = "menu"
		at = kept.get("menu", 0)
		glide = at
		turned = 0.0)
	focus_mode = FOCUS_ALL
	built = true


func sheet(code: String) -> ColorRect:
	var r := ColorRect.new()
	var s := Shader.new()               # its code first: an empty shader is a 3D one,
	s.code = code                       # and a sheet that starts so stays white
	var m := ShaderMaterial.new()
	m.shader = s
	r.material = m
	r.show_behind_parent = true
	r.mouse_filter = MOUSE_FILTER_IGNORE
	add_child(r)
	return r


## Up again: at START, or straight at the menu, back from a game
func enter(where: String) -> void:
	visible = true
	page = where
	leaving = -1.0
	going = -1
	flare = 0.0
	clock = 0.0
	down = 0.0 if where == "start" else 1.0
	hung = 0.0
	at = kept.get(where, 0)
	glide = at
	turned = 1.0
	speak()
	look = game.option(5)
	near = 1.0 if where == "select" else 0.0
	picker.rest()
	fit()
	pad_awake = false
	read_player()
	roof.own_light(look == 0)
	roof.visible = true
	roof.set_process(true)
	roof.eye.make_current()
	get_viewport().disable_3d = false
	get_viewport().msaa_3d = Viewport.MSAA_4X
	set_process(true)
	grab_focus()


func rest() -> void:
	visible = false
	roof.visible = false
	roof.set_process(false)
	picker.rest()
	get_viewport().scaling_3d_scale = 1.0
	set_process(false)
	mouse_default_cursor_shape = CURSOR_ARROW
	get_viewport().disable_3d = true
	get_viewport().msaa_3d = Viewport.MSAA_DISABLED


func speak() -> void:
	spanish = game.option(0) == 1
	pad_style = clampi(game.option(4), 0, 5)
	words = TEXT.es if spanish else TEXT.en


## profiles.ini: profile=id|name|picture|colour|...|outfit|favourite
func read_player() -> void:
	player = {}
	var file := dir.path_join("profiles.ini")
	for line in FileAccess.get_file_as_string(file).split("\n") if FileAccess.file_exists(file) else PackedStringArray():
		if line.begins_with("profile="):
			var p := line.substr(8).strip_edges().split("|")
			if p.size() > 2:
				var face: String = FACES[clampi(p[2].to_int(), 0, FACES.size() - 1)]
				var alt := p[7].to_int() if p.size() > 7 else 0
				player = {"name": p[1], "face": null, "favourite": p[-1] if p.size() > 8 and p[-1] != "-" else face}
				var names := [face + ("_C%d" % (alt + 1) if alt > 0 else ""), face]
				for f: String in (["original/" + names[0], "original/" + face] if look == 0 else []) + names:
					var path := folder().get_base_dir().path_join("base/textures/portraits/%s.png" % f)
					if player.face == null and FileAccess.file_exists(path):
						var im := Image.load_from_file(path)
						im.generate_mipmaps()
						player.face = ImageTexture.create_from_image(im)


# ---------------------------------------------------------------- entries

## The rows of a page: [what, its name, what it is for]
func items() -> Array:
	match page:
		"menu":
			return [["arcade", words.arcade, words.about_arcade], ["options", words.options, words.about_options],
					["games", words.games, words.about_games]]
		"arcade":
			return [["go_on", words.go_on, words.about_go_on % game.arcade()], ["new", words["new"], words.about_new]]
		"options":
			return [["language", words.language, words.about_language], ["music", words.music, words.about_music],
					["sfx", words.sfx, words.about_sfx], ["screen", words.screen, words.about_screen],
					["size", words.size, words.about_size], ["pad", words.pad, words.about_pad]]
	return []


func turn(to: String) -> void:
	kept[page] = at
	page = to
	at = kept.get(to, 0) if to == "menu" else 0
	glide = at
	turned = 0.0


func start() -> void:
	if page == "start" and flare == 0:
		flare = 0.001


func choose() -> void:
	if leaving >= 0:
		return
	if page == "start":
		start()
		return
	if page == "select":
		picker.accept()
		return
	if hung < 0.6:
		return
	match items()[at][0]:
		"arcade":
			if game.arcade() > 0:
				turn("arcade")
			else:
				go(1)
		"go_on": go(2)
		"new": go(1)
		"options": turn("options")
		"games": go(0)
		_: change(1, true)


func go(how: int) -> void:
	if how == 1:                        # to the character select: here, the camera only comes closer
		kept.menu = 0
		page = "select"
		arcade_wanted.emit(1)
		return
	going = how
	leaving = 0.0


func change(way: int, picked := false) -> void:
	if page != "options":
		return
	if at == 0 or at == 3:
		game.set_option(at, 1 - game.option(at))
		speak()
	elif at == 4:
		game.set_option(6, posmod(game.option(6) + way, SIZES.size()))
		fit()
	elif at == 5:
		game.set_option(4, next_style(way))
		speak()
	elif not picked:
		game.set_option(at, clampi(roundi(game.option(at) / 10.0) * 10 + way * 10, 0, 100))


## The resolution, on the roof too: the game takes it for the fights by itself
const SIZES := [0, 720, 900, 1080, 1440, 2160]
const NAMES := ["", "1280 x 720", "1600 x 900", "1920 x 1080", "2560 x 1440", "3840 x 2160"]

func fit() -> void:
	var tall_: int = SIZES[clampi(game.option(6), 0, SIZES.size() - 1)]
	get_viewport().scaling_3d_scale = clampf(tall_ / maxf(DisplayServer.window_get_size().y, 1), 0.25, 2.0) if tall_ else 1.0


func leave() -> void:
	if leaving >= 0:
		return
	match page:
		"start":
			if flare == 0:
				back_wanted.emit()
		"menu":
			page = "start"              # its sheet covers all at once: nothing is seen being put away
			flare = 0.0
			clock = 0.0
			hung = 0.0
		_: turn("menu")


# ------------------------------------------------------------------ input

func _input(e: InputEvent) -> void:
	if not visible or OS.has_environment("UMK3_GODOT_DEAF"):
		return
	if e is InputEventJoypadButton or e is InputEventJoypadMotion:
		get_viewport().set_input_as_handled()       # pad_turns() reads them
		return
	var was := where()
	touched(e)
	heard(was)


func loudness() -> int:
	return clampi(game.option(2), 0, 100)


func where() -> Array:
	if page == "select":
		var w: Array = picker.where()
		return [w[0] + 1, w[1], w[2], w[3]]
	var set_ := []
	for i in 7:
		set_.append(game.option(i))
	return [0 if page == "start" else 1 if page == "menu" else 2, at, set_, "back" if leaving >= 0 and going == 0 else "play" if leaving >= 0 else "start" if flare > 0 and page == "start" else ""]


func turn_of(what: String) -> void:
	if page == "select":
		if picker.visible:
			picker.turn_of(what)
		return
	var n := items().size()
	match what:
		"accept": choose()
		"start":
			if page == "start":
				choose()
		"back": leave()
		"up", "down":
			if n and leaving < 0:
				at = posmod(at + (1 if what == "down" else -1), n)
		"left", "right":
			if leaving < 0:
				change(1 if what == "right" else -1)


## F4: the stage's light and the portraits, HD or the game's own
func other_look() -> void:
	if look < 0:
		return
	look = 1 - look
	game.set_option(5, look)
	roof.own_light(look == 0)
	read_player()
	if picker.visible:
		picker.light(look)


func touched(e: InputEvent) -> void:
	var said := key_turn(e)
	if said:
		turn_of(said)
	elif e is InputEventKey and e.pressed and not e.echo and e.keycode == KEY_F4 and not e.alt_pressed:
		other_look()
	elif page == "select":
		if e is InputEventMouseButton and e.pressed and e.button_index in [MOUSE_BUTTON_WHEEL_UP, MOUSE_BUTTON_WHEEL_DOWN]:
			picker.wheel(1 if e.button_index == MOUSE_BUTTON_WHEEL_DOWN else -1)
		elif e is InputEventMouseMotion or (e is InputEventMouseButton and e.pressed and e.button_index == MOUSE_BUTTON_LEFT):
			if picker.visible:
				picker.clicked(e.position, e is InputEventMouseButton)
				mouse_default_cursor_shape = CURSOR_POINTING_HAND if picker.over else CURSOR_ARROW
		else:
			return
	elif e is InputEventMouseMotion:
		over = spot_at(e.position)
		if over.begins_with("row"):
			at = over.substr(3, 1).to_int()
		mouse_default_cursor_shape = CURSOR_POINTING_HAND if over else CURSOR_ARROW
		return
	elif e is InputEventMouseButton and e.pressed and e.button_index == MOUSE_BUTTON_LEFT:
		pad = false
		var spot := spot_at(e.position)
		if spot.begins_with("row"):
			at = spot.substr(3, 1).to_int()
			var part := spot.substr(4)
			if part.is_valid_int():
				game.set_option(at, part.to_int() * 10)
			elif part:
				change(-1 if part == "<" else 1)
			else:
				choose()
		match spot:
			"pick", "start": choose()
			"back": leave()
	else:
		return
	get_viewport().set_input_as_handled()


func _process(delta: float) -> void:
	delta = minf(delta, 1.0 / 20)
	clock += delta
	for t: String in pad_turns(delta):
		var was := where()
		turn_of(t)
		heard(was)
	if flare > 0 and page == "start":
		flare += delta
		if flare > 0.42:                # the light has filled the screen: the roof is behind it
			page = "menu"
			at = 0
			glide = 0
	elif page != "start":
		flare = move_toward(flare, 0.0, delta * 0.7)
	down = move_toward(down, 0.0 if page == "start" else 1.0, delta * (4.0 if page == "start" else 0.42))
	near = move_toward(near, 1.0 if page == "select" else 0.0, delta * 1.05)
	hung = move_toward(hung, 1.0 if page != "start" and page != "select" and down > 0.55 and leaving < 0 else 0.0, delta * (1.15 if leaving < 0 and page != "select" else 3.0))
	turned = move_toward(turned, 1.0, delta * 4.0)
	glide = lerpf(glide, at, 1 - exp(-delta * 20))
	var ease_ := 1 - exp(-delta * 10)
	wide = lerpf(wide, WIDE if page == "options" else SLIM, ease_)
	tall = lerpf(tall, 128 + maxi(items().size(), 2) * STEP + 200, ease_)
	roof.look(down, near)
	mind_picker(delta)
	if leaving >= 0:
		leaving += delta
		if leaving > 0.5 and going >= 0 and not Input.is_anything_pressed():
			var how := going            # the key is let go: the game would read it too
			going = -1
			if how:
				arcade_wanted.emit(how)
			else:
				back_wanted.emit()
				return
	queue_redraw()


## The select comes when the game is at its own, under it, and stays until
## its last frame has gone
func mind_picker(delta: float) -> void:
	picker.pad = pad
	picker.pad_style = pad_style
	picker.pad_auto = pad_auto
	picker.spanish = spanish
	if page == "select":
		if not picker.visible and game.sel(0) and hung < 0.2:
			picker.enter(look, player.get("favourite", ""))
	elif picker.visible and picker.leaving < 0:
		picker.leaving = 200.0          # back: it goes out
	if picker.visible:
		picker.tick(delta)
		if picker.leaving >= 200 and picker.come <= 0:
			picker.rest()


## The game's picture of this frame (main.gd)
func take(picture_: Texture2D) -> void:
	if picker and picker.visible:
		picker.take(picture_)


# ------------------------------------------------------------------- draw

## START: the skeletons in the dark, coming and going in a violet haze, and
## the light that comes out from behind the 3
const TITLE := """shader_type canvas_item;
uniform sampler2D bones : source_color, filter_linear_mipmap, repeat_enable;
uniform vec2 size = vec2(1920.0, 1080.0);
uniform vec2 heart = vec2(0.5, 0.42);
uniform float shown = 1.0;
uniform float flare = 0.0;
float hash(vec2 p) { uvec2 q = uvec2(ivec2(floor(p))) * uvec2(1597334673u, 3812015801u); uint n = (q.x ^ q.y) * 1597334673u; return float(n >> 8u) / 16777215.0; }
float noise(vec2 p) {
	vec2 i = floor(p), f = fract(p); f = f * f * (3.0 - 2.0 * f);
	return mix(mix(hash(i), hash(i + vec2(1, 0)), f.x), mix(hash(i + vec2(0, 1)), hash(i + vec2(1, 1)), f.x), f.y);
}
float fbm(vec2 p) { float s = 0.0, a = 0.5; for (int i = 0; i < 5; i++) { s += a * noise(p); p = mat2(vec2(1.6, 1.2), vec2(-1.2, 1.6)) * p + 7.3; a *= 0.5; } return s; }
float beam(float a, float where, float thin) { float d = abs(mod(a - where + PI, TAU) - PI); return exp(-d / thin) + 0.35 * exp(-d / (thin * 5.0)); }
void fragment() {
	float wide = size.x / size.y;
	vec2 p = (UV - 0.5) * vec2(wide, 1.0);
	float t = TIME;
	// two depths of bones, the far one slower and out of focus
	vec2 push = p * (1.0 - 0.035 * sin(t * 0.07));
	vec2 warp = vec2(noise(p * 2.2 + t * 0.05), noise(p * 2.2 - t * 0.04 + 9.0)) - 0.5;
	vec3 near = textureLod(bones, vec2(push.x * 0.33 + 0.25, push.y * 0.46 + 0.30) + warp * 0.006 + vec2(t * 0.0012, 0.0), 0.6).rgb;
	vec3 far = textureLod(bones, vec2(push.x * 0.56 - 0.05, push.y * 0.78 + 0.66) + warp * 0.016 - vec2(t * 0.0022, 0.0), 2.8).rgb;
	float ln = dot(near, vec3(0.35, 0.4, 0.25)), lf = dot(far, vec3(0.35, 0.4, 0.25));
	float haze = fbm(p * vec2(1.5, 2.1) + vec2(t * 0.028, -t * 0.012));
	float haze2 = fbm(p * vec2(2.6, 3.4) - vec2(t * 0.02, t * 0.016) + 4.0);
	float seen = smoothstep(0.40, 0.68, haze);
	float l = mix(pow(lf, 1.15) * 1.0, pow(ln, 1.25) * 3.1, seen);
	float blood = smoothstep(0.50, 0.70, haze2);
	vec3 violet = mix(vec3(0.05, 0.02, 0.22), vec3(0.60, 0.34, 1.0), clamp(l * 1.3, 0.0, 1.0));
	vec3 red = mix(vec3(0.12, 0.0, 0.03), vec3(1.0, 0.16, 0.24), clamp(l * 1.3, 0.0, 1.0));
	vec3 c = mix(violet, red, blood * 0.72) * l * 1.25;
	c += mix(vec3(0.10, 0.03, 0.25), vec3(0.26, 0.01, 0.07), blood) * smoothstep(0.36, 0.80, haze2) * 0.75;
	// black round the edges and in a band behind the letters' foot
	vec2 e = p / vec2(wide * 0.5, 0.5);
	c *= 1.0 - smoothstep(0.45, 1.02, length(e * vec2(0.92, 1.0)));
	c *= mix(1.0, 0.25, smoothstep(0.52, 0.86, UV.y));
	// the light behind the 3
	vec2 q = (UV - heart) * vec2(wide, 1.0);
	float r = length(q), a = atan(q.y, q.x);
	float b = beam(a, -PI * 0.5, 0.010) * 0.9 + beam(a, 0.20, 0.010) + beam(a, 0.38, 0.008) * 0.8 + beam(a, PI - 0.18, 0.010)
			+ beam(a, PI - 0.36, 0.012) + beam(a, PI - 0.55, 0.009) * 0.9 + beam(a, 1.45, 0.008) * 0.6 + beam(a, 1.75, 0.010) * 0.8 + beam(a, 1.88, 0.006) * 0.6
			+ beam(a, -2.35, 0.010) * 0.8;
	float live = 0.82 + 0.18 * noise(vec2(a * 9.0, t * 0.7));
	c += (vec3(0.30, 0.20, 1.0) * 0.9 + vec3(0.7, 0.5, 1.0) * exp(-r * 5.0)) * b * exp(-r * 2.1) * live * 0.85;
	c += vec3(0.42, 0.14, 0.72) * exp(-r * r * 9.0) * 0.55;
	// START pressed: it opens and fills everything
	float open = smoothstep(0.0, 0.42, flare);
	c += (vec3(0.60, 0.30, 1.0) * b * 1.2 + vec3(0.42, 0.13, 0.80) * exp(-r * mix(9.0, 0.55, open)) * 1.5) * open;
	c += (hash(floor(UV * size) + floor(fract(t) * 91.0) * 37.0) - 0.5) * 0.018;
	COLOR = vec4(c, shown);
}"""

## The banner: a dark cloth worn at its edges, two threads of gold along it,
## its foot cut to a point. Its shape is worked out here, so it takes any size.
const CLOTH := """shader_type canvas_item;
uniform sampler2D weave : source_color, filter_linear_mipmap, repeat_enable;
uniform vec2 box = vec2(430.0, 600.0);   // with 40 around it for its shadow
uniform float shown = 1.0;
float hash(vec2 p) { uvec2 q = uvec2(ivec2(floor(p))) * uvec2(1597334673u, 3812015801u); uint n = (q.x ^ q.y) * 1597334673u; return float(n >> 8u) / 16777215.0; }
float noise(vec2 p) {
	vec2 i = floor(p), f = fract(p); f = f * f * (3.0 - 2.0 * f);
	return mix(mix(hash(i), hash(i + vec2(1, 0)), f.x), mix(hash(i + vec2(0, 1)), hash(i + vec2(1, 1)), f.x), f.y);
}
float fbm(vec2 p) { float s = 0.0, a = 0.5; for (int i = 0; i < 4; i++) { s += a * noise(p); p = p * 2.03 + 7.3; a *= 0.5; } return s; }
// how far inside the cloth, in its own pixels
float inside(vec2 p) {
	float half_w = box.x * 0.5 - 40.0, h = box.y - 80.0;
	float x = abs(p.x - box.x * 0.5), y = p.y - 40.0;
	float side = half_w - x;
	float point = 104.0;
	float foot = (h - y - point * (x / half_w)) * half_w / length(vec2(half_w, point));
	return min(side, min(foot, y + 4.0));
}
void fragment() {
	vec2 p = UV * box;
	float drop = clamp((p.y - 40.0) / (box.y - 80.0), 0.0, 1.0);
	vec2 q = p;
	q.x += sin(TIME * 0.8 + p.y * 0.006) * 5.0 * drop * drop;
	q.y += sin(TIME * 0.65 + p.x * 0.010) * 4.0 * drop;
	float d = inside(q);
	float torn = (fbm(q * 0.030) - 0.45) * 15.0 + (fbm(q * 0.15) - 0.45) * 7.0;
	torn *= smoothstep(0.0, 60.0, p.y - 40.0);
	float e = d - max(torn, 0.0);
	float a = smoothstep(-0.8, 0.8, e);
	float fold = sin(q.x * 0.030 + sin(q.y * 0.006 + TIME * 0.5) * 1.1 + TIME * 0.25) * 0.5 + 0.5;
	float grain = dot(texture(weave, q / 620.0).rgb, vec3(0.333));
	float thread = 0.93 + 0.07 * sin(q.x * 2.2) * sin(q.y * 2.2);
	vec3 c = mix(vec3(0.030, 0.021, 0.024), vec3(0.098, 0.050, 0.046), fold * 0.55 + grain * 0.6) * thread;
	c *= mix(0.62, 1.12, smoothstep(0.0, 0.25, drop)) * mix(1.0, 0.72, smoothstep(0.6, 1.0, drop));
	c += vec3(0.10, 0.012, 0.008) * smoothstep(0.55, 1.0, q.x / box.x) * (0.4 + fold);   // the vortex's red on it
	float burnt = 1.0 - smoothstep(0.0, 10.0, e);
	c = mix(c, mix(vec3(0.30, 0.17, 0.09), vec3(0.015, 0.008, 0.007), fbm(q * 0.09)), burnt * 0.85);
	float worn = smoothstep(0.30, 0.62, fbm(q * 0.05 + 3.0));
	float gold = (1.0 - smoothstep(0.9, 1.9, abs(d - 23.0))) + (1.0 - smoothstep(0.3, 1.1, abs(d - 30.0))) * 0.6;
	c = mix(c, vec3(0.78, 0.50, 0.16) * (0.55 + 0.65 * fold), clamp(gold, 0.0, 1.0) * mix(0.35, 0.95, worn));
	float s = inside(p - vec2(12.0, 14.0));
	float shade = 0.62 * smoothstep(-34.0, 14.0, s);
	COLOR = vec4(mix(vec3(0.0), c, a), max(a * 0.975, shade) * shown);
}"""


func _draw() -> void:
	var u := minf(size.y / 1080.0, size.x / 1700.0)
	spots = []
	title.visible = page == "start" or flare > 0
	cloth.visible = hung > 0
	if title.visible:
		draw_title(u)
	if hung > 0:
		draw_banner(u)
	if page != "start" and hung > 0:
		draw_strips(u)
	if leaving > 0:
		draw_rect(Rect2(Vector2.ZERO, size), Color(0, 0, 0, smoothstep(0.0, 0.45, leaving)))
	elif down == 1.0 and clock < 0.5 and flare == 0:  # back from a game: out of the dark
		draw_rect(Rect2(Vector2.ZERO, size), Color(0, 0, 0, 1 - smoothstep(0.0, 0.5, clock)))


## One of the logo's pieces, `w` wide about `c`, its light behind it
func piece(name_: String, c: Vector2, w: float, light: Color, a := 1.0) -> Rect2:
	if not pictures.has(name_):
		return Rect2(c, Vector2.ZERO)
	var t: Texture2D = pictures[name_]
	var s := Vector2(w, w * t.get_height() / t.get_width())
	var g: Texture2D = pictures.get(name_ + "_glow")
	if g:
		var gs := g.get_size() * 4.0 * w / t.get_width()
		draw_texture_rect(g, Rect2(c - gs / 2, gs), false, fade(light, a))
	draw_texture_rect(t, Rect2(c - s / 2, s), false, Color(1, 1, 1, a))
	return Rect2(c - s / 2, s)


func draw_title(u: float) -> void:
	var mid := size.x * 0.5
	title.size = size
	title_look.set_shader_parameter("size", size)
	title_look.set_shader_parameter("heart", Vector2(0.5, 0.455))
	title_look.set_shader_parameter("flare", flare if page == "start" else 0.42)
	var gone := 1.0 if page == "start" else smoothstep(0.0, 0.42, flare)
	title_look.set_shader_parameter("shown", gone)
	if page != "start":
		return
	var come := smoothstep(0.0, 1.1, clock)
	var out := 1 - smoothstep(0.05, 0.38, flare)
	var grow := 1 + flare * 0.35
	var breath := 0.85 + 0.15 * sin(clock * 1.3)
	piece("start_ultimate", Vector2(mid, 128 * u), 880 * u * grow, Color(0.86, 0.84, 1.0, 0.45), smoothstep(0.5, 1.2, clock) * out)
	piece("start_three", Vector2(mid, 492 * u), 506 * u * lerpf(1.10, 1.0, come) * grow, Color(0.86, 0.62, 1.0, 0.95 * breath), come * out)
	piece("start_mk", Vector2(mid, 858 * u), 872 * u * grow, Color(0.86, 0.80, 0.36, 0.42), smoothstep(0.7, 1.4, clock) * out)
	piece("start_midway", Vector2(size.x - 168 * u, 74 * u), 190 * u, Color.WHITE, smoothstep(1.0, 1.6, clock) * out)
	# the glint on the medallion's rim
	var turn_ := fposmod(clock, 5.0)
	var g := sin(clampf((turn_ - 1.6) / 0.9, 0, 1) * PI)
	if g > 0:
		var c := Vector2(mid + 90 * u, 409 * u)
		for i in 4:
			var d := Vector2.RIGHT.rotated(i * PI / 2)
			draw_polygon([c + d * 118 * u * g, c + d.orthogonal() * 5 * u, c - d.orthogonal() * 5 * u],
					[Color(1, 1, 1, 0), Color(1, 1, 1, 0.9 * g * out), Color(1, 1, 1, 0.9 * g * out)])
	var beat := 0.62 + 0.38 * cos(clock * 3.0) if flare == 0 else float(int(flare * 24) % 2)
	var r := piece("start_game", Vector2(mid, 1000 * u), 520 * u, Color(1.0, 0.72, 0.20, 0.55 * beat), smoothstep(1.2, 1.8, clock) * lerpf(0.45, 1.0, beat))
	spots.append([Rect2(Vector2.ZERO, size) if flare == 0 else r, "start"])


func draw_banner(u: float) -> void:
	var fall := 1 - pow(1 - hung, 3.0)
	var swing := sin(hung * PI * 2.2) * (1 - hung) * 26 * u
	var left := 74 * u
	var w := wide * u
	var h := tall * u * lerpf(0.25, 1.0, fall)
	var top := TOP * u
	var a := smoothstep(0.0, 0.25, hung)
	cloth.position = Vector2(left - 40 * u, top - 40 * u + swing * 0.4)
	cloth.size = Vector2(wide + 80, tall + 80)
	cloth.scale = Vector2(u, h / (tall * u) * u)
	cloth_look.set_shader_parameter("box", Vector2(wide + 80, tall + 80))
	cloth_look.set_shader_parameter("shown", a)

	# the bar it hangs from
	var bar := Rect2(left - 26 * u, top - 15 * u, w + 52 * u, 17 * u)
	draw_rect(Rect2(bar.position + Vector2(4, 8) * u, bar.size), Color(0, 0, 0, 0.45 * a))
	draw_polygon([bar.position, Vector2(bar.end.x, bar.position.y), Vector2(bar.end.x, bar.position.y + 6 * u), bar.position + Vector2(0, 6 * u)],
			[Color(0.42, 0.29, 0.15, a), Color(0.60, 0.40, 0.22, a), Color(0.86, 0.62, 0.34, a), Color(0.70, 0.50, 0.27, a)])
	draw_polygon([bar.position + Vector2(0, 6 * u), Vector2(bar.end.x, bar.position.y + 6 * u), bar.end, Vector2(bar.position.x, bar.end.y)],
			[Color(0.52, 0.35, 0.18, a), Color(0.62, 0.40, 0.21, a), Color(0.13, 0.07, 0.04, a), Color(0.13, 0.07, 0.04, a)])
	for s: float in [bar.position.x, bar.end.x]:
		picture("knot", Rect2(s - 25 * u, bar.get_center().y - 25 * u, 50 * u, 50 * u), Color(1, 1, 1, a))

	var rows := items()
	var shows := smoothstep(0.55, 0.95, hung) * turned * (1 - smoothstep(0.0, 0.3, maxf(leaving, 0)))
	# the dragon at the cloth's foot, faint, worked into it
	var e := 112 * u
	picture("emblem", Rect2(left + w / 2 - e / 2, top + h - 104 * u - e, e, e), Color(0.62, 0.50, 0.42, 0.50 * smoothstep(0.7, 1.0, hung)))
	if rows.is_empty() or shows <= 0:
		return
	var first := top + 66 * u
	var step_ := STEP * u
	var in_ := left + 24 * u
	var wide_ := w - 48 * u
	glow_row(Rect2(in_ + 8 * u, first + glide * step_, wide_ - 16 * u, 74 * u), shows, u)
	for i in rows.size():
		var y := first + i * step_
		var on := i == at
		var hot := fade(BONE_TOP if on else Color(0.80, 0.76, 0.69), shows)
		var low := fade(EMBER if on else BONE_LOW, shows)
		var h_ := (28 if rows[i][0] == "games" else 34 if page == "options" else 38) * u    # what is not for playing, smaller
		var x := in_ + 34 * u + (1 - turned) * -24 * u
		say(rows[i][1], Vector2(x, y + (74 * u - h_) / 2), h_, hot, low)
		if page == "options":
			value(i, in_ + wide_ - 30 * u, y, on, hot, low, shows, u)
		if leaving < 0:
			spots.append([Rect2(in_, y, wide_, step_), "row%d" % i])


## What a row of the options is set to
func value(i: int, end: float, y: float, on: bool, hot: Color, low: Color, a: float, u: float) -> void:
	var v: int = game.option([0, 1, 2, 3, 6, 4][i])
	if i == 0 or i > 2:
		var mid := end - 130 * u
		var said: String = words.tongue if i == 0 else NAMES[clampi(v, 0, 5)] if i == 4 and v > 0 else words.auto if i == 4 else PADS[clampi(v, 0, 5)] if i == 5 else words.full if v else words.window
		var tall_ := minf(30.0, 30.0 * 196 * u / width(said, 30 * u)) * u
		say(said, Vector2(mid, y + 37 * u - tall_ / 2), tall_, hot, low, 1)
		for s: float in [-1.0, 1.0]:
			arrow(Vector2(mid + s * 118 * u, y + 37 * u), s, fade(EMBER, a * (1.0 if on else 0.3)), u)
			spots.append([Rect2(mid + (s * 118 - 28) * u, y, 56 * u, 74 * u), "row%d%s" % [i, "<" if s < 0 else ">"]])
		return
	say(str(v), Vector2(end - width(str(v), 28 * u), y + 23 * u), 28 * u, hot, low)
	var x0 := end - 326 * u
	strokes(Vector2(x0, y + 23 * u), v, on, a, u)
	for n in 10:
		spots.append([Rect2(x0 + n * 25 * u, y, 25 * u, 74 * u), "row%d%d" % [i, n + 1]])
	spots.append([Rect2(x0 - 30 * u, y, 30 * u, 74 * u), "row%d0" % i])


## The player at the top, over the banner, and what each key does at the foot
func draw_strips(u: float) -> void:
	var a := smoothstep(0.4, 0.9, hung) * (1 - smoothstep(0.0, 0.3, maxf(leaving, 0)))
	if a <= 0:
		return
	if not player.is_empty():
		var r := Rect2(74 * u, 44 * u, SLIM * u, 92 * u)
		var c := Color(0.025, 0.017, 0.019, 0.90 * a)
		var cut := 16 * u
		draw_polygon([r.position, Vector2(r.end.x - cut, r.position.y), Vector2(r.end.x, r.position.y + cut), Vector2(r.end.x, r.end.y), Vector2(r.position.x + cut, r.end.y), Vector2(r.position.x, r.end.y - cut)],
				[c, fade(c, 0.6), fade(c, 0.6), fade(c, 0.6), c, c])
		var f := Rect2(r.position + Vector2(9, 9) * u, Vector2(74, 74) * u)
		if player.face:
			draw_texture_rect(player.face, f, false, Color(1, 1, 1, a))
		draw_rect(f, Color(GOLD, 0.75 * a), false, 1.6 * u)
		say(player.name, Vector2(f.end.x + 20 * u, r.position.y + 30 * u), 32 * u, fade(BONE_TOP, a), fade(BONE_LOW, a))
		draw_rect(Rect2(f.end.x + 20 * u, r.end.y - 9 * u, r.size.x - 130 * u, 1.5 * u), Color(GOLD, 0.45 * a))

	var foot := 104 * u
	draw_polygon([Vector2(0, size.y - foot * 1.6), Vector2(size.x, size.y - foot * 1.6), Vector2(size.x, size.y), Vector2(0, size.y)],
			[Color(0, 0, 0, 0), Color(0, 0, 0, 0), Color(0, 0, 0, 0.80 * a), Color(0, 0, 0, 0.80 * a)])
	var rows := items()
	if at < rows.size():
		var k := a * turned
		say(rows[at][2], Vector2(78 * u, size.y - 66 * u), 27 * u, fade(BONE_TOP, k), fade(BONE_LOW.lightened(0.25), k), 0, 0.12)
	var x := size.x - 74 * u
	for what: String in ["back", "pick"] if page != "options" else ["back", "move"]:
		var h := 36 * u
		var t: String = words.change if what == "move" else words[what]
		var kw := h * 1.5 if what == "move" else h if pad else width(cap(what), h * 0.42) + h * 0.55
		var w := kw + 14 * u + width(t, 27 * u)
		var p := Vector2(x - w, size.y - 72 * u)
		var lit := over == what
		draw_set_transform(Vector2.ZERO, 0, Vector2.ONE)
		key(what, p, h)
		say(t, p + Vector2(kw + 14 * u, 5 * u), 27 * u, fade(EMBER if lit else BONE_TOP, a), fade(GOLD if lit else BONE_LOW, a))
		if what != "move" and leaving < 0:
			spots.append([Rect2(p - Vector2(8, 10) * u, Vector2(w + 16 * u, h + 20 * u)), what])
		x -= w + 40 * u
