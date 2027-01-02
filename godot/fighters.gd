extends "res://plates.gd"
## KOMBATANTS: a page of EXTRAS (menu.gd). All of them as they are chosen from,
## in grey but the one under the cursor, and him before KAHN'S KAVE (kave.gd);
## then a page of his own with what the game tells of him and how his story ends.
## He is the game's, posed by it at its own character select, which runs under
## this (runtime/godot_select.h), and its texts are the game's own.

signal left

const TEXT := {
	"es": {"title": "Kombatientes", "order": "Orden", "back": "Atrás", "pick": "Seleccionar", "bio": "Historia", "ending": "Final", "next": "Otro kombatiente"},
	"en": {"title": "Kombatants", "order": "Order", "back": "Back", "pick": "Select", "bio": "Story", "ending": "Ending", "next": "Another kombatant"},
}
enum { HERE = 0, DRAWN = 1, AWAY = 5, WHO_NOW = 6 }                     # godot_select.h has the same
enum { WHO = 0, BACK = 4, WALK = 5, EYE = 8, FOV = 14, SIDE = 20, OTHER = 27 }
const COLUMNS := 7                      # of the widest row; each of the last ones is a cell narrower
const CELL := Vector2(128, 166)
const GAP := Vector2(14, 15)
const GRID := Vector2(806, 176)
const TALL := 150.0

# the colours: brown stone, its lines of gold, letters of bone
const STONE := Color(1.30, 0.86, 0.62)
const DEEP := Color(0.070, 0.050, 0.041)
const EDGE := Color(0.29, 0.225, 0.18)
const CREAM := Color(0.97, 0.92, 0.80)
const CREAM_LOW := Color(0.70, 0.63, 0.51)
const LINE := Color(0.86, 0.56, 0.20)
const BLUE := Color(0.25, 0.66, 1.0)
const GREY := Color(0.86, 0.76, 0.65)

const NAMES := {"CYRAX": 1, "ERMAC": 1, "JADE": 1, "JAX": 1, "KABAL": 1, "KANO": 1, "KITANA": 1, "MILEENA": 1, "MOTARO": 1, "NIGHTWOLF": 1, "REPTILE": 1,
		"SCORPION": 1, "SEKTOR": 1, "SHEEVA": 1, "SINDEL": 1, "SMOKE": 1, "SONYA": 1, "STRYKER": 1, "KURTIS": 1, "SUB-ZERO": 1, "RAIN": 1, "NOOB": 1, "SAIBOT": 1,
		"SHAO": 1, "KAHN": 1, "SHANG": 1, "TSUNG": 1, "LIU": 1, "KANG": 1, "KUNG": 1, "LAO": 1, "LIN": 1, "KUEI": 1, "RAIDEN": 1, "BARAKA": 1, "JERROD": 1,
		"EDENIA": 1, "OUTWORLD": 1, "SHAOLIN": 1, "SHOKAN": 1, "MORTAL": 1, "KOMBAT": 1, "KANE": 1, "LK-4D4": 1, "LK-7T2": 1, "LK-9T9": 1}
const BAND := """shader_type spatial;
render_mode unshaded, blend_mix, depth_draw_never, cull_disabled, fog_disabled;
uniform float shown = 0.0;
void vertex() { POSITION = PROJECTION_MATRIX * MODELVIEW_MATRIX * vec4(VERTEX, 1.0); }
void fragment() {
	float y = abs(UV.y - 0.5) * 2.0;
	float line = smoothstep(0.978, 0.984, y);
	ALBEDO = pow(mix(vec3(0.045, 0.030, 0.024), vec3(0.62, 0.39, 0.13), line * (1.0 - abs(UV.x - 0.5) * 1.5)), vec3(2.2));
	ALPHA = mix(0.90, 0.95, line) * shown;
}"""

var game: RefCounted
var roof: Node3D                        # kave.gd
var dir := ""
var words: Dictionary = TEXT.en
var look := 1
var people: Array = []
var tales := {}
var faces := {}                         # by id -> [in colour, in grey]
var at := 0
var by_name := false
var page := "all"                       # "all", "one"
var tale := 0                           # 0 his story, 1 its end
var shown := 0.0                        # menu.gd's: out of the dark
var turned := 0.0                       # 0 all of them, 1 his page
var told := 0.0                         # the text coming in
var mark := 0.0                         # between the two marks of the line
var clock := 0.0
var over := ""
var him: Node3D
var shade: MeshInstance3D
var band_: MeshInstance3D
var who_ := -1
var rested := 0.0
var fresh := 0
var live := 0.0
var gone := 0.0
var leaving := false


func _ready() -> void:
	set_anchors_and_offsets_preset(PRESET_FULL_RECT)
	mouse_filter = MOUSE_FILTER_IGNORE
	texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR_WITH_MIPMAPS
	texture_repeat = CanvasItem.TEXTURE_REPEAT_ENABLED     # the wall's stone goes on
	visible = false


## Its stage is there: who stands in it
func stand(stage: Node3D) -> void:
	roof = stage
	him = load("res://fighter.gd").new()
	him.roof = roof
	him.position = roof.SPOT
	roof.add_child(him)
	shade = MeshInstance3D.new()
	var q := PlaneMesh.new()
	q.size = Vector2(1.7, 1.05)
	shade.mesh = q
	shade.material_override = made_of(load("res://select.gd").SHADE)
	shade.material_override.render_priority = 20
	roof.add_child(shade)
	band_ = MeshInstance3D.new()        # behind him and before the cave
	band_.mesh = QuadMesh.new()
	band_.material_override = made_of(BAND)
	band_.custom_aabb = AABB(Vector3(-50, -50, -50), Vector3(100, 100, 100))
	roof.eye.add_child(band_)


func made_of(code: String) -> ShaderMaterial:
	var s := Shader.new()
	s.code = code
	var m := ShaderMaterial.new()
	m.shader = s
	return m


func enter(light_: int) -> void:
	words = TEXT.es if spanish else TEXT.en
	look = light_
	page = "all"
	tale = 0
	turned = 0.0
	mark = 0.0
	live = 0.0
	gone = 0.0
	who_ = -1
	rested = 0.0
	leaving = false
	visible = true
	for k: int in [SIDE, OTHER]:
		game.set_sel(k, 0)
	read()


func rest() -> void:
	visible = false
	over = ""
	if him:
		him.rest()
		shade.visible = false
		band_.visible = false


func read() -> void:
	var was := id()
	var file := dir.path_join("godot-roster.json")
	if game.roster(file):
		var got: Variant = JSON.parse_string(FileAccess.get_file_as_string(file))
		people = got if got is Array else []
	file = dir.path_join("godot-tales.json")
	if game.tales(file):
		var got: Variant = JSON.parse_string(FileAccess.get_file_as_string(file))
		tales = got if got is Dictionary else {}
	people = people.filter(func(p: Dictionary): return tales.has(str(int(p.who))))
	if by_name:
		people.sort_custom(func(a: Dictionary, b: Dictionary): return a.name < b.name)
	for i in people.size():
		if people[i].id == was:
			at = i
	at = clampi(at, 0, maxi(people.size() - 1, 0))
	load_faces()


func id() -> String:
	return people[at].id if at < people.size() else ""


func load_faces() -> void:
	faces = {}
	var from := folder().get_base_dir().path_join("base/textures/portraits")
	var images := []
	images.resize(people.size() * 2)
	var job := WorkerThreadPool.add_group_task(func(i: int):
		var p: Dictionary = people[i]
		var f := from.path_join(p.id + ".png")
		if not (look == 1 and p.outfits[0].key != "") and FileAccess.file_exists(from.path_join("original/%s.png" % p.id)):
			f = from.path_join("original/%s.png" % p.id)
		var im: Image = Image.load_from_file(f) if FileAccess.file_exists(f) else null
		if im == null:
			return
		if im.get_height() > 300:
			im.resize(roundi(im.get_width() * 300.0 / im.get_height()), 300, Image.INTERPOLATE_LANCZOS)
		var grey: Image = im.duplicate()
		grey.adjust_bcs(1.0, 1.08, 0.0)
		im.generate_mipmaps()
		grey.generate_mipmaps()
		images[i * 2] = im
		images[i * 2 + 1] = grey, people.size())
	WorkerThreadPool.wait_for_group_task_completion(job)
	for i in people.size():
		if images[i * 2]:
			faces[people[i].id] = [ImageTexture.create_from_image(images[i * 2]), ImageTexture.create_from_image(images[i * 2 + 1])]
		else:                           # no portrait made for him: the game's own, small
			var im: Image = load("res://cabinet.gd").read(game, dir.path_join("res/Textures/IPAD%sPORTRAIT.PNG" % people[i].id))
			if im:
				im = im.get_region(Rect2i(0, 0, mini(96, im.get_width()), mini(118, im.get_height())))
				im.resize(244, 300, Image.INTERPOLATE_LANCZOS)
				var grey: Image = im.duplicate()
				grey.adjust_bcs(1.0, 1.08, 0.0)
				faces[people[i].id] = [ImageTexture.create_from_image(im), ImageTexture.create_from_image(grey)]


func light(l: int) -> void:             # F4
	look = l
	read()
	change()


# --------------------------------------------------------------- the choice

func rows_() -> Array:
	var out := []
	var n := people.size()
	while n > 0:                        # 7, 7, 6, 5: the frame closes downwards
		out.append(mini(n, COLUMNS - maxi(out.size() - 1, 0)))
		n -= out[-1]
	return out


func cell(i: int) -> Vector2i:
	var all := rows_()
	var y := 0
	while y < all.size() - 1 and i >= all[y]:
		i -= all[y]
		y += 1
	return Vector2i(i, y)


func number(c: int, y: int) -> int:
	var all := rows_()
	for k in y:
		c += int(all[k])
	return c


func turn_of(what: String) -> void:
	if leaving or people.is_empty() or shown < 0.5:
		return
	if page == "one":
		match what:
			"left", "right": tell(0 if what == "left" else 1)
			"up", "down": move_to(posmod(at + (1 if what == "down" else -1), people.size()))
			"accept": tell(1 - tale)
			"back": page = "all"
		return
	match what:
		"back":
			leaving = true
			game.set_sel(BACK, 1)
			left.emit()
		"accept":
			page = "one"
			tale = first()
			told = 0.0
		"options": sort_()
		"left", "right":
			var c := cell(at)
			var n: int = rows_()[c.y]
			move_to(number(posmod(c.x + (1 if what == "right" else -1), n), c.y))
		"up", "down":
			var c := cell(at)
			var all := rows_()
			var y := posmod(c.y + (1 if what == "down" else -1), all.size())
			var x := clampi(roundi(c.x + (int(all[y]) - int(all[c.y])) * 0.5 - 0.01), 0, int(all[y]) - 1)     # a short row is in the middle
			move_to(number(x, y))


func sort_() -> void:
	by_name = not by_name
	read()


## The binary has no story of some (MILEENA, ERMAC, the classic SUB-ZERO, SMOKE): their end alone
func first() -> int:
	return 1 if tale_of(0).is_empty() else 0


func move_to(i: int) -> void:
	if i != at:
		at = i
		tale = maxi(tale, first())
		told = 0.0
		rested = 0.0


func tell(k: int) -> void:
	if k != tale and k >= first():
		tale = k
		told = 0.0


func where() -> Array:
	return [5 if page == "all" else 6, at, [tale, by_name, look], ""]


func clicked(p: Vector2, press: bool) -> void:
	over = spot_at(p)
	if over.begins_with("cell ") and page == "all":
		var i := over.substr(5).to_int()
		if press and i == at:
			turn_of("accept")
		elif press or p != over_at:
			move_to(i)
	elif press and over.begins_with("tale "):
		tell(over.substr(5).to_int())
	elif press:
		match over:
			"accept", "back", "options", "up", "down": turn_of(over)
	over_at = p

var over_at := Vector2.ZERO


# -------------------------------------------------------------------- him

func change() -> void:
	if live > 0.05:
		him.swap()
		gone = live
		live = 0.0
	fresh = 3


## What the game drew this frame (menu.gd)
func take(_picture: Texture2D) -> void:
	if him == null or not visible or who_ < 0 or game.sel(DRAWN) != 0 or game.sel(WHO_NOW) != who_:
		return
	if fresh > 1:
		fresh -= 1
		return
	fresh = 0
	him.take(game, game.sel(AWAY), 0)


func see_him(delta: float) -> void:
	var e: Camera3D = roof.eye
	var from: Vector3 = e.global_position - him.position
	var to := from - e.global_transform.basis.z * 6.0
	var v := [from.x, from.y, from.z, to.x, to.y, to.z]
	for i in 6:
		game.set_sel(EYE + i, roundi(v[i] * 1000))
	game.set_sel(FOV, roundi(e.fov * 100))
	rested += delta
	if leaving or game.sel(HERE) == 0:
		live = move_toward(live, 0.0, delta * 4.0)
	elif people.size():
		var w := int(people[at].who)
		if w != who_ and (rested > 0.12 or who_ < 0):
			if who_ >= 0:
				change()
			who_ = w
			fresh = 3
			game.set_sel(WHO, w)
			game.set_sel(WALK, 0)
		if fresh == 0 and him.live.ready and who_ == w and game.sel(DRAWN) >= 0:
			live = move_toward(live, 1.0, delta * 3.6)
	gone = move_toward(gone, 0.0, delta * 3.6)
	him.live.shown = live
	him.past.shown = gone
	him.see(e, roof.clock)
	shade.visible = true
	shade.position = him.position + Vector3(0, 0.02, 0)
	shade.material_override.set_shader_parameter("shown", maxf(live, gone))


## The dark band across his page, behind him: as far as the cave begins
func lay_band() -> void:
	var a := smoothstep(0.35, 1.0, turned)
	band_.visible = a > 0
	if a <= 0:
		return
	var e: Camera3D = roof.eye
	var d := 4.4
	var tall := 2 * d * tan(deg_to_rad(e.fov) / 2)
	var r := band_rect()
	band_.mesh.size = Vector2(tall * size.x / size.y * 1.02, tall * r.size.y / size.y)
	band_.position = Vector3(0, tall * (0.5 - r.get_center().y / size.y), -d)
	band_.material_override.set_shader_parameter("shown", a)


func unit() -> float:
	return minf(size.y / 1080.0, size.x / 1920.0)


func band_rect() -> Rect2:
	var u := unit()
	return Rect2(0, 236 * u, size.x, 440 * u)


func tick(delta: float) -> void:
	clock += delta
	turned = move_toward(turned, 1.0 if page == "one" else 0.0, delta * 1.9)
	told = move_toward(told, 1.0, delta * 4.5)
	mark = lerpf(mark, tale, 1 - exp(-delta * 12))
	if him:
		roof.look(1.0, turned)
		see_him(delta)
		lay_band()
	queue_redraw()


# ------------------------------------------------------------------- draw

func _draw() -> void:
	var u := unit()
	var a := smoothstep(0.0, 1.0, shown)
	spots = []
	if a <= 0 or people.is_empty():
		return
	var all := a * (1 - smoothstep(0.0, 0.45, turned))
	var one := a * smoothstep(0.5, 1.0, turned)
	if all > 0:
		draw_wall(all, u)
		draw_grid(all, u)
		draw_box(all, u)
	if one > 0:
		draw_tale(one, u)
		draw_line_(one, u)
	draw_header(a, u)
	if page == "all":
		spots = spots.filter(func(s: Array): return not s[1].begins_with("tale"))
	else:
		spots = spots.filter(func(s: Array): return not s[1].begins_with("cell"))


## Brown stone: the wall's own picture, held down
func stone(r: Rect2, c: Color, scale_ := 1.0) -> void:
	var t: Texture2D = pictures.get("wall")
	if t == null:
		draw_rect(r, c.darkened(0.6))
		return
	draw_texture_rect_region(t, r, Rect2(r.position / scale_, r.size / scale_), c)


func shadow(r: Rect2, deep: float, c: Color) -> void:      # below a stone: dark that thins out
	draw_polygon([r.position, Vector2(r.end.x, r.position.y), Vector2(r.end.x, r.position.y + deep), Vector2(r.position.x, r.position.y + deep)],
			[c, c, Color(c, 0), Color(c, 0)])


func draw_header(a: float, u: float) -> void:
	var h := TALL * u
	shadow(Rect2(0, h, size.x, 0), 46 * u, Color(0, 0, 0, 0.75 * a))
	draw_rect(Rect2(0, 0, size.x, h), fade(DEEP, a))
	stone(Rect2(0, 0, size.x, h), fade(STONE, a), u * 0.9)
	draw_polygon([Vector2.ZERO, Vector2(size.x, 0), Vector2(size.x, h), Vector2(0, h)],
			[Color(0.02, 0.012, 0.01, 0.15 * a), Color(0.02, 0.012, 0.01, 0.15 * a), Color(0.02, 0.012, 0.01, 0.70 * a), Color(0.02, 0.012, 0.01, 0.70 * a)])
	# the fire's light on it, from the emblem
	var c := Vector2(82, 78) * u
	for i in 7:
		draw_circle(c, (200 - i * 24) * u, Color(0.85, 0.30, 0.06, 0.028 * a), true, -1, true)
	draw_rect(Rect2(0, h - 2 * u, size.x, 3 * u), Color(0, 0, 0, 0.8 * a))
	# two threads of gold, worn to their ends, and the diamond between them
	var mid := size.x * 0.5
	for k: Array in [[126.0, 2.6, 0.95], [137.0, 2.0, 0.65]]:
		for s: float in [-1.0, 1.0]:
			var y: float = k[0] * u
			var t: float = k[1] * u
			var near := mid + s * 34 * u
			var far := mid + s * mid
			draw_polygon([Vector2(near, y), Vector2(far, y), Vector2(far, y + t), Vector2(near, y + t)],
					[fade(Color(1.0, 0.78, 0.36), a * k[2]), Color(LINE, 0.25 * a * k[2]), Color(LINE, 0.15 * a * k[2]), fade(LINE, a * k[2])])
	diamond(Vector2(mid, 131 * u), 26 * u, a, u)
	coin_(c, 74 * u, a)
	var name_: String = people[at].name
	var k := smoothstep(0.4, 1.0, turned)
	if k < 1:
		say(words.title, Vector2(150 * u, 50 * u), 54 * u, fade(CREAM, a * (1 - k)), fade(CREAM_LOW, a * (1 - k)), 0, 0.12)
	if k > 0:
		say(words.title, Vector2(150 * u, 30 * u), 25 * u, fade(CREAM.darkened(0.12), a * k), fade(CREAM_LOW, a * k))
		say(clean(nice(name_)), Vector2(150 * u, 66 * u), 50 * u, fade(CREAM, a * k), fade(CREAM_LOW, a * k), 0, 0.12)
	var x := size.x - 34 * u
	for what: String in (["pick", "back", "options"] if page == "all" else ["back"]):
		x = button(what, {"pick": words.pick, "back": words.back, "options": words.order}[what], x, a, u)


## A button of the header, its right end at `x`; where the next one ends
func button(what: String, text: String, x: float, a: float, u: float) -> float:
	var h := 32 * u
	var th := 29 * u
	var kw := h if pad else width(cap(what), h * 0.42) + h * 0.55
	var w := kw + width(text, th) + 48 * u
	var r := Rect2(x - w, 49 * u, w, 60 * u)
	var does: String = "accept" if what == "pick" else what
	var lit := over == does
	var c := Color(0.42, 0.20, 0.07, (0.62 if lit else 0.36) * a)
	var d := Color(0.20, 0.09, 0.04, (0.55 if lit else 0.30) * a)
	draw_polygon([r.position, Vector2(r.end.x, r.position.y), r.end, Vector2(r.position.x, r.end.y)], [d, d, c, c])
	if a > 0.6:
		key(what, Vector2(r.position.x + 16 * u, r.get_center().y - h * 0.5), h)
	say(text, Vector2(r.position.x + 28 * u + kw, r.get_center().y - th * 0.5), th, fade(Color(1.0, 0.88, 0.58), a), fade(Color(0.93, 0.58, 0.18), a))
	spots.append([r, does])
	return r.position.x - 9 * u


func diamond(c: Vector2, d: float, a: float, u: float) -> void:
	var at_ := func(p: Vector2, k: float) -> PackedVector2Array:
		return PackedVector2Array([p + Vector2(0, -k), p + Vector2(k, 0), p + Vector2(0, k), p + Vector2(-k, 0), p + Vector2(0, -k)])
	draw_colored_polygon((at_.call(c, d * 1.25) as PackedVector2Array).slice(0, 4), fade(DEEP, a))
	for p: Vector2 in [Vector2(0, -d * 0.46), Vector2(0, d * 0.46), Vector2(-d * 0.32, 0), Vector2(d * 0.32, 0)]:
		draw_polyline(at_.call(c + p, d * 0.46), fade(LINE, a), 2.2 * u, true)
	draw_polyline(at_.call(c, d * 0.22), fade(Color(1.0, 0.80, 0.40), a), 2.0 * u, true)


## The dragon in its ring of fire
func coin_(c: Vector2, d: float, a: float) -> void:
	if fire == null:
		fire = burning()
	if fire:
		draw_texture_rect(fire, Rect2(c - Vector2(d, d) * 0.5, Vector2(d, d)), false, Color(1, 1, 1, a))

var fire: Texture2D

## The dragon of a round won (ui/hud_coin.png), black before the fire
func burning() -> Texture2D:
	var t := small_picture("ui/hud_coin.png")
	if t == null:
		return null
	var im := t.get_image()
	im.clear_mipmaps()
	im.convert(Image.FORMAT_RGBA8)
	var n := im.get_width()
	var out := Image.create(n, n, false, Image.FORMAT_RGBA8)
	for y in n:
		for x in n:
			var p := Vector2(x + 0.5, y + 0.5) / n - Vector2(0.5, 0.5)
			var far := p.length() * 2.0
			if far > 1.0:
				continue
			var c := im.get_pixel(x, y)
			var hot := Color(1.0, 0.80, 0.20).lerp(Color(0.84, 0.16, 0.02), clampf(far * 0.75 + p.y * 0.55 + 0.05, 0, 1))
			var black := Color(0.035, 0.012, 0.01)
			var ring := smoothstep(0.76, 0.80, far)
			var k := maxf(smoothstep(0.07, 0.20, c.g), 0.0)
			var inner := hot.lerp(black, k)
			var rim := Color(0.20, 0.085, 0.04).lerp(Color(0.62, 0.30, 0.10), smoothstep(0.45, 0.95, c.g))
			out.set_pixel(x, y, Color(inner.lerp(rim, ring), smoothstep(1.0, 0.975, far)))
	out.generate_mipmaps()
	return ImageTexture.create_from_image(out)


## What lies round the grid: darker to the right, where the portraits are
func draw_wall(a: float, _u: float) -> void:
	var c := Color(0.035, 0.022, 0.018)
	var x := size.x * 0.30
	var m := size.x * 0.46
	draw_polygon([Vector2(x, 0), Vector2(m, 0), Vector2(m, size.y), Vector2(x, size.y)], [Color(c, 0), Color(c, 0.72 * a), Color(c, 0.72 * a), Color(c, 0)])
	draw_rect(Rect2(m, 0, size.x - m, size.y), Color(c, 0.72 * a))
	draw_polygon([Vector2(0, size.y * 0.60), Vector2(size.x, size.y * 0.60), size, Vector2(0, size.y)], [Color(c, 0), Color(c, 0), Color(c, 0.85 * a), Color(c, 0.85 * a)])


func box_of(i: int, u: float) -> Rect2:
	var c := cell(i)
	var n: int = rows_()[c.y]
	var in_ := (COLUMNS - n) * 0.5 * (CELL.x + GAP.x)
	return Rect2(grid_at(u) + Vector2(in_ + c.x * (CELL.x + GAP.x), c.y * (CELL.y + GAP.y)) * u, CELL * u)


func grid_at(u: float) -> Vector2:      # by the right side, whatever the picture's shape
	return Vector2(size.x - (1920 - GRID.x) * u, GRID.y * u)


func draw_grid(a: float, u: float) -> void:
	var rows := rows_()
	var base := grid_at(u)
	# the frame, a stone with the shape of what it holds
	for pass_ in 3:
		for y in rows.size():
			var in_: float = (COLUMNS - int(rows[y])) * 0.5 * (CELL.x + GAP.x)
			var r := Rect2(base + Vector2(in_, y * (CELL.y + GAP.y)) * u, Vector2(rows[y] * (CELL.x + GAP.x) - GAP.x, CELL.y) * u)
			r = r.grow([22.0, 18.0, 15.0][pass_] * u)
			if y > 0 and rows[y] < rows[y - 1]:     # no line where one goes on in the other
				r.position.y += 7 * u
				r.size.y -= 7 * u
			if pass_ == 0:
				draw_rect(r, Color(0, 0, 0, 0.75 * a))
			elif pass_ == 1:
				draw_rect(r, fade(EDGE, a))
			else:
				if y > 0 and rows[y] < rows[y - 1]:
					r.position.y -= 14 * u
					r.size.y += 14 * u
				draw_rect(r, fade(DEEP.lightened(0.02), a))
				stone(r, fade(STONE.darkened(0.35), a), u * 0.8)
	var on := Rect2()
	for i in people.size():
		var r := box_of(i, u)
		var mid_ := over == "cell %d" % i
		draw_rect(r.grow(3.5 * u), Color(0, 0, 0, 0.85 * a))
		draw_rect(r.grow(2 * u), fade(EDGE.lightened(0.10), a))
		if i == at:
			on = r
		else:
			face(i, r, 1, fade(GREY.lightened(0.25) if mid_ else GREY, a))
		spots.append([r.grow_individual(GAP.x * 0.5 * u, GAP.y * 0.5 * u, GAP.x * 0.5 * u, GAP.y * 0.5 * u), "cell %d" % i])
	var beat := 0.82 + 0.18 * sin(clock * 3.6)
	for i in 9:
		draw_rect(on.grow((5 + i * 3.2) * u), Color(BLUE, 0.34 * beat * a * pow(1 - i / 9.0, 1.7)), false, 3.6 * u)
	face(at, on, 0, Color(1, 1, 1, a))
	draw_rect(on.grow(1 * u), fade(Color(0.72, 0.90, 1.0), a), false, 6 * u)
	draw_rect(on.grow(-2.5 * u), fade(Color(0.20, 0.36, 0.48), a), false, 1.5 * u)


func face(i: int, r: Rect2, grey: int, c: Color) -> void:
	draw_rect(r, Color(0.02, 0.014, 0.012, c.a))
	if not faces.has(people[i].id):
		say(clean(people[i].name.left(6)), r.get_center() - Vector2(0, r.size.y * 0.07), r.size.y * 0.13, fade(CREAM_LOW, c.a), fade(CREAM_LOW, c.a), 1)
		return
	var t: Texture2D = faces[people[i].id][grey]
	var s := t.get_size()
	var k := minf(s.x / r.size.x, s.y / r.size.y)
	draw_texture_rect_region(t, r, Rect2(Vector2((s.x - r.size.x * k) * 0.5, 0), r.size * k), c)


## His name over him, and the first of what is told of him in its box
func draw_box(a: float, u: float) -> void:
	var c := 398 * u
	var name_ := clean(nice(people[at].name)).to_upper()
	var h := fitted(name_, 84 * u, 620 * u)
	say(name_, Vector2(c, 250 * u - h * 0.5), h, fade(CREAM, a), fade(CREAM_LOW, a), 1, 0.12)
	var r := Rect2(92 * u, 742 * u, 642 * u, 290 * u)
	draw_rect(r.grow(5 * u), Color(0, 0, 0, 0.75 * a))
	draw_rect(r, fade(DEEP, a))
	stone(r, fade(STONE.darkened(0.30), a), u * 0.8)
	var i_ := r.grow(-14 * u)
	draw_rect(i_, Color(0.020, 0.015, 0.013, 0.92 * a))
	draw_rect(i_, fade(EDGE.lightened(0.08), a), false, 1.6 * u)
	paragraph(tale_of(first()), Rect2(i_.position + Vector2(18, 18) * u, i_.size - Vector2(36, 30) * u), 23 * u, a * told, true)


func tale_of(k: int) -> String:
	var t: Dictionary = tales.get(str(int(people[at].who)), {})
	return sentence(t.get(["bio", "ending"][k], ""))


## The game writes in capitals; here they begin what begins a sentence
func sentence(t: String) -> String:
	if said_.has(t):
		return said_[t]
	var key_ := t
	var out := ""
	var big := true
	t = " ".join(t.split(" ", false))
	var i := 0
	while i < t.length():
		var c := t[i]
		if i == 0 or t[i - 1] in " ¿¡(":  # a name
			var w := t.substr(i).get_slice(" ", 0).rstrip(".,;:!?)")
			if NAMES.has(w):
				out += w if "4" in w or "7" in w or "9" in w else nice(w)
				i += w.length()
				big = false
				continue
		i += 1
		out += c.to_upper() if big else c.to_lower()
		if c in ".!?¡¿":
			big = true
		elif c != " ":
			big = false
	said_[key_] = out
	return out

var said_ := {}


## A text in a box, as large as it fits up to `h`; `cut`: the first of it only
func paragraph(t: String, r: Rect2, h: float, a: float, cut := false) -> void:
	var id_ := [t, r.size, h]
	if not laid.has(id_):
		if laid.size() > 60:
			laid = {}
		var g := h
		var l := wrapped(t, g, r.size.x)
		while not cut and l.size() * g * 1.62 > r.size.y and g > h * 0.45:
			g *= 0.96
			l = wrapped(t, g, r.size.x)
		laid[id_] = [g, l]
	var size_: float = laid[id_][0]
	var step_ := size_ * 1.62
	var l: Array = laid[id_][1]
	var fit_ := int((r.size.y + step_ - size_) / step_)
	for i in mini(l.size(), fit_):
		var s: String = l[i]
		if cut and i == fit_ - 1 and l.size() > fit_:
			s = s.get_slice(" ", 0) if not s.contains(" ") else s.left(s.rfind(" "))
			s += "..."
		say(s, r.position + Vector2(0, i * step_), size_, fade(CREAM, a), fade(CREAM.darkened(0.14), a), 0, 0.12)

var laid := {}


# ---------------------------------------------------------------- his page

func draw_tale(a: float, u: float) -> void:
	var r := band_rect()
	var x := size.x * 0.435
	var k := a * told
	say([words.bio, words.ending][tale], Vector2(x, r.position.y + 28 * u), 52 * u, fade(CREAM, k), fade(CREAM_LOW, k), 0, 0.12)
	paragraph(tale_of(tale), Rect2(x, r.position.y + 104 * u, size.x - x - 84 * u, r.size.y - 128 * u), 29 * u, k)


## The line of his story, and its two marks
func draw_line_(a: float, u: float) -> void:
	var y := 868 * u
	var x0 := size.x * 0.56
	var x1 := size.x * 0.83
	shadow(Rect2(0, 676 * u, size.x, 0), 60 * u, Color(0, 0, 0, 0.5 * a))
	draw_polygon([Vector2(x0 - 420 * u, size.y * 0.66), Vector2(size.x, size.y * 0.66), size, Vector2(x0 - 420 * u, size.y)],
			[Color(0, 0, 0, 0), Color(0, 0, 0, 0.15 * a), Color(0, 0, 0, 0.60 * a), Color(0, 0, 0, 0)])
	for t: Array in [] if first() else [[9.0, Color(0, 0, 0, 0.7)], [5.5, Color(0.34, 0.28, 0.22)], [1.8, Color(0.60, 0.50, 0.38)]]:
		draw_line(Vector2(x0, y), Vector2(x1, y), fade(t[1], a), t[0] * u, true)
	if first() == 0:
		diamond(Vector2((x0 + x1) * 0.5, y), 17 * u, a, u)
	var on := Vector2(lerpf(x0, x1, mark), y)
	for i in 10:                        # the light round the one that is open
		draw_circle(on, (172 - i * 14) * u, Color(0.80, 0.62, 0.42, 0.016 * a), true, -1, true)
	draw_arc(on, 172 * u, 0, TAU, 72, Color(0.90, 0.76, 0.56, 0.22 * a), 1.6 * u, true)
	for i in 26:
		var d := Vector2.RIGHT.rotated(i * TAU / 26 + clock * 0.12 + sin(i * 7.7) * 0.2) * (92 + 26 * sin(i * 3.1 + clock * 0.5)) * u
		draw_circle(on + d, (1.6 + 1.1 * absf(sin(i * 5.3))) * u, Color(1.0, 0.90, 0.74, (0.35 + 0.35 * sin(clock * 1.7 + i * 2.1)) * a), true, -1, true)
	for k in range(first(), 2):
		var c := Vector2([x0, x1][k], y)
		var lit := 1 - absf(mark - k)
		var d := lerpf(62, 124, clampf(lit, 0, 1)) * u
		draw_circle(c, d * 0.56, Color(0, 0, 0, 0.7 * a), true, -1, true)
		if lit > 0.5:
			coin_(c, d, a)
		else:
			draw_circle(c, d * 0.5, fade(Color(0.11, 0.085, 0.07), a), true, -1, true)
			draw_arc(c, d * 0.48, 0, TAU, 48, fade(LINE.darkened(0.25) if over == "tale %d" % k else EDGE.lightened(0.2), a), 2.6 * u, true)
			book(c, d * 0.5, fade(CREAM_LOW, a), u) if k == 0 else star(c, d * 0.26, fade(CREAM_LOW, a))
		var hot := lit > 0.5
		say([words.bio, words.ending][k], c + Vector2(0, lerpf(48, 84, clampf(lit, 0, 1)) * u), 28 * u, fade(CREAM if hot else CREAM_LOW, a), fade(LINE if hot else CREAM_LOW.darkened(0.2), a), 1)
		spots.append([Rect2(c - Vector2(95, 75) * u, Vector2(190, 200) * u), "tale %d" % k])
	# up and down: another one
	var h := 32 * u
	var tw := width(words.next, 23 * u)
	var x := size.x - 60 * u - tw
	say(words.next, Vector2(x, size.y - 62 * u), 23 * u, fade(CREAM, a), fade(CREAM_LOW, a))
	for s: String in ["<v", "<^"]:
		x -= h + 10 * u
		key_cap(s, Vector2(x, size.y - 67 * u), h, a)
		spots.append([Rect2(x, size.y - 67 * u, h, h), "down" if s == "<v" else "up"])


func book(c: Vector2, d: float, col: Color, u: float) -> void:
	for s: float in [-1.0, 1.0]:
		var r := Rect2(c.x if s > 0 else c.x - d * 0.5, c.y - d * 0.34, d * 0.5, d * 0.66)
		draw_rect(r, col, false, 2.2 * u)
		for i in 3:
			draw_line(Vector2(r.position.x + d * 0.10, r.position.y + d * (0.17 + i * 0.16)), Vector2(r.end.x - d * 0.10, r.position.y + d * (0.17 + i * 0.16)), col, 1.8 * u)


func star(c: Vector2, d: float, col: Color) -> void:
	var pts := PackedVector2Array()
	for i in 10:
		pts.append(c + Vector2.UP.rotated(i * PI / 5) * d * (1.0 if i % 2 == 0 else 0.45))
	draw_colored_polygon(pts, col)


## The game's names, in capitals with no accents, as they are written here
func nice(n: String) -> String:
	return " ".join(Array(n.split(" ", false)).map(func(w: String): return w.capitalize() if not w.contains("-") else "-".join(Array(w.split("-")).map(func(x: String): return x.capitalize()))))
