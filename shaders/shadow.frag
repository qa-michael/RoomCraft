#version 410 core
in vec3 worldPosition;
uniform vec3 lightPosition;
uniform float shadowFar;

void main() {
    // Radial depth is comparable across all six cubemap faces.
    gl_FragDepth = length(worldPosition - lightPosition) / shadowFar;
}
