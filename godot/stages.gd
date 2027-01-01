extends "res://letters.gd"
## Where the fight is, after both fighters are chosen (select.gd): two rows of
## stages with the random one among them and the stage under the cursor behind it
## all, as Mortal Kombat X has it. The pictures are the game's own sheets, or the
## launcher's of each stage; which there are, the game says (stage_menu_list,
## runtime/debug_menu.c).

const TEXT := {
	"es": {"title": "Elige la pista", "random": "Aleatoria", "back": "Volver", "pick": "Pelear"},
	"en": {"title": "Choose the stage", "random": "Random", "back": "Back", "pick": "Fight"},
}
const CELL := Vector2(148, 99)
const GAP := 12.0
const RANDOM := 4                       # its place in the first row

var game: RefCounted
var dir := ""
var words: Dictionary = TEXT.en
var list: Array = []                    # as the game gives it, the random one among them: {"level": -1}
var pics := {}                          # by scene
var at := 0
var shown := 0.0
var up := false
var going := 0.0                        # to the fight
var clock := 0.0
var back_now := ""                      # the scene behind, and the one it covers
var back_was := ""
var mix_ := 1.0
var two: Array = []                     # who fight: [name, portrait]
var over := ""
var job := -1
var images := {}
var frame: Callable                     # select.gd's own steel


func _ready() -> void:
	set_anchors_and_offsets_preset(PRESET_FULL_RECT)
	mouse_filter = MOUSE_FILTER_IGNORE
	texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR_WITH_MIPMAPS
	visible = false


## The list and its pictures, while the fighters are chosen
func prepare() -> void:
	if list.size() or job >= 0:
		return
	var file := dir.path_join("godot-stages.json")
	if not game.stages(file):
		return
	var got: Variant = JSON.parse_string(FileAccess.get_file_as_string(file))
	if not got is Array or got.is_empty():
		return
	list = got
	list.insert(mini(RANDOM, list.size()), {"level": -1, "scene": "", "name": "", "sheet": ""})
	var all := list.duplicate()
	var from := folder().get_base_dir().path_join("base/textures/stages")
	var given := dir.path_join("aditional textures/stages")      # the launcher's (lib/godot.js)
	var res := dir.path_join("res/Textures")
	var made := images
	var game_ := game
	job = WorkerThreadPool.add_task(func():
		for s: Dictionary in all:
			var im: Image = null
			if s.scene == "SOULCHAMBER" and FileAccess.file_exists(from.path_join("SOULCHAMBER.png")):
				im = Image.load_from_file(from.path_join("SOULCHAMBER.png"))       # its sheet shows THE PIT III
			elif s.sheet:
				var raw := OS.get_user_data_dir().path_join("stage-%d.raw" % OS.get_process_id())
				var size_: int = game_.picture(res.path_join(s.sheet.get_basename() + ".pvr"), raw)
				if size_:
					var w := size_ & 0xffff
					var h := size_ >> 16
					im = Image.create_from_data(w, h, false, Image.FORMAT_RGBA8, FileAccess.get_file_as_bytes(raw))
					im = im.get_region(Rect2i(0, 0, w * 15 / 16, h * 5 / 8))      # the sheet's part with the picture
					DirAccess.remove_absolute(raw)
			else:                       # Scislac's by its own name came out without its sky
				for f: String in ["SCISLAC", s.scene] if s.scene == "SCISLACBUSOREZ" else [s.scene]:
					for at_: String in [from, given]:
						if im == null and f and FileAccess.file_exists(at_.path_join(f + ".png")):
							im = Image.load_from_file(at_.path_join(f + ".png"))
			if im:
				im.generate_mipmaps()
				made[s.scene] = im)


func take_pictures() -> void:
	if job < 0 or not WorkerThreadPool.is_task_completed(job):
		return
	WorkerThreadPool.wait_for_task_completion(job)
	job = -1
	for k: String in images:
		pics[k] = ImageTexture.create_from_image(images[k])
	images.clear()


func _exit_tree() -> void:
	if job >= 0:
		WorkerThreadPool.wait_for_task_completion(job)


func enter(fighters: Array) -> void:
	words = TEXT.es if spanish else TEXT.en
	two = fighters
	up = true
	going = 0.0
	visible = true
	back_now = seen()
	back_was = ""
	mix_ = 1.0


func rest() -> void:
	up = false
	visible = false
	shown = 0.0


## How many the first row has: one more than the second, or as many
func first() -> int:
	return ceili(list.size() / 2.0)


func step(side: int, fall: int) -> void:
	if list.is_empty():
		return
	var n := first()
	var low := at >= n
	if side:
		at = n + posmod(at - n + side, list.size() - n) if low else posmod(at + side, n)
	elif fall:
		var x := (at - n) - (list.size() - n - 1) * 0.5 if low else at - (n - 1) * 0.5
		at = clampi(floori(x + (n - 1) * 0.5), 0, n - 1) if low else n + clampi(floori(x + (list.size() - n - 1) * 0.5), 0, list.size() - n - 1)


## The level for the fight. The random one goes to a stage, and that is seen
func choose() -> int:
	if list.is_empty():
		return -1
	if int(list[at].level) < 0:
		var to := randi() % (list.size() - 1)
		at = to if to < at else to + 1
	return int(list[at].level)


func name_of(level: int) -> String:
	for s: Dictionary in list:
		if int(s.level) == level and level >= 0:
			return s.name
	return ""


## The stage behind: with the random one, they all go by
func seen() -> String:
	if list.is_empty():
		return ""
	if int(list[at].level) >= 0:
		return list[at].scene
	var k := int(clock / 1.1) % list.size()
	return list[k].scene if list[k].scene else list[(k + 1) % list.size()].scene


func tick(delta: float) -> void:
	take_pictures()
	shown = move_toward(shown, 1.0 if up else 0.0, delta * 3.6)
	if not visible:
		return
	clock += delta
	if shown <= 0 and not up:
		visible = false
	mix_ = move_toward(mix_, 1.0, delta * 3.4)
	var s := seen()
	if s != back_now and mix_ >= 0.5:
		back_was = back_now
		back_now = s
		mix_ = 0.0
	queue_redraw()


func cover(t: Texture2D, r: Rect2, c: Color, high := 0.5) -> void:
	var s := t.get_size()
	var k := minf(s.x / r.size.x, s.y / r.size.y)
	var part := r.size * k
	draw_texture_rect_region(t, r, Rect2(Vector2((s.x - part.x) / 2, (s.y - part.y) * high), part), c)


func _draw() -> void:
	var u := minf(size.y / 1080.0, size.x / 1840.0)
	var a := smoothstep(0.0, 1.0, shown)
	spots = []
	var all := Rect2(Vector2.ZERO, size)
	draw_rect(all, Color(0.01, 0.006, 0.008, a))
	var near := 1.03 + 0.03 * sin(clock * 0.23)         # it breathes: a still picture looks dead behind all this
	var big := Rect2(size * (1 - near) / 2, size * near)
	for k: Array in [[back_was, 1.0], [back_now, smoothstep(0.0, 1.0, mix_)]]:
		var t: Texture2D = pics.get(k[0])
		if t:
			cover(t, big, Color(0.80, 0.78, 0.78, a * k[1]))
	# dark where it is written on, clear in the middle
	var dark := Color(0.012, 0.006, 0.008, 0.90 * a)
	var none := Color(dark, 0.0)
	draw_polygon([Vector2.ZERO, Vector2(size.x, 0), Vector2(size.x, size.y * 0.26), Vector2(0, size.y * 0.26)], [dark, dark, none, none])
	var y0 := size.y * 0.42
	var y1 := size.y * 0.70
	draw_polygon([Vector2(0, y0), Vector2(size.x, y0), Vector2(size.x, y1), Vector2(0, y1)], [none, none, dark, dark])
	draw_rect(Rect2(0, y1, size.x, size.y - y1), dark)

	var c := size.x / 2
	say(words.title, Vector2(c, 40 * u), 50 * u, fade(Color(1.0, 0.86, 0.52), a), fade(Color(0.72, 0.43, 0.12), a), 1, 0.14)
	if list.is_empty():
		return
	var n := first()
	var top := size.y - (118 + CELL.y * 2 + GAP) * u
	var s: Dictionary = list[at]
	say(s.name if s.name else words.random, Vector2(c, top - 104 * u), 58 * u, fade(BONE_TOP, a), fade(Color(0.80, 0.70, 0.56), a), 1)
	var half := (n * (CELL.x + GAP) - GAP) * u / 2
	for w: float in [-1.0, 1.0]:                          # a thread of gold under it
		draw_polygon([Vector2(c, top - 27 * u), Vector2(c + w * half, top - 26 * u), Vector2(c, top - 25 * u)], [Color(GOLD, 0.9 * a), Color(GOLD, 0), Color(GOLD, 0.9 * a)])

	var beat := 0.75 + 0.25 * sin(clock * 5.0)
	var last := Callable()
	for i in list.size():
		var row := 1 if i >= n else 0
		var many := list.size() - n if row else n
		var col := i - n if row else i
		var r := Rect2(Vector2(c + ((col - (many - 1) * 0.5) * (CELL.x + GAP) - CELL.x / 2) * u, top + row * (CELL.y + GAP) * u), CELL * u)
		var paint := func(r_: Rect2, on: bool):
			draw_rect(r_, Color(0.05, 0.02, 0.02, a))
			var t: Texture2D = pics.get(list[i].scene)
			if int(list[i].level) < 0:
				draw_rect(r_, Color(0.20, 0.03, 0.03, a) if on else Color(0.10, 0.02, 0.02, a))
				say("?", Vector2(r_.get_center().x, r_.get_center().y - 30 * u), 60 * u, fade(EMBER if on else BONE_TOP, a), fade(GOLD if on else BONE_LOW, a), 1)
			elif t:
				cover(t, r_.grow(-3 * u), Color(1, 1, 1, a) if on else Color(0.62, 0.59, 0.59, a))
			else:
				say(list[i].name, r_.get_center() - Vector2(0, 8 * u), 16 * u, fade(BONE_LOW, a), fade(BONE_LOW, a), 1)
			frame.call(self, r_, 4.0 * u, a, beat if on else 0.0)
		if i == at:
			last = paint.bind(r.grow(8 * u), true)
		else:
			paint.call(r, false)
		if up and going == 0:
			spots.append([r.grow(GAP / 2 * u), "stage %d" % i])
	if last.is_valid():
		last.call()

	# who fight, one at each end
	for i in two.size():
		var h := (CELL.y * 2 + GAP) * u
		var w := h / 1.5
		var x := maxf(c - half - 30 * u - w, 20 * u) if i == 0 else minf(c + half + 30 * u, size.x - w - 20 * u)
		var r := Rect2(x, top, w, h)
		draw_rect(r, Color(0.05, 0.02, 0.02, a))
		if two[i][1]:
			cover(two[i][1], r.grow(-3 * u), Color(1, 1, 1, a), 0.0)
		frame.call(self, r, 4.0 * u, a, 0.0)
		var h_ := minf(24 * u, 24 * u * (w + 24 * u) / width(two[i][0], 24 * u))
		say(two[i][0], Vector2(r.get_center().x, r.position.y - 16 * u - h_), h_, fade(BONE_TOP, a), fade(BONE_LOW, a), 1)

	var x := size.x - 74 * u
	for what: String in ["back", "pick"]:
		var h := 34 * u
		var kw := h if pad else width(cap(what), h * 0.42) + h * 0.55
		var w := kw + 14 * u + width(words[what], 26 * u)
		var p := Vector2(x - w, size.y - 62 * u)
		var lit := over == what
		key(what, p, h)
		say(words[what], p + Vector2(kw + 14 * u, 4 * u), 26 * u, fade(EMBER if lit else BONE_TOP, a), fade(GOLD if lit else BONE_LOW, a))
		if going == 0:
			spots.append([Rect2(p - Vector2(8, 10) * u, Vector2(w + 16 * u, h + 20 * u)), what])
		x -= w + 40 * u
	if going > 0:
		draw_rect(all, Color(0, 0, 0, smoothstep(0.1, 0.5, going)))
