cmake_minimum_required(VERSION 3.24)

project(MiniEffectEngine LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(FetchContent)

FetchContent_Declare(
    glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG 3.4
)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_WAYLAND OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_X11 ON CACHE BOOL "" FORCE)

FetchContent_Declare(
    glad
    GIT_REPOSITORY https://github.com/Dav1dde/glad.git
    GIT_TAG v2.0.8
)

FetchContent_MakeAvailable(glfw glad)
add_subdirectory("${glad_SOURCE_DIR}/cmake" "${glad_BINARY_DIR}")
glad_add_library(glad_gl_core_33 REPRODUCIBLE API gl:core=3.3)

add_executable(mini_effect_engine
    src/Framebuffer.cpp
    src/main.cpp
    src/RenderPipeline.cpp
    src/Shader.cpp
    src/Texture.cpp
)

target_include_directories(mini_effect_engine
    PRIVATE
        include
)

target_link_libraries(mini_effect_engine
    PRIVATE
        glfw
        glad_gl_core_33
)

if(APPLE)
    target_link_libraries(mini_effect_engine PRIVATE "-framework OpenGL")
elseif(UNIX)
    target_link_libraries(mini_effect_engine PRIVATE GL)
endif()

target_compile_options(mini_effect_engine PRIVATE
    $<$<CXX_COMPILER_ID:Clang,GNU>:-Wall -Wextra -Wpedantic>
    $<$<CXX_COMPILER_ID:MSVC>:/W4>
)
