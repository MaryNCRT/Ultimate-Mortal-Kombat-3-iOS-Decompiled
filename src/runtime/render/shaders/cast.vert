// The shadow casters' vertex stage, for Vulkan (rgl_vk.c vk_casters). The
// triangles arrive as they are in the world, xyz and the caster's id, sent
// once a frame; the light's or a cube face's matrix comes per instance, so
// the GPU places them for each map instead of the CPU. The rest as ff.vert.
#version 450
layout(location = 0) in vec4 wp;
layout(location = 1) in vec4 m0;
layout(location = 2) in vec4 m1;
layout(location = 3) in vec4 m2;
layout(location = 4) in vec4 m3;
layout(location = 5) in vec4 opt;       // x: the fighters only (id 0 is the stage)
layout(location = 0) out vec4 v_col;
layout(location = 1) out vec2 v_uv;
layout(location = 2) out vec4 v_sh;
layout(location = 3) out vec3 v_n;
layout(location = 4) out vec3 v_p;
void main()
{
    vec4 pos = m0 * wp.x + m1 * wp.y + m2 * wp.z + m3;
    v_col = vec4(1.0);
    v_uv = vec2(0.0);
    v_sh = vec4(wp.w, 0.0, 0.0, 0.0);
    v_n = vec3(0.0);
    v_p = vec3(0.0);
    if (opt.x > 0.0 && wp.w == 0.0)
        pos = vec4(2.0, 2.0, 2.0, 1.0); // outside: the whole triangle goes
    gl_Position = vec4(pos.x, -pos.y, (pos.z + pos.w) * 0.5, pos.w);
}
