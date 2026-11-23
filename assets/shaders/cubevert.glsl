#version 430
uniform mat4 VP;
uniform mat3 rot;
uniform vec3 pos;
uniform vec3 ext;
uniform vec4 col;

const int tris[36] = int[](
    0,4,2, 2,4,6,
    1,3,5, 3,7,5,
    0,1,4, 1,5,4,
    2,6,3, 3,6,7,
    0,2,1, 1,2,3,
    4,5,6, 5,7,6
);

out vec4 fcol;

void main() {
    int i = tris[gl_VertexID];
    vec3 corner = vec3(
        i & 1, 
        (i >> 1) & 1, 
        (i >> 2) & 1
    ) * 2.0 - 1.0;

    vec4 clip = (VP * vec4(rot * (corner * ext) + pos, 1.0));
    gl_Position = clip;
    fcol = col / (gl_VertexID * 0.05f + 1);
}