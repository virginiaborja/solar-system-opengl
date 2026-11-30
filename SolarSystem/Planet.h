#pragma once
#include <string>
#include <glm/glm.hpp>
#include <GL/glew.h>

struct Planet
{
    std::string name;

    // Rendering
    float       radius;          // Display radius (AU-ish scale)
    glm::vec3   color;           // Fallback color (used to tint procedural texture)

    // Orbit
    float       orbitRadius;     // Distance from Sun
    float       orbitSpeed;      // Radians per second (sim time)
    float       orbitAngle;      // Current angle in radians

    // Elliptical orbit
    float orbitSemiMajor;     // a (long axis)
    float orbitSemiMinor;     // b (short axis)
    float orbitInclination;   // tilt in degrees

    // Rotation
    float       rotationSpeed;   // Self-rotation radians per second
    float       rotationAngle;   // Current self-rotation
    float       axialTilt;       // Degrees

    // Texture
    unsigned int textureID;      // OpenGL texture handle (0 = none)

    // Flags
    bool        hasRings;        // Saturn
    bool        isSun;

    // Moon data (simplified: single moon per planet)
    bool        hasMoon;
    float       moonRadius;
    float       moonOrbitRadius;
    float       moonOrbitSpeed;
    float       moonOrbitAngle;
    unsigned int moonTextureID;
};
