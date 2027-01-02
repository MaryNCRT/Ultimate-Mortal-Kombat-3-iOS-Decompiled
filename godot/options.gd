extends "res://plates.gd"
## The options: a screen of its own over THE STREET (street.gd), a page of the
## main menu (menu.gd). What there is to set, what it says and what it does is
## the game's (src/runtime/godot_settings.h): it writes its rows, this one puts
## them in categories and submenus and asks for the changes.

signal left

const Pads3D := preload("res://pads3d.gd")

const ORDER := 80                       # godot_settings.h has the same
const SERIAL := 81
const WAITS := 82
enum { NONE, OPEN, LESS, MORE, PICK, BAR, BIND, CANCEL, CLOSE }

## The menus, and what each one that sets things holds: names of the game's rows
## (godot_settings.h, gs_name); one with a "-" before it is a heading
const TABS := ["game", "face", "screen", "graphics", "sound", "controls"]     # always at the top
const MENUS := {"": ["game", "face", "screen", "graphics", "sound", "controls"],
		"graphics": ["quality", "models", "light", "effects", "dlss"], "controls": ["keys1", "keys2", "pad1", "pad2"]}
const SETS := {
	"game": ["-fight", "SLIDE", "XMAS", "-tag", "TAGREGEN", "TAGTIME"],
	"face": ["-text", "LANG", "-hud", "ASPECT", "UI", "HIDE", "CORNER"],
	"screen": ["-window", "DISPLAY", "MONITOR", "RES", "APPLY", "-speed", "RRES", "REND", "VSYNC", "LOWLAT"],
	"sound": ["-volume", "MUSIC", "SFX", "-out", "CLICKS", "AUDIODEV"],
	"quality": ["GQ", "AA", "SMOOTH", "TEXQ", "GPU"],
	"models": ["HDMODEL", "MKXLIGHT", "SMODEL", "SHARPA", "SHARPS"],
	"light": ["RTSHADOW", "AO", "CONTACT", "RTX"],
	"effects": ["BLOOM", "TONEMAP"],
	"dlss": ["DLSS5", "DLSS5_NR", "DLSS5_SCALE", "DLSS5_PRESET", "DLSS5_STAGE", "DLSS5_FIGHT"]}
const DEVICES := {"keys1": [0, 0], "keys2": [0, 1], "pad1": [1, 0], "pad2": [1, 1]}
const TEXT := {
	"es": {"": "Opciones", "game": "Juego", "face": "Interfaz", "screen": "Pantalla", "graphics": "Gráficos", "sound": "Sonido", "controls": "Controles",
		"quality": "Calidad", "models": "Modelos", "light": "Luz y sombras", "effects": "Efectos", "dlss": "DLSS 5",
		"keys1": "Teclado: jugador 1", "keys2": "Teclado: jugador 2", "pad1": "Mando: jugador 1", "pad2": "Mando: jugador 2",
		"-fight": "Pelea", "-tag": "Tag Team", "-text": "Textos", "-hud": "En la pelea", "-window": "Ventana", "-speed": "Rendimiento",
		"-volume": "Volumen", "-out": "Salida", "-ours": "Pelea", "-menus": "Menús",
		"about": {"game": "Kombos, gorro de Navidad y las reglas de Tag Team.", "face": "Idioma, forma de la imagen y lo que se ve durante la pelea.",
			"screen": "Ventana, resolución y rendimiento.", "graphics": "Calidad, modelos, luz, efectos y DLSS 5.",
			"sound": "Volumen de la música y los efectos, y por dónde suenan.", "controls": "Las teclas y los botones de cada jugador.",
			"quality": "Bordes, animaciones, texturas y tarjeta gráfica.", "models": "Los luchadores en HD o los del juego original.",
			"light": "Sombras en tiempo real, relieve y trazado de rayos.", "effects": "El resplandor y los tonos de la imagen.",
			"dlss": "La imagen rehecha por la red neuronal de NVIDIA.", "keys1": "Elige una acción y pulsa la tecla que quieras.",
			"keys2": "Elige una acción y pulsa la tecla que quieras.", "pad1": "Elige una acción y pulsa el botón que quieras.",
			"pad2": "Elige una acción y pulsa el botón que quieras."},
		"yes": "Sí", "no": "No", "back": "Volver", "pick": "Elegir", "change": "Cambiar", "bind": "Asignar", "apply": "Aplicar",
		"key": "Pulsa una tecla", "button": "Pulsa un botón", "cancel": "Cancelar", "none": "Sin asignar", "textures": "Calidad de texturas",
		"spin": "Arrastra el mando o usa el stick derecho para girarlo", "move": "Caminar y saltar",
		"player": "Jugador", "short": "J", "keyboard": "Teclado", "jump": "Saltar", "duck": "Agacharse", "walk": "Mover", "start": "Start / Pausa",
		"as_pad": "Ver el mando", "as_panel": "Ver panel de arcade",
		"does": {0: "Golpe a la cara. Agachado, el gancho.", 1: "Golpe rápido al cuerpo.", 2: "Te cubres mientras lo mantienes pulsado.",
			3: "Patada a la cabeza. Con atrás, la giratoria.", 4: "Patada al cuerpo. Con atrás, la barrida.", 5: "Corres hacia el rival mientras te quede barra verde.",
			6: "La tecla S de la lista: con direcciones, saca los movimientos especiales.", 7: "Todos los puñetazos. Agachado, el gancho.",
			9: "Te cubres mientras lo mantienes pulsado.", 10: "Todas las patadas. Con atrás, la barrida.", 12: "Corres hacia el rival mientras te quede barra verde.",
			14: "Detiene la pelea y abre el menú de pausa.", 15: "Abre la lista de movimientos en plena pelea.", 16: "Abre estas opciones desde cualquier parte.",
			17: "Cambia las reglas al elegir luchadores en Versus.", 18: "Entra tu compañero y sale el que pelea.", 19: "Tu compañero entra un momento a atacar."}},
	"en": {"": "Options", "game": "Game", "face": "Interface", "screen": "Display", "graphics": "Graphics", "sound": "Sound", "controls": "Controls",
		"quality": "Quality", "models": "Models", "light": "Light and shadows", "effects": "Effects", "dlss": "DLSS 5",
		"keys1": "Keyboard: player 1", "keys2": "Keyboard: player 2", "pad1": "Controller: player 1", "pad2": "Controller: player 2",
		"-fight": "Fight", "-tag": "Tag Team", "-text": "Text", "-hud": "In the fight", "-window": "Window", "-speed": "Performance",
		"-volume": "Volume", "-out": "Output", "-ours": "Fight", "-menus": "Menus",
		"about": {"game": "Kombos, the Christmas hat and the rules of Tag Team.", "face": "Language, the picture's shape and what shows during a fight.",
			"screen": "Window, resolution and performance.", "graphics": "Quality, models, light, effects and DLSS 5.",
			"sound": "The volume of music and effects, and where they play.", "controls": "The keys and buttons of each player.",
			"quality": "Edges, animations, textures and graphics card.", "models": "The fighters in HD, or those of the original game.",
			"light": "Real-time shadows, relief and ray tracing.", "effects": "The picture's glow and tones.",
			"dlss": "The picture redone by NVIDIA's neural network.", "keys1": "Choose an action, then press the key you want.",
			"keys2": "Choose an action, then press the key you want.", "pad1": "Choose an action, then press the button you want.",
			"pad2": "Choose an action, then press the button you want."},
		"yes": "On", "no": "Off", "back": "Back", "pick": "Select", "change": "Change", "bind": "Assign", "apply": "Apply",
		"key": "Press a key", "button": "Press a button", "cancel": "Cancel", "none": "Not set", "textures": "Texture quality",
		"spin": "Drag the controller or use the right stick to turn it", "move": "Walk and jump",
		"player": "Player", "short": "P", "keyboard": "Keyboard", "jump": "Jump", "duck": "Duck", "walk": "Move", "start": "Start / Pause",
		"as_pad": "See the controller", "as_panel": "See the arcade panel",
		"does": {0: "A hit to the face. Crouching, the uppercut.", 1: "A quick hit to the body.", 2: "You block for as long as you hold it.",
			3: "A kick to the head. With back, the roundhouse.", 4: "A kick to the body. With back, the sweep.", 5: "You run at your rival while there is green bar left.",
			6: "The S of the move list: with directions, it does the special moves.", 7: "All the punches. Crouching, the uppercut.",
			9: "You block for as long as you hold it.", 10: "All the kicks. With back, the sweep.", 12: "You run at your rival while there is green bar left.",
			14: "Stops the fight and opens the pause menu.", 15: "Opens the move list in the middle of a fight.", 16: "Opens these options from anywhere.",
			17: "Changes the rules while choosing fighters in Versus.", 18: "Your partner comes in and the one fighting goes out.", 19: "Your partner comes in for a moment to attack."}}}

## The game's own lines are in capitals without accents: how they are written here
const WORDS := {"PUNO": "puño", "BOTON": "botón", "RESOLUCION": "resolución", "TAMANO": "tamaño", "MUSICA": "música", "ILUMINACION": "iluminación",
		"OCLUSION": "oclusión", "RELACION": "relación", "SELECCION": "selección", "COMPANERO": "compañero", "ANGULO": "ángulo", "CONSERVACION": "conservación",
		"GRAFICA": "gráfica", "GRAFICO": "gráfico", "AUTOMATICO": "automático", "AUTOMATICA": "automática", "MAS": "más", "PROXIMA": "próxima",
		"CUANTO": "cuánto", "LINEA": "línea", "PEQUENO": "pequeño", "PEQUENAS": "pequeñas", "POLIGONOS": "polígonos", "TACTILES": "táctiles",
		"ESTAN": "están", "PUBLICO": "público", "PULSACION": "pulsación", "CONEXION": "conexión", "LIMITE": "límite", "ESPANOL": "Español",
		"FRANCAIS": "Français", "AMPLIA": "amplía", "QUIEN": "quién", "ENGLISH": "English", "DEUTSCH": "Deutsch", "ITALIANO": "Italiano", "KOREAN": "Korean",
		"CHINESE": "Chinese", "HD": "HD", "MKX": "MKX", "RTX": "RTX", "DLSS": "DLSS", "DLAA": "DLAA", "VSYNC": "VSync", "NVIDIA": "NVIDIA", "DXR": "DXR",
		"IPHONE": "iPhone", "IPAD": "iPad", "XBOX": "Xbox", "OPENGL": "OpenGL", "VULKAN": "Vulkan", "DIRECTX": "DirectX", "DIRECT3D": "Direct3D",
		"MORTAL": "Mortal", "KOMBAT": "Kombat", "X": "X", "TAG": "Tag", "TEAM": "Team", "NAVIDAD": "Navidad", "DECEMBER": "December", "CHRISTMAS": "Christmas",
		"RESHADE": "ReShade", "PLAYSTATION": "PlayStation", "NINTENDO": "Nintendo", "SEGA": "Sega", "DREAMCAST": "Dreamcast", "XINPUT": "XInput", "UMK3": "umk3",
		"MENUS": "menús", "3D": "3D", "X2": "x2", "X4": "x4", "X8": "x8", "X16": "x16"}
const ASKS := ["en que ", "a que ", "con que ", "de que ", "desde que "]     # where "que" asks

var game: RefCounted
var dir := ""
var words: Dictionary = TEXT.en
var data := {}
var tall := -1                          # what the fights are drawn at, 0 the window's
var path: Array = ["game"]              # the tab, and the submenu gone into: ["graphics", "light"]
var bar := true                         # the tabs have the turn, not the rows
var slid := 0.0                         # where the light on the tabs is
var kept := {}                          # where each was left
var at := 0
var side := 0                           # which column, on the controls
var rows: Array = []                    # [{"m": a menu, or "r": a row}, "c": -1 across, 0 and 1 the columns, "t": a heading before it]
var glide := 0.0
var turned := 1.0
var deep := 1.0                         # which way the page came: 1 in, -1 out
var clock := 0.0
var shown := 0.0                        # menu.gd's: out of the dark
var serial := -1
var waiting := 0                        # 1 asked for, 2 the game waits for a key
var waited := 0.0
var quiet := 0.0                        # a key just assigned is not a move
var over := ""
var bar_held := -1
var pads: Pads3D                        # the pad in three dimensions, on its pages
var hand := Vector2.INF                 # the mouse turning it
var pad_box := Rect2()
var arcade := false                     # the pads' pages as an arcade's panel too (the keyboard's always are)
var walk_at := -1                       # where on the left what the d-pad does is said
var over_fight := false                 # opened from the pause (pause.gd): the fight is seen behind
var changed: Callable                   # the menu's: the language, the size


func _ready() -> void:
	set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	visible = false
	pads = Pads3D.new()
	add_child(pads)
	var kept_ := ConfigFile.new()
	if kept_.load(dir.path_join("godot-controls.ini")) == OK:
		arcade = bool(kept_.get_value("controls", "arcade", false))


func order(what: int, r := {}, arg := 0) -> void:
	game.set_sel(ORDER, what << 26 | player() << 25 | int(r.get("k", 0)) << 16 | arg)


func here() -> String:
	return path[-1] if path else ""


func player() -> int:
	return DEVICES[here()][1] if DEVICES.has(here()) else 0


func enter(first := "game") -> void:
	path = [first]
	kept = {}
	at = 0
	bar = true
	hand = Vector2.INF
	slid = tab()
	glide = 0
	turned = 1.0
	waiting = 0
	bar_held = -1
	game.settings(dir.path_join("godot-options.json"))
	order(OPEN)
	lay()


func rest() -> void:
	if visible:
		order(CLOSE)
	pads.rest()
	visible = false
	waiting = 0


func tick(delta: float) -> void:
	clock += delta
	quiet = maxf(quiet - delta, 0.0)
	turned = move_toward(turned, 1.0, delta * 5.5)
	glide = lerpf(glide, at, 1 - exp(-delta * 22))
	slid = lerpf(slid, tab(), 1 - exp(-delta * 18))
	if waiting:
		waited += delta
		var now: int = game.sel(WAITS)
		if waiting == 1 and now:
			waiting = 2
		elif (waiting == 2 and not now) or (waiting == 1 and waited > 1.5):
			waiting = 0
			quiet = 0.35
			sound("change")
	if on_pad() and not on_panel() and pads.kind:
		for d in Input.get_connected_joypads():
			var v := Vector2(Input.get_joy_axis(d, JOY_AXIS_RIGHT_X), Input.get_joy_axis(d, JOY_AXIS_RIGHT_Y))
			if v.length() > 0.25 and not OS.has_environment("UMK3_GODOT_DEAF"):
				pads.drag(v * delta * 3.2)
		pads.light_up(buttons_of(rows[at].r) if not bar and at < rows.size() and rows[at].r.n == "PADB" else [])
		pads.tick(delta, pad_box.size)
	var n: int = game.sel(SERIAL)
	if n != serial:
		var d: Variant = JSON.parse_string(FileAccess.get_file_as_string(dir.path_join("godot-options.json"))) if FileAccess.file_exists(dir.path_join("godot-options.json")) else null
		if d is Dictionary and d.has("pages"):
			serial = n
			take(d)
	queue_redraw()


func take(d: Dictionary) -> void:
	var was := [spanish, tall]
	data = d
	spanish = int(d.es) != 0
	tall = int(d.tall)
	words = TEXT.es if spanish else TEXT.en
	lay()
	if changed.is_valid() and was != [spanish, tall]:
		changed.call()


# -------------------------------------------------------------------- rows

func on_pad() -> bool:
	return here().begins_with("pad")


func on_panel() -> bool:
	return here().begins_with("keys") or (on_pad() and arcade)


## The pictures of a pad's buttons, in the game's order (plat_pad_glyph)
const BUTTON_ART := {"xb": ["A_Color", "B_Color", "X_Color", "Y_Color", "LB_", "RB_", "LT_", "RT_", "Share", "T_X_X_Retro", "Left_Stick", "Right_Stick"],
	"ps": ["Cross", "Circle", "Square", "Triangle", "L1", "R1", "L2", "R2", "Share", "Options", "L3", "R3"],
	"ns": ["S_B", "S_A", "S_Y", "S_X", "S_LB", "S_RB", "S_LT", "S_RT", "Minus", "Plus", "S_L", "S_R", "Home"],
	"dc": ["n-A", "n-B", "n-X", "n-Y", "n-C", "n-Z", "n-L", "n-R", "?", "Start"]}
const BUTTON_SAID := {"SOUTH": 0, "EAST": 1, "WEST": 2, "NORTH": 3, "L1": 4, "R1": 5, "L2": 6, "R2": 7, "SELECT": 8, "START": 9, "OPTIONS": 9, "MENU": 9, "L3": 10, "R3": 11, "HOME": 12}

## The buttons a control is on: ["b4", "b6"]
func buttons_of(r: Dictionary) -> Array:
	var out := []
	var parts: PackedStringArray = r.v.split("\u0001")
	for i in parts.size():
		if i % 2 == 0:
			for w in parts[i].replace("+", " ").split(" ", false):
				if BUTTON_SAID.has(w):
					out.append("b%d" % BUTTON_SAID[w])
			continue
		var set_: Array = BUTTON_ART.get("ps" if parts[i].begins_with("p4/") else parts[i].left(2), [])
		var best := -1
		for k in set_.size():           # "S_L" is in "S_LB" too: the longest that fits
			if parts[i].contains(set_[k]) and (best < 0 or set_[k].length() > set_[best].length()):
				best = k
		if best >= 0:
			out.append("b%d" % best)
	return out


## A label for each button, on its side of the pad and in the order of their
## heights, so that no line to them crosses another. An action on two buttons
## has one beside each
func lay_pad(all: Array) -> void:
	var kind := ""
	for r: Dictionary in all:
		if r.n == "PADB" and kind.is_empty() and r.v.contains("/"):
			kind = r.v.get_slice("\u0001", 1).left(2)
	pads.show_kind(kind if BUTTON_ART.has(kind) or kind == "p4" else Pads3D.KINDS[pad_style if pad_style else pad_auto])
	var acts := [[], []]
	var loose := []                     # the ones with no button, or none of this pad's
	for r: Dictionary in all:
		if r.n != "PADB":
			continue
		var some := 0
		for v: String in split_buttons(r.v):
			var one := r.duplicate()
			one.v = v
			var b := buttons_of(one)
			if b.is_empty() or pads.place(b[0]) == null:
				continue
			var p: Vector2 = pads.lies(b[0])
			var s := 0 if p.x <= 0.01 else 1
			acts[s].append([p, {"r": one, "c": s, "t": ""}])
			some += 1
		if some == 0:
			loose.append({"r": r, "c": 0, "t": ""})
	walk_at = -1
	for s in 2:
		acts[s].sort_custom(func(a: Array, b: Array):
			if absf(a[0].y - b[0].y) > 0.02:
				return a[0].y > b[0].y
			if absf(a[0].x - b[0].x) > 0.02:
				return absf(a[0].x) > absf(b[0].x)
			return int(a[1].r.a) < int(b[1].r.a))
		for a: Array in acts[s]:
			if s == 0 and walk_at < 0 and pads.place("dpad") != null and a[0].y < pads.lies("dpad").y:
				walk_at = acts[0].find(a)
			rows.append(a[1])
		if s == 0:
			rows += loose
			for r: Dictionary in all:
				if r.n == "PRESET":
					rows.append({"r": r, "c": 0, "t": ""})


## What an action is on, one by one: pictures between \u0001, or a button's name
func split_buttons(v: String) -> Array:
	var out := []
	var parts := v.split("\u0001")
	for i in parts.size():
		if i % 2:
			out.append("\u0001" + parts[i] + "\u0001")
		else:
			out.append_array(Array(parts[i].replace("+", " ").split(" ", false)))
	return out


func lay() -> void:
	var was: Array = [rows[at].r.n, rows[at].r.a, rows[at].r.v] if (on_pad() or on_panel()) and at < rows.size() and rows[at].has("r") else []
	rows = []
	var on := here()
	if MENUS.has(on):
		for m: String in MENUS[on]:
			rows.append({"m": m, "c": -1, "t": ""})
	elif SETS.has(on):
		var all := {}
		for p: Dictionary in data.get("pages", []):
			if int(p.page) < 5:
				for r: Dictionary in p.rows:
					all[r.n] = r
		var head := ""
		for n: String in SETS[on]:
			if n.begins_with("-"):
				head = n
			elif all.has(n):
				rows.append({"r": all[n], "c": -1, "t": head})
				head = ""
	elif on_panel():
		lay_panel()
	else:
		for p: Dictionary in data.get("pages", []):
			if int(p.page) != 5 or [int(p.sub), int(p.player)] != DEVICES[on]:
				continue
			if on_pad():
				for r: Dictionary in p.rows:
					if r.n in ["LAYOUT", "DEVICE", "PICONS"]:
						rows.append({"r": r, "c": -1, "t": ""})
				lay_pad(p.rows)
				break
			var menus := []
			var fight := []
			var past := false           # the menus' come first, then what resets them, then the fight's
			for r: Dictionary in p.rows:
				if r.n in ["LAYOUT", "DEVICE", "PICONS"]:
					rows.append({"r": r, "c": -1, "t": ""})
				else:
					(fight if past else menus).append({"r": r, "c": 0 if past else 1, "t": ""})
					past = past or r.n in ["KRESET", "PRESET"]
			if fight:
				fight[0].t = "-ours"
				menus[0].t = "-menus"
			rows += fight + menus
	at = clampi(at, 0, maxi(rows.size() - 1, 0))
	if was:                             # a button changed may move its action: the choice goes with it
		for i in rows.size():
			if [rows[i].r.n, rows[i].r.a] == was.slice(0, 2):
				at = i
				side = maxi(rows[i].c, 0)
				if rows[i].r.v == was[2]:
					break


func go(to: Array, way: float) -> void:
	kept[here()] = at
	path = to
	rows = []
	at = kept.get(here(), 0) if way < 0 else 0
	side = 0
	hand = Vector2.INF
	lay()
	glide = at
	turned = 0.0
	deep = way


func tab() -> int:
	return TABS.find(path[0])


func to_tab(n: int, way: float) -> void:
	go([TABS[posmod(n, TABS.size())]], way)
	at = 0
	glide = 0


func column(c: int) -> Array:
	return range(rows.size()).filter(func(i: int): return rows[i].c == c)


func turn_of(what: String) -> void:
	if waiting or quiet > 0 or rows.is_empty():
		return
	if what == "next" or what == "prev":
		to_tab(tab() + (1 if what == "next" else -1), 1.0 if what == "next" else -1.0)
		return
	if bar:
		match what:
			"left": to_tab(tab() - 1, -1.0)
			"right": to_tab(tab() + 1, 1.0)
			"down", "accept": bar = false
			"back": left.emit()
		return
	var it: Dictionary = rows[at]
	if what == "options" and on_pad():
		arcade = not arcade
		var kept_ := ConfigFile.new()
		kept_.set_value("controls", "arcade", arcade)
		kept_.save(dir.path_join("godot-controls.ini"))
		if arcade:
			pads.rest()
		turned = 0.0
		deep = 0.0
		lay()
		return
	if on_panel() and what in ["up", "down", "left", "right"] and not (what in ["left", "right"] and it.r.n in ["LAYOUT", "DEVICE", "PICONS"]):
		walk(what)
		return
	match what:
		"up", "down":
			var way := 1 if what == "down" else -1
			var list := column(-1) + column(side)       # as they follow one another down this side
			if way < 0 and list.find(at) == 0:
				bar = true
				return
			at = list[posmod(list.find(at) + way, list.size())]
		"left", "right":
			var way := 1 if what == "right" else -1
			if it.c >= 0:
				var from := column(it.c)
				var to := column(1 - it.c)
				if to and (way > 0) == (it.c == 0):
					side = 1 - it.c
					at = to[mini(from.find(at), to.size() - 1)]
			elif it.has("r"):
				change(it.r, way)
		"accept":
			if it.has("m"):
				go(path + [it.m], 1.0)
			elif it.r.n in ["KEY", "PADB"]:
				order(BIND, it.r, int(it.r.a))
				waiting = 1
				waited = 0.0
			elif it.r.n in ["APPLY", "KRESET", "PRESET"]:
				if int(it.r.e):
					order(PICK, it.r)
					sound("accept")
				else:
					sound("no")
			elif int(it.r.bar) < 0:
				change(it.r, 1)
		"back":
			if path.size() > 1:
				go(path.slice(0, -1), -1.0)
			else:
				bar = true


func change(r: Dictionary, way: int) -> void:
	if r.n in ["APPLY", "KRESET", "PRESET"]:
		return
	if not int(r.e):
		sound("no")
		return
	order(MORE if way > 0 else LESS, r)
	sound("change")


# ------------------------------------------------------------------- input

func loudness() -> int:
	return clampi(game.option(2), 0, 100)


func where() -> Array:
	return [0 if bar else path.size(), tab() * 100 + (at if not waiting else -1), waiting > 0, ""]


func touched(e: InputEvent) -> void:
	if waiting:
		if (e is InputEventKey and e.pressed and e.keycode == KEY_ESCAPE and here().begins_with("pad")) or (e is InputEventMouseButton and e.pressed):
			order(CANCEL)
			waiting = 2
		return
	if e is InputEventMouseMotion:
		if hand != Vector2.INF:
			pads.drag((e.position - hand) * 5.0 / size.y)
			hand = e.position
			return
		if bar_held >= 0:
			drag(e.position.x)
			return
		over = spot_at(e.position)
		if over.begins_with("row") and quiet <= 0:
			at = over.substr(3).to_int()
			side = maxi(rows[at].c, 0)
			bar = false
		mouse_default_cursor_shape = CURSOR_DRAG if over == "spin" else CURSOR_POINTING_HAND if over else CURSOR_ARROW
	elif e is InputEventMouseButton and e.button_index == MOUSE_BUTTON_LEFT:
		if not e.pressed:
			bar_held = -1
			hand = Vector2.INF
			return
		var s := spot_at(e.position)
		if s == "spin":
			hand = e.position
			return
		if s.begins_with("tab"):
			var n := s.substr(3).to_int()
			if n != tab() or path.size() > 1:
				to_tab(n, 1.0 if n > tab() else -1.0)
			bar = true
			return
		if not s in ["", "back", "accept"]:
			bar = false
		if s.begins_with("less") or s.begins_with("more"):
			at = s.substr(4).to_int()
			turn_of("right" if s.begins_with("more") else "left")
		elif s.begins_with("bar"):
			at = s.substr(3).to_int()
			bar_held = at
			drag(e.position.x)
		elif s.begins_with("row"):
			at = s.substr(3).to_int()
			side = maxi(rows[at].c, 0)
			turn_of("accept")
		elif s.begins_with("that"):     # the other player's, on the panel
			cross(beside[s.substr(4).to_int()].r)
		elif s:
			turn_of(s)
	elif e is InputEventMouseButton and e.pressed and e.button_index == MOUSE_BUTTON_RIGHT:
		turn_of("back")


func drag(x: float) -> void:
	for s: Array in spots:
		if s[1] == "bar%d" % bar_held:
			var r: Rect2 = (s[0] as Rect2).grow_individual(-12 * size.y / 1080.0, 0, -12 * size.y / 1080.0, 0)
			var v := roundi(clampf((x - r.position.x) / r.size.x, 0, 1) * 100)
			var it: Dictionary = rows[bar_held].r
			if absi(v - int(it.bar)) >= 2:
				it.bar = v
				order(BAR, it, v)


# -------------------------------------------------------------------- text

func nice(t: String) -> String:
	if t == "SI":
		return "Sí"
	var out := ""
	for w: String in t.split(" ", false):
		var lead := ""
		var tail := ""
		while w and not (w[0].to_upper() != w[0].to_lower() or w[0].is_valid_int()):
			lead += w[0]
			w = w.substr(1)
		while w and not (w[-1].to_upper() != w[-1].to_lower() or w[-1].is_valid_int()):
			tail = w[-1] + tail
			w = w.left(-1)
		var stem := w.trim_suffix("'S")
		if WORDS.has(stem):
			w = WORDS[stem] + ("'s" if stem != w else "")
		elif w == w.to_upper() and not w.is_valid_int():
			w = w.to_lower()
		if spanish and w == "que" and (out.is_empty() or out.ends_with(". ") or ASKS.any(func(q: String): return (" " + out.to_lower()).ends_with(" " + q.trim_suffix("que ")) and out.count(" ") < 3)):
			w = "qué"
		if (out.is_empty() or out.ends_with(". ") or out.ends_with("(")) and w and not w in ["iPhone", "iPad", "umk3"]:
			w = w[0].to_upper() + w.substr(1)
		out += lead + w + tail + " "
	return out.strip_edges()


## A row's value: ["what is chosen", "what is said after it"]
func value(r: Dictionary) -> Array:
	var v: String = r.v
	var rest := ""
	if int(r.on) >= 0:
		return [words.yes if int(r.on) else words.no, ""]
	if v.begins_with("< "):
		var end := v.rfind(" >")
		rest = v.substr(end + 2).strip_edges()
		v = v.substr(2, end - 2)
	if r.n in ["MONITOR", "GPU", "AUDIODEV"] and not (v.begins_with("AUTOMATIC") or v.begins_with("LA DEL SIS") or v.begins_with("THE SYSTEM")):
		return [v, ""]                  # a name, as it is
	return [nice(v), rest if rest != rest.to_upper() else nice(rest)]


# ------------------------------------------------------------------- drawn

func _draw() -> void:
	spots.clear()
	if shown <= 0:
		if not over_fight:
			draw_rect(Rect2(Vector2.ZERO, size), Color.BLACK)
		return
	var w := size
	var u := minf(w.y / 1080.0, w.x / 1440.0)
	var c := w.x * 0.5
	var a := smoothstep(0.35, 1.0, shown)
	if over_fight:
		a = smoothstep(0.0, 1.0, shown)
	draw_rect(Rect2(Vector2.ZERO, w), Color(0, 0, 0, 0.40 * a if over_fight else 0.22))
	var dark := Color(0, 0, 0, 0.92 * (a if over_fight else 1.0))
	draw_polygon([Vector2(0, w.y - 130 * u), Vector2(w.x, w.y - 130 * u), w, Vector2(0, w.y)], [Color(0, 0, 0, 0), Color(0, 0, 0, 0), dark, dark])
	draw_polygon([Vector2.ZERO, Vector2(w.x, 0), Vector2(w.x, 130 * u), Vector2(0, 130 * u)], [dark, dark, Color(0, 0, 0, 0), Color(0, 0, 0, 0)])
	say(words[""], Vector2(c, 26 * u), 54 * u, fade(BONE_TOP, a), fade(BONE_LOW, a), 1)
	draw_panel(Rect2(c - reach(u), 104 * u, reach(u) * 2, 908 * u), a, u)
	draw_tabs(c, a, u)
	if path.size() > 1 and not on_panel():
		plate(Rect2(c - 300 * u, 190 * u, 600 * u, 48 * u), a, u)
		say(words[here()], Vector2(c, 201.5 * u), 25 * u, fade(EMBER, a), fade(GOLD, a), 1)
	var b := a * smoothstep(0.0, 1.0, turned)
	var slip := (1.0 - smoothstep(0.0, 1.0, turned)) * 46 * u * deep
	if rows.is_empty():
		pass
	elif rows[0].has("m"):
		draw_menu(c + slip, b, u)
	elif on_panel():
		draw_arcade(c + slip, b, u)
	elif on_pad():
		draw_pad(c + slip, b, u)
	else:
		draw_rows(c + slip, b, u)
	draw_foot(w, c, a, b, u)
	if shown < 1 and not over_fight:
		draw_rect(Rect2(Vector2.ZERO, w), Color(0, 0, 0, 1 - smoothstep(0.0, 1.0, shown)))


## Half the panel's width: nearly the whole screen
func reach(u: float) -> float:
	return minf(890 * u, size.x * 0.5 - 30 * u)


func shoulder(s: int) -> String:
	var side_: String = ["L", "R"][s]
	match pad_style if pad_style else pad_auto:
		2: return "ps/T_P5_%s1_Retro" % side_
		3: return "ns/T_S_%s" % side_
		4: return "p4/T_P4_%s1_Stylized" % side_
		5: return ""                    # a Dreamcast's has none by that name
	return "xb/T_X_%sB_Retro" % side_


func cut_box(r: Rect2, k: float) -> PackedVector2Array:
	return PackedVector2Array([r.position + Vector2(k, 0), Vector2(r.end.x - k, r.position.y), Vector2(r.end.x, r.position.y + k), Vector2(r.end.x, r.end.y - k),
			Vector2(r.end.x - k, r.end.y), Vector2(r.position.x + k, r.end.y), Vector2(r.position.x, r.end.y - k), Vector2(r.position.x, r.position.y + k)])


## The black everything is on: a slab with its corners cut and a thin gold edge
func draw_panel(r: Rect2, a: float, u: float) -> void:
	var thick := (0.66 if over_fight else 0.95) * a
	var up := Color(0.022, 0.013, 0.014, thick)
	var low := Color(0.004, 0.003, 0.004, thick)
	draw_polygon(cut_box(r, 26 * u), [up, up, up, low, low, low, low, up])
	var red := Color(0.40, 0.02, 0.015, 0.20 * a)       # an ember's light under the tabs
	var none := Color(red, 0)
	var y := r.position.y + 72 * u
	draw_polygon([Vector2(r.position.x + 4 * u, y), Vector2(r.end.x - 4 * u, y), Vector2(r.end.x - 4 * u, y + 230 * u), Vector2(r.position.x + 4 * u, y + 230 * u)], [red, red, none, none])
	for e: Array in [[r, 26.0, Color(0, 0, 0, 0.8), 5.0], [r, 26.0, GOLD.darkened(0.35), 2.0], [r.grow(-9 * u), 22.0, GOLD.darkened(0.72), 1.2]]:
		var pts := cut_box(e[0], e[1] * u)
		pts.append(pts[0])
		draw_polyline(pts, fade(e[2], a), e[3] * u, true)


## The categories, all of them always there, and what turns them at both ends
func draw_tabs(c: float, a: float, u: float) -> void:
	var top := 116 * u
	var tall_ := 60 * u
	var end := reach(u) - 14 * u
	var in_ := end - 74 * u
	var each := in_ * 2 / TABS.size()
	var dim := 0.35 if waiting else 1.0
	var x := c - in_ + slid * each
	var q := Rect2(x, top, each, tall_)
	var hot := Color(0.50, 0.045, 0.035, a * dim) if bar else Color(0.25, 0.03, 0.025, a * dim)
	draw_polygon([q.position, Vector2(q.end.x, q.position.y), q.end, Vector2(q.position.x, q.end.y)], [Color(hot, hot.a * 0.35), Color(hot, hot.a * 0.35), hot, hot])
	draw_rect(Rect2(c - end, top + tall_, end * 2, 1.5 * u), fade(GOLD.darkened(0.55), a))
	draw_rect(Rect2(x, top + tall_ - 2 * u, each, 4.5 * u), fade(EMBER if bar else GOLD, a * dim))
	var h := 31 * u
	for t: String in TABS:              # all of one size, that of the longest
		h = minf(h, fitted(words[t], 31 * u, each - 28 * u))
	for i in TABS.size():
		var on := i == tab()
		var lit := on or over == "tab%d" % i
		if i:
			draw_rect(Rect2(c - in_ + i * each, top + 16 * u, 1.2 * u, tall_ - 32 * u), fade(GOLD.darkened(0.65), a))
		say(words[TABS[i]], Vector2(c - in_ + (i + 0.5) * each, top + (tall_ - h) * 0.5), h, fade(BONE_TOP if lit else PALE, a * dim), fade(EMBER if on else PALE.darkened(0.25), a * dim), 1)
		spots.append([Rect2(c - in_ + i * each, top - 8 * u, each, tall_ + 8 * u), "tab%d" % i])
	for s in 2:
		var m := Vector2(c + (in_ + 37 * u) * (1 if s else -1), top + tall_ * 0.5)
		var t := small_picture("glyphs/%s.png" % shoulder(s)) if pad else null
		if t:
			var z := Vector2(44.0 * t.get_width() / t.get_height(), 44) * u
			draw_texture_rect(t, Rect2(m - z * 0.5, z), false, Color(1, 1, 1, a * dim))
		else:
			var said := "E" if s else "Q"
			var kw := key_cap(said, Vector2.ZERO, 36 * u, 0)
			key_cap(said, m - Vector2(kw * 0.5, 18 * u), 36 * u, a * dim)
		spots.append([Rect2(m - Vector2(36, 34) * u, Vector2(72, 68) * u), "next" if s else "prev"])


func draw_menu(c: float, a: float, u: float) -> void:
	var gap := 92 * u
	var top := 575 * u - gap * rows.size() * 0.5
	for i in rows.size():
		var on := i == at and not bar
		var near := clampf(1.0 - absf(glide - i), 0.0, 1.0) if not bar else 0.0
		var mid := top + gap * (i + 0.5)
		var h := 38 * u                 # fixed, and grown by the transform: each size is a mesh (letters.gd)
		var grown := lerpf(1.0, 1.2, near)
		var said: String = words[rows[i].m]
		if near > 0.01:
			band(c - 460 * u, c + 460 * u, mid - gap * 0.42, gap * 0.84, near * a)
			for s: float in [-1.0, 1.0]:
				coin(Vector2(c + s * (width(said, h) * grown * 0.5 + 48 * u), mid), 46 * u, near * a)
		draw_set_transform(Vector2(c, mid), 0, Vector2(grown, grown))
		say(said, Vector2(0, -h * 0.5), h, fade(BONE_TOP if on else PALE, a), fade(EMBER if on else PALE.darkened(0.3), a), 1)
		draw_set_transform(Vector2.ZERO)
		if i:
			hair(mid - gap * 0.5, c - 420 * u, c + 420 * u, a, u)
		spots.append([Rect2(c - 460 * u, mid - gap * 0.5, 920 * u, gap), "row%d" % i])


func draw_rows(c: float, a: float, u: float) -> void:
	var half := reach(u) - 90 * u
	var two: bool = rows[-1].c >= 0
	var lines := 0.0                    # how tall the longest side is, in rows
	var heads := 0.0
	for s in 2:
		var n := 0.0
		var t := 0.0
		for it: Dictionary in rows:
			if it.c < 0 or it.c == s:
				n += 1
				t += 1 if it.t else 0
		if n + t * 0.9 > lines + heads * 0.9:
			lines = n
			heads = t
	var gap := minf(68.0 if not two else 48.0, 665.0 / (lines + heads * 0.9)) * u
	var y := [252 * u, 252 * u]
	if not two:                         # a short page sits in the middle
		y[0] += maxf(0, (665 * u - gap * (lines + heads * 0.9)) * 0.22)
	for i in rows.size():
		var it: Dictionary = rows[i]
		var k: int = maxi(it.c, 0)
		var x0 := c - half if it.c <= 0 else c + 26 * u
		var x1 := c + half if it.c != 0 else c - 26 * u
		if it.t:
			var hh := minf(22 * u, gap * 0.42)
			say(words[it.t], Vector2(x0 + 8 * u, y[k] + gap * 0.9 - hh - gap * 0.16), hh, fade(Color(0.90, 0.22, 0.15), a), fade(Color(0.66, 0.07, 0.05), a))
			hair(y[k] + gap * 0.9 - 2 * u, x0, x1, a, u)
			y[k] += gap * 0.9
		draw_row(i, it, Rect2(x0, y[k], x1 - x0, gap), a, u)
		y[k] += gap
		if it.c < 0:
			y[1] = y[k]


## A pad's page: what there is to choose about it, and the pad itself between
## its buttons' labels. What the chosen one does is said at the foot
func draw_pad(c: float, a: float, u: float) -> void:
	var half := reach(u) - 56 * u
	var y := 246 * u
	var acts := [[], []]
	for i in rows.size():
		if rows[i].c < 0:
			draw_row(i, rows[i], Rect2(c - half + 120 * u, y, half * 2 - 240 * u, 47 * u), a, u)
			y += 47 * u
		else:
			acts[rows[i].c].append(i)
	if walk_at >= 0:
		acts[0].insert(walk_at, -1)
	y += 20 * u
	var foot := 920 * u
	var mid := minf(700 * u, half * 0.86)
	pad_box = Rect2(c - mid * 0.5, y, mid, foot - y - 30 * u)
	if pads.there():
		draw_texture_rect(pads.room.get_texture(), pad_box, false, Color(1, 1, 1, a * (0.45 if waiting else 1.0)))
		var h := fitted(words.spin, 18 * u, mid)
		say(words.spin, Vector2(c, foot - 24 * u), h, fade(PALE, a), fade(PALE.darkened(0.15), a), 1)
	spots.push_front([pad_box, "spin"])
	var wide := half - mid * 0.5 - 10 * u
	for s in 2:
		var gap := minf(66 * u, (foot - y) / maxi(acts[s].size(), 1))
		var x := c - half if s == 0 else c + half - wide
		var down: float = y + (foot - y - gap * acts[s].size()) * 0.5
		for i: int in acts[s]:          # the chosen one's line over the others
			if i != at or bar:
				draw_act(i, Rect2(x, down + gap * acts[s].find(i), wide, gap), s, a, u)
		if at in acts[s] and not bar:
			draw_act(at, Rect2(x, down + gap * acts[s].find(at), wide, gap), s, a, u)


## A label beside its button: the name, its picture, and the line to where it is
func draw_act(i: int, q: Rect2, s: int, a: float, u: float) -> void:
	var r: Dictionary = rows[i].r if i >= 0 else {"n": "WALK", "v": "", "a": -1}
	var on := i == at and not bar
	var b := a * (0.35 if waiting and not on else 1.0)
	var out := 1.0 if s == 0 else -1.0
	var in_ := q.end.x if s == 0 else q.position.x         # the side the pad is on
	var mid := q.get_center().y
	var ph := minf(44 * u, q.size.y * 0.80)
	var ask: bool = on and waiting != 0 and r.n == "PADB"
	var said: String = words.button if ask else words.move if i < 0 else clean(nice(r.l))
	var parts := 0.0 if ask or r.n == "PRESET" else ph if i < 0 else buttons_width(r.v, ph)
	var h := fitted(said, 29 * u, q.size.x - parts - 40 * u)
	var long := width(said, h) + parts + (34 * u if parts else 20 * u)
	if on:
		var box := Rect2(in_ - long if s == 0 else in_, q.position.y + 3 * u, long, q.size.y - 6 * u)
		draw_rect(box, Color(RED, 0.55 * a))
		draw_rect(box, fade(GOLD, a * 0.8), false, 1.6 * u)
	if i >= 0:
		spots.push_front([q, "row%d" % i])
	var hue := fade(EMBER, a) if on else Color(0.86, 0.80, 0.70, 0.50 * b)
	if not ask and pads.there():
		for n: String in ["dpad"] if i < 0 else buttons_of(r):
			var p: Variant = pads.seen(n)
			if p == null:
				continue
			var to: Vector2 = pad_box.position + p * pad_box.size
			var from := Vector2(in_ + out * 2 * u, mid)
			var bend := Vector2(from.x + out * 26 * u, mid)
			draw_polyline([from, bend, to], Color(0, 0, 0, 0.45 * b), (5.6 if on else 3.6) * u, true)
			draw_polyline([from, bend, to], hue, (2.8 if on else 1.6) * u, true)
			draw_circle(to, (7.0 if on else 5.0) * u, Color(0, 0, 0, 0.6 * b), true, -1, true)
			draw_circle(to, (5.0 if on else 3.2) * u, hue, true, -1, true)
	if i < 0:
		key("move", Vector2(in_ - 12 * u - ph, mid - ph * 0.5), ph)
	elif parts:
		control(r.v, in_ - 12 * u if s == 0 else in_ + 12 * u + parts, mid, ph, b, on)
	var far := parts + (24 * u if parts else 10 * u)
	var at_ := Vector2(in_ - far - width(said, h) if s == 0 else in_ + far, mid - h * 0.5)
	if r.n == "PRESET":
		say(said, at_, h, fade(EMBER if on else GOLD.darkened(0.15), b), fade(GOLD if on else GOLD.darkened(0.45), b))
	elif ask:
		var beat := 0.55 + 0.45 * sin(clock * 6.0)
		say(said, at_, h, fade(EMBER, a * beat), fade(GOLD, a * beat))
	else:
		say(said, at_, h, fade(BONE_TOP if on else PALE.lightened(0.25), b), fade(BONE_LOW if on else PALE, b))


## How wide `control` draws it
func buttons_width(v: String, h: float) -> float:
	return control(v, 0, 0, h, 0, false)


func draw_row(i: int, it: Dictionary, q: Rect2, a: float, u: float) -> void:
	var r: Dictionary = it.r
	var on := i == at and not bar
	var live := int(r.e) != 0
	var b := a * (1.0 if live else 0.42)
	if waiting and not on:
		b *= 0.35
	var mid := q.get_center().y
	var h := minf(32 * u if it.c < 0 else 27 * u, q.size.y * 0.5)
	if on:
		band(q.position.x, q.end.x, q.position.y + q.size.y * 0.05, q.size.y * 0.90, a)
		coin(Vector2(q.position.x + 20 * u, mid), minf(32 * u, q.size.y * 0.72), a)
	else:
		hair(q.end.y - 1 * u, q.position.x, q.end.x, a * 0.8, u)
	var top := fade(BONE_TOP if on else PALE.lightened(0.25), b)
	var low := fade(BONE_LOW if on else PALE, b)
	var bind: bool = r.n in ["KEY", "PADB"]
	var room := q.size.x * (0.56 if bind else 0.50)
	var said := clean(words.textures if r.n == "TEXQ" else nice(r.l))
	var x := q.position.x + 48 * u
	h = fitted(said, h, room - 48 * u)
	if r.n in ["KRESET", "PRESET"]:
		top = fade(EMBER if on else GOLD.darkened(0.15), b)
		low = fade(GOLD if on else GOLD.darkened(0.45), b)
	say(said, Vector2(x, mid - h * 0.5), h, top, low)
	spots.push_front([q, "row%d" % i])
	var end := q.end.x - 24 * u
	if bind:
		if on and waiting:
			var ask: String = words.key if r.n == "KEY" else words.button
			var ah := fitted(ask, h, q.size.x * 0.40)
			var beat := 0.55 + 0.45 * sin(clock * 6.0)
			say(ask, Vector2(end - width(ask, ah), mid - ah * 0.5), ah, fade(EMBER, a * beat), fade(GOLD, a * beat))
		else:
			control(r.v, end, mid, minf(34 * u, q.size.y * 0.78), b, on)
		return
	if r.n in ["APPLY", "KRESET", "PRESET"]:
		if r.n == "APPLY" and live:
			var t: String = words.apply
			var tw := width(t, h) + 48 * u
			plate(Rect2(end - tw, mid - q.size.y * 0.36, tw, q.size.y * 0.72), a, u)
			say(t, Vector2(end - tw * 0.5, mid - h * 0.42), h * 0.84, fade(EMBER, a), fade(GOLD, a), 1)
		return
	var box := q.size.x * 0.45          # what is chosen, between its arrows
	var c := end - box * 0.5
	if int(r.bar) >= 0:
		var t := clean(r.v)
		var well := Rect2(end - box + 26 * u, mid - 7 * u, box - 130 * u, 14 * u)
		draw_rect(well.grow(2.5 * u), fade(Color(0.42, 0.33, 0.20), b))
		draw_rect(well, Color(0.03, 0.015, 0.015, b))
		var f := Rect2(well.position, Vector2(well.size.x * int(r.bar) / 100.0, well.size.y))
		var hot := fade(EMBER if on else GOLD.darkened(0.25), b)
		var red := fade(Color(0.70, 0.08, 0.04) if on else Color(0.42, 0.06, 0.04), b)
		draw_polygon([f.position, Vector2(f.end.x, f.position.y), f.end, Vector2(f.position.x, f.end.y)], [red, hot, hot, red])
		if on:
			var p := Vector2(f.end.x, mid)
			draw_colored_polygon([p + Vector2(0, -15) * u, p + Vector2(9, 0) * u, p + Vector2(0, 15) * u, p + Vector2(-9, 0) * u], fade(BONE_TOP, b))
		say(t, Vector2(end - width(t, h * 0.9), mid - h * 0.45), h * 0.9, top, low)
		if live:
			spots.push_front([Rect2(well.position.x - 12 * u, q.position.y, well.size.x + 24 * u, q.size.y), "bar%d" % i])
		return
	var v := value(r)
	var t := clean(v[0])
	var note := clean(v[1])
	var vh := fitted(t, h, box - 84 * u)
	var up := vh * 0.42 if note else 0.0
	say(t, Vector2(c, mid - vh * 0.5 - up), vh, fade(BONE_TOP if on else BONE_LOW, b), fade(EMBER if on else BONE_LOW.darkened(0.25), b), 1)
	if note:
		var nh := fitted(note, h * 0.62, box - 60 * u)
		say(note, Vector2(c, mid + vh * 0.5 - up + 5 * u), nh, fade(PALE, b), fade(PALE, b), 1)
	if on and live:
		for s: float in [-1.0, 1.0]:
			arrow(Vector2(c + s * (box * 0.5 - 16 * u), mid), s, fade(EMBER, a), u)
			spots.push_front([Rect2(c + s * (box * 0.5 - 16 * u) - 30 * u, q.position.y, 60 * u, q.size.y), "less%d" % i if s < 0 else "more%d" % i])


## The keys or buttons of an action, ending at `x`: caps and pictures, between \u0001
func control(v: String, x: float, y: float, h: float, a: float, on: bool) -> float:
	var end := x
	var parts := v.split("\u0001")
	if v == "-" or v.is_empty():
		var t: String = words.none
		say(t, Vector2(x - width(t, h * 0.6), y - h * 0.3), h * 0.6, fade(PALE.darkened(0.2), a), fade(PALE.darkened(0.2), a))
		return width(t, h * 0.6)
	for i in range(parts.size() - 1, -1, -1):
		var p := parts[i].strip_edges()
		if p.is_empty():
			continue
		if i % 2 == 0:
			if parts.size() == 1:       # a key with no picture: its name on a cap
				x -= key_cap(p, Vector2.ZERO, h, 0)
				key_cap(p, Vector2(x, y - h * 0.5), h, a)
				continue
			var t := clean(p)
			x -= width(t, h * 0.6) + h * 0.2
			say(t, Vector2(x, y - h * 0.3), h * 0.6, fade(BONE_TOP if on else PALE, a), fade(BONE_LOW if on else PALE, a))
			x -= h * 0.15
		elif p.begins_with("kb/"):
			var label := key_name(p + ".png")
			x -= key_cap(label, Vector2.ZERO, h, 0)
			key_cap(label, Vector2(x, y - h * 0.5), h, a)
			x -= h * 0.15
		else:
			var t := small_picture("glyphs/%s.png" % p)
			if t:
				var s := Vector2(h * t.get_width() / t.get_height(), h) * 1.12
				x -= s.x
				draw_texture_rect(t, Rect2(Vector2(x, y - s.y * 0.5), s), false, Color(1, 1, 1, a))
				x -= h * 0.1
	return end - x


func draw_foot(w: Vector2, c: float, a: float, b: float, u: float) -> void:
	if rows.is_empty():
		return
	var it: Dictionary = rows[at]
	var help: String = words.about[path[0]] if bar else words.about[it.m] if it.has("m") else words.does.get(int(it.r.a), words.about.pad1) if it.r.n == "PADB" else nice(it.r.h)
	var h := 24 * u
	hair(930 * u, c - 560 * u, c + 560 * u, a, u)
	if waiting and on_panel():
		help = words.key if it.r.n == "KEY" else words.button
	var lines_ := wrapped(clean(help), h, 1120 * u)
	for i in mini(lines_.size(), 2):
		say(lines_[i], Vector2(c, (942 + (0 if lines_.size() > 1 else 6) + i * 31) * u), h if lines_.size() < 2 else h * 0.92, fade(BONE_TOP, b), fade(BONE_LOW.lightened(0.2), b), 1, 0.12)
	var x := w.x - 60 * u
	var y := 1030 * u
	if waiting:
		hint("back", words.cancel, x, y, a, u)
		return
	x = hint("back", words.back, x, y, a, u)
	if on_pad():
		x = hint("options", words.as_pad if arcade else words.as_panel, x, y, a, u)
	if it.has("m") or bar:
		hint("pick", words.pick, x, y, a, u)
	elif it.r.n in ["KEY", "PADB"]:
		hint("pick", words.bind, x, y, a, u)
	elif it.r.n in ["APPLY", "KRESET", "PRESET"]:
		hint("pick", words.pick, x, y, a, u)
	else:
		x -= width(words.change, 24 * u)
		say(words.change, Vector2(x, y + 6 * u), 24 * u, fade(BONE_TOP, a), fade(BONE_LOW, a))
		if a > 0.6:
			key("move", Vector2(x - 66 * u, y), 36 * u)


# ------------------------------------------------------------- arcade panel

## The controls as a cabinet has them: a marble panel, a stick and its round
## buttons, each with the key or button it is on. What a cabinet has no button
## for is under it. Measured on a sheet of PANEL's size
const PANEL := Vector2(1752, 743)
const BOXES := [Rect2(28, 176, 836, 396), Rect2(888, 176, 836, 396)]
const BALL := Vector2(205, 205)
const WAYS_ := {"up": Vector2(0, -116), "down": Vector2(0, 116), "left": Vector2(-116, 0), "right": Vector2(116, 0)}
const TINTS := {"red": Color(1.0, 0.12, 0.10), "white": Color(1, 1, 1), "blue": Color(0.20, 0.24, 1.0), "yellow": Color(1.0, 0.88, 0.08), "green": Color(0.16, 0.78, 0.22)}
## What each is there: its place in the box, its colour, its name over (-1) or under it
const SIX := [[Vector2(455, 134), "red", -1], [Vector2(455, 262), "red", 1], [Vector2(572, 184), "white", -1], [Vector2(690, 134), "blue", -1],
		[Vector2(690, 262), "blue", 1], [Vector2(345, 300), "yellow", 1], [Vector2(572, 300), "green", 1]]
const FIVE := {"punch": [Vector2(455, 180), "red", -1], "kick": [Vector2(690, 180), "blue", -1]}

var beside: Array = []                  # the other player's, seen beside: [{"r", "p", "d"}]


func panel_rows(pl: int) -> Array:
	for p: Dictionary in data.get("pages", []):
		if int(p.page) == 5 and int(p.sub) == int(DEVICES[here()][0]) and int(p.player) == pl:
			return p.rows
	return []


## Where a control is on the panel: {"p": its middle, "way"/"tint"/"name"}; empty when it is none of its
func put(r: Dictionary, pl: int) -> Dictionary:
	var a := int(r.a)
	var from: Vector2 = BOXES[pl].position
	if r.n == "KEY":                    # platform.h's PK_*
		a -= 10 if a >= 10 and a < 20 else 0
		if a < 4:
			var w: String = ["up", "down", "left", "right"][a]
			return {"p": from + BALL + WAYS_[w], "way": w}
		if a in [31, 49]:
			return {"p": Vector2(from.x + 290, 140), "start": true}
		a = a - 4 if a < 10 else {38: 7, 44: 7, 39: 2, 45: 2, 40: 10, 46: 10, 41: 5, 47: 5, 36: 6, 37: 6}.get(a, -1)
	elif r.n == "PADB":                 # port_pad_action's
		if a == 14:
			return {"p": Vector2(from.x + 290, 140), "start": true}
		a = {9: 2, 12: 5}.get(a, a)
	else:
		return {}
	var what: Array = FIVE.punch if a == 7 else FIVE.kick if a == 10 else SIX[a] if a >= 0 and a < 7 else []
	return {"p": from + what[0], "tint": what[1], "name": what[2]} if what else {}


func lay_panel() -> void:
	beside = []
	var pl := player()
	var under := []
	for r: Dictionary in panel_rows(pl):
		var d := put(r, pl)
		if r.n == "LAYOUT":
			rows.append({"r": r, "c": -1, "t": "", "p": Vector2(1560, 28), "d": {}})
		elif d:
			rows.append({"r": r, "c": -1, "t": "", "p": d.p, "d": d})
		else:
			under.append(r)
	for r: Dictionary in panel_rows(1 - pl):
		var d := put(r, 1 - pl)
		if d:
			beside.append({"r": r, "p": d.p, "d": d})
	under.sort_custom(func(a: Dictionary, b: Dictionary): return a.n not in ["KRESET", "PRESET"] and b.n in ["KRESET", "PRESET"])
	var first := under.size() if under.size() <= 4 else ceili(under.size() / 2.0)
	for i in under.size():              # in two lines, each in the middle
		var line := 0 if i < first else 1
		var n := first if line == 0 else under.size() - first
		var wide := (PANEL.x - 56) / maxi(first, 3)
		var tall_ := 50.0
		rows.append({"r": under[i], "c": -1, "t": "", "d": {}, "w": wide - 14,
				"p": Vector2(PANEL.x * 0.5 + (i - line * first - (n - 1) * 0.5) * wide, 618 + line * (tall_ + 12) + (0 if under.size() > first else 31))})


## To the nearest that way, the other player's too
func walk(what: String) -> void:
	if what == "down" and rows[at].r.n == "LAYOUT":     # into this player's own
		for i in rows.size():
			if rows[i].d.has("start"):
				at = i
		return
	var d: Vector2 = {"up": Vector2.UP, "down": Vector2.DOWN, "left": Vector2.LEFT, "right": Vector2.RIGHT}[what]
	var from: Vector2 = rows[at].p
	var best := INF
	var to := {}
	for it: Dictionary in rows + (beside if d.y == 0 else []):
		var v: Vector2 = it.p - from
		var along := v.dot(d)
		if along < 12:
			continue
		var cost := along + absf(v.dot(d.orthogonal())) * (2.6 if d.y == 0 else 1.5)
		if cost < best:
			best = cost
			to = it
	if to.is_empty():
		if what == "up":
			bar = true
	elif to.has("c"):
		at = rows.find(to)
	else:
		cross(to.r)


## To the other player's page, on the same control
func cross(r: Dictionary) -> void:
	kept[here()] = at
	path[-1] = path[-1].left(-1) + ("2" if player() == 0 else "1")
	rows = []
	lay()
	at = 0
	for i in rows.size():
		if rows[i].r.n == r.n and int(rows[i].r.a) == int(r.a):
			at = i
	glide = at


## White letters with their black edge
func inked(text: String, p: Vector2, h: float, col: Color, low: Color, a: float, align := 1) -> void:
	var e := h * 0.13
	for i in 8:
		say(text, p + Vector2.RIGHT.rotated(i * TAU / 8) * e, h, Color(0.02, 0.015, 0.015, a), Color(0.02, 0.015, 0.015, a), align)
	say(text, p, h, fade(col, a), fade(low, a), align)


## A box with round corners
func round_box(q: Rect2, rad: float) -> PackedVector2Array:
	var out := PackedVector2Array()
	for k in 4:
		var c: Vector2 = [Vector2(q.end.x - rad, q.position.y + rad), q.end - Vector2(rad, rad), Vector2(q.position.x + rad, q.end.y - rad), q.position + Vector2(rad, rad)][k]
		for i in 9:
			out.append(c + Vector2.RIGHT.rotated((k - 1 + i / 8.0) * PI / 2) * rad)
	return out


## What a control is on, in a disc `d` wide
func disc_face(v: String, c: Vector2, d: float, a: float) -> void:
	var parts := split_buttons(v)
	var low := 0.0
	if "NUM" in parts and parts.size() > 1:     # the keypad's
		parts.erase("NUM")
		say("NUM", c - Vector2(0, d * 0.40), d * 0.20, Color(0.72, 0.68, 0.62, a), Color(0.72, 0.68, 0.62, a), 1)
		low = d * 0.10
	if not v.contains("\u0001"):
		parts = [v if v != "-" and v else "-"]
	var n := parts.size()
	var z := d * (1.0 if n == 1 else 0.58 if n == 2 else 0.46)
	for i in n:
		var p := c + Vector2((i - (n - 1) * 0.5) * z * 0.92, low)
		var t: String = parts[i].replace("\u0001", "")
		if t.begins_with("kb/") or not t.contains("/"):
			var said := key_name(t + ".png") if t.begins_with("kb/") else t
			var h := z * 1.12
			var long := width(clean(said), h * 0.42)
			if said.length() > 1 and not SIGNS.has(said) and not said.begins_with("<") and long > z * 0.88:
				h *= z * 0.88 / long
			key_sign(said, p, h * (0.84 if low else 1.0), a)
		else:
			var g := small_picture("glyphs/%s.png" % t)
			if g:
				var s := Vector2(g.get_size()) * z * 0.94 / maxf(g.get_width(), g.get_height())
				draw_texture_rect(g, Rect2(p - s * 0.5, s), false, Color(1, 1, 1, a))


func pewter() -> Texture2D:             # the dragon of a round won, without its gold
	if not small.has("pewter"):
		var t := small_picture("ui/hud_coin.png")
		var im: Image = t.get_image() if t else null
		if im:
			im.clear_mipmaps()
			im.adjust_bcs(0.62, 1.35, 0.06)
			im.generate_mipmaps()
		small["pewter"] = ImageTexture.create_from_image(im) if im else null
	return small["pewter"]


func draw_arcade(c: float, a: float, u: float) -> void:
	var k := minf(u, (reach(u) - 14 * u) / (PANEL.x * 0.5))
	var o := Vector2(c - PANEL.x * 0.5 * k, 182 * u + (PANEL.y * (u - k)) * 0.5)
	var all := Rect2(o, PANEL * k)
	var m := small_picture("marble.jpg")
	if m:
		draw_texture_rect(m, Rect2(o + Vector2(0, 56 * k), (PANEL - Vector2(0, 56)) * k), false, Color(0.94, 0.94, 0.94, a))
	# the bar: who, what page, how many buttons
	draw_rect(Rect2(o, Vector2(all.size.x, 56 * k)), Color(0.055, 0.05, 0.05, a))
	draw_rect(Rect2(o + Vector2(0, 56 * k), Vector2(all.size.x, 4 * k)), Color(0.78, 0.04, 0.04, a))
	var pl := player()
	var kind := ""
	for it: Dictionary in rows:
		if kind.is_empty() and it.r.n == "PADB" and it.r.v.contains("/"):
			kind = it.r.v.get_slice("\u0001", 1).left(2)
	var with: String = words.keyboard if not on_pad() else {"xb": "Xbox", "ps": "PS5", "p4": "PS4", "ns": "Switch", "dc": "Dreamcast"}.get(kind, "")
	say(clean(("%s%d  /  %s" % [words.short, pl + 1, with]).to_upper()), o + Vector2(60, 16) * k, 25 * k, fade(Color.WHITE, a), fade(Color(0.85, 0.84, 0.82), a))
	say(clean(words.controls.to_upper()), o + Vector2(PANEL.x * 0.5, 10) * k, 37 * k, fade(Color(1, 0.99, 0.94), a), fade(Color(0.86, 0.84, 0.78), a), 1, 0.16)
	var coin_ := pewter()
	if coin_:
		for x: float in [78.0, PANEL.x - 78]:
			var z := Vector2(104, 104) * k
			draw_circle(o + Vector2(x + 3, 120) * k, 54 * k, Color(0, 0, 0, 0.35 * a), true, -1, true)
			draw_texture_rect(coin_, Rect2(o + Vector2(x, 115) * k - z * 0.5, z), false, Color(1, 1, 1, a))
	for s in 2:
		var q: Rect2 = BOXES[s]
		var r := Rect2(o + q.position * k, q.size * k)
		for i in 7:                     # the dark round its edge
			draw_colored_polygon(round_box(r.grow((16 - i * 2) * k), (32 - i) * k), Color(0, 0, 0, 0.11 * a))
		draw_colored_polygon(round_box(r, 26 * k), Color(0.10, 0.08, 0.07, a))
		if m:
			var t := Vector2(m.get_size())
			var pts := round_box(r, 26 * k)
			var uv := PackedVector2Array()
			for p in pts:
				uv.append(((p - r.position) / k + Vector2(330 + s * 480, 180)) / t)
			draw_polygon(pts, [Color(1.45, 1.40, 1.36, a)], uv, m)
		var edge := round_box(r, 26 * k)
		edge.append(edge[0])
		draw_polyline(edge, fade(GOLD if s == pl else GOLD.darkened(0.5), a), 2.2 * k, true)
		# who: red the one of this page
		var name_ := clean(("%s %d" % [words.player, s + 1]).to_upper())
		var nw := width(name_, 30 * k) + 44 * k
		var nr := Rect2(r.get_center().x - nw * 0.5, o.y + 70 * k, nw, 42 * k)
		draw_rect(nr, fade(GOLD if s == pl else GOLD.darkened(0.5), a))
		draw_rect(nr.grow(-3 * k), fade(Color(0.66, 0.05, 0.05) if s == pl else Color(0.09, 0.085, 0.085), a))
		say(name_, Vector2(nr.get_center().x, nr.position.y + 6 * k), 30 * k, fade(Color.WHITE, a), fade(Color(0.88, 0.86, 0.82), a), 1)
		var stick := small_picture("arcade_stick.png")
		var ball := o + (q.position + BALL) * k
		draw_circle(ball + Vector2(3, 6) * k, 72 * k, Color(0, 0, 0, 0.35 * a), true, -1, true)
		if stick:
			draw_circle(ball, 75.5 * k, fade(GOLD.darkened(0.35), a), true, -1, true)
			draw_texture_rect(stick, Rect2(ball - Vector2(74, 74) * k, Vector2(148, 148) * k), false, Color(1, 1, 1, a))
		if on_pad():                    # a pad walks with its cross, which nothing changes
			for w: String in WAYS_:
				draw_part({"l": "", "v": "", "n": "", "a": 0}, {"p": q.position + BALL + WAYS_[w], "way": w}, o, k, a, -1, false)
	for i in beside.size():
		draw_part(beside[i].r, beside[i].d, o, k, a * (0.5 if waiting else 1.0), -1, false)
		spots.push_front([Rect2(o + (beside[i].p - Vector2(50, 50)) * k, Vector2(100, 100) * k), "that%d" % i])
	for i in rows.size():
		if rows[i].d:
			draw_part(rows[i].r, rows[i].d, o, k, a * (0.5 if waiting and i != at else 1.0), i, i == at and not bar)
		else:
			draw_under(i, o, k, a * (0.5 if waiting and i != at else 1.0))


func draw_part(r: Dictionary, d: Dictionary, o: Vector2, k: float, a: float, i: int, on: bool) -> void:
	var c: Vector2 = o + d.p * k
	var ask: bool = on and waiting != 0
	var beat := 0.5 + 0.5 * sin(clock * 6.0)
	var size_ := 50.0 if d.has("way") else 66.0 if d.has("start") else 96.0
	if on:
		for j in 6:
			draw_circle(c, (size_ * 0.5 + 15 - j * 2.2) * k, Color(1.0, 0.72, 0.10, 0.17 * a), true, -1, true)
		draw_circle(c, (size_ * 0.5 + 4.5) * k, fade(Color(1.0, 0.84, 0.30), a), true, -1, true)
	draw_circle(c + Vector2(2, 5) * k, size_ * 0.5 * k, Color(0, 0, 0, 0.38 * a), true, -1, true)
	var well := size_ * 0.58
	if d.has("way"):
		draw_circle(c, size_ * 0.5 * k, fade(GOLD.darkened(0.25), a), true, -1, true)
		draw_circle(c, (size_ * 0.5 - 2.2) * k, Color(0.03, 0.03, 0.03, a), true, -1, true)
		well = size_ * 0.86
	else:
		var b := small_picture("arcade_button.png")
		var s := small_picture("arcade_shine.png")
		var q := Rect2(c - Vector2(size_, size_) * 0.53 * k, Vector2(size_, size_) * 1.06 * k)
		if b and s:
			draw_texture_rect(b, q, false, fade(TINTS[d.get("tint", "white")], a))
			draw_texture_rect(s, q, false, Color(1, 1, 1, a))
	if ask:
		say("?", c - Vector2(0, well * 0.32) * k, well * 0.64 * k, fade(EMBER, a * beat), fade(GOLD, a * beat), 1)
	elif r.n:
		disc_face(r.v, c, well * k, a)
	else:                               # a white arrow
		var w: Vector2 = WAYS_[d.way].normalized()
		var n := w.orthogonal()
		draw_line(c - w * 13 * k, c + w * 5 * k, Color(1, 1, 1, a), 7 * k, true)
		draw_colored_polygon([c + w * 15 * k, c + n * 12 * k + w * 1 * k, c - n * 12 * k + w * 1 * k], Color(1, 1, 1, a))
	var top := Color(1.0, 0.90, 0.42) if on else Color.WHITE
	var low := Color(1.0, 0.70, 0.18) if on else Color(0.90, 0.90, 0.92)
	if d.has("way"):
		var h := 23 * k
		var t := clean((words[{"up": "jump", "down": "duck"}.get(d.way, "walk")] as String).to_upper())
		var side_ := Vector2(0, -29 - 27 if d.way == "up" else 31) * k if d.way in ["up", "down"] else Vector2(-6 if d.way == "left" else 6, -29 - 27) * k
		inked(t, c + side_, h, top, low, a)
	elif d.has("start"):
		inked(clean((words.start as String).to_upper()), c + Vector2(46, -16) * k, 32 * k, top, low.darkened(0.1), a, 0)
	else:
		var said := clean(nice(r.l)).to_upper()
		var lines_ := said.split(" ", false)        # one word over the other, as on a cabinet
		for j in lines_.size():
			var y := -size_ * 0.5 - 8 - (lines_.size() - j) * 25 if d.name < 0 else size_ * 0.5 + 8 + j * 25
			inked(lines_[j], c + Vector2(0, y) * k, 22 * k, top, low, a)
	if i >= 0:
		spots.push_front([Rect2(c - Vector2(size_, size_) * 0.56 * k, Vector2(size_, size_) * 1.12 * k), "row%d" % i])


## What is no cabinet's: a dark plate with its name and its key, or what is chosen
func draw_under(i: int, o: Vector2, k: float, a: float) -> void:
	var it: Dictionary = rows[i]
	var r: Dictionary = it.r
	var on := i == at and not bar
	var c: Vector2 = o + it.p * k
	var pick_: bool = r.n in ["LAYOUT", "DEVICE", "PICONS"]
	if r.n == "LAYOUT":
		var t := clean(value(r)[0]).to_upper()
		var h := 27 * k
		say(t, c - Vector2(0, 16 * k), h, fade(EMBER if on else Color.WHITE, a), fade(GOLD if on else Color(0.85, 0.84, 0.82), a), 1)
		for j in 7:
			draw_rect(Rect2(c + Vector2(-112 + j * 33, 17) * k, Vector2(26, 3) * k), Color(0.95, 0.66, 0.12, a))
		if on:
			ends(i, c, 140 * k, 28 * k, a, k)
		spots.push_front([Rect2(c - Vector2(150, 28) * k, Vector2(300, 56) * k), "row%d" % i])
		return
	var q := Rect2(c - Vector2(it.w * 0.5, 25) * k, Vector2(it.w, 50) * k)
	draw_rect(q.grow(3 * k), Color(0, 0, 0, 0.30 * a))
	draw_rect(q, fade(Color(0.42, 0.03, 0.03) if on else Color(0.06, 0.052, 0.052), a))
	draw_rect(q, fade(EMBER if on else Color(0.33, 0.30, 0.28), a), false, (2.4 if on else 1.4) * k)
	spots.push_front([q, "row%d" % i])
	var top := fade(Color.WHITE, a)
	var low := fade(Color(1.0, 0.86, 0.55) if on else Color(0.82, 0.80, 0.77), a)
	var said := clean(nice(r.l))
	if r.n in ["KRESET", "PRESET"]:
		var h := fitted(said, 24 * k, q.size.x - 30 * k)
		say(said, c - Vector2(0, h * 0.5), h, fade(EMBER, a), fade(GOLD, a), 1)
		return
	var wide := q.size.x * 0.5 - 44 * k if pick_ else 0.0
	if pick_:
		var v := clean(value(r)[0])
		var vc := Vector2(q.end.x - q.size.x * 0.25 - 8 * k, c.y)
		var vh := fitted(v, 23 * k, wide)
		say(v, vc - Vector2(0, vh * 0.5), vh, fade(EMBER, a), fade(GOLD, a), 1)
		if on:
			ends(i, vc, q.size.x * 0.25 - 12 * k, 25 * k, a, k)
		wide = q.size.x * 0.5
	elif on and waiting:
		var beat := 0.5 + 0.5 * sin(clock * 6.0)
		say("?", Vector2(q.end.x - 34 * k, c.y - 14 * k), 28 * k, fade(EMBER, a * beat), fade(GOLD, a * beat), 1)
		wide = 60 * k
	else:
		wide = control(r.v, q.end.x - 14 * k, c.y, 34 * k, a, true) + 22 * k
	var h := fitted(said, 24 * k, q.size.x - wide - 30 * k)
	say(said, Vector2(q.position.x + 18 * k, c.y - h * 0.5), h, top, low)


func ends(i: int, c: Vector2, far: float, tall_: float, a: float, k: float) -> void:
	for s: float in [-1.0, 1.0]:
		arrow(c + Vector2(s * far, 0), s, fade(EMBER, a), k)
		spots.push_front([Rect2(c + Vector2(s * far - 24 * k, -tall_), Vector2(48 * k, tall_ * 2)), "less%d" % i if s < 0 else "more%d" % i])
