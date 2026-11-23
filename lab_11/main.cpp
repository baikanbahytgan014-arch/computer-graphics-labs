#include <iostream>
#include <vector>
#include <string>
#include <cmath>

#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

const unsigned int SCR_WIDTH = 1000;
const unsigned int SCR_HEIGHT = 700;

glm::vec3 camPos(0.0f, 0.0f, 3.0f);
glm::vec3 camFront(0.0f, 0.0f, -1.0f);
glm::vec3 targetFront(0.0f, 0.0f, -1.0f);
glm::vec3 camUp(0.0f, 1.0f, 0.0f);

float yaw = -90.0f, pitch = 0.0f, fov = 45.0f;
float lastX = SCR_WIDTH / 2.0f, lastY = SCR_HEIGHT / 2.0f;
bool firstMouse = true;
float mouseSensitivity = 0.03f, cameraSpeed = 1.2f;

float uvScale = 1.0f;
unsigned int textureID = 0;
GLenum currentWrap = GL_REPEAT;
GLenum currentMag = GL_LINEAR;
GLenum currentMin = GL_LINEAR_MIPMAP_LINEAR;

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
    gl_Position = projection * view * model * vec4(aPos, 1.0);
    vTexCoord = aTexCoord;
}
)";

const char* fragmentShaderSource = R"(
#version 330 core
in vec2 vTexCoord;
out vec4 FragColor;
uniform sampler2D ourTexture;
uniform float uvScale;

void main()
{
    FragColor = texture(ourTexture, vTexCoord * uvScale);
}
)";

unsigned int compileShader(unsigned int type, const char* source)
{
    unsigned int shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    int success;
    char infoLog[1024];
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(shader, 1024, nullptr, infoLog);
        std::cerr << "Shader compilation error:\n" << infoLog << '\n';
    }
    return shader;
}

unsigned int createShaderProgram()
{
    unsigned int vs = compileShader(GL_VERTEX_SHADER, vertexShaderSource);
    unsigned int fs = compileShader(GL_FRAGMENT_SHADER, fragmentShaderSource);
    unsigned int program = glCreateProgram();

    glAttachShader(program, vs);
    glAttachShader(program, fs);
    glLinkProgram(program);

    int success;
    char infoLog[1024];
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (!success) {
        glGetProgramInfoLog(program, 1024, nullptr, infoLog);
        std::cerr << "Shader linking error:\n" << infoLog << '\n';
    }

    glDeleteShader(vs);
    glDeleteShader(fs);
    return program;
}

void mouse_callback(GLFWwindow*, double xpos, double ypos)
{
    if (firstMouse) {
        lastX = static_cast<float>(xpos);
        lastY = static_cast<float>(ypos);
        firstMouse = false;
    }

    float xoffset = static_cast<float>(xpos) - lastX;
    float yoffset = lastY - static_cast<float>(ypos);
    lastX = static_cast<float>(xpos);
    lastY = static_cast<float>(ypos);

    xoffset *= mouseSensitivity;
    yoffset *= mouseSensitivity;
    yaw += xoffset;
    pitch += yoffset;

    pitch = glm::clamp(pitch, -89.0f, 89.0f);

    glm::vec3 direction;
    direction.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
    direction.y = sin(glm::radians(pitch));
    direction.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
    targetFront = glm::normalize(direction);
}

void scroll_callback(GLFWwindow*, double, double yoffset)
{
    fov -= static_cast<float>(yoffset);
    fov = glm::clamp(fov, 1.0f, 45.0f);
}

void setWrapMode(GLenum mode, const char* name)
{
    currentWrap = mode;
    glBindTexture(GL_TEXTURE_2D, textureID);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, mode);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, mode);
    float border[] = {1.0f, 0.0f, 0.0f, 1.0f};
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, border);
    std::cout << "Wrapping: " << name << " | UV scale = " << uvScale << '\n';
}

void setMagFilter(GLenum mode, const char* name)
{
    currentMag = mode;
    glBindTexture(GL_TEXTURE_2D, textureID);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, mode);
    std::cout << "Magnification filter: " << name << '\n';
}

void setMinFilter(GLenum mode, const char* name)
{
    currentMin = mode;
    glBindTexture(GL_TEXTURE_2D, textureID);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, mode);
    std::cout << "Minification filter: " << name << '\n';
}

void processInput(GLFWwindow* window, float dt)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    float speed = cameraSpeed * dt;
    if (glfwGetKey(window, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS)
        speed *= 2.0f;

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) camPos += camFront * speed;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) camPos -= camFront * speed;

    glm::vec3 right = glm::normalize(glm::cross(camFront, camUp));
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) camPos -= right * speed;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) camPos += right * speed;
    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS) camPos += camUp * speed;
    if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS) camPos -= camUp * speed;

    static bool key1=false, key2=false, key3=false, key4=false;
    static bool keyN=false, keyL=false, keyM=false, keyT=false, keyB=false;
    static bool keyLeft=false, keyRight=false, keyZero=false;

    auto pressed = [](int key) { return glfwGetKey(glfwGetCurrentContext(), key) == GLFW_PRESS; };

    if (pressed(GLFW_KEY_1) && !key1) { uvScale=2.0f; setWrapMode(GL_REPEAT, "GL_REPEAT"); }
    if (pressed(GLFW_KEY_2) && !key2) { uvScale=2.0f; setWrapMode(GL_MIRRORED_REPEAT, "GL_MIRRORED_REPEAT"); }
    if (pressed(GLFW_KEY_3) && !key3) { uvScale=2.0f; setWrapMode(GL_CLAMP_TO_EDGE, "GL_CLAMP_TO_EDGE"); }
    if (pressed(GLFW_KEY_4) && !key4) { uvScale=2.0f; setWrapMode(GL_CLAMP_TO_BORDER, "GL_CLAMP_TO_BORDER (red border)"); }
    if (pressed(GLFW_KEY_N) && !keyN) setMagFilter(GL_NEAREST, "GL_NEAREST");
    if (pressed(GLFW_KEY_L) && !keyL) setMagFilter(GL_LINEAR, "GL_LINEAR");
    if (pressed(GLFW_KEY_M) && !keyM) setMinFilter(GL_LINEAR, "GL_LINEAR (without mipmaps)");
    if (pressed(GLFW_KEY_T) && !keyT) setMinFilter(GL_LINEAR_MIPMAP_LINEAR, "GL_LINEAR_MIPMAP_LINEAR (trilinear)");

    if (pressed(GLFW_KEY_B) && !keyB) {
        glBindTexture(GL_TEXTURE_2D, textureID);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        GLenum err = glGetError();
        std::cout << "Invalid MAG_FILTER test: glGetError() = 0x"
                  << std::hex << err << std::dec
                  << ". OpenGL rejects this setting; it does not guarantee a black cube.\n";
    }

    if (pressed(GLFW_KEY_LEFT_BRACKET) && !keyLeft)
        uvScale = glm::max(0.5f, uvScale - 0.5f);
    if (pressed(GLFW_KEY_RIGHT_BRACKET) && !keyRight)
        uvScale = glm::min(8.0f, uvScale + 0.5f);
    if (pressed(GLFW_KEY_0) && !keyZero) {
        uvScale = 1.0f;
        setWrapMode(GL_REPEAT, "GL_REPEAT");
        setMagFilter(GL_LINEAR, "GL_LINEAR");
        setMinFilter(GL_LINEAR_MIPMAP_LINEAR, "GL_LINEAR_MIPMAP_LINEAR");
    }

    key1=pressed(GLFW_KEY_1); key2=pressed(GLFW_KEY_2);
    key3=pressed(GLFW_KEY_3); key4=pressed(GLFW_KEY_4);
    keyN=pressed(GLFW_KEY_N); keyL=pressed(GLFW_KEY_L);
    keyM=pressed(GLFW_KEY_M); keyT=pressed(GLFW_KEY_T);
    keyB=pressed(GLFW_KEY_B);
    keyLeft=pressed(GLFW_KEY_LEFT_BRACKET);
    keyRight=pressed(GLFW_KEY_RIGHT_BRACKET);
    keyZero=pressed(GLFW_KEY_0);
}

unsigned int loadTexture(const std::string& path)
{
    int width=0, height=0, channels=0;
    stbi_set_flip_vertically_on_load(true);
    unsigned char* data = stbi_load(path.c_str(), &width, &height, &channels, 0);

    if (!data) {
        std::cerr << "Texture loading failed: " << path << "\n"
                  << stbi_failure_reason() << '\n';
        return 0;
    }

    GLenum format = (channels == 4) ? GL_RGBA : GL_RGB;

    unsigned int texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);

    glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0,
                 format, GL_UNSIGNED_BYTE, data);
    glGenerateMipmap(GL_TEXTURE_2D);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    std::cout << "Loaded texture: " << path << " | "
              << width << "x" << height << " | channels: " << channels << '\n';

    stbi_image_free(data);
    return texture;
}

void addVertex(std::vector<float>& v, glm::vec3 p, glm::vec2 uv)
{
    v.insert(v.end(), {p.x, p.y, p.z, uv.x, uv.y});
}

void addFace(std::vector<float>& v, glm::vec3 a, glm::vec3 b,
             glm::vec3 c, glm::vec3 d)
{
    addVertex(v, a, {0.0f, 0.0f});
    addVertex(v, b, {1.0f, 0.0f});
    addVertex(v, c, {1.0f, 1.0f});
    addVertex(v, c, {1.0f, 1.0f});
    addVertex(v, d, {0.0f, 1.0f});
    addVertex(v, a, {0.0f, 0.0f});
}

std::vector<float> createCubeVertices()
{
    std::vector<float> v;
  
    addFace(v, {-0.5f,-0.5f,-0.5f}, {0.5f,-0.5f,-0.5f},
               {0.5f,0.5f,-0.5f}, {-0.5f,0.5f,-0.5f});
  
    addFace(v, {-0.5f,-0.5f,0.5f}, {0.5f,-0.5f,0.5f},
               {0.5f,0.5f,0.5f}, {-0.5f,0.5f,0.5f});
   
    addFace(v, {-0.5f,0.5f,0.5f}, {-0.5f,0.5f,-0.5f},
               {-0.5f,-0.5f,-0.5f}, {-0.5f,-0.5f,0.5f});
  
    addFace(v, {0.5f,0.5f,0.5f}, {0.5f,0.5f,-0.5f},
               {0.5f,-0.5f,-0.5f}, {0.5f,-0.5f,0.5f});

    addFace(v, {-0.5f,-0.5f,-0.5f}, {0.5f,-0.5f,-0.5f},
               {0.5f,-0.5f,0.5f}, {-0.5f,-0.5f,0.5f});

    addFace(v, {-0.5f,0.5f,-0.5f}, {0.5f,0.5f,-0.5f},
               {0.5f,0.5f,0.5f}, {-0.5f,0.5f,0.5f});
    return v;
}

int main()
{
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW\n";
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT,
                                          "Week 11 - Texture Mapping", nullptr, nullptr);
    if (!window) {
        std::cerr << "Failed to create GLFW window\n";
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) {
        std::cerr << "Failed to initialize GLEW\n";
        glfwTerminate();
        return -1;
    }

    glViewport(0, 0, SCR_WIDTH, SCR_HEIGHT);
    glEnable(GL_DEPTH_TEST);

    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);

    unsigned int shaderProgram = createShaderProgram();
    textureID = loadTexture("assets/container.png");
    if (textureID == 0) {
        std::cerr << "Put container.png (512x512) into lab_11/assets/\n";
        glDeleteProgram(shaderProgram);
        glfwTerminate();
        return -1;
    }

    std::vector<float> vertices = createCubeVertices();
    unsigned int VBO, VAO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float),
                 vertices.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float),
                          (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glm::vec3 cubePositions[] = {
        { 0.0f,  0.0f,   0.0f},
        { 2.0f,  5.0f, -15.0f},
        {-1.5f, -2.2f,  -2.5f},
        {-3.8f, -2.0f, -12.3f},
        { 2.4f, -0.4f,  -3.5f},
        {-1.7f,  3.0f,  -7.5f},
        { 1.3f, -2.0f,  -2.5f},
        { 1.5f,  2.0f,  -2.5f},
        { 1.5f,  0.2f,  -1.5f},
        {-1.3f,  1.0f,  -1.5f},
        {-2.0f,  0.0f, -40.0f},
        { 0.0f,  2.0f, -42.0f},
        { 2.0f, -1.0f, -45.0f},
        {-3.0f,  2.0f, -48.0f},
        { 3.0f,  1.0f, -50.0f},
        { 1.0f, -3.0f, -55.0f}
    };

    glUseProgram(shaderProgram);
    glUniform1i(glGetUniformLocation(shaderProgram, "ourTexture"), 0);

    float lastFrame = 0.0f;
    while (!glfwWindowShouldClose(window)) {
        float currentFrame = static_cast<float>(glfwGetTime());
        float dt = currentFrame - lastFrame;
        lastFrame = currentFrame;
        if (dt > 0.1f) dt = 0.1f;

        processInput(window, dt);
        float smoothing = 1.0f - exp(-3.0f * dt);
        camFront = glm::normalize(glm::mix(camFront, targetFront, smoothing));

        glClearColor(0.08f, 0.08f, 0.12f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glUseProgram(shaderProgram);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, textureID);
        glUniform1f(glGetUniformLocation(shaderProgram, "uvScale"), uvScale);

        glm::mat4 view = glm::lookAt(camPos, camPos + camFront, camUp);
        glm::mat4 projection = glm::perspective(glm::radians(fov),
                            (float)SCR_WIDTH / (float)SCR_HEIGHT, 0.1f, 150.0f);

        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "view"),
                           1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "projection"),
                           1, GL_FALSE, glm::value_ptr(projection));

        glBindVertexArray(VAO);
        for (unsigned int i = 0; i < 16; i++) {
            glm::mat4 model(1.0f);
            model = glm::translate(model, cubePositions[i]);
            float angle = 20.0f * i + static_cast<float>(glfwGetTime()) * 15.0f;
            model = glm::rotate(model, glm::radians(angle),
                                glm::vec3(1.0f, 0.3f, 0.5f));
            glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"),
                               1, GL_FALSE, glm::value_ptr(model));
            glDrawArrays(GL_TRIANGLES, 0, 36);
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteTextures(1, &textureID);
    glDeleteProgram(shaderProgram);
    glfwTerminate();
    return 0;
}
