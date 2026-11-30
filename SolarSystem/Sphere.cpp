#include "Sphere.h"
#include <cmath>
#include <glm/glm.hpp>

static const float PI = 3.14159265358979323846f;

SphereData generateSphere(int stacks, int slices)
{
    SphereData data;

    for (int i = 0; i <= stacks; ++i) {
        float phi = PI * i / (float)stacks;        // 0 .. PI

        for (int j = 0; j <= slices; ++j) {
            float theta = 2.f * PI * j / (float)slices;  // 0 .. 2PI

            float x = sin(phi) * cos(theta);
            float y = cos(phi);
            float z = sin(phi) * sin(theta);

            // Position
            data.vertices.push_back(x);
            data.vertices.push_back(y);
            data.vertices.push_back(z);
            // Normal (same as position for unit sphere)
            data.vertices.push_back(x);
            data.vertices.push_back(y);
            data.vertices.push_back(z);
            // UV
            data.vertices.push_back((float)j / (float)slices);
            data.vertices.push_back((float)i / (float)stacks);
        }
    }

    // Indices
    for (int i = 0; i < stacks; ++i) {
        for (int j = 0; j < slices; ++j) {
            unsigned int first  = i * (slices + 1) + j;
            unsigned int second = first + slices + 1;

            data.indices.push_back(first);
            data.indices.push_back(second);
            data.indices.push_back(first + 1);

            data.indices.push_back(second);
            data.indices.push_back(second + 1);
            data.indices.push_back(first + 1);
        }
    }

    return data;
}
