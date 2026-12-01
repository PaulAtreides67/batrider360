#version 450
// batrider360 test 44: intro video + logo crossfade/fade to black
// Push constants (same layout as quad.frag): a = (brightness, scan depth, outline 0/1, board's lines),
// b = (1/BR_W, 1/BR_H, BR_W, BR_H), r/g/k = SCREEN COLOR's matrix rows (xyz) and offsets (w).
layout(location = 0) in vec2 v_uv;
layout(location = 0) out vec4 o_color;
layout(set = 0, binding = 0) uniform sampler2D u_texture;
layout(push_constant) uniform Look {
	vec4 a;
	vec4 b;
	vec4 r;
	vec4 g;
	vec4 k;
} look;

void main()
{
	vec4 c = texture(u_texture, v_uv);
	o_color = vec4(c.rgb * look.a.x, look.a.y);
}