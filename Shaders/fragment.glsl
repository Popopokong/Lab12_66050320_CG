#version 330 core
in vec2 vUV;
in vec3 FragPos;   
in vec3 Normal;    

out vec4 FragColor;

uniform sampler2D uTex;
uniform vec3 lightColour;  // สีไฟ (เช่น cyan หรือ white)
uniform vec3 lightPos;     // ตำแหน่งไฟใน world-space
uniform vec3 viewPos;      // ตำแหน่งกล้องใน world-space

// --- Ambient ---
vec3 ambientLight() {
    float ambientStrength = 0.2;      // 20%
    return lightColour * ambientStrength;
}

// --- Diffuse (Lambert) ---
vec3 diffuseLight() {
    float diffuseStrength = 0.5;
    vec3 L = normalize(lightPos - FragPos); // light direction
    vec3 N = normalize(Normal);
    float diff = max(dot(N, L), 0.0);
    return lightColour * diff * diffuseStrength;
}

// --- Specular (Phong) ---
vec3 specularLight() {
    float specularStrength = 0.8;
    float shininess = 64.0;

    vec3 L = normalize(lightPos - FragPos);
    vec3 N = normalize(Normal);
    vec3 V = normalize(viewPos - FragPos);   // view dir
    vec3 R = reflect(-L, N);                 // reflect(-L) คือทิศสะท้อน

    float spec = pow(max(dot(V, R), 0.0), shininess);
    return lightColour * spec * specularStrength;
}

void main() {
    vec3 lighting = ambientLight() + diffuseLight() + specularLight();
    vec4 texCol = texture(uTex, vUV);
    FragColor = texCol * vec4(lighting, 1.0);
}
