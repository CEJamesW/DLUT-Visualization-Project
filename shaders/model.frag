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
    float normalLength = length(vNormal);
    vec3 normal = normalLength > 0.000001 ? vNormal / normalLength : vec3(0.0, 0.0, 1.0);
    float lightLength = length(uLightDir);
    vec3 lightDir = lightLength > 0.000001 ? uLightDir / lightLength : vec3(0.0, 0.0, -1.0);
    float diffuse = max(dot(normal, -lightDir), 0.0);
    vec3 color = baseColor * (0.32 + 0.68 * diffuse);

    if (vTriangleId == uSelectedTriangle) {
        color = mix(color, vec3(1.0, 0.9, 0.05), 0.65);
    }

    FragColor = vec4(color, 1.0);
}
