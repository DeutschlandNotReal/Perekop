#version 430
uniform mat4 VP;
layout(location = 0) in vec3 pos;
layout(location = 1) in mat3 rot;
layout(location = 4) in vec3 ext;
layout(location = 5) in vec4 col;

const int edges[24] = int[](
    0,1, 2,3, 4,5, 6,7,
    0,2, 1,3, 4,6, 5,7,
    0,4, 1,5, 2,6, 3,7
);

out vec4 fcol;

void main() {
    int i = edges[gl_VertexID];
    vec3 corner = vec3(
        i & 1, 
        (i >> 1) & 1, 
        (i >> 2) & 1
    ) * 2.0 - 1.0;

    vec4 clip = (VP * vec4(rot * (corner * ext) + pos, 1.0));
    gl_Position = clip;
    fcol = col;
}