#version 330 core
layout (location = 0) in vec3 aPos;     // ตรงกับ Mesh: position
layout (location = 1) in vec2 aUV;      // ตรงกับ Mesh: uv
layout (location = 2) in vec3 aNormal;  // ตรงกับ Mesh: normal

out vec2 vUV;
out vec3 FragPos;   // ตำแหน่งจุดใน world-space
out vec3 Normal;    // นอร์มัลใน world-space

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main() {
    // world-space
    vec4 worldPos = model * vec4(aPos, 1.0);
    FragPos = worldPos.xyz;

    // แปลง normal ให้ถูกต้อง (รองรับ scale/rotate)
    mat3 normalMatrix = mat3(transpose(inverse(model)));
    Normal = normalize(normalMatrix * aNormal);

    vUV = aUV;

    gl_Position = projection * view * worldPos;
}
