#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "shader.h"
#include "camera.h"
#include "sphere.h"
#include "orbit.h"

#include <iostream>

void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void mouse_callback(GLFWwindow* window, double xpos, double ypos);
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset);
void processInput(GLFWwindow *window);

const unsigned int SCR_WIDTH = 1280;
const unsigned int SCR_HEIGHT = 720;

Camera camera(glm::vec3(0.0f, 10.0f, 30.0f));
float lastX = SCR_WIDTH / 2.0f;
float lastY = SCR_HEIGHT / 2.0f;
bool firstMouse = true;

float deltaTime = 0.0f;
float lastFrame = 0.0f;

struct Planet {
    std::string name;
    float distance;
    float radius;
    float orbitSpeed;
    float rotationSpeed;
    glm::vec3 color;
};

int main() {
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Solar System Simulator", NULL, NULL);
    if (window == NULL) {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);

    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cout << "Failed to initialize GLAD" << std::endl;
        return -1;
    }

    glEnable(GL_DEPTH_TEST);

    Shader ourShader("shaders/vertex.glsl", "shaders/fragment.glsl");
    Sphere sphere(64, 64);
    Orbit orbit(128);

    std::vector<Planet> planets = {
        {"Sun",     0.0f,  3.0f, 0.0f,  0.2f, glm::vec3(1.0f, 0.8f, 0.0f)},
        {"Mercury", 5.0f,  0.4f, 1.5f,  0.5f, glm::vec3(0.7f, 0.7f, 0.7f)},
        {"Venus",   8.0f,  0.9f, 1.1f,  0.4f, glm::vec3(0.9f, 0.6f, 0.2f)},
        {"Earth",   12.0f, 1.0f, 1.0f,  1.0f, glm::vec3(0.2f, 0.5f, 1.0f)},
        {"Mars",    16.0f, 0.5f, 0.8f,  0.9f, glm::vec3(0.9f, 0.3f, 0.1f)},
        {"Jupiter", 22.0f, 2.0f, 0.4f,  2.0f, glm::vec3(0.8f, 0.7f, 0.5f)},
        {"Saturn",  28.0f, 1.7f, 0.3f,  1.8f, glm::vec3(0.9f, 0.8f, 0.6f)}
    };

    while (!glfwWindowShouldClose(window)) {
        float currentFrame = glfwGetTime();
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        processInput(window);

        glClearColor(0.05f, 0.05f, 0.05f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        ourShader.use();
        ourShader.setVec3("lightPos", glm::vec3(0.0f, 0.0f, 0.0f));
        ourShader.setVec3("viewPos", camera.Position);

        glm::mat4 projection = glm::perspective(glm::radians(camera.Zoom), (float)SCR_WIDTH / (float)SCR_HEIGHT, 0.1f, 100.0f);
        glm::mat4 view = camera.GetViewMatrix();
        ourShader.setMat4("projection", projection);
        ourShader.setMat4("view", view);

        // Draw Orbits
        for (const auto& planet : planets) {
            if (planet.distance > 0.0f) {
                glm::mat4 model = glm::mat4(1.0f);
                model = glm::scale(model, glm::vec3(planet.distance)); // Scale unit circle
                ourShader.setMat4("model", model);
                ourShader.setVec3("objectColor", glm::vec3(0.2f, 0.2f, 0.2f)); // Faint Grey
                ourShader.setBool("isSun", true); // Unlit
                orbit.draw();
            }
        }

        // Draw Planets
        for (const auto& planet : planets) {
            glm::mat4 planetModel = glm::mat4(1.0f);
            
            // 1. Planet Orbit (Rotation around Sun)
            if (planet.distance > 0.0f) {
                float orbitAngle = currentFrame * planet.orbitSpeed;
                planetModel = glm::rotate(planetModel, orbitAngle, glm::vec3(0.0f, 1.0f, 0.0f));
                planetModel = glm::translate(planetModel, glm::vec3(planet.distance, 0.0f, 0.0f));
            }

            // Save this matrix for the Moon (Hierarchical Transformation)
            glm::mat4 planetPositionOnly = planetModel;

            // 2. Planet Self Rotation
            planetModel = glm::rotate(planetModel, currentFrame * planet.rotationSpeed, glm::vec3(0.0f, 1.0f, 0.0f));
            
            // 3. Planet Scale
            planetModel = glm::scale(planetModel, glm::vec3(planet.radius));

            ourShader.setMat4("model", planetModel);
            ourShader.setVec3("objectColor", planet.color);
            ourShader.setBool("isSun", (planet.name == "Sun"));
            sphere.draw();

            // Add a Moon for Earth
            if (planet.name == "Earth") {
                // Moon Orbit Path
                glm::mat4 moonOrbitModel = planetPositionOnly;
                moonOrbitModel = glm::scale(moonOrbitModel, glm::vec3(2.0f)); // Moon distance
                ourShader.setMat4("model", moonOrbitModel);
                ourShader.setVec3("objectColor", glm::vec3(0.3f, 0.3f, 0.3f));
                ourShader.setBool("isSun", true);
                orbit.draw();

                glm::mat4 moonModel = planetPositionOnly; // Start from Earth's position
                
                // 1. Moon Orbit around Earth
                float moonOrbitAngle = currentFrame * 2.0f;
                moonModel = glm::rotate(moonModel, moonOrbitAngle, glm::vec3(0.0f, 1.0f, 0.0f));
                moonModel = glm::translate(moonModel, glm::vec3(2.0f, 0.0f, 0.0f));
                
                // 2. Moon Scale
                moonModel = glm::scale(moonModel, glm::vec3(0.25f));
                
                ourShader.setMat4("model", moonModel);
                ourShader.setVec3("objectColor", glm::vec3(0.7f, 0.7f, 0.7f));
                ourShader.setBool("isSun", false);
                sphere.draw();
            }
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}

void processInput(GLFWwindow *window) {
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        camera.ProcessKeyboard(FORWARD, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        camera.ProcessKeyboard(BACKWARD, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        camera.ProcessKeyboard(LEFT, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        camera.ProcessKeyboard(RIGHT, deltaTime);
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
}

void mouse_callback(GLFWwindow* window, double xpos, double ypos) {
    if (firstMouse) {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }

    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos; // reversed since y-coordinates go from bottom to top

    lastX = xpos;
    lastY = ypos;

    camera.ProcessMouseMovement(xoffset, yoffset);
}

void scroll_callback(GLFWwindow* window, double xoffset, double yoffset) {
    camera.ProcessMouseScroll(yoffset);
}
