#version 430
out vec4 fragColor;

uniform sampler2D T;

in vec2 f_uv;

void main() {
    //fragColor = vec4(1.f, 0.f, 0.f, 1.f);
    fragColor = texture(T, f_uv);
}