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
#include <glm/gtc/constants.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#ifdef _WIN32
#include <cstdio>
#include <fcntl.h>
#include <io.h>
#endif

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
uniform vec3 viewPos;
uniform sampler2D diffuseMap;
uniform sampler2D specularMap;
uniform bool useSpecularMap;
uniform bool useAttenuation;
uniform bool useBlinn;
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
        float width = source.cutOff - source.outerCutOff;
        cone = clamp((theta - source.outerCutOff) / width, 0.0, 1.0);
    }

    float d = distanceToLight;
    float attenuation = useAttenuation
                      ? 1.0 / (source.Kc + source.Kl * d + source.Kq * d * d)
                      : 1.0;
    return (ambient + cone * (diffuse + specular)) * attenuation;
}

void main()
{
    vec3 N = normalize(Normal);
    vec3 V = normalize(viewPos - FragPos);
    vec3 albedo = texture(diffuseMap, vTexCoord).rgb;
    vec3 specMap = useSpecularMap ? texture(specularMap, vTexCoord).rgb : vec3(1.0);
    vec3 color = illuminate(light, N, V, albedo, specMap, useSpotlight);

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


std::filesystem::path findAssets(const char* executable)
{
    std::filesystem::path directory = std::filesystem::absolute(executable).parent_path();
#ifdef __linux__
    std::error_code error;
    const auto runningExecutable = std::filesystem::read_symlink("/proc/self/exe", error);
    if (!error)
        directory = runningExecutable.parent_path();
#endif
    // A downloaded executable can run from either CPC/build or CPC.
    for (const auto& candidate : {directory / "assets", directory.parent_path() / "assets"})
    {
        if (std::filesystem::is_regular_file(candidate / "container.png")
            && std::filesystem::is_regular_file(candidate / "container_specular.png"))
            return candidate;
    }
    return SRS_ASSET_DIR;
}

GLuint loadTexture(const std::filesystem::path& filename, GLint internalFormat)
{
    const std::string path = filename.string();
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


struct Light
{
    glm::vec3 position{0.0f};
    glm::vec3 ambient{0.24f};
    glm::vec3 diffuse{0.85f};
    glm::vec3 specular{1.65f};
    glm::vec3 attenuation{1.0f, 0.09f, 0.032f};
    glm::vec3 direction{0.0f, 0.0f, -1.0f};
};

struct Camera
{
    glm::vec3 position;
    float yaw;
    float pitch;
    float fieldOfView;

    Camera(glm::vec3 eye, glm::vec3 target, float fov = 37.0f)
        : position(eye), fieldOfView(fov)
    {
        const glm::vec3 forward = glm::normalize(target - eye);
        yaw = std::atan2(forward.z, forward.x);
        pitch = std::asin(forward.y);
    }

    glm::vec3 forward() const
    {
        return {std::cos(pitch) * std::cos(yaw), std::sin(pitch),
                std::cos(pitch) * std::sin(yaw)};
    }
};

const Camera overview({7.5f, 3.15f, 12.8f}, {-0.85f, -0.5f, -5.9f});
const Camera closeUp({4.05f, 1.30f, 4.0f}, {4.0f, 1.55f, 0.0f}, 38.0f);
constexpr float lightPeriod = 20.0f;
constexpr float chromeLightTime = 3.65f;
constexpr float videoSeconds = 36.0f;
constexpr float spotlightTime = 24.0f;

struct Scene
{
    Camera camera = overview;
    bool useBlinn = true;
    bool useSpecularMap = true;
    bool useAttenuation = true;
    bool useSpotlight = false;
    bool paused = false;
    bool haveMousePosition = false;
    double mouseX = 0.0;
    double mouseY = 0.0;
    float time = 0.0f;
    float shininessScale = 1.0f;
};

struct MaterialPreset
{
    float shininess;
    float specular;
};

constexpr MaterialPreset materials[] = {
    {4.0f, 0.1f}, {16.0f, 0.3f}, {32.0f, 0.6f}, {128.0f, 0.9f}, {256.0f, 1.0f}
};
constexpr glm::vec3 distanceCenters[] = {
    {-4.8f, -2.85f, -2.0f}, {-3.0f, -2.85f, -6.0f}, {-2.0f, -2.85f, -10.0f},
    {-0.7f, -2.85f, -16.0f}, {1.0f, -2.85f, -24.0f}
};

struct Renderer
{
    GLuint shader = createProgram(litVertex, litFragment);
    GLuint lamp = createProgram(lampVertex, lampFragment);
    TransformUniforms transform{shader};
    TransformUniforms lampTransform{lamp};
    GLint normalMatrix = glGetUniformLocation(shader, "normalMatrix");
    GLuint textures[2];
    GLuint vao, vbo;

    explicit Renderer(const std::filesystem::path& assets)
        : textures{loadTexture(assets / "container.png", GL_SRGB8_ALPHA8),
                   loadTexture(assets / "container_specular.png", GL_RGBA8)}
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

    void setLight(const Light& light) const
    {
        glUniform3fv(location("light.position"), 1, glm::value_ptr(light.position));
        glUniform3fv(location("light.ambient"), 1, glm::value_ptr(light.ambient));
        glUniform3fv(location("light.diffuse"), 1, glm::value_ptr(light.diffuse));
        glUniform3fv(location("light.specular"), 1, glm::value_ptr(light.specular));
        glUniform1f(location("light.Kc"), light.attenuation.x);
        glUniform1f(location("light.Kl"), light.attenuation.y);
        glUniform1f(location("light.Kq"), light.attenuation.z);
        glUniform3fv(location("light.direction"), 1, glm::value_ptr(light.direction));
        glUniform1f(location("light.cutOff"), std::cos(glm::radians(12.5f)));
        glUniform1f(location("light.outerCutOff"), std::cos(glm::radians(17.5f)));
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
        lampTransform.draw(glm::scale(model, glm::vec3(0.22f)));
    }


    void setMaterial(MaterialPreset material, float shininessScale) const
    {
        glUniform1f(location("material.shininess"), material.shininess * shininessScale);
        glUniform3f(location("material.specular"), material.specular, material.specular, material.specular);
    }

    void render(const Scene& scene, int frameWidth, int frameHeight) const
    {
        Light light;
        const float phase = 2.0f * glm::pi<float>() * scene.time / lightPeriod;
        light.position = {4.35f * std::sin(phase), 2.45f, 2.65f};
        const glm::vec3 standCenter(-0.55f, -0.65f, -5.8f);
        light.direction = glm::normalize(standCenter - light.position);
        const glm::vec3 eye = scene.camera.position;
        const glm::mat4 view = glm::lookAt(eye, eye + scene.camera.forward(), glm::vec3(0, 1, 0));
        const glm::mat4 projection = glm::perspective(glm::radians(scene.camera.fieldOfView),
            static_cast<float>(frameWidth) / frameHeight, 0.1f, 100.0f);

        glViewport(0, 0, frameWidth, frameHeight);
        glClearColor(0.040f, 0.048f, 0.062f, 1.0f);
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
        glUniform1i(location("useBlinn"), scene.useBlinn);
        glUniform1i(location("useSpecularMap"), scene.useSpecularMap);
        glUniform1i(location("useAttenuation"), scene.useAttenuation);
        glUniform1i(location("useSpotlight"), scene.useSpotlight);
        setLight(light);

        constexpr float cubeSize = 1.28f;
        for (int index = 0; index < 5; ++index)
        {
            setMaterial(materials[index], scene.shininessScale);
            drawCube(glm::vec3(-4.0f + 2.0f * index, 1.55f, 0.0f), cubeSize);
        }

        setMaterial(materials[2], scene.shininessScale);
        for (const glm::vec3& center : distanceCenters)
            drawCube(center, cubeSize);

        glUseProgram(lamp);
        lampTransform.setCamera(view, projection);
        drawLamp(light.position);
    }
};

struct FrameCapture
{
    int width, height;
    std::vector<unsigned char> pixels;

    FrameCapture(GLFWwindow* window)
    {
        glfwGetFramebufferSize(window, &width, &height);
        if (width <= 0 || height <= 0)
            throw std::runtime_error("Framebuffer is unavailable.");
        pixels.resize(static_cast<std::size_t>(width) * height * 3);
        glPixelStorei(GL_PACK_ALIGNMENT, 1);
        glReadBuffer(GL_BACK);
    }

    void render(const Renderer& renderer, const Scene& scene)
    {
        renderer.render(scene, width, height);
        glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
        if (glGetError() != GL_NO_ERROR)
            throw std::runtime_error("OpenGL framebuffer read failed.");
    }

    void write(std::ostream& output) const
    {
        const int stride = width * 3;
        for (int row = height - 1; row >= 0; --row)
            output.write(reinterpret_cast<const char*>(pixels.data() + row * stride), stride);
        if (!output)
            throw std::runtime_error("Could not write captured frame.");
    }
};

void captureScreenshots(GLFWwindow* window, const Renderer& renderer, const std::filesystem::path& directory)
{
    std::filesystem::create_directories(directory);
    FrameCapture frame(window);
    const auto save = [&](const char* name, const Scene& scene) {
        frame.render(renderer, scene);
        std::ofstream output(directory / (std::string(name) + ".ppm"), std::ios::binary);
        output << "P6\n" << frame.width << ' ' << frame.height << "\n255\n";
        frame.write(output);
        output.close();
        if (!output)
            throw std::runtime_error(std::string("Could not save screenshot: ") + name);
    };

    Scene reference;
    save("1", reference);
    Scene comparison = reference;
    comparison.time = 19.65f;
    comparison.useBlinn = false;
    save("2", comparison);
    comparison.useBlinn = true;
    save("3", comparison);
    comparison.useSpecularMap = false;
    save("4", comparison);

    Scene experiment = reference;
    experiment.useAttenuation = false;
    save("5", experiment);
    experiment = reference;
    experiment.useSpotlight = true;
    save("6", experiment);
    experiment = reference;
    experiment.camera = closeUp;
    experiment.time = chromeLightTime;
    save("7", experiment);
}

void captureVideo(GLFWwindow* window, const Renderer& renderer)
{
    FrameCapture frame(window);
    constexpr int framesPerSecond = 24;
    std::cout << frame.width << ' ' << frame.height << ' ' << framesPerSecond << ' '
              << static_cast<int>(videoSeconds * framesPerSecond) << '\n';
    Scene scene;
    for (int i = 0; i < static_cast<int>(videoSeconds * framesPerSecond); ++i)
    {
        scene.time = static_cast<float>(i) / framesPerSecond;
        scene.useSpotlight = scene.time >= spotlightTime;
        frame.render(renderer, scene);
        frame.write(std::cout);
    }
}

void onKey(GLFWwindow* window, int key, int, int action, int)
{
    if (action != GLFW_PRESS)
        return;

    auto& scene = *static_cast<Scene*>(glfwGetWindowUserPointer(window));
    switch (key)
    {
    case GLFW_KEY_B: scene.useBlinn = !scene.useBlinn; break;
    case GLFW_KEY_M: scene.useSpecularMap = !scene.useSpecularMap; break;
    case GLFW_KEY_N: scene.useAttenuation = !scene.useAttenuation; break;
    case GLFW_KEY_P: scene.useSpotlight = !scene.useSpotlight; break;
    case GLFW_KEY_SPACE: scene.paused = !scene.paused; break;
    case GLFW_KEY_HOME:
        scene.camera = overview;
        scene.haveMousePosition = false;
        break;
    case GLFW_KEY_E:
        scene.camera = closeUp;
        scene.time = chromeLightTime;
        scene.paused = true;
        scene.haveMousePosition = false;
        break;
    case GLFW_KEY_ESCAPE: glfwSetWindowShouldClose(window, GLFW_TRUE); break;
    }
}

void onMouse(GLFWwindow* window, double x, double y)
{
    auto& scene = *static_cast<Scene*>(glfwGetWindowUserPointer(window));
    if (scene.haveMousePosition)
    {
        constexpr float sensitivity = 0.0023f;
        scene.camera.yaw += static_cast<float>(x - scene.mouseX) * sensitivity;
        scene.camera.pitch = std::clamp(scene.camera.pitch - static_cast<float>(y - scene.mouseY) * sensitivity,
                                        -1.5f, 1.5f);
    }
    scene.mouseX = x;
    scene.mouseY = y;
    scene.haveMousePosition = true;
}

void runInteractive(GLFWwindow* window, const Renderer& renderer)
{
    Scene scene;
    glfwSetWindowUserPointer(window, &scene);
    glfwSetKeyCallback(window, onKey);
    glfwSetCursorPosCallback(window, onMouse);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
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
            scene.time = std::fmod(scene.time + dt, lightPeriod);
        const int shinDirection = held(GLFW_KEY_RIGHT_BRACKET) - held(GLFW_KEY_LEFT_BRACKET);
        scene.shininessScale = std::clamp(scene.shininessScale * std::exp(dt * shinDirection), 0.5f, 4.0f);
        const glm::vec3 forward = scene.camera.forward();
        const glm::vec3 right = glm::normalize(glm::cross(forward, glm::vec3(0, 1, 0)));
        const glm::vec3 movement = static_cast<float>(held(GLFW_KEY_W) - held(GLFW_KEY_S)) * forward
                                 + static_cast<float>(held(GLFW_KEY_D) - held(GLFW_KEY_A)) * right;
        const float speed = glm::length(movement);
        if (speed > 0.0f)
            scene.camera.position += (4.0f * dt / speed) * movement;

        std::ostringstream title;
        title << "Material Stand | B " << (scene.useBlinn ? "Blinn-Phong" : "Phong")
              << " | M map " << (scene.useSpecularMap ? "on" : "off")
              << " | N attenuation " << (scene.useAttenuation ? "on" : "off")
              << " | P " << (scene.useSpotlight ? "spotlight" : "point light")
              << " | shininess x" << std::fixed << std::setprecision(2) << scene.shininessScale;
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
    glfwSetCursorPosCallback(window, nullptr);
    glfwSetKeyCallback(window, nullptr);
    glfwSetWindowUserPointer(window, nullptr);
}
}

int main(int argc, char** argv)
{
    const bool screenshots = argc == 3 && std::string(argv[1]) == "--capture";
    const bool video = argc == 2 && std::string(argv[1]) == "--video";
    if (argc != 1 && !screenshots && !video)
    {
        std::cerr << "Usage: week14_srs [--capture directory | --video]\n";
        return 1;
    }

#ifdef _WIN32
    if (video)
        _setmode(_fileno(stdout), _O_BINARY);
#endif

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
        glfwWindowHint(GLFW_VISIBLE, (screenshots || video) ? GLFW_FALSE : GLFW_TRUE);
        GLFWwindow* window = glfwCreateWindow(video ? 800 : width, video ? 560 : height,
                                               "Material Stand", nullptr, nullptr);
        if (!window)
            throw std::runtime_error("Cannot create an OpenGL 3.3 window.");
        glfwMakeContextCurrent(window);
        glewExperimental = GL_TRUE;
        if (glewInit() != GLEW_OK)
            throw std::runtime_error("GLEW initialization failed.");
        glGetError();

        const Renderer renderer(findAssets(argv[0]));
        if (screenshots)
            captureScreenshots(window, renderer, argv[2]);
        else if (video)
            captureVideo(window, renderer);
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

