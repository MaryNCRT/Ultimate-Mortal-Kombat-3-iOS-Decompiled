## LEGACY's arcade machine dressed from the player's own copy, for a folder
## whose base/ui has not got its pictures (tools/godot_ui/make_covers.py made
## the project's): the same side, marquee and desk, put together from the
## game's skulls, logo, Sindel and Scorpion. What is ours of them (light,
## shade, the mark) comes in base/cabinet (tools/godot/own_fx.py).

static func read(game: Object, file: String) -> Image:
	var raw := OS.get_user_data_dir().path_join("cabinet-%d.raw" % OS.get_process_id())
	var size: int = game.picture(file, raw)
	if size == 0:
		return null
	var im := Image.create_from_data(size & 0xffff, size >> 16, false, Image.FORMAT_RGBA8, FileAccess.get_file_as_bytes(raw))
	DirAccess.remove_absolute(raw)
	return im


static func wide(im: Image, w: int) -> Image:
	var o: Image = im.duplicate()
	o.resize(w, roundi(float(im.get_height()) * w / im.get_width()), Image.INTERPOLATE_LANCZOS)
	return o


## `im` cut to w x h, `at` saying which part stays
static func fill(im: Image, w: int, h: int, at: Vector2) -> Image:
	var k := maxf(float(w) / im.get_width(), float(h) / im.get_height())
	var o: Image = im.duplicate()
	o.resize(ceili(im.get_width() * k), ceili(im.get_height() * k), Image.INTERPOLATE_LANCZOS)
	return o.get_region(Rect2i(Vector2i(Vector2(o.get_size() - Vector2i(w, h)) * at), Vector2i(w, h)))


## over it, centred at cx, with its shadow
static func put(base: Image, im: Image, cx: float, y: float, shadow := 0) -> void:
	var at := Vector2i(roundi(cx - im.get_width() / 2.0), roundi(y))
	if shadow:
		var s := Image.create_empty(im.get_width() + 4 * shadow, im.get_height() + 4 * shadow, false, Image.FORMAT_RGBA8)
		s.blit_rect(im, Rect2i(Vector2i.ZERO, im.get_size()), Vector2i.ONE * 2 * shadow)
		var whole := s.get_size()
		s.resize(maxi(2, whole.x / shadow), maxi(2, whole.y / shadow), Image.INTERPOLATE_TRILINEAR)
		s.adjust_bcs(0, 1, 1)
		s.resize(whole.x, whole.y, Image.INTERPOLATE_CUBIC)
		base.blend_rect(s, Rect2i(Vector2i.ZERO, whole), at - Vector2i.ONE * 2 * shadow + Vector2i(0, shadow / 3))
	base.blend_rect(im, Rect2i(Vector2i.ZERO, im.get_size()), at)


static func make(game: Object, res: String, ui: String) -> bool:
	var ours := ui.get_base_dir().path_join("cabinet")
	if not DirAccess.dir_exists_absolute(ours) or FileAccess.file_exists(ui.path_join("legacy_side.jpg")):
		return false
	var got := {}
	for n: String in ["FE_TITLE_BG.pvr", "FELOGO.pvr", "FE_TITLE_MAINLOGO.PNG", "SINDEL_VERSUS.PNG", "SCORPION_VERSUS.PNG"]:
		got[n] = read(game, res.path_join("Textures/" + n))
		if got[n] == null:
			return false
	for n: String in ["side", "side_top", "marquee", "marquee_top", "desk"]:
		got[n] = Image.load_from_file(ours.path_join(n + ".png"))
		if got[n] == null:
			return false
		got[n].convert(Image.FORMAT_RGBA8)
	var bones: Image = got["FE_TITLE_BG.pvr"].get_region(Rect2i(0, 0, 1024, 760))
	var logo: Image = got["FE_TITLE_MAINLOGO.PNG"].get_region(Rect2i(0, 0, 934, 372))
	var three: Image = got["FELOGO.pvr"].get_region(Rect2i(160, 246, 350, 400))

	var side := fill(bones, 768, 1824, Vector2(0.3, 0.5))
	put(side, got.side, 384, 0)
	var who: Image = got["SINDEL_VERSUS.PNG"]
	who = wide(who.get_region(who.get_used_rect()), 470)
	for y in mini(110, who.get_height()):           # she ends in the dark, over him
		for x in who.get_width():
			var c := who.get_pixel(x, who.get_height() - 1 - y)
			c.a *= y / 110.0
			who.set_pixel(x, who.get_height() - 1 - y, c)
	put(side, who, 196, 450, 24)
	who = got["SCORPION_VERSUS.PNG"]
	put(side, wide(who.get_region(who.get_used_rect()), 610), 312, 905, 30)
	put(side, got.side_top, 384, 0)
	put(side, wide(three, 270), 320, 60, 20)

	var marquee := fill(bones, 1024, 264, Vector2(0.5, 0.22))
	put(marquee, got.marquee, 512, 0)
	put(marquee, wide(logo, 592), 512, 14, 14)
	put(marquee, got.marquee_top, 512, 0)
	put(got.desk, wide(three, 96), 527, 400, 8)

	# the header's dragon: the logo's medallion
	var coin := logo.get_region(Rect2i(467 - 96, 224 - 96, 192, 192))
	coin.resize(400, 400, Image.INTERPOLATE_LANCZOS)
	for y in 400:
		for x in 400:
			var c := coin.get_pixel(x, y)
			c.a *= clampf(198.0 - Vector2(x - 199.5, y - 199.5).length(), 0, 1)
			coin.set_pixel(x, y, c)
	coin.save_png(ui.path_join("emblem.png"))
	marquee.save_jpg(ui.path_join("legacy_marquee.jpg"), 0.92)
	got.desk.save_jpg(ui.path_join("legacy_desk.jpg"), 0.92)
	side.save_jpg(ui.path_join("legacy_side.jpg"), 0.92)            # last: with it there, all are
	return true
