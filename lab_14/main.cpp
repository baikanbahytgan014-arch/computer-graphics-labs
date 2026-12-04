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

const std::string litVertex = std::string("#version 330 core\n") + vertexInputs + R"(
uniform mat3 normalMatrix;
out vec3 FragPos;
out vec3 Normal;
out vec2 vTexCoord;

void main()
{
    FragPos = vec3(model * vec4(aPos, 1.0));
    Normal = normalMatrix * aNormal;
    vTexCoord = aTexCoord;
    gl_Position = projection * view * vec4(FragPos, 1.0);
}
)";

const char* litFragment = R"(#version 330 core
struct Material {
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    float shininess;
};

struct Light {
    vec3 position;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    float Kc;
    float Kl;
    float Kq;
    vec3 direction;
    float cutOff;
    float outerCutOff;
};

in vec3 FragPos;
in vec3 Normal;
in vec2 vTexCoord;
out vec4 FragColor;

uniform Material material;
uniform Light light;
uniform Light secondLight;
uniform vec3 viewPos;
uniform sampler2D diffuseMap;
uniform sampler2D specularMap;
uniform int mapMode;
uniform bool useBlinn;
uniform bool useSecondLight;
uniform bool useSpotlight;

vec3 illuminate(Light source, vec3 N, vec3 V, vec3 albedo, vec3 specMap, bool spotlight)
{
    vec3 toLight = source.position - FragPos;
    float distanceToLight = length(toLight);
    vec3 L = toLight / max(distanceToLight, 0.000001);
    float nDotL = max(dot(N, L), 0.0);
    vec3 ambient = source.ambient * material.ambient * albedo;
    vec3 diffuse = source.diffuse * material.diffuse * albedo * nDotL;
    vec3 specular = vec3(0.0);
    if (nDotL > 0.0)
    {
        vec3 halfSum = L + V;
        vec3 halfway = halfSum / max(length(halfSum), 0.000001);
        float alignment = useBlinn ? dot(N, halfway) : dot(reflect(-L, N), V);
        float spec = pow(max(alignment, 0.0), material.shininess);
        specular = source.specular * material.specular * specMap * spec;
    }

    float cone = 1.0;
    if (spotlight)
    {
        float theta = dot(L, normalize(-source.direction));
        cone = smoothstep(source.outerCutOff, source.cutOff, theta);
    }

    float d = distanceToLight;
    float attenuation = 1.0 / (source.Kc + source.Kl * d + source.Kq * d * d);
    return (ambient + cone * (diffuse + specular)) * attenuation;
}

void main()
{
    vec3 N = normalize(Normal);
    vec3 V = normalize(viewPos - FragPos);
    vec3 albedo = texture(diffuseMap, vTexCoord).rgb;
    vec3 specMap = texture(specularMap, vTexCoord).rgb;
    if (mapMode == 1)
        specMap = vec3(1.0);
    else if (mapMode == 2)
        specMap = vec3(1.0) - specMap;

    vec3 color = illuminate(light, N, V, albedo, specMap, useSpotlight);
    if (useSecondLight)
        color += illuminate(secondLight, N, V, albedo, specMap, false);

    // Encode linear lighting for display. The diffuse texture is decoded on sampling.
    vec3 srgb = mix(12.92 * color, 1.055 * pow(color, vec3(1.0 / 2.4)) - 0.055,
                   step(vec3(0.0031308), color));
    FragColor = vec4(srgb, 1.0);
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


GLuint loadTexture(const char* filename, GLint internalFormat)
{
    const std::string path = std::string(LAB14_ASSET_DIR) + "/" + filename;
    int imageWidth, imageHeight, channels;
    stbi_set_flip_vertically_on_load(true);
    unsigned char* pixels = stbi_load(path.c_str(), &imageWidth, &imageHeight, &channels, STBI_rgb_alpha);
    if (!pixels)
        throw std::runtime_error("Cannot load texture: " + path);

    GLuint texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, imageWidth, imageHeight, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    stbi_image_free(pixels);
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    return texture;
}

enum class Mode { Basic, Attenuation, Compare, Shininess, Orbit, SpecularMap, Color, TwoLights, Spotlight };
enum class MapMode { Texture, White, Inverted };
constexpr const char* modeNames[] = {
    "Basic", "Attenuation", "Comparison", "Shininess", "Moving light", "Specular map",
    "Color light", "Two lights", "Spotlight"
};
constexpr const char* mapNames[] = {"texture", "white", "inverted"};
constexpr glm::vec3 attenuation[] = {
    {1.0f, 0.7f, 1.8f},
    {1.0f, 0.22f, 0.20f},
    {1.0f, 0.045f, 0.0075f}
};
constexpr int attenuationRanges[] = {7, 20, 100};

struct Scene
{
    Mode mode = Mode::Basic;
    MapMode map = MapMode::Texture;
    bool useBlinn = true;
    bool paused = false;
    float shininess = 32.0f;
    float specular = 1.0f;
    float yaw = 0.0f;
    float pitch = 0.0f;
    float time = 0.0f;
    int range = 0;
    const char* materialName = "Default";
};

Scene makeScene(Mode mode)
{
    Scene scene;
    scene.mode = mode;
    if (mode == Mode::Compare || mode == Mode::Shininess || mode == Mode::Orbit)
        scene.map = MapMode::White;
    if (mode == Mode::Compare)
        scene.shininess = 8.0f;
    if (mode == Mode::Shininess)
        scene.specular = 0.68f;
    if (mode == Mode::Orbit)
        scene.shininess = 12.0f;
    return scene;
}

struct Light
{
    glm::vec3 position{0.35f, 0.26f, 1.45f};
    glm::vec3 ambient{0.2f};
    glm::vec3 diffuse{0.8f};
    glm::vec3 specular{1.0f};
    glm::vec3 attenuation{1.0f, 0.09f, 0.032f};
    glm::vec3 direction{0.0f, 0.0f, -1.0f};
};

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
    GLuint shader = createProgram(litVertex, litFragment);
    GLuint lamp = createProgram(lampVertex, lampFragment);
    TransformUniforms transform{shader};
    TransformUniforms lampTransform{lamp};
    GLint normalMatrix = glGetUniformLocation(shader, "normalMatrix");
    GLuint textures[2] = {
        loadTexture("container.png", GL_SRGB8_ALPHA8),
        loadTexture("container_specular.png", GL_RGBA8)
    };
    GLuint vao, vbo;

    Renderer()
    {
        glGenVertexArrays(1, &vao);
        glGenBuffers(1, &vbo);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
        constexpr GLsizei stride = 8 * sizeof(float);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, nullptr);
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, stride,
                              reinterpret_cast<void*>(3 * sizeof(float)));
        glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, stride,
                              reinterpret_cast<void*>(5 * sizeof(float)));
        glEnableVertexAttribArray(0);
        glEnableVertexAttribArray(1);
        glEnableVertexAttribArray(2);

        glEnable(GL_DEPTH_TEST);
        glEnable(GL_CULL_FACE);
        glUseProgram(shader);
        glUniform1i(location("diffuseMap"), 0);
        glUniform1i(location("specularMap"), 1);
        glUniform3f(location("material.ambient"), 1.0f, 1.0f, 1.0f);
        glUniform3f(location("material.diffuse"), 1.0f, 1.0f, 1.0f);
    }

    ~Renderer()
    {
        glDeleteVertexArrays(1, &vao);
        glDeleteBuffers(1, &vbo);
        glDeleteTextures(2, textures);
        glDeleteProgram(shader);
        glDeleteProgram(lamp);
    }

    GLint location(const char* name) const { return glGetUniformLocation(shader, name); }

    void setLight(const std::string& prefix, const Light& light) const
    {
        const auto field = [&](const char* name) { return location((prefix + name).c_str()); };
        glUniform3fv(field(".position"), 1, glm::value_ptr(light.position));
        glUniform3fv(field(".ambient"), 1, glm::value_ptr(light.ambient));
        glUniform3fv(field(".diffuse"), 1, glm::value_ptr(light.diffuse));
        glUniform3fv(field(".specular"), 1, glm::value_ptr(light.specular));
        glUniform1f(field(".Kc"), light.attenuation.x);
        glUniform1f(field(".Kl"), light.attenuation.y);
        glUniform1f(field(".Kq"), light.attenuation.z);
        glUniform3fv(field(".direction"), 1, glm::value_ptr(light.direction));
        glUniform1f(field(".cutOff"), std::cos(glm::radians(12.5f)));
        glUniform1f(field(".outerCutOff"), std::cos(glm::radians(17.5f)));
    }

    void drawCube(const glm::vec3& center, float size = 1.0f) const
    {
        const glm::mat4 model = glm::scale(glm::translate(glm::mat4(1.0f), center), glm::vec3(size));
        const glm::mat3 normal = glm::transpose(glm::inverse(glm::mat3(model)));
        glUniformMatrix3fv(normalMatrix, 1, GL_FALSE, glm::value_ptr(normal));
        transform.draw(model);
    }

    void drawLamp(const glm::vec3& position) const
    {
        const glm::mat4 model = glm::translate(glm::mat4(1.0f), position);
        lampTransform.draw(glm::scale(model, glm::vec3(0.12f)));
    }

    void render(const Scene& scene, int frameWidth, int frameHeight) const
    {
        glm::vec3 target(0.0f);
        glm::vec3 eye(0.65f, 0.45f, 3.15f);
        Light light;
        Light secondLight;
        bool showLamp = false;

        switch (scene.mode)
        {
        case Mode::Attenuation:
            target = glm::vec3(0.0f, 0.0f, -17.5f);
            eye = glm::vec3(28.0f, 16.0f, -9.0f);
            light.position = glm::vec3(1.25f, 1.35f, 0.6f);
            light.attenuation = attenuation[scene.range];
            light.ambient *= 4.0f;
            light.diffuse *= 4.0f;
            showLamp = true;
            break;
        case Mode::Compare:
            eye = glm::vec3(2.8f, 1.12f, 1.5f);
            light.position = glm::vec3(-0.08f, 0.88f, -0.10f);
            light.diffuse = glm::vec3(0.34f);
            light.specular = glm::vec3(1.55f);
            break;
        case Mode::Shininess:
        case Mode::SpecularMap:
            light.position = glm::vec3(-0.12f, -0.23f, 1.45f);
            break;
        case Mode::Orbit:
        case Mode::Color:
            light.position = glm::vec3(2.0f * std::sin(scene.time * 0.7f),
                                       1.0f + 0.5f * std::sin(scene.time * 0.4f),
                                       2.0f * std::cos(scene.time * 0.7f));
            eye = glm::vec3(3.2f, 2.3f, 4.4f);
            showLamp = true;
            if (scene.mode == Mode::Color)
            {
                glm::vec3 color = 0.5f + 0.5f * glm::vec3(std::sin(scene.time * 2.0f),
                    std::sin(scene.time * 0.7f + 1.5f), std::sin(scene.time * 1.3f + 3.0f));
                light.diffuse *= color;
                light.specular *= color;
            }
            break;
        case Mode::TwoLights:
            eye = glm::vec3(0.3f, 1.05f, 4.6f);
            light.position = glm::vec3(1.3f, 0.4f, 1.0f);
            light.ambient *= glm::vec3(0.8f, 0.04f, 0.04f);
            light.diffuse *= glm::vec3(1.0f, 0.06f, 0.05f);
            light.specular = glm::vec3(1.0f, 0.05f, 0.04f);
            secondLight.position = glm::vec3(-1.3f, 0.6f, 1.1f);
            secondLight.ambient *= glm::vec3(0.04f, 0.08f, 0.8f);
            secondLight.diffuse *= glm::vec3(0.06f, 0.16f, 1.0f);
            secondLight.specular = glm::vec3(0.05f, 0.13f, 1.0f);
            showLamp = true;
            break;
        case Mode::Spotlight:
            light.position = glm::vec3(0.1f, 0.05f, 1.7f);
            light.ambient = glm::vec3(0.08f);
            break;
        case Mode::Basic:
            break;
        }

        const glm::vec3 offset = eye - target;
        const float distance = glm::length(offset);
        const float yaw = std::atan2(offset.x, offset.z) + scene.yaw;
        const float pitch = std::clamp(std::asin(offset.y / distance) + scene.pitch, -1.4f, 1.4f);
        eye = target + distance * glm::vec3(std::cos(pitch) * std::sin(yaw),
                                             std::sin(pitch), std::cos(pitch) * std::cos(yaw));
        const glm::mat4 view = glm::lookAt(eye, target, glm::vec3(0, 1, 0));
        const float fieldOfView = scene.mode == Mode::Attenuation ? 54.0f : 45.0f;
        const glm::mat4 projection = glm::perspective(glm::radians(fieldOfView),
            static_cast<float>(frameWidth) / frameHeight, 0.1f, 150.0f);

        glViewport(0, 0, frameWidth, frameHeight);
        if (scene.mode == Mode::Attenuation)
            glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        else
            glClearColor(0.075f, 0.085f, 0.11f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glUseProgram(shader);
        glBindVertexArray(vao);
        for (int unit = 0; unit < 2; ++unit)
        {
            glActiveTexture(GL_TEXTURE0 + unit);
            glBindTexture(GL_TEXTURE_2D, textures[unit]);
        }
        transform.setCamera(view, projection);
        glUniform3fv(location("viewPos"), 1, glm::value_ptr(eye));
        glUniform1f(location("material.shininess"), scene.shininess);
        glUniform3f(location("material.specular"), scene.specular, scene.specular, scene.specular);
        glUniform1i(location("useBlinn"), scene.useBlinn);
        glUniform1i(location("mapMode"), static_cast<int>(scene.map));
        glUniform1i(location("useSecondLight"), scene.mode == Mode::TwoLights);
        glUniform1i(location("useSpotlight"), scene.mode == Mode::Spotlight);
        setLight("light", light);
        if (scene.mode == Mode::TwoLights)
            setLight("secondLight", secondLight);

        if (scene.mode == Mode::Attenuation)
        {
            constexpr float depths[] = {0.0f, -3.0f, -8.0f, -13.0f, -18.0f,
                                        -23.0f, -28.0f, -34.0f, -40.0f};
            for (float z : depths)
                drawCube(glm::vec3(0.0f, 0.0f, z), 1.6f);
        }
        else
            drawCube(glm::vec3(0.0f));

        if (showLamp)
        {
            glUseProgram(lamp);
            lampTransform.setCamera(view, projection);
            drawLamp(light.position);
            if (scene.mode == Mode::TwoLights)
                drawLamp(secondLight.position);
        }
    }
};

void saveCaptures(GLFWwindow* window, const Renderer& renderer, const std::filesystem::path& directory)
{
    std::filesystem::create_directories(directory);
    int frameWidth, frameHeight;
    glfwGetFramebufferSize(window, &frameWidth, &frameHeight);
    if (frameWidth <= 0 || frameHeight <= 0)
        throw std::runtime_error("Framebuffer is unavailable.");

    const int rowSize = 3 * frameWidth;
    std::vector<unsigned char> pixels(static_cast<std::size_t>(rowSize) * frameHeight);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadBuffer(GL_BACK);
    const auto save = [&](const char* name, const Scene& scene) {
        renderer.render(scene, frameWidth, frameHeight);
        glReadPixels(0, 0, frameWidth, frameHeight, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
        if (glGetError() != GL_NO_ERROR)
            throw std::runtime_error(std::string("OpenGL could not capture ") + name);

        const auto path = directory / (std::string(name) + ".ppm");
        std::ofstream file(path, std::ios::binary);
        file << "P6\n" << frameWidth << ' ' << frameHeight << "\n255\n";
        for (int y = frameHeight - 1; y >= 0; --y)
            file.write(reinterpret_cast<const char*>(pixels.data() + y * rowSize), rowSize);
        file.close();
        if (!file)
            throw std::runtime_error("Cannot write capture: " + path.string());
    };

    save("01-basic", makeScene(Mode::Basic));
    Scene scene = makeScene(Mode::Compare);
    scene.useBlinn = false;
    save("02-phong", scene);
    scene.useBlinn = true;
    save("03-blinn", scene);

    scene = makeScene(Mode::Shininess);
    scene.shininess = 2.0f;
    save("04-shin-2", scene);
    scene.shininess = 32.0f;
    save("05-shin-32", scene);
    scene.shininess = 256.0f;
    save("06-shin-256", scene);

    scene = makeScene(Mode::Orbit);
    save("07-light-moving", scene);
    scene.time = 1.15f;
    save("07b-light-moving", scene);
    scene.time = 2.35f;
    save("07c-light-moving", scene);

    scene = makeScene(Mode::Attenuation);
    save("08-att-7", scene);
    scene.range = 1;
    save("08b-att-20", scene);
    scene.range = 2;
    save("09-att-100", scene);

    scene = makeScene(Mode::SpecularMap);
    save("10a-specmap", scene);
    scene.map = MapMode::White;
    save("10-no-specmap", scene);
    scene.map = MapMode::Inverted;
    save("11-inverted-specmap", scene);

    scene = makeScene(Mode::Basic);
    scene.yaw = 0.45f;
    save("check-camera", scene);
    scene = makeScene(Mode::Color);
    scene.time = 1.2f;
    save("check-color", scene);
    save("check-two-lights", makeScene(Mode::TwoLights));
    save("check-spotlight", makeScene(Mode::Spotlight));
}

void onKey(GLFWwindow* window, int key, int, int action, int)
{
    if (action != GLFW_PRESS)
        return;

    auto& scene = *static_cast<Scene*>(glfwGetWindowUserPointer(window));
    if (key >= GLFW_KEY_1 && key <= GLFW_KEY_3)
    {
        scene = makeScene(Mode::Attenuation);
        scene.range = key - GLFW_KEY_1;
    }
    else if (key >= GLFW_KEY_4 && key <= GLFW_KEY_9)
    {
        constexpr Mode modes[] = {Mode::Compare, Mode::Shininess, Mode::Orbit,
                                  Mode::SpecularMap, Mode::Color, Mode::TwoLights};
        scene = makeScene(modes[key - GLFW_KEY_4]);
    }
    else if (key >= GLFW_KEY_F1 && key <= GLFW_KEY_F3)
    {
        constexpr const char* names[] = {"Rubber", "Plastic", "Chrome"};
        constexpr float coefficients[] = {0.1f, 0.6f, 1.0f};
        constexpr float exponents[] = {4.0f, 32.0f, 128.0f};
        const int index = key - GLFW_KEY_F1;
        scene.materialName = names[index];
        scene.specular = coefficients[index];
        scene.shininess = exponents[index];
    }
    else if (key == GLFW_KEY_0)
        scene = makeScene(Mode::Basic);
    else if (key == GLFW_KEY_P)
        scene = makeScene(Mode::Spotlight);
    else if (key == GLFW_KEY_B)
        scene.useBlinn = !scene.useBlinn;
    else if (key == GLFW_KEY_M)
        scene.map = static_cast<MapMode>((static_cast<int>(scene.map) + 1) % 3);
    else if (key == GLFW_KEY_SPACE)
        scene.paused = !scene.paused;
    else if (key == GLFW_KEY_ESCAPE)
        glfwSetWindowShouldClose(window, GLFW_TRUE);
}

void runInteractive(GLFWwindow* window, const Renderer& renderer)
{
    Scene scene = makeScene(Mode::Basic);
    glfwSetWindowUserPointer(window, &scene);
    glfwSetKeyCallback(window, onKey);
    glfwSwapInterval(1);

    const auto held = [window](int key) { return glfwGetKey(window, key) == GLFW_PRESS; };
    double previousTime = glfwGetTime();
    std::string previousTitle;
    while (!glfwWindowShouldClose(window))
    {
        glfwPollEvents();
        const double now = glfwGetTime();
        const float dt = static_cast<float>(std::clamp(now - previousTime, 0.0, 0.1));
        previousTime = now;

        if (!scene.paused)
            scene.time += dt;
        const int shinDirection = held(GLFW_KEY_RIGHT_BRACKET) - held(GLFW_KEY_LEFT_BRACKET);
        scene.shininess = std::clamp(scene.shininess * std::exp(1.5f * dt * shinDirection), 2.0f, 256.0f);
        scene.yaw += dt * (held(GLFW_KEY_RIGHT) - held(GLFW_KEY_LEFT));
        scene.pitch = std::clamp(scene.pitch + dt * (held(GLFW_KEY_UP) - held(GLFW_KEY_DOWN)),
                                 -1.4f, 1.4f);

        std::ostringstream title;
        title << "Lab 14 | " << modeNames[static_cast<int>(scene.mode)]
              << (scene.useBlinn ? " | Blinn-Phong" : " | Phong")
              << " | " << scene.materialName << " | shininess " << std::fixed << std::setprecision(1)
              << scene.shininess << " | map: " << mapNames[static_cast<int>(scene.map)];
        if (scene.mode == Mode::Attenuation)
            title << " | range " << attenuationRanges[scene.range];
        if (scene.paused)
            title << " | paused";
        const std::string currentTitle = title.str();
        if (currentTitle != previousTitle)
        {
            previousTitle = currentTitle;
            glfwSetWindowTitle(window, currentTitle.c_str());
        }

        int frameWidth, frameHeight;
        glfwGetFramebufferSize(window, &frameWidth, &frameHeight);
        if (frameWidth > 0 && frameHeight > 0)
        {
            renderer.render(scene, frameWidth, frameHeight);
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
        std::cerr << "Usage: lab_14 [--capture directory]\n";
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
        GLFWwindow* window = glfwCreateWindow(width, height, "Lab 14", nullptr, nullptr);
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


