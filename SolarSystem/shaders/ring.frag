#version 330 core

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoord;

out vec4 FragColor;

uniform vec3 lightPos;
uniform vec3 viewPos;

void main()
{
    // Distance from center (0.5 = inner edge, 1.0 = outer edge mapped via UV)
    float dist = length(TexCoord - vec2(0.5)) * 2.0;

    // Discard fragments outside the ring
    if (dist < 0.3 || dist > 1.0) discard;

    // Banded ring color — golden/brown tones
    float band = fract(dist * 12.0);
    vec3  ringColor;
    if (band < 0.3)      ringColor = vec3(0.75, 0.65, 0.50);
    else if (band < 0.6) ringColor = vec3(0.60, 0.50, 0.38);
    else                 ringColor = vec3(0.85, 0.78, 0.62);

    // Simple diffuse lighting
    vec3  norm     = vec3(0.0, 1.0, 0.0);
    vec3  lightDir = normalize(lightPos - FragPos);
    float diff     = max(dot(norm, lightDir), 0.15);

    // Fade alpha near edges for soft look
    float alpha = 1.0 - smoothstep(0.85, 1.0, dist);
    alpha *= smoothstep(0.3, 0.38, dist);
    alpha *= 0.75;

    FragColor = vec4(ringColor * diff, alpha);
}
