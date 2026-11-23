
#include <iostream>
#include <string>
#include <algorithm>

#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#define STB_IMAGE_IMPLEMENTATION
#include "assets/stb_image.h"

const unsigned int WIDTH = 1000;
const unsigned int HEIGHT = 700;

float blendValue = 0.5f;
int blendMode = 0;

float lastFrame = 0.0f;

const char* vertexShaderSource = R"(
#version 330 core

layout (location = 0) in vec3 aPos;
layout (location = 1) in vec2 aTexCoord;

out vec2 vTexCoord;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main()
{
    vTexCoord = aTexCoord;
    gl_Position = projection * view * model * vec4(aPos, 1.0);
}
)";

const char* fragmentShaderSource = R"(
#version 330 core

in vec2 vTexCoord;
out vec4 FragColor;

uniform sampler2D texture1;
uniform sampler2D texture2;
uniform sampler2D texture3;

uniform float blend;
uniform int blendMode;

void main()
{
    vec4 a = texture(texture1, vTexCoord);
    vec4 b = texture(texture2, vTexCoord);
    vec4 decal = texture(texture3, vTexCoord);

    if (blendMode == 0)
    {
        FragColor = mix(a, b, blend);
    }
    else if (blendMode == 1)
    {
        FragColor = a * b;
    }
    else if (blendMode == 2)
    {
        FragColor = a + b;
    }
    else if (blendMode == 3)
    {
        FragColor = clamp(a + b, 0.0, 1.0);
    }
    else if (blendMode == 4)
    {
        FragColor = mix(a, decal, decal.a);
    }
    else if (blendMode == 5)
    {
        FragColor = mix(a, b, vTexCoord.y);
    }
    else if (blendMode == 6)
    {
        float t = smoothstep(0.3, 0.7, vTexCoord.y);
        FragColor = mix(a, b, t);
    }
}
)";

unsigned int compileShader(
    unsigned int type,
    const char* source)
{
    unsigned int shader = glCreateShader(type);

    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    int success;
    char infoLog[512];

    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);

    if (!success)
    {
        glGetShaderInfoLog(shader, 512, nullptr, infoLog);
        std::cout << "Shader compilation error:\n"
                  << infoLog << std::endl;
    }

    return shader;
}

unsigned int createShaderProgram()
{
    unsigned int vertexShader =
        compileShader(GL_VERTEX_SHADER, vertexShaderSource);

    unsigned int fragmentShader =
        compileShader(GL_FRAGMENT_SHADER, fragmentShaderSource);

    unsigned int program = glCreateProgram();

    glAttachShader(program, vertexShader);
    glAttachShader(program, fragmentShader);
    glLinkProgram(program);

    int success;
    char infoLog[512];

    glGetProgramiv(program, GL_LINK_STATUS, &success);

    if (!success)
    {
        glGetProgramInfoLog(program, 512, nullptr, infoLog);
        std::cout << "Shader linking error:\n"
                  << infoLog << std::endl;
    }

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    return program;
}

unsigned int loadTexture(const std::string& path)
{
    unsigned int textureID;

    glGenTextures(1, &textureID);

    int width, height, channels;

    stbi_set_flip_vertically_on_load(true);

    unsigned char* data = stbi_load(
        path.c_str(),
        &width,
        &height,
        &channels,
        0
    );

    if (data)
    {
        GLenum format = GL_RGB;

        if (channels == 1)
            format = GL_RED;
        else if (channels == 3)
            format = GL_RGB;
        else if (channels == 4)
            format = GL_RGBA;

        glBindTexture(GL_TEXTURE_2D, textureID);

        glTexImage2D(
            GL_TEXTURE_2D,
            0,
            format,
            width,
            height,
            0,
            format,
            GL_UNSIGNED_BYTE,
            data
        );

        glGenerateMipmap(GL_TEXTURE_2D);

        glTexParameteri(
            GL_TEXTURE_2D,
            GL_TEXTURE_WRAP_S,
            GL_REPEAT
        );

        glTexParameteri(
            GL_TEXTURE_2D,
            GL_TEXTURE_WRAP_T,
            GL_REPEAT
        );

        glTexParameteri(
            GL_TEXTURE_2D,
            GL_TEXTURE_MIN_FILTER,
            GL_LINEAR_MIPMAP_LINEAR
        );

        glTexParameteri(
            GL_TEXTURE_2D,
            GL_TEXTURE_MAG_FILTER,
            GL_LINEAR
        );

        std::cout << "Loaded: " << path
                  << " | " << width << "x" << height
                  << " | channels: " << channels
                  << " | texture ID: " << textureID
                  << std::endl;
    }
    else
    {
        std::cout << "ERROR: Cannot load " << path << std::endl;
    }

    stbi_image_free(data);

    return textureID;
}

void processInput(GLFWwindow* window, float deltaTime)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)
        blendValue += 0.5f * deltaTime;

    if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)
        blendValue -= 0.5f * deltaTime;

    blendValue = std::clamp(blendValue, 0.0f, 1.0f);

    if (glfwGetKey(window, GLFW_KEY_1) == GLFW_PRESS)
        blendMode = 0;

    if (glfwGetKey(window, GLFW_KEY_2) == GLFW_PRESS)
        blendMode = 1;

    if (glfwGetKey(window, GLFW_KEY_3) == GLFW_PRESS)
        blendMode = 2;

    if (glfwGetKey(window, GLFW_KEY_4) == GLFW_PRESS)
        blendMode = 3;

    if (glfwGetKey(window, GLFW_KEY_5) == GLFW_PRESS)
        blendMode = 4;

    if (glfwGetKey(window, GLFW_KEY_6) == GLFW_PRESS)
        blendMode = 5;

    if (glfwGetKey(window, GLFW_KEY_7) == GLFW_PRESS)
        blendMode = 6;
}

int main()
{
    if (!glfwInit())
    {
        std::cout << "GLFW initialization failed!" << std::endl;
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(
        WIDTH,
        HEIGHT,
        "Lab 12 - Texture Blending",
        nullptr,
        nullptr
    );

    if (!window)
    {
        std::cout << "Window creation failed!" << std::endl;
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);

    glewExperimental = GL_TRUE;

    if (glewInit() != GLEW_OK)
    {
        std::cout << "GLEW initialization failed!" << std::endl;
        glfwTerminate();
        return -1;
    }

    glEnable(GL_DEPTH_TEST);

    std::cout << "OpenGL initialized successfully!" << std::endl;

    unsigned int shader = createShaderProgram();

    unsigned int texture1 = loadTexture("assets/container.png");
    unsigned int texture2 = loadTexture("assets/pattern.png");
    unsigned int texture3 = loadTexture("assets/logo.png");

    // Cube vertices: position (3) + texture coordinates (2)
    float vertices[] = {
        // positions              // texture coordinates
        -0.5f,-0.5f,-0.5f,        0.0f,0.0f,
         0.5f,-0.5f,-0.5f,        1.0f,0.0f,
         0.5f, 0.5f,-0.5f,        1.0f,1.0f,
         0.5f, 0.5f,-0.5f,        1.0f,1.0f,
        -0.5f, 0.5f,-0.5f,        0.0f,1.0f,
        -0.5f,-0.5f,-0.5f,        0.0f,0.0f,

        -0.5f,-0.5f, 0.5f,        0.0f,0.0f,
         0.5f,-0.5f, 0.5f,        1.0f,0.0f,
         0.5f, 0.5f, 0.5f,        1.0f,1.0f,
         0.5f, 0.5f, 0.5f,        1.0f,1.0f,
        -0.5f, 0.5f, 0.5f,        0.0f,1.0f,
        -0.5f,-0.5f, 0.5f,        0.0f,0.0f,

        -0.5f, 0.5f, 0.5f,        1.0f,0.0f,
        -0.5f, 0.5f,-0.5f,        1.0f,1.0f,
        -0.5f,-0.5f,-0.5f,        0.0f,1.0f,
        -0.5f,-0.5f,-0.5f,        0.0f,1.0f,
        -0.5f,-0.5f, 0.5f,        0.0f,0.0f,
        -0.5f, 0.5f, 0.5f,        1.0f,0.0f,

         0.5f, 0.5f, 0.5f,        1.0f,0.0f,
         0.5f, 0.5f,-0.5f,        1.0f,1.0f,
         0.5f,-0.5f,-0.5f,        0.0f,1.0f,
         0.5f,-0.5f,-0.5f,        0.0f,1.0f,
         0.5f,-0.5f, 0.5f,        0.0f,0.0f,
         0.5f, 0.5f, 0.5f,        1.0f,0.0f,

        -0.5f,-0.5f,-0.5f,        0.0f,1.0f,
         0.5f,-0.5f,-0.5f,        1.0f,1.0f,
         0.5f,-0.5f, 0.5f,        1.0f,0.0f,
         0.5f,-0.5f, 0.5f,        1.0f,0.0f,
        -0.5f,-0.5f, 0.5f,        0.0f,0.0f,
        -0.5f,-0.5f,-0.5f,        0.0f,1.0f,

        -0.5f, 0.5f,-0.5f,        0.0f,1.0f,
         0.5f, 0.5f,-0.5f,        1.0f,1.0f,
         0.5f, 0.5f, 0.5f,        1.0f,0.0f,
         0.5f, 0.5f, 0.5f,        1.0f,0.0f,
        -0.5f, 0.5f, 0.5f,        0.0f,0.0f,
        -0.5f, 0.5f,-0.5f,        0.0f,1.0f
    };

    unsigned int VAO, VBO;

    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);

    glBufferData(
        GL_ARRAY_BUFFER,
        sizeof(vertices),
        vertices,
        GL_STATIC_DRAW
    );

    glVertexAttribPointer(
        0, 3, GL_FLOAT, GL_FALSE,
        5 * sizeof(float), (void*)0
    );

    glEnableVertexAttribArray(0);

    glVertexAttribPointer(
        1, 2, GL_FLOAT, GL_FALSE,
        5 * sizeof(float),
        (void*)(3 * sizeof(float))
    );

    glEnableVertexAttribArray(1);

    glUseProgram(shader);

    // Texture samplers receive texture unit numbers, not texture IDs.
    glUniform1i(
        glGetUniformLocation(shader, "texture1"), 0
    );

    glUniform1i(
        glGetUniformLocation(shader, "texture2"), 1
    );

    glUniform1i(
        glGetUniformLocation(shader, "texture3"), 2
    );

    while (!glfwWindowShouldClose(window))
    {
        float currentFrame = (float)glfwGetTime();

        float deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        processInput(window, deltaTime);

        glClearColor(0.12f, 0.12f, 0.16f, 1.0f);

        glClear(
            GL_COLOR_BUFFER_BIT |
            GL_DEPTH_BUFFER_BIT
        );

        glUseProgram(shader);

        // Activate texture units and bind textures.
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, texture1);

        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, texture2);

        glActiveTexture(GL_TEXTURE2);
        glBindTexture(GL_TEXTURE_2D, texture3);

        glUniform1f(
            glGetUniformLocation(shader, "blend"),
            blendValue
        );

        glUniform1i(
            glGetUniformLocation(shader, "blendMode"),
            blendMode
        );

        glm::mat4 model = glm::mat4(1.0f);

        model = glm::rotate(
            model,
            currentFrame * glm::radians(35.0f),
            glm::vec3(0.5f, 1.0f, 0.0f)
        );

        glm::mat4 view = glm::translate(
            glm::mat4(1.0f),
            glm::vec3(0.0f, 0.0f, -3.0f)
        );

        glm::mat4 projection = glm::perspective(
            glm::radians(45.0f),
            (float)WIDTH / (float)HEIGHT,
            0.1f,
            100.0f
        );

        glUniformMatrix4fv(
            glGetUniformLocation(shader, "model"),
            1, GL_FALSE, glm::value_ptr(model)
        );

        glUniformMatrix4fv(
            glGetUniformLocation(shader, "view"),
            1, GL_FALSE, glm::value_ptr(view)
        );

        glUniformMatrix4fv(
            glGetUniformLocation(shader, "projection"),
            1, GL_FALSE, glm::value_ptr(projection)
        );

        glBindVertexArray(VAO);

        glDrawArrays(GL_TRIANGLES, 0, 36);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteProgram(shader);

    glfwTerminate();

    return 0;
}
