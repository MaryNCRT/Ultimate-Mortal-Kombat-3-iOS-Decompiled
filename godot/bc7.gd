extends RefCounted
## The HD fighters' pictures, compressed for the card (BC7: a quarter of the
## memory, and nothing to unpack as they load). Each is compared with its
## original once compressed, and one that would look different stays whole. They
## are kept in <game>/bc7, apart; the mods' own files are never touched, and one
## changed since is made again. draw_gl.c (bc7_read) takes them.
## Image.compress is there only in Godot's editor builds, the ones the game
## runs on for now; elsewhere nothing is made and the pictures go whole.

const MARK := 0x31374255                # "UB71"
const HEAD := 64
const LEAST := 512                      # smaller ones weigh nothing
const PEAK := 42.0                      # dB, pixel by pixel
const PATCH := 12.0                     # of 255: the most a 4x4 patch may change as a whole

var game_dir := ""
var todo: Array = []
var total := 0
var made := 0
var whole := 0                          # that stay as they were
var stop := false
var hold := false                       # a fight is on: later
var report := false
var thread: Thread


static func can() -> bool:
	return OS.has_feature("editor")


## as bc7_read finds it: by its folder and name
static func key(file: String) -> String:
	var s := (file.get_base_dir().get_file() + "/" + file.get_file()).to_lower()
	var h := -3750763034362895579       # FNV-1a, 64 bits
	for c in s.to_utf8_buffer():
		h = (h ^ c) * 1099511628211
	var out := ""
	for i in 16:
		out += "0123456789abcdef"[(h >> (60 - i * 4)) & 15]
	return out + ".bc7"


static func size_of(file: String) -> int:
	var f := FileAccess.open(file, FileAccess.READ)
	return f.get_length() if f else -1


func ready_for(file: String) -> bool:
	var f := FileAccess.open(game_dir.path_join("bc7").path_join(key(file)), FileAccess.READ)
	if f == null or f.get_length() < HEAD or f.get_32() != MARK:
		return false
	f.seek(16)
	return f.get_64() == size_of(file) and f.get_64() == FileAccess.get_modified_time(file)


## What is not made yet of the mods' folders called HD
func look() -> void:
	todo.clear()
	var mods := game_dir.path_join("mods")
	for d in (DirAccess.get_directories_at(mods) if DirAccess.dir_exists_absolute(mods) else PackedStringArray()):
		if not d.begins_with("HD "):
			continue
		for f in DirAccess.get_files_at(mods.path_join(d)):
			if f.get_extension().to_lower() == "png" and not f.contains("_ZONES") and not ready_for(mods.path_join(d).path_join(f)):
				todo.append(mods.path_join(d).path_join(f))
	total = todo.size()


## All of it, behind, one at a time
func start() -> void:
	if thread or not can():
		return
	thread = Thread.new()
	thread.start(func():
		look()
		while todo and not stop:
			if hold:
				OS.delay_msec(500)
				continue
			one(todo.pop_front())
			OS.delay_msec(60), Thread.PRIORITY_LOW)


func finish() -> void:
	stop = true
	if thread:
		thread.wait_to_finish()
		thread = null


func one(file: String) -> void:
	var size := size_of(file)
	var time := FileAccess.get_modified_time(file)
	var img := Image.load_from_file(file)
	if img == null:
		return
	var w := img.get_width()
	var h := img.get_height()
	var head := PackedByteArray()
	head.resize(HEAD)
	head.encode_u32(0, MARK)
	head.encode_s32(4, w)
	head.encode_s32(8, h)
	head.encode_s64(16, size)
	head.encode_s64(24, time)
	var data := PackedByteArray()
	if maxi(w, h) >= LEAST and w % 4 == 0 and h % 4 == 0:
		img.convert(Image.FORMAT_RGBA8)
		var px := img.get_data()
		var a := mean(px, w, h)
		head.encode_float(32, bump(px, w, h))
		for k in 3:
			head.encode_float(36 + k * 4, a[k])
		img.generate_mipmaps()          # as rgl_ff.c: each level the mean of four
		var b: Image = img.duplicate()
		if b.compress_from_channels(Image.COMPRESS_BPTC, Image.USED_CHANNELS_RGBA) == OK and b.get_format() == Image.FORMAT_BPTC_RGBA:
			data = b.get_data()
			var levels := b.get_mipmap_count() + 1
			if alike(img, b, file):
				head.encode_s32(12, levels)
				made += 1
			else:
				data.clear()
				whole += 1
	var dir := game_dir.path_join("bc7")
	DirAccess.make_dir_recursive_absolute(dir)
	var to := dir.path_join(key(file))
	var f := FileAccess.open(to + ".new", FileAccess.WRITE)     # whole or not there
	if f == null:
		return
	f.store_buffer(head)
	f.store_buffer(data)
	f.close()
	DirAccess.rename_absolute(to + ".new", to)


## `b` unpacked against `a`: each pixel, and each patch of 4x4 as a whole (what
## the eye takes for blocks or for another colour)
func alike(a: Image, b: Image, file := "") -> bool:
	b.decompress()
	b.convert(Image.FORMAT_RGBA8)
	var m := first(a, 0).compute_image_metrics(first(b, 0), false)
	var p := first(a, 2).compute_image_metrics(first(b, 0, 2), false)
	if report:
		print("%s;%s;%dx%d;%.1f;%d;%.1f;%d" % [file.get_base_dir().get_file(), file.get_file(), a.get_width(), a.get_height(), m.peak_snr, m.max, p.peak_snr, p.max])
	return m.peak_snr >= PEAK and p.max <= PATCH


## one level alone; `down`: made smaller here, not the level it carries
static func first(i: Image, level: int, down := 0) -> Image:
	var w := maxi(1, i.get_width() >> level)
	var h := maxi(1, i.get_height() >> level)
	var at := i.get_mipmap_offset(level)
	var o := Image.create_from_data(w, h, false, Image.FORMAT_RGBA8, i.get_data().slice(at, at + w * h * 4))
	if down:
		o.generate_mipmaps()
		return first(o, down)
	return o


## rgl_ff.c tex_avg
static func mean(px: PackedByteArray, w: int, h: int) -> Array:
	var step := maxi(1, maxi(w, h) / 64)
	var a := [0.0, 0.0, 0.0]
	var n := 0.0
	for y in range(0, h, step):
		for x in range(0, w, step):
			var q := (y * w + x) * 4
			var wt := px[q + 3] / 255.0
			for k in 3:
				a[k] += pow(px[q + k] / 255.0, 2.2) * wt
			n += wt
	return a.map(func(v): return v / n if n > 0 else 0.0)


## rgl_ff.c tex_bump
static func bump(px: PackedByteArray, w: int, h: int) -> float:
	var step := maxi(1, maxi(w, h) / 128)
	var lum := func(x: int, y: int) -> float:
		var q := (y * w + x) * 4
		return 0.299 * px[q] + 0.587 * px[q + 1] + 0.114 * px[q + 2]
	var sum := 0.0
	var n := 0
	for y in range(1, h - 1, step):
		for x in range(1, w - 1, step):
			if px[(y * w + x) * 4 + 3] < 128:
				continue
			var gx: float = lum.call(x + 1, y - 1) + 2.0 * lum.call(x + 1, y) + lum.call(x + 1, y + 1) \
					- lum.call(x - 1, y - 1) - 2.0 * lum.call(x - 1, y) - lum.call(x - 1, y + 1)
			var gy: float = lum.call(x - 1, y + 1) + 2.0 * lum.call(x, y + 1) + lum.call(x + 1, y + 1) \
					- lum.call(x - 1, y - 1) - 2.0 * lum.call(x, y - 1) - lum.call(x + 1, y - 1)
			sum += sqrt(gx * gx + gy * gy) * (0.125 / 255.0)
			n += 1
	if n < 16 or sum / n < 0.002:
		return 0.0
	return minf(0.22 / (sum / n), 24.0)
