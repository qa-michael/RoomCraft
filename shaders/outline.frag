#version 410 core
uniform vec3 color;
uniform float opacity;
out vec4 fragColor;

void main() {
    fragColor = vec4(color, opacity);
}
