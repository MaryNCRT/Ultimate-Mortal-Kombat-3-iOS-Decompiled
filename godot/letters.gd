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
var widths := {}


static func folder() -> String:
	return ProjectSettings.globalize_path("res://ui") if OS.has_feature("editor") \
			else OS.get_executable_path().get_base_dir().path_join("ui")


func load_pictures() -> void:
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
	WorkerThreadPool.wait_for_group_task_completion(job)
	for i in names.size():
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
			lines.clear()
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
	if pad and what != "move":
		var c := p + Vector2(h * 0.5, h * 0.5)
		draw_circle(c, h * 0.52, Color(0.05, 0.05, 0.055), true, -1, true)
		draw_circle(c, h * 0.46, Color(0.55, 0.53, 0.50), false, h * 0.05, true)
		var tint: Color = {"pick": Color(0.55, 0.85, 0.30), "options": Color(0.98, 0.80, 0.25)}.get(what, Color(0.92, 0.25, 0.20))
		say({"pick": "A", "options": "Y"}.get(what, "B"), c - Vector2(0, h * 0.27), h * 0.54, tint, tint, 1)
		return h
	var label := cap(what)
	var w := h * 1.5 if what == "move" else width(label, h * 0.42) + h * 0.55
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
