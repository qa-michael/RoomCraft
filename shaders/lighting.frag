#version 410 core

in vec3 worldPosition;
in vec3 worldNormal;
in vec2 texCoord;
out vec4 fragColor;

uniform vec3 baseColor;
uniform vec3 ka;
uniform vec3 kd;
uniform vec3 ks;
uniform float shininess;
uniform sampler2D diffuseTexture;
uniform bool textured;

uniform vec3 lightPosition;
uniform vec3 lightColor;
uniform float lightIntensity;
uniform vec3 attenuation;
uniform float ambientStrength;
uniform bool lightEnabled;
uniform bool shadowsEnabled;
uniform samplerCube shadowDepth;
uniform float shadowFar;
uniform vec3 eye;
uniform vec3 towardEye;
uniform bool orthographic;

float shadowAmount(vec3 fromLight, float depth, float facing) {
    if (depth >= shadowFar || depth < 0.025) return 0.0;
    vec3 direction = fromLight / depth;
    vec3 axis = abs(direction.y) > 0.96 ? vec3(1, 0, 0) : vec3(0, 1, 0);
    vec3 tangent = normalize(cross(axis, direction));
    vec3 bitangent = cross(direction, tangent);
    float radius = 0.009 + 0.018 * depth / shadowFar;
    float bias = max(0.003, (1.0 - facing) * 0.022) + 0.0008 * depth;

    // PCF averages binary comparisons over a 3 x 3 patch of cubemap directions.
    float hits = 0.0;
    for (int y = -1; y <= 1; ++y) {
        for (int x = -1; x <= 1; ++x) {
            vec3 sampleDirection = direction + radius * (float(x) * tangent + float(y) * bitangent);
            float storedDistance = texture(shadowDepth, sampleDirection).r * shadowFar;
            hits += depth - bias > storedDistance ? 1.0 : 0.0;
        }
    }
    return hits / 9.0;
}

vec3 linearToSrgb(vec3 value) {
    value = max(value, vec3(0.0));
    return mix(1.055 * pow(value, vec3(1.0 / 2.4)) - 0.055, 12.92 * value,
               lessThanEqual(value, vec3(0.0031308)));
}

void main() {
    vec3 pigment = baseColor * (textured ? texture(diffuseTexture, texCoord).rgb : vec3(1.0));
    vec3 normal = normalize(worldNormal);
    vec3 color = ambientStrength * ka * pigment;
    if (lightEnabled) {
        vec3 toLight = lightPosition - worldPosition;
        float distanceToLight = length(toLight);
        vec3 lightDir = toLight / max(distanceToLight, 0.0001);
        float facing = max(dot(normal, lightDir), 0.0);
        if (facing > 0.0) {
            vec3 viewDir = orthographic ? towardEye : normalize(eye - worldPosition);
            vec3 sum = lightDir + viewDir;
            vec3 halfDir = sum / max(length(sum), 0.0001);
            float specular = pow(max(dot(normal, halfDir), 0.0), shininess);
            float falloff = max(dot(attenuation, vec3(1.0, distanceToLight,
                                                    distanceToLight * distanceToLight)), 0.01);
            float shadow = shadowsEnabled ? shadowAmount(-toLight, distanceToLight, facing) : 0.0;
            color += (1.0 - shadow) * lightColor * (lightIntensity / falloff)
                   * (pigment * kd * facing + ks * specular * facing);
        }
    }
    // A soft shoulder retains detail under bright lights before encoding for ImGui.
    color = (color * (1.0 + 0.25 * color)) / (1.0 + color);
    fragColor = vec4(linearToSrgb(color), 1.0);
}
