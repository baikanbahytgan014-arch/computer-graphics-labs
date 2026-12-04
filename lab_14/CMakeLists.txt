cmake_minimum_required(VERSION 3.16)
project(lab_14 LANGUAGES CXX)

find_package(OpenGL REQUIRED)
find_package(GLEW REQUIRED)
find_package(glfw3 REQUIRED)
find_package(glm REQUIRED)

add_executable(lab_14 main.cpp)
target_compile_features(lab_14 PRIVATE cxx_std_17)
target_compile_definitions(lab_14 PRIVATE LAB14_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets")
target_link_libraries(lab_14 PRIVATE OpenGL::GL GLEW::GLEW glfw glm::glm)

