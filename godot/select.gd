extends "res://letters.gd"
## The character select of the Godot version, over THE ROOFTOP in 3D (menu.gd
## shows it as one more of its pages). The roster is an inverted pyramid of
## steel frames under a barred crest; the fighter under the cursor walks in and
## stands on the roof, drawn by the game itself (src/runtime/godot_select.h) and
## laid over it here. Choosing one opens his outfits: cards with his own model,
## his colours under them, and the palettes made for him in a window on top.
##
## For VERSUS it is gone through twice, first the player's fighter and then the
## rival's, one at each side of the roof as Mortal Kombat X has them and the
## roster between them; the stage comes after (stages.gd), and then the two
## face to face -- or, for the finishers, which one to practise (finisher.gd).

signal left                             # back to the menu
signal chosen                           # to the tower

enum {WHO, OUTFIT, PALETTE, CONFIRM, BACK, WALK, VOICE, EYE = 8, FOV = 14, SHOT = 16, SIDE = 20, EYE2 = 21, OTHER = 27}   # godot_select.h
enum {HERE, DRAWN, WALKING, OUTFIT_NOW, PALETTE_NOW, AWAY, WHO_NOW, VERSUS, DRAWN2}
enum {ARCADE, TRAINING, DUEL, TRAINER}  # what VERSUS says
const Cabinet := preload("res://cabinet.gd")
const Stages := preload("res://stages.gd")
const Finisher := preload("res://finisher.gd")
const TEXT := {
	"es": {"title": "Elige tu luchador", "rival": "Elige a tu rival", "first": "Jugador 1: elige", "second": "Jugador 2: elige", "next": "Listo", "one": "J1", "two": "J2", "outfits": "Elige su aspecto", "made": "Paletas creadas", "back": "Volver", "pick": "Seleccionar", "fight": "Pelear",
		"roam": "Moverse", "original": "Original", "colour": "Color %d", "outfit": "Aspecto", "colours": "Paleta de color", "created": "Creadas", "open": "Ver todas", "all": "%d en total", "of": "%d de %d", "none": "Todavía no hay ninguna para este aspecto."},
	"en": {"title": "Choose your fighter", "rival": "Choose your rival", "first": "Player 1: choose", "second": "Player 2: choose", "next": "Ready", "one": "P1", "two": "P2", "outfits": "Choose the look", "made": "Created palettes", "back": "Back", "pick": "Select", "fight": "Fight",
		"roam": "Move", "original": "Original", "colour": "Colour %d", "outfit": "Look", "colours": "Colour palette", "created": "Created", "open": "See all", "all": "%d in all", "of": "%d of %d", "none": "None made for this look yet."},
}
const ROWS := [8, 9, 8]
const ROWS2 := [5, 5, 5, 5, 5]         # VERSUS: as big as they fit between the two, as Mortal Kombat 11's
const BOX2 := Vector2(146, 146)
const GAP2 := 8.0
const TALL := 1.5                       # how high a portrait is by its width
const CELL := 112.0
const GAP := 11.0
const SPOT := Vector3(1.62, 0.0, 0.7)   # where he stands on the roof
const PAIR := [Vector3(1.28, 0.0, 0.7), Vector3(4.46, 0.0, 0.7)]   # the two of VERSUS, each in the middle of his side
const PAIR_SIZE := 0.78                 # and smaller: the portraits are between them
const CLASH := 3.0                      # seconds the two are face to face before the fight
const BONE_STEEL := [Color(0.86, 0.84, 0.80), Color(0.30, 0.28, 0.27)]
const BLOOD := Color(0.42, 0.03, 0.03)
const BACK_TO_MENU := 150.0             # `leaving` from there on: menu.gd has the page back
const LOOKS := "v7"                     # the pictures kept from another version are made again

var game: RefCounted
var roof: Node3D
var dir := ""
var words: Dictionary = TEXT.en
var look := 1                           # F4, the menu's
var people: Array = []                  # the roster, as the game gives it
var page := "roster"                    # "roster", "looks", "made", "stages", "finisher", "clash"
var mode := ARCADE
var holds := [-1, -1]                   # the pad of each, in a duel; -1 the keyboard (hold.gd)
var faced := 0.0                        # seconds of "clash"
var again := 0                          # out of a practised finisher: to its page, the two as they were
var versus := false                     # two are chosen, and the stage
var side := 0                           # whose turn it is: 0 the player, 1 the rival
var places := [0, 1]                    # where each one's cursor was left
var one := {}                           # the player's, once chosen
var stages: Control
var finisher: Control
var at := 0                             # the fighter under the cursor
var line := 0                           # "looks": 0 the outfits, 1 the colours, 2 the ones the player made
var spot := 0                           # and where in the made ones' row: the third place opens the window when they are more than three
const COLUMNS := 3                      # the window of palettes: they are tried on as the cursor moves
const SEEN_ROWS := 3
var top := 0                            # its first row seen, and where the rows are on their way there
var slip := 0.0
var before := 0                         # what he wore when it opened
var settle := 0.0
var own := 0                            # the cursor in the window of palettes
var clock := 0.0
var come := 0.0                         # the frames coming in
var turned := 0.0                       # 0 the roster, 1 the outfits
var opened := 0.0                       # the window of palettes
var slide := 0.0                        # the cards' place, following the outfit
var leaving := -1.0
var over := ""
var canvas: Control = self              # where the steel is drawn
var faces := {}                         # portraits, by file
var said := false

# him
var shown_who := -1
var rested := 0.0
var live := 0.0                         # how much of him there is
var gone := 0.0                         # how much is left of the one before
var fresh := 0                          # frames until what the game draws is him
var due := false                        # the one seen is the one before: he goes when the next is here
var him: Node3D                         # on the roof with the rest of it (fighter.gd)
var hims: Array = []                    # the two of VERSUS: him, the one whose turn it is, is one of them
var other := 0.0                        # how much there is of the one across
var shades: Array = []
var first := true

# the pictures of the outfits
var looks := {}                         # by name -> Texture2D
var wanted: Array = []                  # [name, who, outfit, palette]
var shot: Array = []                    # the one being drawn
var turn_ := 0
var lens: SubViewport
var lens_pic: TextureRect
var lens_wait := -1

const PLAIN := """shader_type canvas_item;
render_mode blend_disabled, unshaded;
void fragment() { COLOR = texture(TEXTURE, UV); }"""

const SHADE := """shader_type spatial;
render_mode unshaded, blend_mix, depth_draw_never, cull_disabled;
uniform float shown = 1.0;
void fragment() {
	float r = length((UV - 0.5) * 2.0);
	ALBEDO = vec3(0.0);
	ALPHA = pow(1.0 - clamp(r, 0.0, 1.0), 1.4) * 0.6 * shown;
}"""


## Is player two of the duel the computer? (hold.gd)
func machine() -> bool:
	return mode == DUEL and game.sel(100) > 0


func _ready() -> void:
	set_anchors_and_offsets_preset(PRESET_FULL_RECT)
	mouse_filter = MOUSE_FILTER_IGNORE
	texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR_WITH_MIPMAPS
	lens = port_()
	lens_pic = lens.get_child(0)
	var s := Shader.new()
	s.code = SHADE
	for i in 2:
		var f: Node3D = load("res://fighter.gd").new()
		f.roof = roof
		f.position = PAIR[1] if i else SPOT
		roof.add_child(f)
		hims.append(f)
		var shade := MeshInstance3D.new()
		var q := PlaneMesh.new()
		q.size = Vector2(1.7, 1.05)
		shade.mesh = q
		var m := ShaderMaterial.new()
		m.shader = s
		m.render_priority = 20
		shade.material_override = m
		shade.visible = false
		roof.add_child(shade)
		shades.append(shade)
	him = hims[0]


	stages = Stages.new()
	stages.game = game
	stages.dir = dir
	stages.pictures = pictures
	stages.glyphs = glyphs
	stages.frame = frame_on
	add_child(stages)
	finisher = Finisher.new()
	finisher.game = game
	finisher.dir = dir
	finisher.pictures = pictures
	finisher.glyphs = glyphs
	finisher.fight.connect(func(): leaving = 0.0)
	add_child(finisher)


func rect(code: String, to: Node) -> TextureRect:
	var r := TextureRect.new()
	var s := Shader.new()
	s.code = code
	var m := ShaderMaterial.new()
	m.shader = s
	r.material = m
	r.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
	r.stretch_mode = TextureRect.STRETCH_SCALE
	r.set_anchors_preset(PRESET_FULL_RECT)
	r.show_behind_parent = true
	r.mouse_filter = MOUSE_FILTER_IGNORE
	to.add_child(r)
	return r


## A place where the game's picture is copied, alpha and all, when asked
func port_() -> SubViewport:
	var v := SubViewport.new()
	v.transparent_bg = true
	v.disable_3d = true
	v.render_target_update_mode = SubViewport.UPDATE_DISABLED
	v.render_target_clear_mode = SubViewport.CLEAR_MODE_ALWAYS
	add_child(v)
	rect(PLAIN, v)
	return v


func enter(light: int, favourite: String) -> void:
	visible = true
	words = TEXT.es if spanish else TEXT.en
	look = light
	page = "roster"
	clock = 0.0
	come = 0.0
	turned = 0.0
	opened = 0.0
	leaving = -1.0
	live = 0.0
	gone = 0.0
	shown_who = -1
	first = true
	due = false
	shot = []
	wanted = []
	lens_wait = -1
	mode = game.sel(VERSUS)
	versus = mode != ARCADE
	again = 2 if mode == TRAINER and again else 0
	side = 0
	him = hims[0]
	one = {}
	other = 0.0
	faced = 0.0
	stages.rest()
	finisher.rest()
	game.set_sel(SIDE, 0)
	game.set_sel(OTHER, 0)
	if versus:
		stages.prepare()
	read_people()
	if not said:                        # who it opens on: his favourite; then, the last one
		said = true
		for i in people.size():
			if people[i].id == favourite:
				at = i
	if again:                           # what was being practised
		at = places[0]
		page = "finisher"
	load_faces()


func rest() -> void:
	visible = false
	stages.rest()
	finisher.rest()
	for i in 2:
		shades[i].visible = false
		hims[i].rest()
	lens_pic.texture = null


func read_people() -> void:
	var file := dir.path_join("godot-roster.json")
	if game.roster(file):
		var got: Variant = JSON.parse_string(FileAccess.get_file_as_string(file))
		if got is Array:
			people = got
	for p: Dictionary in people:        # tests: as if he had made that many
		while OS.has_environment("UMK3_TEST_MADE") and p.made.size() and p.made.size() < OS.get_environment("UMK3_TEST_MADE").to_int():
			p.made.append(p.made[p.made.size() % 2 if p.made.size() > 1 else 0].duplicate())
	# the two kinds of model are never side by side: with the HD ones on, a fighter
	# who has his wears only that; the outfits made for the game's own models are
	# there with the classic graphics
	for p: Dictionary in people:
		if hd(p):
			p.outfits = [p.outfits[0]]
			if int(p.outfit) > 0:
				p.outfit = 0
	at = clampi(at, 0, maxi(people.size() - 1, 0))


func hd(p: Dictionary) -> bool:
	return look == 1 and p.outfits[0].key != ""


func light(l: int) -> void:
	look = l
	wanted = []
	keep_him()
	fresh = 3
	read_people()
	if page == "made" and made().is_empty():
		page = "looks"
	line = lines_()[0]
	load_faces()
	if page != "roster":
		ask_looks()


func load_faces() -> void:
	var from := folder().get_base_dir().path_join("base/textures/portraits")
	var files := []
	for p: Dictionary in people:
		var f: String = p.id + ".png"
		if not hd(p) and FileAccess.file_exists(from.path_join("original/" + f)):
			f = "original/" + f
		p.face = f
		if not faces.has(f) and FileAccess.file_exists(from.path_join(f)):
			files.append(f)
		elif not faces.has(f):          # no portrait made for him: the game's own, small
			var im := Cabinet.read(game, dir.path_join("res/Textures/IPAD%sPORTRAIT.PNG" % p.id))
			if im:
				im = im.get_region(Rect2i(0, 0, mini(96, im.get_width()), mini(118, im.get_height())))
				im.resize(244, 300, Image.INTERPOLATE_LANCZOS)
				im.generate_mipmaps()
				faces[f] = ImageTexture.create_from_image(im)
	if files.is_empty():
		return
	var images := []
	images.resize(files.size())
	var job := WorkerThreadPool.add_group_task(func(i: int):
		var im := Image.load_from_file(from.path_join(files[i]))
		if im:
			if im.get_height() > 300:
				im.resize(roundi(im.get_width() * 300.0 / im.get_height()), 300, Image.INTERPOLATE_LANCZOS)
			im.generate_mipmaps()
		images[i] = im, files.size())
	WorkerThreadPool.wait_for_group_task_completion(job)
	for i in files.size():
		if images[i]:
			faces[files[i]] = ImageTexture.create_from_image(images[i])


# --------------------------------------------------------------- the choice

func who() -> Dictionary:
	return people[at] if at < people.size() else {}


func outfit() -> int:
	return clampi(int(who().outfit), 0, who().outfits.size() - 1)


func palette() -> int:
	return maxi(int(who().palette), 1)


## The palettes the player made on the outfit he wears
func made() -> Array:
	var id := int(who().outfits[outfit()].id)
	return who().made.filter(func(m: Dictionary): return int(m.skin) == id)


func colours() -> int:
	return int(who().outfits[outfit()].colours)


## The rows the cursor goes through: his outfits when he has more than one, his
## colours, the ones made for him
func lines_() -> Array:
	return ([0] if who().outfits.size() > 1 else []) + [1] + ([2] if made().size() else [])


func wear(k: int) -> void:
	var p := who()
	k = posmod(k, p.outfits.size())
	if k == outfit():
		return
	p.outfit = k
	if palette() >= 10 or palette() > colours():   # a palette is made on one outfit
		dye(1)
	game.set_sel(OUTFIT, k)
	turn_him()
	ask_looks()


func dye(n: int) -> void:
	who().palette = n
	game.set_sel(PALETTE, n)
	turn_him()


## The other one's turn: he comes in as any other under the cursor
func turn_to(s: int) -> void:
	places[side] = at
	if s == 1:
		one = {"at": at, "name": who().name, "face": faces.get(who().face)}
	else:
		one = {}
	side = s
	him.past.shown = 0.0                # both stay where they are: it is only the turn that changes
	him = hims[s]
	var here := live
	live = other
	other = here
	gone = 0.0
	due = false
	fresh = 1
	game.set_sel(SIDE, s)
	at = clampi(places[s], 0, people.size() - 1)
	was_at = at
	read_people()                       # each has his own outfits and colours
	load_faces()
	shown_who = int(who().who)
	rested = 0.0
	game.set_sel(WHO, shown_who)


## The one across from whose turn it is
func across() -> Dictionary:
	return people[clampi(places[1 - side], 0, people.size() - 1)]


## His look is chosen: to the tower or, in versus, whoever is next
func done() -> void:
	if not versus:
		leaving = 0.0
	elif side == 0:
		turn_to(1)
		page = "roster"
	else:
		page = "stages"
		stages.enter([[one.name, one.face], [who().name, faces.get(who().face)]])


## Something about him changes: what is seen now burns away, and he comes back
func turn_him() -> void:
	due = true
	fresh = 3


func keep_him() -> void:
	if live <= 0.05:
		return
	him.swap()
	gone = live
	live = 0.0


func go_to(p: String) -> void:
	page = p
	if p == "looks":
		slide = outfit()
		line = lines_()[0]
		ask_looks()
	elif p == "made":
		own = 0
		before = palette()
		var l := made()
		for i in l.size():
			if int(l[i].uid) + 10 == palette():
				own = i
		top = 0
		keep_seen()
		slip = top
		settle = 0.3
		for m: Dictionary in l:
			ask(outfit(), int(m.uid) + 10, m.mark)


func accept() -> void:
	if leaving >= 0 or people.is_empty() or come < 0.5:
		return
	match page:
		"clash":
			leaving = 0.0
		"finisher":
			finisher.accept()
		"roster":
			game.set_sel(VOICE, 1)
			go_to("looks")
		"looks":
			if on_all():
				go_to("made")
			else:
				done()
		"made":
			if int(made()[own].uid) + 10 != palette():
				dye(int(made()[own].uid) + 10)
			spot = made_seen().find(own)
			page = "looks"
		"stages":
			var level: int = stages.choose()
			if level >= 0:
				stage = level
				stages.up = false
				if mode == TRAINER:
					to_finisher()
				else:
					page = "clash"
					faced = 0.0


## Which finisher, and how it is practised: the last thing before the fight
func to_finisher() -> void:
	page = "finisher"
	finisher.enter(int(people[places[0] if side else at].who), [people[places[0]].name if side else who().name, who().name], stages.name_of(stage))


func back() -> void:
	if leaving >= 0:
		return
	match page:
		"finisher":
			if finisher.back():
				page = "stages"
				stages.enter([[people[places[0]].name, faces.get(people[places[0]].face)], [who().name, faces.get(who().face)]])
		"roster":
			if side == 1:
				turn_to(0)
				go_to("looks")
				return
			game.set_sel(BACK, 1)
			left.emit()
		"stages":
			stages.up = false
			page = "looks"
		"looks": page = "roster"
		"made":
			if palette() != before:
				dye(before)
			page = "looks"


## Which of his colours he wears, or of the palettes made; -1 none of them
func chip_at() -> int:
	return -1 if palette() >= 10 else palette() - 1


func made_at() -> int:
	var l := made()
	for i in l.size():
		if int(l[i].uid) + 10 == palette():
			return i
	return -1


## The made ones that fit in the row, by their number in made(): all of them up
## to three; past that two, the one he wears among them, and the way to the rest
func made_seen() -> Array:
	var n := made().size()
	if n <= 3:
		return range(n)
	var m := made_at()
	return [0, m] if m > 1 else [0, 1]


## On the way to all of them
func on_all() -> bool:
	return line == 2 and made().size() > 3 and spot == 2


func rows_() -> Array:
	return ROWS2 if versus else ROWS


func cell_place(i: int) -> Vector2i:    # [column, row]
	var r := 0
	while r < rows_().size() - 1 and i >= rows_()[r]:
		i -= rows_()[r]
		r += 1
	return Vector2i(i, r)


func cell_number(c: int, r: int) -> int:
	var n := c
	for k in r:
		n += rows_()[k]
	return n


func turn_of(what: String) -> void:
	if leaving >= 0 or people.is_empty():
		return
	match what:
		"accept": accept()
		"start":
			if page != "made" and come >= 0.5:
				if page == "finisher":
					finisher.start()
					return
				if page in ["stages", "clash"]:
					accept()
					return
				if page == "roster":
					game.set_sel(VOICE, 1)
				done()
		"back": back()
		"left", "right", "up", "down": step(what)


func step(what: String) -> void:
	var side := 1 if what == "right" else -1 if what == "left" else 0
	var fall := 1 if what == "down" else -1 if what == "up" else 0
	match page:
		"finisher":
			finisher.step(side, fall)
		"stages":
			stages.step(side, fall)
		"roster":
			var c := cell_place(at)
			if side:
				at = cell_number(posmod(c.x + side, rows_()[c.y]), c.y)
			else:                       # the frame nearest above or below; past the end, round
				var r := posmod(c.y + fall, rows_().size())
				var x: float = c.x - (rows_()[c.y] - 1) * 0.5
				at = cell_number(clampi(roundi(x + (rows_()[r] - 1) * 0.5), 0, rows_()[r] - 1), r)
			at = mini(at, people.size() - 1)
		"looks":
			roam(side, fall)
		"made":
			var n := made().size()
			if side:
				own = posmod(own + side, n)
			elif fall < 0:
				own = own - COLUMNS if own >= COLUMNS else own
			elif own / COLUMNS < (n - 1) / COLUMNS:      # the last row can be a short one
				own = mini(own + COLUMNS, n - 1)
			settle = 0.18
			keep_seen()


## The cursor goes where it is pointed: the outfit at the top changes to the
## sides, his colours are under it in rows of three, and the ones made under
## them. What it is on, he wears
func roam(side: int, fall: int) -> void:
	var made_ := made_seen()
	if line == 0:
		if side:
			wear(outfit() + side)
		elif fall > 0:
			line = 1
			if chip_at() < 0:
				dye(1)
		return
	var c := maxi(chip_at(), 0) if line == 1 else 6 + spot     # its place among the nine
	var to := c + fall * 3 + side
	if side and (to < 0 or to / 3 != c / 3):                    # the row's end
		return
	if to < 0:
		if 0 in lines_():
			line = 0
		return
	if line == 2 and fall < 0:                                  # up to a row that can be a short one
		to = mini(to, colours() - 1)
	elif line == 1 and fall > 0 and to >= colours():            # down past the last of them
		to = 6 + c % 3
	if to < 6:
		if to < colours():
			line = 1
			dye(to + 1)
		return
	if to > 8 or made_.is_empty():
		return
	to = mini(to - 6, 2 if made().size() > 3 else made_.size() - 1)
	line = 2
	spot = to
	if not on_all() and made_[to] != made_at():
		dye(int(made()[made_[to]].uid) + 10)


## The cursor's row among the ones seen
func keep_seen() -> void:
	top = clampi(top, own / COLUMNS - SEEN_ROWS + 1, own / COLUMNS)


## The mouse's wheel, in the window of palettes
func wheel(way: int) -> void:
	if page == "made":
		top = clampi(top + way, 0, maxi(ceili(made().size() / float(COLUMNS)) - SEEN_ROWS, 0))


func where() -> Array:
	if page == "finisher":
		return [9] + finisher.where() + ["play" if leaving >= 0 else ""]
	if page == "stages" or page == "clash":
		return [3, stages.at, 0, "play" if leaving >= 0 or page == "clash" else ""]
	var p := who()
	return [["roster", "looks", "made"].find(page) + side * 4, [at, line, own, spot], [p.get("outfit"), p.get("palette")], "play" if leaving >= 0 else ""]


func clicked(p: Vector2, press: bool) -> void:
	if page == "finisher":
		if leaving < 0:
			finisher.clicked(p, press)
			over = finisher.over
			if press and over == "back":
				back()
		return
	over = stages.spot_at(p) if page == "stages" else spot_at(p)
	stages.over = over
	if leaving >= 0:
		return
	var n := over.get_slice(" ", 1).to_int()
	match over.get_slice(" ", 0):
		"stage":
			stages.at = n
			if press:
				accept()
		"cell":
			var same := at == n
			at = n
			if press and same:
				accept()
		"turn":
			if press:
				line = 0
				wear(outfit() + n)
		"chip":
			if press:
				line = 1
				dye(n + 1)
		"created":
			if press:
				line = 2
				spot = n
				if on_all():
					go_to("made")
				elif made_seen()[n] != made_at():
					dye(int(made()[made_seen()[n]].uid) + 10)
		"own":
			if n != own:
				own = n
				settle = 0.18
			if press:
				accept()
		"pick":
			if press:
				accept()
		"back":
			if press:
				back()


# ------------------------------------------------- the pictures of the outfits

func ask_looks() -> void:
	var p := who()
	var o := outfit()
	for k in p.outfits.size():          # each outfit in its first colour, the one worn in all of them
		ask(k, 1)
	for c in colours():
		ask(o, c + 1)
	for m: Dictionary in made():
		ask(o, int(m.uid) + 10, m.mark)


func look_name(k: int, colour: int, mark := "") -> String:
	var p := who()
	if colour >= 10 and mark.is_empty():
		for m: Dictionary in p.made:
			if int(m.uid) + 10 == colour:
				mark = m.mark
	return "%s-%s" % [p.id, ("%s|%s|%d|%s|%d" % [LOOKS, p.outfits[k].key, colour, mark, look]).md5_text().left(16)]


func look_of(k: int, colour: int) -> Texture2D:
	return looks.get(look_name(k, colour))


func ask(k: int, colour: int, mark := "") -> void:
	var n := look_name(k, colour, mark)
	if looks.has(n) or wanted.any(func(w: Array): return w[0] == n) or (shot.size() and shot[0] == n):
		return
	var file := dir.path_join("looks/%s.png" % n)
	if FileAccess.file_exists(file):
		var im := Image.load_from_file(file)
		if im:
			im.generate_mipmaps()
			looks[n] = ImageTexture.create_from_image(im)
			return
	wanted.append([n, int(who().who), k, colour])


## One picture every few frames: the game draws it in place of one of his
func mind_looks() -> void:
	turn_ += 1
	if lens_wait > 0:                   # copied by now: kept, here and in the game's folder
		lens_wait -= 1
		if lens_wait == 0:
			var im := lens.get_texture().get_image()
			lens_pic.texture = null
			im.convert(Image.FORMAT_RGBA8)
			im = im.get_region(Rect2i(0, 4, im.get_width(), im.get_height() - 6))      # the first row is a dark line across the game's picture
			im = only_him(im)
			DirAccess.make_dir_recursive_absolute(dir.path_join("looks"))
			im.save_png(dir.path_join("looks/%s.png" % shot[0]))
			im.generate_mipmaps()
			looks[shot[0]] = ImageTexture.create_from_image(im)
			shot = []
		return
	if shot.is_empty() and wanted.size() and turn_ % 3 == 0 and page != "roster" and live >= 1.0 and fresh == 0:
		shot = wanted.pop_front()
		game.set_sel(SHOT + 1, shot[1])
		game.set_sel(SHOT + 2, shot[2])
		game.set_sel(SHOT + 3, shot[3])
		game.set_sel(SHOT, 1)


## His picture cut to him. The game's has a dark line across at its edges, as
## thick as the window is large: with one left, he was a speck in his tile
func only_him(im: Image) -> Image:
	var w := im.get_width()
	var h := im.get_height()
	for i in 24:
		var y := i if i < 12 else h - 1 - (i - 12)
		var full := 0
		for k in 40:
			full += int(im.get_pixel((k * 2 + 1) * w / 80, y).a > 0.0)
		if full > 28:                   # no fighter is that wide
			im.fill_rect(Rect2i(0, y, w, 1), Color(0, 0, 0, 0))
	var all := im.get_used_rect()
	return im.get_region(all) if all.has_area() else im


## What the game drew this frame (main.gd): him, or one of the pictures
func take(picture_: Texture2D) -> void:
	var what: int = game.sel(DRAWN)
	if versus and people.size() and game.sel(DRAWN2) == int(across().who):
		hims[1 - side].take(game, 0, (1 - side) * 4)
	if what == 0:
		if game.sel(WHO_NOW) != shown_who:
			pass                        # still the one before: his pictures are loading
		elif fresh > 1:
			fresh -= 1
		else:
			fresh = 0
			if due:
				due = false
				keep_him()
			him.take(game, game.sel(AWAY), side * 4)
	elif what > 0 and shot.size():
		var h := 900.0
		lens.size = Vector2i(1440, 900)     # the whole of him, arms out
		lens_pic.size = Vector2(h * size.x / size.y, h)
		lens_pic.position = Vector2((1440 - lens_pic.size.x) / 2, 0)
		lens_pic.texture = picture_
		lens.render_target_update_mode = SubViewport.UPDATE_ONCE
		lens_wait = 2


# -------------------------------------------------------------------- him

func see_him(delta: float) -> void:
	var e: Camera3D = roof.eye
	for k in 2:
		var big := PAIR_SIZE if versus else 1.0
		hims[k].position = PAIR[k] if versus else SPOT
		hims[k].scale = Vector3.ONE * big
		shades[k].scale = Vector3.ONE * big
		var from: Vector3 = (e.global_position - hims[k].position) / big
		var to := from - e.global_transform.basis.z * 6.0
		var v := [from.x, from.y, from.z, to.x, to.y, to.z]
		for i in 6:
			game.set_sel((EYE2 if k else EYE) + i, roundi(v[i] * 1000))
	game.set_sel(FOV, roundi(e.fov * 100))
	if people.is_empty():
		return
	game.set_sel(OTHER, int(across().who) + 1 if versus and not first else 0)
	if leaving >= BACK_TO_MENU or game.sel(HERE) == 0:      # back to the menu: he burns away as the roof draws off
		live = move_toward(live, 0.0, delta * 3.0)
		gone = move_toward(gone, 0.0, delta * 3.0)
		other = move_toward(other, 0.0, delta * 3.0)
		show_him(e)
		return
	var w := int(who().who)
	rested = 0.0 if shown_who != w and rested < 0 else rested + delta
	if w != shown_who:
		if rested > 0.14 or first:
			due = not first
			shown_who = w
			game.set_sel(WHO, w)
			fresh = 3
			if first:
				game.set_sel(WALK, 1900)
				first = false
	if fresh == 0 and him.live.ready and shown_who == w and game.sel(DRAWN) >= 0:
		live = move_toward(live, 1.0, delta * 3.4)
	gone = move_toward(gone, 0.0, delta * 3.4)
	if versus and hims[1 - side].live.ready and game.sel(DRAWN2) == int(across().who):
		other = move_toward(other, 1.0, delta * 2.2)
	show_him(e)


func show_him(e: Camera3D) -> void:
	him.live.shown = live
	him.past.shown = gone
	hims[1 - side].live.shown = other if versus else 0.0
	for i in 2:
		hims[i].see(e, roof.clock)
		var here := i == side
		shades[i].visible = here or versus
		shades[i].position = hims[i].position + Vector3(game.sel(AWAY) / 1000.0 * hims[i].scale.x if here else 0.0, 0.02, 0)
		shades[i].material_override.set_shader_parameter("shown", maxf(live, gone) if here else other)


var was_at := -1
var stage := -1                         # the level chosen, for the fight

func tick(delta: float) -> void:
	clock += delta
	if at != was_at:
		was_at = at
		rested = 0.0
	come = move_toward(come, 1.0 if leaving < 0 else 0.0, delta * 1.9)
	turned = move_toward(turned, 0.0 if page == "roster" else 1.0, delta * 4.2)
	slip = lerpf(slip, top, 1 - exp(-delta * 16))
	if page == "made" and settle > 0 and live >= 1.0:       # he puts on the one under the cursor
		settle -= delta
		if settle <= 0 and own < made().size() and int(made()[own].uid) + 10 != palette():
			dye(int(made()[own].uid) + 10)
	opened = move_toward(opened, 1.0 if page == "made" else 0.0, delta * 5.5)
	if not people.is_empty():
		slide = lerpf(slide, outfit(), 1 - exp(-delta * 13))
	see_him(delta)
	mind_looks()
	stages.pad = pad
	stages.pad_style = pad_style
	stages.pad_auto = pad_auto
	stages.spanish = spanish
	stages.going = maxf(leaving, 0.0) if page == "stages" and leaving < BACK_TO_MENU else 0.0
	stages.tick(delta)
	finisher.pad = pad
	finisher.pad_style = pad_style
	finisher.pad_auto = pad_auto
	finisher.spanish = spanish
	finisher.up = page == "finisher" and leaving < BACK_TO_MENU
	finisher.tick(delta)
	if again:
		mind_again()
	if page == "clash" and leaving < 0:
		var was := faced
		faced += delta
		if was < 0.15 and faced >= 0.15:
			game.set_sel(VOICE, 2)
		if was < 0.75 and faced >= 0.75:
			game.set_sel(VOICE, 3)
		if faced > CLASH:
			leaving = 0.0
	if leaving >= 0:
		leaving += delta
		if leaving > 0.55 and not Input.is_anything_pressed() and leaving < 90:
			leaving = 100.0
			again = 1 if mode == TRAINER else 0
			places[side] = at
			game.set_sel(CONFIRM, stage + 1 if versus else 1)
			chosen.emit()
	queue_redraw()


## Back from the finisher's fight: the game hears of the two again, one after the other
func mind_again() -> void:
	if again == 2 and game.sel(DRAWN) == 0 and game.sel(WHO_NOW) == int(who().who):
		again = 3
		turn_to(1)
		to_finisher()
	elif again == 3 and live >= 1.0:
		again = 0


# ------------------------------------------------------------------- draw

func _draw() -> void:
	if people.is_empty():
		return
	var u := minf(size.y / 1080.0, size.x / 1840.0)
	spots = []
	var a := smoothstep(0.15, 0.9, come)
	var right := size.x - 74 * u
	var box := BOX2 if versus else Vector2(CELL, CELL * TALL)
	var gap := GAP2 if versus else GAP
	var wide: float = (rows_().max() * (box.x + gap) - gap) * u
	var mid := size.x / 2 if versus else right - wide / 2
	var r := smoothstep(0.0, 1.0, turned)
	var mid2 := size.x / 2 if versus else right - COLUMN / 2 * u    # the looks take half as much: he and the roof stay in sight
	if page == "clash" or page == "finisher":
		draw_two(a, u)
	else:
		if versus:
			draw_dark2(a, u, lerpf(wide, COLUMN * u, r))
		else:
			draw_dark(a * (1 - 0.35 * r), lerpf(mid - wide * 0.62, mid2 - COLUMN * 0.60 * u, r))
		draw_head(lerpf(mid, mid2, r), lerpf(wide, COLUMN * u, r), a, u)
		if r < 1:
			draw_roster(mid, a * (1 - r), u, r, box, gap)
		if r > 0:
			draw_looks(mid2, a * r * (1 - smoothstep(0.0, 0.7, opened)), u, r)
		if versus:
			draw_two(a, u)
		else:
			draw_name(a, u)
		if opened > 0:
			draw_made(mid2, smoothstep(0.0, 1.0, opened) * a, u)
		draw_foot(a, u)
	if leaving >= 0 and leaving < BACK_TO_MENU:     # to the tower; back to the menu only the roof draws away
		draw_rect(Rect2(Vector2.ZERO, size), Color(0, 0, 0, smoothstep(0.1, 0.5, leaving)))


## The roof goes darker behind the frames, never behind him
func draw_dark(a: float, x: float) -> void:
	var c := Color(0.02, 0.006, 0.008, 0.52 * a)
	draw_polygon([Vector2(x - size.x * 0.12, 0), Vector2(x + size.x * 0.10, 0), Vector2(x + size.x * 0.10, size.y), Vector2(x - size.x * 0.12, size.y)],
			[fade(c, 0), c, c, fade(c, 0)])
	draw_rect(Rect2(x + size.x * 0.10, 0, size.x, size.y), c)


## With two, only behind what is between them, out into the roof at its sides
func draw_dark2(a: float, u: float, wide: float) -> void:
	var c := Color(0.02, 0.006, 0.008, 0.60 * a)
	var x := size.x / 2
	var h := wide * 0.5 + 26 * u
	var far := h + 150 * u
	for s: float in [-1.0, 1.0]:
		draw_polygon([Vector2(x, 0), Vector2(x + s * h, 0), Vector2(x + s * h, size.y), Vector2(x, size.y)], [c, c, c, c])
		draw_polygon([Vector2(x + s * h, 0), Vector2(x + s * far, 0), Vector2(x + s * far, size.y), Vector2(x + s * h, size.y)], [c, fade(c, 0), fade(c, 0), c])


## The two of VERSUS, each with his name under him; face to face, the VS between
func draw_two(a: float, u: float) -> void:
	var clash := page == "clash"
	var e := smoothstep(0.0, 0.45, faced) if clash else 0.0
	for s in 2:
		var mine := s == side
		var p: Dictionary = who() if mine else across()
		var k := a if mine or clash or page == "finisher" else a * (1.0 if one.size() else 0.45)
		var away := 0.0 if not clash else (1 - e) * 260 * u
		name_plate(p.name, s == 1, k, u, lerpf(1.0, 1.25, e), away, words.one if s == 0 else "CPU" if machine() else words.two, mine and not clash and page != "finisher")
	if not clash:
		return
	var c := Vector2(size.x / 2, size.y * 0.46)
	var hit := smoothstep(0.55, 0.78, faced)
	if hit <= 0:
		return
	var big := lerpf(560.0, 250.0, hit) * u
	var flash := 1.0 - smoothstep(0.78, 1.25, faced)
	for i in 6:                         # the blow's light, gone in half a second
		draw_circle(c, (90 + i * 75) * u, Color(1.0, 0.30, 0.07, 0.10 * flash * a), true, -1, true)
	say("VS", Vector2(c.x + 6 * u, c.y - big / 2 + 8 * u), big, Color(0, 0, 0, 0.7 * a * hit), Color(0, 0, 0, 0.7 * a * hit), 1, 0.06)
	say("VS", c - Vector2(0, big / 2), big, fade(Color(1.0, 0.90, 0.62), a * hit), fade(Color(0.66, 0.20, 0.05), a * hit), 1, 0.06)
	var out := smoothstep(0.78, 1.2, faced)
	if out <= 0:
		return
	for s: float in [-1.0, 1.0]:
		draw_polygon([c + Vector2(0, big * 0.5 + 44 * u), c + Vector2(s * 420 * u * out, big * 0.5 + 46 * u), c + Vector2(0, big * 0.5 + 48 * u)], [Color(GOLD, a * out), Color(GOLD, 0), Color(GOLD, a * out)])
	say(stages.name_of(stage), c + Vector2(0, big * 0.5 + 66 * u), 34 * u, fade(BONE_TOP, a * out), fade(BONE_LOW, a * out), 1, 0.12)


## A name at the foot of his side, on a strip of blood that goes out towards the middle
func name_plate(n: String, right: bool, a: float, u: float, k: float, away: float, tag: String, turn: bool) -> void:
	var h := 54 * u * k
	h *= minf(1.0, 360 * u * k / width(n, h))
	var tall := 74 * u * k
	var y := 906 * u - (tall - 74 * u)
	var far := (74 + 430 * k) * u
	var s := -1.0 if right else 1.0
	var x := (size.x + away) if right else -away
	var pts := [Vector2(x, y), Vector2(x + s * far, y), Vector2(x + s * (far - 24 * u), y + tall), Vector2(x, y + tall)]
	draw_polygon(pts, [Color(0.02, 0.01, 0.012, 0.92 * a), Color(BLOOD, 0.0), Color(BLOOD, 0.0), Color(0.02, 0.01, 0.012, 0.92 * a)])
	var lit := 0.85 if turn else 0.5
	draw_polygon(pts, [Color(BLOOD, lit * a), Color(BLOOD, 0.0), Color(BLOOD, 0.0), Color(BLOOD.darkened(0.6), lit * a)])
	for l: float in [0.0, tall]:
		draw_polygon([Vector2(x, y + l - u), Vector2(x + s * far, y + l), Vector2(x, y + l + u)], [Color(GOLD, 0.9 * a), Color(GOLD, 0), Color(GOLD, 0.9 * a)])
	say(n, Vector2(x + s * 60 * u, y + (tall - h) / 2), h, fade(BONE_TOP, a), fade(Color(0.80, 0.70, 0.56), a), 2 if right else 0)
	say(tag, Vector2(x + s * 60 * u, y - 36 * u), 26 * u, fade(EMBER if turn else BONE_LOW, a), fade(GOLD if turn else BONE_LOW, a), 2 if right else 0, 0.12)
	if turn:                            # what he wears
		say(worn_name(), Vector2(x + s * 60 * u, y + tall + 14 * u), 24 * u, fade(Color(1.0, 0.90, 0.66), a), fade(EMBER, a), 2 if right else 0, 0.10)


func plane(p: Array, a: Color, b: Color) -> void:   # the first half of its points in one tone, the rest in the other
	var cs := PackedColorArray()
	for i in p.size():
		cs.append(a if i < p.size() / 2 else b)
	canvas.draw_polygon(PackedVector2Array(p), cs)


## The title and, under it, the bar: steel, a blade at each end, the dragon in
## its ring at the middle
func draw_head(mid: float, wide: float, a: float, u: float) -> void:
	var t: String = words.outfits if page != "roster" else words.rival if side and machine() else [words.first, words.second][side] if mode == DUEL else words.rival if side else words.title
	var drop := (1 - smoothstep(0.0, 1.0, come)) * -60 * u
	say(t, Vector2(mid, 28 * u + drop), 50 * u, fade(Color(1.0, 0.86, 0.52), a), fade(Color(0.72, 0.43, 0.12), a), 1, 0.14)
	var y := 154 * u + drop
	var grown := smoothstep(0.1, 1.0, come)
	for s: float in [-1.0, 1.0]:
		var far := mid + s * wide * 0.5 * grown
		var near := mid + s * 58 * u
		plane([Vector2(near, y - 7 * u), Vector2(far, y - 5 * u), Vector2(far, y), Vector2(near, y)], Color(0.88, 0.85, 0.80, a), Color(0.42, 0.39, 0.37, a))
		plane([Vector2(near, y), Vector2(far, y), Vector2(far, y + 5 * u), Vector2(near, y + 7 * u)], Color(0.30, 0.27, 0.26, a), Color(0.10, 0.08, 0.08, a))
		draw_line(Vector2(near, y), Vector2(far, y), Color(GOLD, 0.85 * a), 1.6 * u, true)
		# the blade: it leaves the bar, curves down and ends in a point
		var top := PackedVector2Array()
		var low := PackedVector2Array()
		for i in 13:
			var k := i / 12.0
			var c := Vector2(far - s * 26 * u + s * (58 * sin(k * 1.75)) * u, y - 20 * u + 74 * k * k * u - 6 * sin(k * PI) * u)
			var w := 15 * (1 - k) * (0.55 + 0.9 * sin(minf(k * 2.4, 1.0) * PI * 0.5)) * u
			top.append(c + Vector2(s * w * 0.75, -w * 0.5))
			low.append(c - Vector2(s * w * 0.75, -w * 0.5))
		for i in 12:
			plane([top[i], top[i + 1], low[i + 1], low[i]], Color(0.93, 0.90, 0.85, a), Color(0.26, 0.22, 0.21, a))
	var c0 := Vector2(mid, y)
	for i in 2:                         # two points of steel beside the ring
		var s := 1.0 if i else -1.0
		plane([c0 + Vector2(s * 104, 0) * u, c0 + Vector2(s * 44, -21) * u, c0 + Vector2(s * 44, 0) * u, c0 + Vector2(s * 44, 0) * u], Color(0.92, 0.89, 0.83, a), Color(0.55, 0.50, 0.46, a))
		plane([c0 + Vector2(s * 104, 0) * u, c0 + Vector2(s * 44, 21) * u, c0 + Vector2(s * 44, 0) * u, c0 + Vector2(s * 44, 0) * u], Color(0.34, 0.29, 0.27, a), Color(0.16, 0.13, 0.12, a))
	draw_circle(c0, 53 * u, Color(0, 0, 0, 0.55 * a), true, -1, true)
	draw_circle(c0, 48 * u, Color(0.13, 0.035, 0.03, a), true, -1, true)
	picture("emblem", Rect2(c0 - Vector2(43, 43) * u, Vector2(86, 86) * u), Color(1.0, 0.80, 0.50, a))
	draw_arc(c0, 48 * u, 0, TAU, 64, Color(0.24, 0.19, 0.17, a), 7 * u, true)
	draw_arc(c0, 49.5 * u, PI * 1.02, PI * 1.98, 40, Color(0.93, 0.89, 0.83, a), 3 * u, true)
	draw_arc(c0, 44.5 * u, 0, TAU, 64, Color(GOLD, 0.8 * a), 1.5 * u, true)


func frame_on(c: Control, r: Rect2, thick: float, a: float, lit: float) -> void:    # for the stages: the same steel
	canvas = c
	frame(r, thick, a, lit)
	canvas = self


func frame(r: Rect2, thick: float, a: float, lit := 0.0) -> void:
	if lit > 0:
		for i in 5:
			canvas.draw_rect(r.grow(thick * (0.6 + i * 0.9)), Color(1.0, 0.36, 0.08, 0.20 * lit * a * (1 - i / 5.0)), false, thick * 1.1)
	canvas.draw_rect(r.grow(thick * 0.2), Color(0, 0, 0, 0.8 * a), false, thick * 0.6)
	var i_ := r.grow(-thick)
	var hi := Color(0.86, 0.84, 0.80).lerp(Color(1.0, 0.86, 0.50), lit)
	var lo := Color(0.33, 0.31, 0.30).lerp(Color(0.52, 0.25, 0.05), lit)
	var tl := r.position
	var tr := Vector2(r.end.x, r.position.y)
	var br := r.end
	var bl := Vector2(r.position.x, r.end.y)
	var jl := i_.position
	var jr := Vector2(i_.end.x, i_.position.y)
	var kr := i_.end
	var kl := Vector2(i_.position.x, i_.end.y)
	plane([tl, tr, jr, jl], fade(hi, a), fade(hi.darkened(0.22), a))
	plane([bl, tl, jl, kl], fade(hi.darkened(0.12), a), fade(hi.darkened(0.35), a))
	plane([tr, br, kr, jr], fade(lo.lightened(0.18), a), fade(lo, a))
	plane([br, bl, kl, kr], fade(lo, a), fade(lo.darkened(0.35), a))
	canvas.draw_rect(i_, Color(0, 0, 0, 0.9 * a), false, maxf(1.0, thick * 0.3))


func fill(t: Texture2D, r: Rect2, c: Color, high := 0.0) -> void:    # the picture's middle, no stretching
	var s := t.get_size()
	var k := minf(s.x / r.size.x, s.y / r.size.y)
	var part := r.size * k
	draw_texture_rect_region(t, r, Rect2(Vector2((s.x - part.x) / 2, (s.y - part.y) * high), part), c)


func draw_roster(mid: float, a: float, u: float, r: float, cell: Vector2, gap: float) -> void:
	var beat := 0.75 + 0.25 * sin(clock * 5.0)
	var last := Callable()
	for i in people.size():
		var c := cell_place(i)
		var n: int = rows_()[c.y]
		var s := cell * u
		var wait := smoothstep(0.0, 1.0, clampf(come * 2.6 - 0.35 - c.y * 0.22 - absf(c.x - (n - 1) * 0.5) * 0.05, 0, 1))
		var p := Vector2(mid + (c.x - (n - 1) * 0.5) * (cell.x + gap) * u, ((226 if versus else 234) + cell.y / 2 + c.y * (cell.y + gap)) * u - (1 - wait) * 34 * u + r * 26 * u)
		var on := i == at
		var box := Rect2(p - s / 2, s)
		var paint := func(box_: Rect2):
			var k := a * wait
			draw_rect(box_, Color(0.05, 0.02, 0.02, k))
			var f: Texture2D = faces.get(people[i].face)
			if f:
				fill(f, box_.grow(-3 * u), Color(1, 1, 1, k) if on else Color(0.72, 0.68, 0.68, k))
			else:                       # nobody made his portrait: his name, then
				say(people[i].name.left(6), box_.get_center() - Vector2(0, 9 * u), 18 * u, fade(BONE_LOW, k), fade(BONE_LOW, k), 1)
			frame(box_, 4.5 * u, k, beat if on else 0.0)
			if one.size() and i == one.at:     # the player's own
				var t := Rect2(box_.position + Vector2(4, 4) * u, Vector2(38, 28) * u)
				draw_rect(t, Color(BLOOD, k))
				say(words.one, t.get_center() - Vector2(0, 8 * u), 16 * u, fade(EMBER, k), fade(GOLD, k), 1)
		if on:
			last = paint.bind(box.grow(9 * u))
		else:
			paint.call(box)
		if page == "roster" and leaving < 0:
			spots.append([box.grow(gap / 2 * u), "cell %d" % i])
	if last.is_valid():
		last.call()


## His name at the foot, on a strip of blood that goes out into the dark
func draw_name(a: float, u: float) -> void:
	var p := who()
	var y := 892 * u
	var n: String = p.name
	var h := minf(68.0, 68.0 * 600 * u / width(n, 68 * u)) * u
	var w := maxf(width(n, h) + 150 * u, 520 * u)
	var x := 74 * u
	var lean := 26 * u
	draw_polygon([Vector2(0, y), Vector2(x + w, y), Vector2(x + w - lean, y + 92 * u), Vector2(0, y + 92 * u)],
			[Color(0.02, 0.01, 0.012, 0.92 * a), Color(BLOOD, 0.0), Color(BLOOD, 0.0), Color(0.02, 0.01, 0.012, 0.92 * a)])
	draw_polygon([Vector2(0, y), Vector2(x + w, y), Vector2(x + w - lean, y + 92 * u), Vector2(0, y + 92 * u)],
			[Color(BLOOD, 0.75 * a), Color(BLOOD, 0.0), Color(BLOOD, 0.0), Color(BLOOD.darkened(0.6), 0.75 * a)])
	for k: float in [0.0, 92.0]:
		draw_polygon([Vector2(0, y + k * u - u), Vector2(x + w, y + k * u - u), Vector2(x + w, y + k * u + u), Vector2(0, y + k * u + u)],
				[Color(GOLD, 0.9 * a), Color(GOLD, 0), Color(GOLD, 0), Color(GOLD, 0.9 * a)])
	draw_set_transform_matrix(Transform2D(Vector2(1, 0), Vector2(-0.16, 1), Vector2(x + 12 * u, y + 46 * u - h / 2)))    # leaning, as the arcade's
	say(n, Vector2.ZERO, h, fade(BONE_TOP, a), fade(Color(0.80, 0.70, 0.56), a))
	draw_set_transform(Vector2.ZERO)
	if turned < 1:                      # the outfits say it themselves
		a *= 1 - turned
		var dark := width(worn_name(), 26 * u, 0.12) + 170 * u
		draw_polygon([Vector2(0, y + 94 * u), Vector2(x + dark, y + 94 * u), Vector2(x + dark - 30 * u, y + 146 * u), Vector2(0, y + 146 * u)],
				[Color(0, 0, 0, 0.80 * a), Color(0, 0, 0, 0), Color(0, 0, 0, 0), Color(0, 0, 0, 0.80 * a)])
		say(worn_name(), Vector2(x + 2 * u, y + 106 * u), 26 * u, fade(Color(1.0, 0.90, 0.66), a), fade(EMBER, a), 0, 0.12)


func worn_name() -> String:
	var p := who()
	var o: String = p.outfits[outfit()].name
	var c: String = words.colour % palette()
	if palette() >= 10:
		for m: Dictionary in p.made:
			if int(m.uid) + 10 == palette():
				c = m.name
	return "%s   %s" % [o if o else words.original, c]


func draw_look(r: Rect2, k: int, colour: int, a: float, dim: float, face := false) -> void:
	# a lit wall behind him: what he wears is dark more often than not
	var hi := Color(0.24 * dim, 0.045 * dim, 0.04 * dim, a)
	var lo := Color(0.50 * dim, 0.10 * dim, 0.07 * dim, a)
	draw_polygon([r.position, Vector2(r.end.x, r.position.y), r.end, Vector2(r.position.x, r.end.y)], [hi, hi, lo, lo])
	var t := look_of(k, colour)
	if t == null:                       # on its way
		var c := r.get_center()
		var s := minf(r.size.x, r.size.y) * 0.17
		draw_arc(c, s, clock * 4, clock * 4 + 4.2, 32, Color(GOLD, 0.7 * a), s * 0.12, true)
		return
	var b := body_of(look_name(k, colour), t)
	var h: float = b[0].size.y * 0.50
	if not face:                        # the whole of him, arms out and all
		h = maxf(b[0].size.y * 1.16, b[0].size.x * 0.96 * r.size.y / r.size.x)
	var w := h * r.size.x / r.size.y
	var part := Rect2(b[1] - w / 2, b[0].position.y - h * 0.07, w, h)
	if not face:
		part.position = b[0].get_center() - part.size / 2
		part.position.y = b[0].end.y - h * 0.90
	# only what the picture has: past its edge the last of it would be drawn out in a line
	var has := part.intersection(Rect2(Vector2.ZERO, t.get_size()))
	var k_ := r.size.x / w
	draw_texture_rect_region(t, Rect2(r.position + (has.position - part.position) * k_, has.size * k_), has, Color(dim, dim, dim, a))


## Where he is in his picture, and the middle of his head: the poses differ
var bodies := {}

func body_of(n: String, t: Texture2D) -> Array:
	if not bodies.has(n):
		var im := t.get_image()
		var all := im.get_used_rect()
		if all.size.y < 20:
			all = Rect2i(0, 0, im.get_width(), im.get_height())
		var top := im.get_region(Rect2i(all.position, Vector2i(all.size.x, maxi(int(all.size.y * 0.13), 1)))).get_used_rect()
		bodies[n] = [Rect2(all), all.position.x + top.get_center().x]
	return bodies[n]


## A category: its name, a thread of gold after it, and how many there are
func heading(t: String, x: float, y: float, w: float, on: bool, a: float, u: float, count := "") -> void:
	var h := 28 * u
	var tw := say(t, Vector2(x, y), h, fade(EMBER if on else BONE_TOP, a), fade(GOLD if on else BONE_LOW, a), 0, 0.12)
	var end := x + w
	if count:
		end -= width(count, 24 * u, 0.12)
		say(count, Vector2(end, y + 2 * u), 24 * u, fade(EMBER if on else BONE_LOW, a), fade(GOLD if on else BONE_LOW, a), 0, 0.12)
		end -= 16 * u
	var l := y + h * 0.55
	draw_polygon([Vector2(x + tw + 18 * u, l - u), Vector2(end, l - u), Vector2(end, l + u), Vector2(x + tw + 18 * u, l + u)],
			[Color(GOLD, (0.9 if on else 0.45) * a), Color(GOLD, 0.12 * a), Color(GOLD, 0.12 * a), Color(GOLD, (0.9 if on else 0.45) * a)])


## His outfits, his colours and the palettes made for him, one under another in
## a narrow column with nothing behind it: he wears on the roof what is chosen
## here, so the outfit is only its name between two arrows
const COLUMN := 500.0
const TILES := 12.0
const TILE := Vector2((COLUMN - TILES * 2) / 3, 134)

func draw_looks(mid: float, a: float, u: float, r: float) -> void:
	var p := who()
	var n: int = p.outfits.size()
	var w := COLUMN * u
	var x := mid - w / 2 + (1 - r) * 40 * u
	var y := 226 * u
	var here_ := page == "looks" and leaving < 0

	if n > 1:
		heading(words.outfit, x, y, w, line == 0, a, u, words.of % [outfit() + 1, n])
		var bar := Rect2(x, y + 46 * u, w, 58 * u)
		var on := line == 0
		var c0 := Color(0.34, 0.05, 0.035, 0.85 * a) if on else Color(0.05, 0.02, 0.022, 0.62 * a)
		draw_polygon([bar.position, Vector2(bar.end.x, bar.position.y), bar.end, Vector2(bar.position.x, bar.end.y)], [c0, c0, c0.darkened(0.45), c0.darkened(0.45)])
		frame(bar, 3 * u, a, 1.0 if on else 0.0)
		var name_: String = p.outfits[outfit()].name
		name_ = name_ if name_ else words.original
		var h := minf(28.0, 28.0 * (COLUMN - 130) * u / width(name_, 28 * u)) * u
		var off := (slide - outfit()) * 60 * u      # it comes in from its side
		var k := a * clampf(1 - absf(slide - outfit()) * 1.4, 0, 1)
		say(name_, Vector2(bar.get_center().x - off, bar.get_center().y - h / 2), h, fade(EMBER if on else BONE_TOP, k), fade(GOLD if on else BONE_LOW, k), 1)
		for s: float in [-1.0, 1.0]:
			var c := Vector2(bar.get_center().x + s * (w / 2 - 30 * u), bar.get_center().y)
			draw_colored_polygon([c + Vector2(s * 9, 0) * u, c + Vector2(-s * 7, -11) * u, c + Vector2(-s * 7, 11) * u], fade(EMBER, a * (1.0 if on else 0.5)))
			if here_:
				spots.append([Rect2(bar.position.x if s < 0 else bar.get_center().x, bar.position.y, w / 2, bar.size.y), "turn %d" % int(s)])
		y += (46 + 58 + 26) * u

	heading(words.colours, x, y, w, line == 1, a, u, words.colour % palette() if chip_at() >= 0 else "")
	for i in mini(colours(), 6):
		face(slot(x, y, i, u), i + 1, i == chip_at(), line == 1, a, u, "chip %d" % i)

	y += (46 + ceili(mini(colours(), 6) / 3.0) * (TILE.y + TILES) + 16) * u
	var l := made()
	var m := made_at()
	if l.is_empty():
		say(words.none, Vector2(x, y), 21 * u, fade(BONE_LOW, 0.75 * a), fade(BONE_LOW, 0.75 * a), 0, 0.12)
		return
	heading(words.created, x, y, w, line == 2, a, u, l[m].name if m >= 0 else words.all % l.size() if l.size() > 3 else "")
	var seen := made_seen()
	for i in 3:
		if i < seen.size():
			face(slot(x, y, i, u), int(l[seen[i]].uid) + 10, seen[i] == m, line == 2 and spot == i, a, u, "created %d" % i)
		elif l.size() > 3:              # the way to all of them
			var q := slot(x, y, i, u)
			var on := on_all()
			draw_rect(q, Color(0.30, 0.05, 0.04, 0.80 * a) if on else Color(0.10, 0.025, 0.025, 0.70 * a))
			for k in 6:                 # a grid, as the window it opens
				draw_rect(Rect2(q.get_center() + Vector2(-37 + (k % 3) * 27, -48 + (k / 3) * 27) * u, Vector2(21, 21) * u), fade(EMBER if on else BONE_LOW, a), false, 2.0 * u)
			var h_ := minf(23.0, 23.0 * (q.size.x - 20 * u) / width(words.open, 23 * u)) * u
			say(words.open, Vector2(q.get_center().x, q.end.y - 46 * u), h_, fade(EMBER if on else BONE_TOP, a), fade(GOLD if on else BONE_LOW, a), 1)
			frame(q, 4 * u, a, 1.0 if on else 0.0)
			if here_:
				spots.append([q, "created %d" % i])


func slot(x: float, y: float, i: int, u: float) -> Rect2:
	return Rect2(Vector2(x + (i % 3) * (TILE.x + TILES) * u, y + (46 + (i / 3) * (TILE.y + TILES)) * u), TILE * u)


## A small picture: him in that colour, down to his belt
func face(box: Rect2, colour: int, on: bool, lit: bool, a: float, u: float, what: String) -> void:
	draw_look(box, outfit(), colour, a, 1.2 if on else 0.72, true)
	frame(box, 4 * u, a, 1.0 if on and lit else 0.0)
	if on:
		tick_mark(Vector2(box.end.x - 22 * u, box.position.y + 22 * u), a, u)
	if page == "looks" and leaving < 0:
		spots.append([box, what])


## The one he wears: the cursor's frame says where the cursor is, and only that
func tick_mark(c: Vector2, a: float, u: float) -> void:
	draw_circle(c, 14 * u, Color(0.03, 0.015, 0.015, a), true, -1, true)
	draw_polyline([c + Vector2(-7, 0) * u, c + Vector2(-2, 6) * u, c + Vector2(8, -6) * u], fade(EMBER, a), 3.4 * u, true)


## The window on top: every palette made for that outfit, on him
func draw_made(mid: float, a: float, u: float) -> void:
	spots = []
	var l := made()
	var w := COLUMN * u
	var x := mid - w / 2 + (1 - a) * 40 * u
	var y := 226 * u
	var gap := 14 * u
	var cell := Vector2((w - gap * (COLUMNS - 1)) / COLUMNS, 150 * u)
	var step_ := cell.y + 48 * u
	var plate := Rect2(x - 34 * u, y - 24 * u, w + 68 * u, 62 * u + step_ * SEEN_ROWS + 24 * u)
	heading(words.made, x, y, w, true, a, u, words.of % [own + 1, l.size()])
	var first := y + 62 * u
	for i in l.size():
		var row_ := i / COLUMNS - slip
		var seen: float = clampf(1 + row_ * 2, 0, 1) * clampf((SEEN_ROWS - 1 - row_) * 2 + 1, 0, 1)
		if seen <= 0:
			continue
		var k := a * seen
		var r := Rect2(Vector2(x + (i % COLUMNS) * (cell.x + gap), first + row_ * step_), cell)
		var on := i == own
		draw_look(r, outfit(), int(l[i].uid) + 10, k, 1.1 if on else 0.75, true)
		frame(r, 5 * u, k, 1.0 if on else 0.0)
		var n: String = l[i].name
		var t := minf(23.0, 23.0 * cell.x / width(n, 23 * u)) * u
		var worn := int(l[i].uid) + 10 == before
		say(n, Vector2(r.get_center().x, r.end.y + 12 * u), t, fade(EMBER if on or worn else BONE_TOP, k), fade(GOLD if on or worn else BONE_LOW, k), 1)
		if worn:                        # the one he came in with
			tick_mark(Vector2(r.end.x - 22 * u, r.position.y + 22 * u), k, u)
		if page == "made" and seen > 0.9:
			spots.append([r.grow_individual(0, 0, 0, 40 * u), "own %d" % i])
	var rows := ceili(l.size() / float(COLUMNS))
	if rows > SEEN_ROWS:                # where in the list this is
		var bar := Rect2(plate.end.x - 22 * u, first, 5 * u, step_ * SEEN_ROWS - 48 * u)
		draw_rect(bar, Color(0, 0, 0, 0.6 * a))
		draw_rect(Rect2(bar.position.x, bar.position.y + bar.size.y * slip / rows, bar.size.x, bar.size.y * SEEN_ROWS / rows), fade(EMBER, a))


func draw_foot(a: float, u: float) -> void:
	var foot := 70 * u
	draw_polygon([Vector2(0, size.y - foot * 1.7), Vector2(size.x, size.y - foot * 1.7), Vector2(size.x, size.y), Vector2(0, size.y)],
			[Color(0, 0, 0, 0), Color(0, 0, 0, 0), Color(0, 0, 0, 0.72 * a), Color(0, 0, 0, 0.72 * a)])
	var x := size.x - 74 * u
	var all := ["back", "pick"] if page != "looks" else ["back", "pick", "roam"]
	if versus:                          # between the two names
		var w := -40 * u
		for what: String in all:
			w += foot_width(what, u) + 40 * u
		x = size.x / 2 + w / 2
	for what: String in all:
		var h := 34 * u
		var t := foot_text(what)
		var kw := h if pad or what == "roam" else width(cap(what), h * 0.42) + h * 0.55
		var w := kw + 14 * u + width(t, 26 * u)
		var p := Vector2(x - w, size.y - 62 * u)
		var lit := over == what
		key(what, p, h)
		say(t, p + Vector2(kw + 14 * u, 4 * u), 26 * u, fade(EMBER if lit else BONE_TOP, a), fade(GOLD if lit else BONE_LOW, a))
		if what != "roam" and leaving < 0:
			spots.append([Rect2(p - Vector2(8, 10) * u, Vector2(w + 16 * u, h + 20 * u)), what])
		x -= w + 40 * u


func foot_text(what: String) -> String:
	if what == "pick" and page == "looks":
		return words.open if on_all() else words.next if versus else words.fight
	return words[what]


func foot_width(what: String, u: float) -> float:
	var h := 34 * u
	return (h if pad or what == "roam" else width(cap(what), h * 0.42) + h * 0.55) + 14 * u + width(foot_text(what), 26 * u)
