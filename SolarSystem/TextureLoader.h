#pragma once
#include <string>
#include <GL/glew.h>

// Load a texture from file, return OpenGL ID.
// Falls back to a 1x1 solid-color texture if file not found.
unsigned int loadTexture(const char* path);

// Generate a solid-color 1x1 texture (r,g,b in 0-255).
unsigned int makeColorTexture(unsigned char r, unsigned char g, unsigned char b);
