#version 330 core

in vec3 fragPosition;
in vec3 fragNormal;
in vec3 fragColor;

out vec4 outColor;

uniform vec3 lightDir;

void main() {
    vec3 normal = normalize(fragNormal);
    float diffuse = max(0.0, dot(lightDir, normal));
    float ambient = 0.35;
    vec3 lit = (diffuse + ambient) * fragColor;
    outColor = vec4(lit, 1.0);
}
