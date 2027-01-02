extends "res://rooftop.gd"
## KAHN'S KAVE in Godot's own 3D, behind the KOMBATANTS (fighters.gd): the stage's
## own meshes and fires, read as THE ROOFTOP's are, under the light its fight has
## with HD MODELS (rooftop.gdshaderinc, cave_look; render/rgl_ff.c, roof_kind).

## Where who is shown stands, and the eye: the whole of him, and close to him
const SPOT := Vector3(-0.25, 0.0, 0.3)
const WHOLE := [Vector3(2.15, 0.86, 7.2), Vector3(2.15, 0.84, -8.0), 36.0]
const CLOSE := [Vector3(0.86, 1.36, 3.62), Vector3(0.86, 1.36, -8.0), 36.0]

const SEEN := """
	if (texture(tex, UV).a < 0.5)
		discard;
"""

## The cave in the colours of its page: brown stone, the lava's red held down
const TONED := """
vec4 kave_look(float kind, vec2 uv, vec2 gx, vec2 gy, vec3 at, vec3 px, vec3 py, vec3 n0, vec3 eye, float lt, float ao, float t)
{
	vec4 c = roof_look(kind, uv, gx, gy, at, px, py, n0, eye, lt, ao, t);
	float l = dot(c.rgb, vec3(0.35, 0.50, 0.15));
	c.rgb = mix(l * vec3(1.22, 0.96, 0.78), c.rgb, 0.50);
	return vec4(c.rgb * 1.12, c.a);
}
"""

var fires: Array = []                   # [node, places, speed]


func _init() -> void:
	kinds = {"Plane007": 40, "Object03": 40, "Plane01": 41, "Plane006": 42, "Plane008": 42, "Plane009": 42, "Dias": 43, "teeth": 43, "teeth01": 43,
			"SITTING_KHAN": 44, "ATST_Object02": 45, "Plane002": 46, "Object015": 47, "Plane001": 48}
	lit_as = "cave"


func piece(name_: String, picture: String) -> ShaderMaterial:
	var kind: int = kinds.get(name_, 49 if name_.begins_with("newfire") else 41)
	var head := "shader_type spatial;\n"
	var tail := PIECE
	if kind < 47:
		head += "render_mode ambient_light_disabled, specular_disabled, fog_disabled, cull_disabled;\n"
		tail += (SEEN if picture.begins_with("ALPHA") else "") + STONE
	else:
		head += "render_mode unshaded, cull_disabled, shadows_disabled, fog_disabled%s;\n" % (", depth_draw_never, blend_add" if kind > 47 else "")
		tail += AIR + "}"
	var m := lit_by(head + NAMES, TONED + tail.replace("roof_look(", "kave_look("))
	m.set_shader_parameter("tex", texture(picture))
	m.set_shader_parameter("kind", float(kind))
	return m


func build() -> void:
	if red == null:
		red = red_sky()
	var stage := Node3D.new()
	stage.name = "Stage"
	stage.scale = Vector3.ONE * S
	add_child(stage)
	var all := [["CAVE_LEVEL_SCENE", 1.0, Transform3D.IDENTITY]]
	for e: Array in events("CAVE_LEVEL_SCENE.events"):
		all.append([e[0], e[2], e[3]])
	for e: Array in all:
		var set_: Dictionary = await apart(e[0] + ".meshset")
		var sc := scene(e[0] + ".scene")
		for o: Array in sc.objects:
			await breathe()
			if o[0].begins_with("EVENT") or not set_.has(o[0]):
				continue
			var picture: String = set_[o[0]][1]
			var kind: int = kinds.get(o[0], 49 if o[0].begins_with("newfire") else 41)
			var places := []
			for p in o[1]:
				places.append(e[2] * sc.places[p])
			var node := put(set_[o[0]][0], piece(o[0], picture), places[0], kind in [43, 44, 46])
			var plain_ := as_is(picture, BaseMaterial3D.TRANSPARENCY_ALPHA if kind > 47 else BaseMaterial3D.TRANSPARENCY_ALPHA_SCISSOR if picture.begins_with("ALPHA")
					else BaseMaterial3D.TRANSPARENCY_DISABLED)
			if kind > 47:
				plain_.blend_mode = BaseMaterial3D.BLEND_MODE_ADD
			looks.append([node, node.material_override, plain_])
			if places.size() > 1:
				fires.append([node, places, e[1]])
			if OS.has_environment("UMK3_LOG_ROOFTOP"):
				print(e[0], " ", o[0], " ", picture, " ", kind, " ", places.size(), " ", stage.transform * node.transform * (set_[o[0]][0] as Mesh).get_aabb())
	await breathe()
	light()
	storm.look_at_from_position(Vector3(-3.6, 8.0, 4.8), Vector3.ZERO)      # over the fight, from the front
	here.background_mode = Environment.BG_COLOR
	here.background_color = Color.BLACK
	remove_child(world)
	eye.environment = world.environment


func _exit_tree() -> void:
	if world and not world.is_inside_tree():
		world.queue_free()


func own_light(on: bool) -> void:
	super(on)
	eye.environment = world.environment


## `near`: 0 the whole of him, 1 close
func look(_down: float, near := 0.0) -> void:
	var from := WHOLE
	var test := OS.get_environment("UMK3_KAVE_EYE").split_floats(" ", false)
	if test.size() == 7:
		from = [Vector3(test[0], test[1], test[2]), Vector3(test[3], test[4], test[5]), test[6]]
	var k := smoothstep(0.0, 1.0, near)
	var sway := Vector3(sin(clock * 0.13) * 0.05, sin(clock * 0.19 + 1.0) * 0.015, 0)
	eye.fov = lerpf(from[2], CLOSE[2], k)
	eye.look_at_from_position(from[0].lerp(CLOSE[0], k) + sway, from[1].lerp(CLOSE[1], k) + sway * 0.35)


func _process(delta: float) -> void:
	super(delta)
	for p: Array in fires:
		(p[0] as MeshInstance3D).transform = p[1][int(clock * TICK * p[2]) % p[1].size()]
