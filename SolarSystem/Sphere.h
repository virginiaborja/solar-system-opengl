#pragma once
#include <vector>
#include <GL/glew.h>

struct SphereData
{
    std::vector<float>        vertices;  // pos(3) + normal(3) + uv(2) interleaved
    std::vector<unsigned int> indices;
};

// Generates a UV sphere with given stacks and slices.
// Each vertex: x, y, z, nx, ny, nz, u, v
SphereData generateSphere(int stacks = 64, int slices = 64);
