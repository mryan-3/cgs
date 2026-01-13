#ifndef ORBIT_H
#define ORBIT_H

#include <vector>
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <cmath>

class Orbit {
public:
    std::vector<float> vertices;
    unsigned int VAO, VBO;

    Orbit(unsigned int segments = 128) {
        const float PI = 3.14159265359f;
        for (unsigned int i = 0; i <= segments; ++i) {
            float theta = 2.0f * PI * float(i) / float(segments);
            float x = std::cos(theta);
            float z = std::sin(theta);

            // Position
            vertices.push_back(x);
            vertices.push_back(0.0f);
            vertices.push_back(z);
            
            // Normal (dummy values to match Shader layout: location 1)
            vertices.push_back(0.0f);
            vertices.push_back(1.0f);
            vertices.push_back(0.0f);
        }

        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);

        glBindVertexArray(VAO);
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), &vertices[0], GL_STATIC_DRAW);

        // Position attribute
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);
        
        // Normal attribute
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(1);
    }

    void draw() {
        glBindVertexArray(VAO);
        glDrawArrays(GL_LINE_LOOP, 0, vertices.size() / 6);
        glBindVertexArray(0);
    }
};

#endif
