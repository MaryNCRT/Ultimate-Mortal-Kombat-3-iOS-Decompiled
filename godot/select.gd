extends "res://letters.gd"
## The character select of the Godot version, over THE ROOFTOP in 3D (menu.gd
## shows it as one more of its pages). The roster is an inverted pyramid of
## steel frames under a barred crest; the fighter under the cursor walks in and
## stands on the roof, drawn by the game itself (src/runtime/godot_select.h) and
## laid over it here. Choosing one opens his outfits: cards with his own model,
## his colours under them, and the palettes made for him in a window on top.
##
## For VERSUS it is gone through twice, first the player's fighter and then the
## rival's, and the stage comes after them (stages.gd).

signal left                             # back to the menu
signal chosen                           # to the tower

enum {WHO, OUTFIT, PALETTE, CONFIRM, BACK, WALK, VOICE, EYE = 8, FOV = 14, SHOT = 16, SIDE = 20}   # godot_select.h
enum {HERE, DRAWN, WALKING, OUTFIT_NOW, PALETTE_NOW, AWAY, WHO_NOW, VERSUS}
const Stages := preload("res://stages.gd")
const TEXT := {
	"es": {"title": "Elige tu luchador", "rival": "Elige a tu rival", "next": "Listo", "one": "J1", "outfits": "Elige su aspecto", "made": "Paletas creadas", "back": "Volver", "pick": "Seleccionar", "fight": "Pelear",
		"roam": "Moverse", "original": "Original", "colour": "Color %d", "outfit": "Aspecto", "colours": "Paleta de color", "created": "Creadas", "open": "Ver todas", "all": "%d en total", "of": "%d de %d", "none": "Todavía no hay ninguna para este aspecto."},
	"en": {"title": "Choose your fighter", "rival": "Choose your rival", "next": "Ready", "one": "P1", "outfits": "Choose the look", "made": "Created palettes", "back": "Back", "pick": "Select", "fight": "Fight",
		"roam": "Move", "original": "Original", "colour": "Colour %d", "outfit": "Look", "colours": "Colour palette", "created": "Created", "open": "See all", "all": "%d in all", "of": "%d of %d", "none": "None made for this look yet."},
}
const ROWS := [8, 9, 8]
const TALL := 1.5                       # how high a portrait is by its width
const CELL := 112.0
const GAP := 11.0
const SPOT := Vector3(1.62, 0.0, 0.7)   # where he stands on the roof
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
var page := "roster"                    # "roster", "looks", "made", "stages"
var versus := false                     # two are chosen, and the stage
var side := 0                           # whose turn it is: 0 the player, 1 the rival
var places := [0, 1]                    # where each one's cursor was left
var one := {}                           # the player's, once chosen
var stages: Control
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
var shade: MeshInstance3D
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


func _ready() -> void:
	set_anchors_and_offsets_preset(PRESET_FULL_RECT)
	mouse_filter = MOUSE_FILTER_IGNORE
	texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR_WITH_MIPMAPS
	lens = port_()
	lens_pic = lens.get_child(0)
	him = load("res://fighter.gd").new()
	him.roof = roof
	roof.add_child(him)
	shade = MeshInstance3D.new()
	var q := PlaneMesh.new()
	q.size = Vector2(1.7, 1.05)
	shade.mesh = q
	var s := Shader.new()
	s.code = SHADE
	var m := ShaderMaterial.new()
	m.shader = s
	m.render_priority = 20
	shade.material_override = m
	shade.visible = false
	roof.add_child(shade)


	stages = Stages.new()
	stages.game = game
	stages.dir = dir
	stages.pictures = pictures
	stages.glyphs = glyphs
	stages.frame = frame_on
	add_child(stages)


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
	shade.visible = true
	versus = game.sel(VERSUS) == 1
	side = 0
	one = {}
	stages.rest()
	game.set_sel(SIDE, 0)
	if versus:
		stages.prepare()
	read_people()
	if not said:                        # who it opens on: his favourite; then, the last one
		said = true
		for i in people.size():
			if people[i].id == favourite:
				at = i
	load_faces()


func rest() -> void:
	visible = false
	stages.rest()
	shade.visible = false
	him.rest()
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
	game.set_sel(SIDE, s)
	at = clampi(places[s], 0, people.size() - 1)
	was_at = at
	read_people()                       # each has his own outfits and colours
	load_faces()
	shown_who = int(who().who)
	rested = 0.0
	game.set_sel(WHO, shown_who)
	turn_him()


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
				leaving = 0.0


func back() -> void:
	if leaving >= 0:
		return
	match page:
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


func cell_place(i: int) -> Vector2i:    # [column, row]
	var r := 0
	while r < ROWS.size() - 1 and i >= ROWS[r]:
		i -= ROWS[r]
		r += 1
	return Vector2i(i, r)


func cell_number(c: int, r: int) -> int:
	var n := c
	for k in r:
		n += ROWS[k]
	return n


func turn_of(what: String) -> void:
	if leaving >= 0 or people.is_empty():
		return
	match what:
		"accept": accept()
		"start":
			if page != "made" and come >= 0.5:
				if page == "stages":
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
		"stages":
			stages.step(side, fall)
		"roster":
			var c := cell_place(at)
			if side:
				at = cell_number(posmod(c.x + side, ROWS[c.y]), c.y)
			else:                       # the frame nearest above or below; past the end, round
				var r := posmod(c.y + fall, ROWS.size())
				var x: float = c.x - (ROWS[c.y] - 1) * 0.5
				at = cell_number(clampi(roundi(x + (ROWS[r] - 1) * 0.5), 0, ROWS[r] - 1), r)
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
	if page == "stages":
		return [3, stages.at, 0, "play" if leaving >= 0 else ""]
	var p := who()
	return [["roster", "looks", "made"].find(page) + side * 4, [at, line, own, spot], [p.get("outfit"), p.get("palette")], "play" if leaving >= 0 else ""]


func clicked(p: Vector2, press: bool) -> void:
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
			him.take(game, game.sel(AWAY))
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
	var from := e.global_position - SPOT
	var to := from - e.global_transform.basis.z * 6.0
	var v := [from.x, from.y, from.z, to.x, to.y, to.z]
	for i in 6:
		game.set_sel(EYE + i, roundi(v[i] * 1000))
	game.set_sel(FOV, roundi(e.fov * 100))
	if people.is_empty():
		return
	if leaving >= BACK_TO_MENU or game.sel(HERE) == 0:      # back to the menu: he burns away as the roof draws off
		live = move_toward(live, 0.0, delta * 3.0)
		gone = move_toward(gone, 0.0, delta * 3.0)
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
	show_him(e)


func show_him(e: Camera3D) -> void:
	him.position = SPOT
	him.live.shown = live
	him.past.shown = gone
	him.see(e, roof.clock)
	shade.position = SPOT + Vector3(game.sel(AWAY) / 1000.0, 0.02, 0)
	shade.material_override.set_shader_parameter("shown", maxf(live, gone))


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
	if leaving >= 0:
		leaving += delta
		if leaving > 0.55 and not Input.is_anything_pressed() and leaving < 90:
			leaving = 100.0
			game.set_sel(CONFIRM, stage + 1 if versus else 1)
			chosen.emit()
	queue_redraw()


# ------------------------------------------------------------------- draw

func _draw() -> void:
	if people.is_empty():
		return
	var u := minf(size.y / 1080.0, size.x / 1840.0)
	spots = []
	var a := smoothstep(0.15, 0.9, come)
	var right := size.x - 74 * u
	var wide: float = (ROWS.max() * (CELL + GAP) - GAP) * u
	var mid := right - wide / 2
	var r := smoothstep(0.0, 1.0, turned)
	var side := right - COLUMN / 2 * u  # the looks take half as much: he and the roof stay in sight
	draw_dark(a * (1 - 0.35 * r), lerpf(mid - wide * 0.62, side - COLUMN * 0.60 * u, r))
	draw_head(lerpf(mid, side, r), lerpf(wide, COLUMN * u, r), a, u)
	if r < 1:
		draw_roster(mid, a * (1 - r), u, r)
	if r > 0:
		draw_looks(side, a * r * (1 - smoothstep(0.0, 0.7, opened)), u, r)
	draw_name(a, u)
	if one.size():
		draw_one(a, u)
	if opened > 0:
		draw_made(side, smoothstep(0.0, 1.0, opened) * a, u)
	draw_foot(a, u)
	if leaving >= 0 and leaving < BACK_TO_MENU:     # to the tower; back to the menu only the roof draws away
		draw_rect(Rect2(Vector2.ZERO, size), Color(0, 0, 0, smoothstep(0.1, 0.5, leaving)))


## The roof goes darker behind the frames, never behind him
func draw_dark(a: float, x: float) -> void:
	var c := Color(0.02, 0.006, 0.008, 0.52 * a)
	draw_polygon([Vector2(x - size.x * 0.12, 0), Vector2(x + size.x * 0.10, 0), Vector2(x + size.x * 0.10, size.y), Vector2(x - size.x * 0.12, size.y)],
			[fade(c, 0), c, c, fade(c, 0)])
	draw_rect(Rect2(x + size.x * 0.10, 0, size.x, size.y), c)


func plane(p: Array, a: Color, b: Color) -> void:   # the first half of its points in one tone, the rest in the other
	var cs := PackedColorArray()
	for i in p.size():
		cs.append(a if i < p.size() / 2 else b)
	canvas.draw_polygon(PackedVector2Array(p), cs)


## The title and, under it, the bar: steel, a blade at each end, the dragon in
## its ring at the middle
func draw_head(mid: float, wide: float, a: float, u: float) -> void:
	var t: String = (words.rival if side else words.title) if page == "roster" else words.outfits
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


## A frame of steel, bevelled: lit from above. `lit` 0..1: gold, with a glow
## The player's fighter, waiting for his rival
func draw_one(a: float, u: float) -> void:
	var r := Rect2(74 * u, 44 * u, CELL * u, CELL * TALL * u)
	var w := r.size.x + 60 * u + maxf(width(one.name, 34 * u), 60 * u)
	draw_polygon([r.position - Vector2(74, 14) * u, Vector2(r.position.x + w, r.position.y - 14 * u), Vector2(r.position.x + w - 26 * u, r.end.y + 14 * u), Vector2(0, r.end.y + 14 * u)],
			[Color(0.02, 0.01, 0.012, 0.85 * a), Color(BLOOD, 0.0), Color(BLOOD, 0.0), Color(0.02, 0.01, 0.012, 0.85 * a)])
	draw_rect(r, Color(0.05, 0.02, 0.02, a))
	if one.face:
		fill(one.face, r.grow(-3 * u), Color(1, 1, 1, a))
	frame(r, 4.5 * u, a)
	say(one.name, Vector2(r.end.x + 24 * u, r.position.y + 40 * u), 34 * u, fade(BONE_TOP, a), fade(BONE_LOW, a))
	say("VS", Vector2(r.end.x + 24 * u, r.position.y + 92 * u), 44 * u, fade(Color(1.0, 0.86, 0.52), a), fade(Color(0.72, 0.43, 0.12), a))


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


func draw_roster(mid: float, a: float, u: float, r: float) -> void:
	var beat := 0.75 + 0.25 * sin(clock * 5.0)
	var last := Callable()
	for i in people.size():
		var c := cell_place(i)
		var n: int = ROWS[c.y]
		var s := Vector2(CELL, CELL * TALL) * u
		var wait := smoothstep(0.0, 1.0, clampf(come * 2.6 - 0.35 - c.y * 0.22 - absf(c.x - (n - 1) * 0.5) * 0.05, 0, 1))
		var p := Vector2(mid + ((c.x - (n - 1) * 0.5) * (CELL + GAP)) * u, (214 + CELL * TALL / 2 + 20 + c.y * (CELL * TALL + GAP)) * u - (1 - wait) * 34 * u + r * 26 * u)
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
			spots.append([box.grow(GAP / 2 * u), "cell %d" % i])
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
	for what: String in ["back", "pick"] if page != "looks" else ["back", "pick", "roam"]:
		var h := 34 * u
		var fights := page == "looks" and not on_all()
		var t: String = (words.next if versus else words.fight) if what == "pick" and fights else words.open if what == "pick" and page == "looks" else words[what]
		var kw := h if pad or what == "roam" else width(cap(what), h * 0.42) + h * 0.55
		var w := kw + 14 * u + width(t, 26 * u)
		var p := Vector2(x - w, size.y - 62 * u)
		var lit := over == what
		key(what, p, h)
		say(t, p + Vector2(kw + 14 * u, 4 * u), 26 * u, fade(EMBER if lit else BONE_TOP, a), fade(GOLD if lit else BONE_LOW, a))
		if what != "roam" and leaving < 0:
			spots.append([Rect2(p - Vector2(8, 10) * u, Vector2(w + 16 * u, h + 20 * u)), what])
		x -= w + 40 * u
