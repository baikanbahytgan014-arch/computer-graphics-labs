cmake_minimum_required(VERSION 3.16)
project(week14_srs LANGUAGES CXX)

find_package(OpenGL REQUIRED)
find_package(GLEW REQUIRED)
find_package(glfw3 REQUIRED)
find_package(glm REQUIRED)

add_executable(week14_srs main.cpp)
target_compile_features(week14_srs PRIVATE cxx_std_17)
target_compile_definitions(week14_srs PRIVATE SRS_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets")
target_link_libraries(week14_srs PRIVATE OpenGL::GL GLEW::GLEW glfw glm::glm)


