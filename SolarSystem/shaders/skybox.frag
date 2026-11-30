#version 330 core

in  vec3 TexCoords;
out vec4 FragColor;

// Simple hash for procedural stars
float hash(vec3 p)
{
    p  = fract(p * vec3(443.897, 441.423, 437.195));
    p += dot(p, p.yxz + 19.19);
    return fract((p.x + p.y) * p.z);
}

void main()
{
    vec3 dir = normalize(TexCoords);

    // Deep space background gradient
    vec3 bgColor = mix(vec3(0.0, 0.0, 0.02), vec3(0.0, 0.0, 0.0), abs(dir.y));

    // Procedural stars using a grid hash
    float starDensity = 300.0;
    vec3  cell        = floor(dir * starDensity);
    float r           = hash(cell);
    float brightness  = 0.0;

    if (r > 0.997) {                // ~0.3% of cells get a star
        float size = hash(cell + 1.0);
        brightness = pow(size, 3.0) * 2.5;
    }

    // Occasional bright / colored stars
    vec3 starColor = vec3(1.0);
    float colorSeed = hash(cell + 2.0);
    if (colorSeed < 0.2)       starColor = vec3(0.7, 0.85, 1.0);  // blue-white
    else if (colorSeed < 0.35) starColor = vec3(1.0, 0.9,  0.7);  // yellow
    else if (colorSeed < 0.45) starColor = vec3(1.0, 0.6,  0.4);  // orange-red

    vec3 finalColor = bgColor + starColor * brightness;
    FragColor = vec4(finalColor, 1.0);
}
