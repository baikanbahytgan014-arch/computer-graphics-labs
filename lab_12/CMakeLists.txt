cmake_minimum_required(VERSION 3.16)

project(lab_12)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenGL REQUIRED)
find_package(GLEW REQUIRED)
find_package(glfw3 REQUIRED)

add_executable(lab_12 main.cpp)

target_link_libraries(lab_12
    OpenGL::GL
    GLEW::GLEW
    glfw
)
