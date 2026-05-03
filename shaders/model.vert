#version 330 core

layout (location = 0) in vec3 aPosition;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoord;
layout (location = 3) in int aTriangleId;

out vec3 vNormal;
out vec2 vTexCoord;
flat out int vTriangleId;

uniform mat4 uModel;
uniform mat4 uView;
uniform mat4 uProjection;

void main() {
    mat3 normalMatrix = transpose(inverse(mat3(uModel)));
    vNormal = normalize(normalMatrix * aNormal);
    vTexCoord = aTexCoord;
    vTriangleId = aTriangleId;
    gl_Position = uProjection * uView * uModel * vec4(aPosition, 1.0);
}
