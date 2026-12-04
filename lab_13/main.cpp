#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#define STB_IMAGE_IMPLEMENTATION
#include "assets/stb_image.h"

namespace
{
constexpr int width = 1000;
constexpr int height = 700;

constexpr float vertices[] = {
    // position              UV      outward normal
    // Back
    -0.5f, -0.5f, -0.5f,   0.0f, 0.0f,    0,  0, -1,
     0.5f,  0.5f, -0.5f,   1.0f, 1.0f,    0,  0, -1,
     0.5f, -0.5f, -0.5f,   1.0f, 0.0f,    0,  0, -1,
     0.5f,  0.5f, -0.5f,   1.0f, 1.0f,    0,  0, -1,
    -0.5f, -0.5f, -0.5f,   0.0f, 0.0f,    0,  0, -1,
    -0.5f,  0.5f, -0.5f,   0.0f, 1.0f,    0,  0, -1,
    // Front
    -0.5f, -0.5f,  0.5f,   0.0f, 0.0f,    0,  0,  1,
     0.5f, -0.5f,  0.5f,   1.0f, 0.0f,    0,  0,  1,
     0.5f,  0.5f,  0.5f,   1.0f, 1.0f,    0,  0,  1,
     0.5f,  0.5f,  0.5f,   1.0f, 1.0f,    0,  0,  1,
    -0.5f,  0.5f,  0.5f,   0.0f, 1.0f,    0,  0,  1,
    -0.5f, -0.5f,  0.5f,   0.0f, 0.0f,    0,  0,  1,
    // Left
    -0.5f,  0.5f,  0.5f,   1.0f, 0.0f,   -1,  0,  0,
    -0.5f,  0.5f, -0.5f,   1.0f, 1.0f,   -1,  0,  0,
    -0.5f, -0.5f, -0.5f,   0.0f, 1.0f,   -1,  0,  0,
    -0.5f, -0.5f, -0.5f,   0.0f, 1.0f,   -1,  0,  0,
    -0.5f, -0.5f,  0.5f,   0.0f, 0.0f,   -1,  0,  0,
    -0.5f,  0.5f,  0.5f,   1.0f, 0.0f,   -1,  0,  0,
    // Right
     0.5f,  0.5f,  0.5f,   1.0f, 0.0f,    1,  0,  0,
     0.5f, -0.5f, -0.5f,   0.0f, 1.0f,    1,  0,  0,
     0.5f,  0.5f, -0.5f,   1.0f, 1.0f,    1,  0,  0,
     0.5f, -0.5f, -0.5f,   0.0f, 1.0f,    1,  0,  0,
     0.5f,  0.5f,  0.5f,   1.0f, 0.0f,    1,  0,  0,
     0.5f, -0.5f,  0.5f,   0.0f, 0.0f,    1,  0,  0,
    // Bottom
    -0.5f, -0.5f, -0.5f,   0.0f, 1.0f,    0, -1,  0,
     0.5f, -0.5f, -0.5f,   1.0f, 1.0f,    0, -1,  0,
     0.5f, -0.5f,  0.5f,   1.0f, 0.0f,    0, -1,  0,
     0.5f, -0.5f,  0.5f,   1.0f, 0.0f,    0, -1,  0,
    -0.5f, -0.5f,  0.5f,   0.0f, 0.0f,    0, -1,  0,
    -0.5f, -0.5f, -0.5f,   0.0f, 1.0f,    0, -1,  0,
    // Top
    -0.5f,  0.5f, -0.5f,   0.0f, 1.0f,    0,  1,  0,
     0.5f,  0.5f,  0.5f,   1.0f, 0.0f,    0,  1,  0,
     0.5f,  0.5f, -0.5f,   1.0f, 1.0f,    0,  1,  0,
     0.5f,  0.5f,  0.5f,   1.0f, 0.0f,    0,  1,  0,
    -0.5f,  0.5f, -0.5f,   0.0f, 1.0f,    0,  1,  0,
    -0.5f,  0.5f,  0.5f,   0.0f, 0.0f,    0,  1,  0,
};

const char* vertexInputs = R"(
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec2 aTexCoord;
layout(location = 2) in vec3 aNormal;
uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
)";

// The two shading modes evaluate the same equation at different locations.
const char* lighting = R"(
uniform vec3 lightPos;
uniform vec3 lightColor;
uniform vec3 secondLightPos;
uniform vec3 secondLightColor;
uniform vec3 lightDirection;
uniform float ambientStrength;
uniform bool clampDiffuse;
uniform bool directional;
uniform bool twoLights;
uniform bool gouraud;

float lambert(vec3 norm, vec3 direction)
{
    float cosine = dot(norm, direction);
    return clampDiffuse ? max(cosine, 0.0) : cosine;
}

vec3 lightAt(vec3 position, vec3 norm)
{
    vec3 direction = directional
                   ? normalize(-lightDirection)
                   : normalize(lightPos - position);
    vec3 ambientColor = twoLights ? lightColor + secondLightColor : lightColor;
    vec3 ambient = ambientStrength * ambientColor;
    vec3 diffuse = lambert(norm, direction) * lightColor;
    if (twoLights)
        diffuse += lambert(norm, normalize(secondLightPos - position)) * secondLightColor;
    return ambient + diffuse;
}
)";

const std::string litVertex = std::string("#version 330 core\n") + vertexInputs + lighting + R"(
uniform mat3 normalMatrix;
out vec3 FragPos;
out vec3 Normal;
out vec2 vTexCoord;
out vec3 LightResult;

void main()
{
    FragPos = vec3(model * vec4(aPos, 1.0));
    Normal = normalMatrix * aNormal;
    vTexCoord = aTexCoord;
    if (gouraud)
        LightResult = lightAt(FragPos, normalize(Normal));
    gl_Position = projection * view * vec4(FragPos, 1.0);
}
)";

const std::string litFragment = std::string("#version 330 core\n") + lighting + R"(
in vec3 FragPos;
in vec3 Normal;
in vec2 vTexCoord;
in vec3 LightResult;
out vec4 FragColor;
uniform sampler2D ourTexture;

void main()
{
    vec3 illumination = gouraud ? LightResult : lightAt(FragPos, normalize(Normal));
    FragColor = vec4(illumination, 1.0) * texture(ourTexture, vTexCoord);
}
)";

const std::string lampVertex = std::string("#version 330 core\n") + vertexInputs + R"(
void main()
{
    gl_Position = projection * view * model * vec4(aPos, 1.0);
}
)";

const char* lampFragment = R"(#version 330 core
out vec4 FragColor;
void main()
{
    FragColor = vec4(1.0);
}
)";

GLuint compileShader(GLenum type, const std::string& source)
{
    GLuint shader = glCreateShader(type);
    const char* text = source.c_str();
    glShaderSource(shader, 1, &text, nullptr);
    glCompileShader(shader);

    GLint compiled = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (!compiled)
    {
        char log[2048];
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        glDeleteShader(shader);
        throw std::runtime_error(std::string("Shader compilation failed: ") + log);
    }
    return shader;
}

GLuint createProgram(const std::string& vertexSource, const std::string& fragmentSource)
{
    GLuint vertex = compileShader(GL_VERTEX_SHADER, vertexSource);
    GLuint fragment = compileShader(GL_FRAGMENT_SHADER, fragmentSource);
    GLuint program = glCreateProgram();
    glAttachShader(program, vertex);
    glAttachShader(program, fragment);
    glLinkProgram(program);
    glDeleteShader(vertex);
    glDeleteShader(fragment);

    GLint linked = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &linked);
    if (!linked)
    {
        char log[2048];
        glGetProgramInfoLog(program, sizeof(log), nullptr, log);
        glDeleteProgram(program);
        throw std::runtime_error(std::string("Shader linking failed: ") + log);
    }
    return program;
}

GLuint loadTexture()
{
    const char* path = LAB13_ASSET_DIR "/container.png";
    int imageWidth, imageHeight, channels;
    stbi_set_flip_vertically_on_load(true);
    unsigned char* pixels = stbi_load(path, &imageWidth, &imageHeight, &channels, STBI_rgb_alpha);
    if (!pixels)
        throw std::runtime_error(std::string("Cannot load texture: ") + path);

    GLuint texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, imageWidth, imageHeight, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    stbi_image_free(pixels);
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    return texture;
}

enum class Mode { Basic, Orbit, Clamp, Normals, Ambient, Shading, Directional, Color, TwoLights };
constexpr Mode modes[] = {Mode::Basic, Mode::Orbit, Mode::Clamp, Mode::Normals, Mode::Ambient,
                          Mode::Shading, Mode::Directional, Mode::Color, Mode::TwoLights};
constexpr const char* modeNames[] = {"Basic", "Orbit", "Diffuse sign", "Normal matrix", "Ambient",
                                     "Shading", "Directional", "Color", "Two lights"};

struct Scene
{
    Mode mode = Mode::Basic;
    float ambient = 0.1f;
    float yaw = 0.0f;
    float pitch = 0.0f;
    bool clampDiffuse = true;
    bool correctNormals = true;
    bool gouraud = false;
    bool showLamp = false;
};

Scene makeScene(Mode mode)
{
    Scene scene;
    scene.mode = mode;
    if (mode == Mode::Clamp)
    {
        scene.ambient = 0.4f;
        scene.clampDiffuse = false;
    }
    scene.gouraud = mode == Mode::Shading;
    scene.showLamp = mode == Mode::Orbit || mode == Mode::Color || mode == Mode::TwoLights;
    return scene;
}

struct TransformUniforms
{
    GLint model;
    GLint view;
    GLint projection;

    explicit TransformUniforms(GLuint program)
        : model(glGetUniformLocation(program, "model")),
          view(glGetUniformLocation(program, "view")),
          projection(glGetUniformLocation(program, "projection"))
    {
    }

    void setCamera(const glm::mat4& viewMatrix, const glm::mat4& projectionMatrix) const
    {
        glUniformMatrix4fv(view, 1, GL_FALSE, glm::value_ptr(viewMatrix));
        glUniformMatrix4fv(projection, 1, GL_FALSE, glm::value_ptr(projectionMatrix));
    }

    void draw(const glm::mat4& modelMatrix) const
    {
        glUniformMatrix4fv(model, 1, GL_FALSE, glm::value_ptr(modelMatrix));
        glDrawArrays(GL_TRIANGLES, 0, 36);
    }
};

struct Renderer
{
    GLuint shader;
    GLuint lamp;
    TransformUniforms transform;
    TransformUniforms lampTransform;
    GLint normalMatrix;
    GLuint texture;
    GLuint vao, vbo;

    Renderer()
        : shader(createProgram(litVertex, litFragment)),
          lamp(createProgram(lampVertex, lampFragment)),
          transform(shader), lampTransform(lamp),
          normalMatrix(glGetUniformLocation(shader, "normalMatrix")),
          texture(loadTexture())
    {
        glGenVertexArrays(1, &vao);
        glGenBuffers(1, &vbo);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

        constexpr GLsizei stride = 8 * sizeof(float);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, nullptr);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, stride,
                              reinterpret_cast<void*>(3 * sizeof(float)));
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, stride,
                              reinterpret_cast<void*>(5 * sizeof(float)));
        glEnableVertexAttribArray(2);

        glEnable(GL_DEPTH_TEST);
        glEnable(GL_CULL_FACE);
        glClearColor(0.12f, 0.12f, 0.16f, 1.0f);
        glUseProgram(shader);
        glUniform1i(glGetUniformLocation(shader, "ourTexture"), 0);
    }

    ~Renderer()
    {
        glDeleteVertexArrays(1, &vao);
        glDeleteBuffers(1, &vbo);
        glDeleteTextures(1, &texture);
        glDeleteProgram(shader);
        glDeleteProgram(lamp);
    }

    void drawCube(const glm::mat4& model, bool correctNormals) const
    {
        const glm::mat3 linear(model);
        const glm::mat3 normal = correctNormals ? glm::transpose(glm::inverse(linear)) : linear;
        glUniformMatrix3fv(normalMatrix, 1, GL_FALSE, glm::value_ptr(normal));
        transform.draw(model);
    }

    void drawLamp(const glm::vec3& position) const
    {
        glm::mat4 model = glm::translate(glm::mat4(1.0f), position);
        lampTransform.draw(glm::scale(model, glm::vec3(0.1f)));
    }

    void render(const Scene& scene, float time, int frameWidth, int frameHeight) const
    {
        const bool directional = scene.mode == Mode::Directional;
        const bool twoLights = scene.mode == Mode::TwoLights;
        glm::vec3 lightPos(1.2f, 1.0f, 2.0f);
        glm::vec3 lightColor(1.0f);
        const glm::vec3 secondLightPos(-1.35f, 0.3f, 1.15f);
        const glm::vec3 secondLightColor(0.10f, 0.25f, 1.0f);
        glm::vec3 eye(2.1f, 1.55f, 3.2f);
        glm::mat4 model(1.0f);

        switch (scene.mode)
        {
        case Mode::Orbit:
        case Mode::Color:
            lightPos = glm::vec3(1.5f * std::sin(time), 1.0f, 1.5f * std::cos(time));
            eye = glm::vec3(3.0f, 2.4f, 4.4f);
            if (scene.mode == Mode::Color)
                lightColor = 0.5f + 0.5f * glm::vec3(std::sin(time * 2.0f),
                                                      std::sin(time * 0.7f),
                                                      std::sin(time * 1.3f));
            break;
        case Mode::Clamp:
            lightPos = glm::vec3(-0.45f, 1.45f, -2.0f);
            break;
        case Mode::Normals:
            lightPos = glm::vec3(2.0f, 0.25f, 1.6f);
            eye = glm::vec3(2.9f, 1.4f, 4.4f);
            model = glm::scale(model, glm::vec3(1.0f, 2.5f, 1.0f));
            model = glm::rotate(model, glm::radians(45.0f), glm::vec3(0, 0, 1));
            break;
        case Mode::Ambient:
            lightPos = glm::vec3(-1.2f, 1.0f, 2.0f);
            break;
        case Mode::Shading:
            lightPos = glm::vec3(0.22f, 0.14f, 1.2f);
            eye = glm::vec3(0.52f, 0.42f, 3.2f);
            break;
        case Mode::Directional:
            eye = glm::vec3(2.4f, 1.8f, 5.0f);
            break;
        case Mode::TwoLights:
            lightPos = glm::vec3(1.35f, 0.6f, 1.0f);
            lightColor = glm::vec3(1.0f, 0.12f, 0.08f);
            eye = glm::vec3(0.35f, 1.6f, 4.5f);
            break;
        case Mode::Basic:
            break;
        }

        const float distance = glm::length(eye);
        const float yaw = std::atan2(eye.x, eye.z) + scene.yaw;
        const float pitch = std::clamp(std::asin(eye.y / distance) + scene.pitch, -1.4f, 1.4f);
        eye = distance * glm::vec3(std::cos(pitch) * std::sin(yaw), std::sin(pitch),
                                   std::cos(pitch) * std::cos(yaw));
        const glm::mat4 view = glm::lookAt(eye, glm::vec3(0.0f), glm::vec3(0, 1, 0));
        const glm::mat4 projection = glm::perspective(glm::radians(45.0f),
            static_cast<float>(frameWidth) / frameHeight, 0.1f, 100.0f);

        glViewport(0, 0, frameWidth, frameHeight);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glUseProgram(shader);
        glBindVertexArray(vao);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, texture);
        transform.setCamera(view, projection);

        glUniform3fv(glGetUniformLocation(shader, "lightPos"), 1, glm::value_ptr(lightPos));
        glUniform3fv(glGetUniformLocation(shader, "lightColor"), 1, glm::value_ptr(lightColor));
        glUniform3fv(glGetUniformLocation(shader, "secondLightPos"), 1, glm::value_ptr(secondLightPos));
        glUniform3fv(glGetUniformLocation(shader, "secondLightColor"), 1, glm::value_ptr(secondLightColor));
        glUniform3f(glGetUniformLocation(shader, "lightDirection"), -0.2f, -1.0f, -0.3f);
        glUniform1f(glGetUniformLocation(shader, "ambientStrength"), scene.ambient);
        glUniform1i(glGetUniformLocation(shader, "clampDiffuse"), scene.clampDiffuse);
        glUniform1i(glGetUniformLocation(shader, "gouraud"), scene.gouraud);
        glUniform1i(glGetUniformLocation(shader, "directional"), directional);
        glUniform1i(glGetUniformLocation(shader, "twoLights"), twoLights);

        if (directional)
        {
            drawCube(glm::translate(model, glm::vec3(-0.95f, 0.0f, -0.65f)), true);
            drawCube(glm::translate(model, glm::vec3(0.95f, 0.0f, 0.65f)), true);
        }
        else
        {
            drawCube(model, scene.correctNormals);
        }

        if (scene.showLamp && !directional)
        {
            glUseProgram(lamp);
            lampTransform.setCamera(view, projection);
            drawLamp(lightPos);
            if (twoLights)
                drawLamp(secondLightPos);
        }
    }
};

struct Capture
{
    const char* filename;
    Mode mode;
    float ambient = 0.1f;
    bool alternative = false;
    float time = 0.0f;
};

void saveCaptures(GLFWwindow* window, const Renderer& renderer, const std::filesystem::path& directory)
{
    const Capture captures[] = {
        {"01-basic", Mode::Basic},
        {"02-light-moving", Mode::Orbit, 0.1f, false, 1.3f},
        {"03-no-max", Mode::Clamp, 0.4f},
        {"04-wrong-normal", Mode::Normals, 0.1f, true},
        {"05-right-normal", Mode::Normals},
        {"06-ambient-0", Mode::Ambient, 0.0f},
        {"06b-ambient-01", Mode::Ambient},
        {"07-ambient-05", Mode::Ambient, 0.5f},
        {"08-gouraud", Mode::Shading},
        {"09-phong", Mode::Shading, 0.1f, true},
        {"check-max", Mode::Clamp, 0.4f, true},
        {"check-orbit", Mode::Orbit, 0.1f, false, 3.1f},
        {"check-directional", Mode::Directional},
        {"check-color", Mode::Color, 0.1f, false, 1.2f},
        {"check-two-lights", Mode::TwoLights}
    };
    std::filesystem::create_directories(directory);
    int frameWidth, frameHeight;
    glfwGetFramebufferSize(window, &frameWidth, &frameHeight);
    if (frameWidth <= 0 || frameHeight <= 0)
        throw std::runtime_error("Framebuffer is unavailable.");

    const int rowSize = 3 * frameWidth;
    std::vector<unsigned char> pixels(static_cast<std::size_t>(rowSize) * frameHeight);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadBuffer(GL_BACK);
    for (const Capture& capture : captures)
    {
        Scene scene = makeScene(capture.mode);
        scene.ambient = capture.ambient;
        if (capture.alternative)
        {
            scene.clampDiffuse = capture.mode == Mode::Clamp;
            scene.correctNormals = capture.mode != Mode::Normals;
            scene.gouraud = false;
        }
        renderer.render(scene, capture.time, frameWidth, frameHeight);
        glReadPixels(0, 0, frameWidth, frameHeight, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
        if (glGetError() != GL_NO_ERROR)
            throw std::runtime_error(std::string("OpenGL could not capture ") + capture.filename);

        const auto path = directory / (std::string(capture.filename) + ".ppm");
        std::ofstream file(path, std::ios::binary);
        file << "P6\n" << frameWidth << ' ' << frameHeight << "\n255\n";
        for (int y = frameHeight - 1; y >= 0; --y)
            file.write(reinterpret_cast<const char*>(pixels.data() + y * rowSize), rowSize);
        file.close();
        if (!file)
            throw std::runtime_error("Cannot write capture: " + path.string());
    }
}

void onKey(GLFWwindow* window, int key, int, int action, int)
{
    if (action != GLFW_PRESS)
        return;

    auto& scene = *static_cast<Scene*>(glfwGetWindowUserPointer(window));
    if (key >= GLFW_KEY_1 && key <= GLFW_KEY_9)
    {
        scene = makeScene(modes[key - GLFW_KEY_1]);
        glfwSetTime(0.0);
    }
    else if (key == GLFW_KEY_ESCAPE)
        glfwSetWindowShouldClose(window, GLFW_TRUE);
    else if (key == GLFW_KEY_M && scene.mode == Mode::Clamp)
        scene.clampDiffuse = !scene.clampDiffuse;
    else if (key == GLFW_KEY_N && scene.mode == Mode::Normals)
        scene.correctNormals = !scene.correctNormals;
    else if (key == GLFW_KEY_G && scene.mode == Mode::Shading)
        scene.gouraud = !scene.gouraud;
    else if (key == GLFW_KEY_V)
        scene.showLamp = !scene.showLamp;
}

void runInteractive(GLFWwindow* window, const Renderer& renderer)
{
    Scene scene = makeScene(Mode::Basic);
    glfwSetWindowUserPointer(window, &scene);
    glfwSetKeyCallback(window, onKey);
    glfwSwapInterval(1);

    auto held = [window](int key) { return glfwGetKey(window, key) == GLFW_PRESS; };
    double previousTime = glfwGetTime();
    std::string previousTitle;
    while (!glfwWindowShouldClose(window))
    {
        glfwPollEvents();
        const double now = glfwGetTime();
        float dt = static_cast<float>(std::clamp(now - previousTime, 0.0, 0.1));
        previousTime = now;

        scene.ambient = std::clamp(scene.ambient + 0.3f * dt * (held(GLFW_KEY_O) - held(GLFW_KEY_L)),
                                   0.0f, 0.5f);
        scene.yaw += dt * (held(GLFW_KEY_RIGHT) - held(GLFW_KEY_LEFT));
        scene.pitch = std::clamp(scene.pitch + dt * (held(GLFW_KEY_UP) - held(GLFW_KEY_DOWN)),
                                 -1.4f, 1.4f);

        std::ostringstream title;
        const int modeIndex = static_cast<int>(scene.mode);
        title << "Lab 13 | " << modeIndex + 1 << ": " << modeNames[modeIndex]
              << " | ambient " << std::fixed << std::setprecision(2) << scene.ambient;
        if (scene.mode == Mode::Clamp)
            title << (scene.clampDiffuse ? " | max" : " | no max");
        if (scene.mode == Mode::Normals)
            title << (scene.correctNormals ? " | inverse transpose" : " | mat3(model)");
        if (scene.mode == Mode::Shading)
            title << (scene.gouraud ? " | Gouraud" : " | Phong");
        if (title.str() != previousTitle)
        {
            previousTitle = title.str();
            glfwSetWindowTitle(window, previousTitle.c_str());
        }

        int frameWidth, frameHeight;
        glfwGetFramebufferSize(window, &frameWidth, &frameHeight);
        if (frameWidth > 0 && frameHeight > 0)
        {
            renderer.render(scene, static_cast<float>(now), frameWidth, frameHeight);
            glfwSwapBuffers(window);
        }
        else
            glfwWaitEvents();
    }
    glfwSetKeyCallback(window, nullptr);
    glfwSetWindowUserPointer(window, nullptr);
}
}

int main(int argc, char** argv)
{
    const bool capture = argc == 3 && std::string(argv[1]) == "--capture";
    if (argc != 1 && !capture)
    {
        std::cerr << "Usage: lab_13 [--capture directory]\n";
        return 1;
    }

    glfwSetErrorCallback([](int, const char* message) { std::cerr << "GLFW: " << message << '\n'; });
    if (!glfwInit())
        return 1;

    int status = 0;
    try
    {
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
        glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
#endif
        glfwWindowHint(GLFW_VISIBLE, capture ? GLFW_FALSE : GLFW_TRUE);
        GLFWwindow* window = glfwCreateWindow(width, height, "Lab 13", nullptr, nullptr);
        if (!window)
            throw std::runtime_error("Cannot create an OpenGL 3.3 window.");
        glfwMakeContextCurrent(window);

        glewExperimental = GL_TRUE;
        if (glewInit() != GLEW_OK)
            throw std::runtime_error("GLEW initialization failed.");
        // Some GLEW versions probe a legacy enum in a core context.
        glGetError();

        std::cout << "OpenGL " << glGetString(GL_VERSION) << " | " << glGetString(GL_RENDERER) << '\n';
        const Renderer renderer;
        if (capture)
            saveCaptures(window, renderer, argv[2]);
        else
            runInteractive(window, renderer);
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        status = 1;
    }

    glfwTerminate();
    return status;
}
