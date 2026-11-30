#version 330 core

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoord;

out vec4 FragColor;

uniform sampler2D uTexture;
uniform vec3      lightPos;       // Sun position (world space)
uniform vec3      viewPos;        // Camera position
uniform bool      isSun;          // Skip lighting for the Sun itself
uniform vec3      objectColor;    // Fallback color if no texture

void main()
{
    vec4 texColor = texture(uTexture, TexCoord);

    if (isSun) {
        // Sun emits its own light — output full brightness
        FragColor = texColor;
        return;
    }

    // --- Phong Lighting ---
    vec3 color = texColor.rgb;

    // Ambient
    float ambientStrength = 0.05;
    vec3 ambient = ambientStrength * color;

    // Diffuse
    vec3 norm     = normalize(Normal);
    vec3 lightDir = normalize(lightPos - FragPos);
    float diff    = max(dot(norm, lightDir), 0.0);
    vec3 diffuse  = diff * color;

    // Specular
    float specularStrength = 0.3;
    vec3 viewDir    = normalize(viewPos - FragPos);
    vec3 reflectDir = reflect(-lightDir, norm);
    float spec      = pow(max(dot(viewDir, reflectDir), 0.0), 32.0);
    vec3 specular   = specularStrength * spec * vec3(1.0, 1.0, 1.0);

    vec3 result = ambient + diffuse + specular;
    FragColor   = vec4(result, texColor.a);
}
