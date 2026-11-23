#version 430
out vec4 fragColor;
in vec4 fcol;

void main() {
    fragColor = fcol;
}