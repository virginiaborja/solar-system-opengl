#version 330 core

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoord;

out vec4 FragColor;

uniform sampler2D uTexture;
uniform vec3      viewPos;

void main()
{
    vec4 texColor = texture(uTexture, TexCoord);

    // Fresnel-based rim glow
    vec3  norm     = normalize(Normal);
    vec3  viewDir  = normalize(viewPos - FragPos);
    float rim      = 1.0 - max(dot(norm, viewDir), 0.0);
    rim = pow(rim, 2.5);

    // Warm corona color
    vec3 glowColor = vec3(1.0, 0.5, 0.05) * rim * 1.8;

    vec3 finalColor = texColor.rgb + glowColor;
    FragColor = vec4(finalColor, 1.0);
}
