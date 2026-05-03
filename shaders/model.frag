#version 330 core

in vec3 vNormal;
in vec2 vTexCoord;
flat in int vTriangleId;

out vec4 FragColor;

uniform sampler2D uTexture;
uniform vec3 uLightDir;
uniform int uSelectedTriangle;

void main() {
    vec3 baseColor = texture(uTexture, vTexCoord).rgb;
    float diffuse = max(dot(normalize(vNormal), -normalize(uLightDir)), 0.0);
    vec3 color = baseColor * (0.32 + 0.68 * diffuse);

    if (vTriangleId == uSelectedTriangle) {
        color = mix(color, vec3(1.0, 0.9, 0.05), 0.65);
    }

    FragColor = vec4(color, 1.0);
}
