#version 430
out vec4 fragColor;
in vec2 UV;
uniform sampler2D T;

void main() {
    fragColor = texture(T, UV);
}