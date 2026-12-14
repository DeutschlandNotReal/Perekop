#version 430
uniform vec2 pos;
uniform vec2 size;
uniform float Z;

out vec2 UV;

vec2 vertices[6] = vec2[](
    vec2(0,1), vec2(1,0), vec2(1,1),
    vec2(0,0), vec2(0,1), vec2(1,0)
);

void main() {
    vec2 vpos = vertices[gl_VertexID];
    vec2 clip = vpos * size + pos;

    gl_Position = vec4(clip, Z, 1.f);
    vpos.y = 1 - vpos.y;
    UV = vpos;
}