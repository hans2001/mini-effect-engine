#include "RenderPipeline.h"

#include <glad/gl.h>
#include <GLFW/glfw3.h>

#include <iostream>

namespace {

/**
 * @brief Keep the OpenGL viewport aligned with the default framebuffer size.
 *
 * This callback only affects the window framebuffer. Offscreen FBO viewport
 * setup still happens explicitly inside the render pipeline.
 */
void framebufferSizeCallback(GLFWwindow* window, int width, int height) {
    (void)window;
    glViewport(0, 0, width, height);
}

/**
 * @brief Print GLFW errors so window/context failures are visible immediately.
 */
void glfwErrorCallback(int error, const char* description) {
    std::cerr << "GLFW error " << error << ": " << description << '\n';
}

} // namespace

/**
 * @brief Bootstrap the window, OpenGL context, and staged render pipeline.
 *
 * The top-level program stays intentionally small so the learning focus remains
 * on the render pipeline itself:
 * 1. create the GLFW window and GL context
 * 2. load OpenGL entry points
 * 3. create the teaching-oriented RenderPipeline
 * 4. run the input -> render -> present loop
 */
int main() {
    glfwSetErrorCallback(glfwErrorCallback);
    if (glfwInit() == GLFW_FALSE) {
        std::cerr << "Failed to initialize GLFW\n";
        return 1;
    }

    // The project uses a Core Profile OpenGL 3.3 context so the data flow stays
    // modern and explicit from vertex buffers through shaders and framebuffers.
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    GLFWwindow* window = glfwCreateWindow(1280, 720, "Mini Effect Engine", nullptr, nullptr);
    if (window == nullptr) {
        std::cerr << "Failed to create a GLFW window with an OpenGL 3.3 core profile context\n";
        glfwTerminate();
        return 1;
    }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    if (gladLoadGL(glfwGetProcAddress) == 0) {
        std::cerr << "Failed to load OpenGL functions through GLAD\n";
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }

    std::cout << "OpenGL version: " << glGetString(GL_VERSION) << '\n';
    glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);
    glViewport(0, 0, 1280, 720);

    RenderPipeline pipeline(1280, 720);
    if (!pipeline.isValid()) {
        std::cerr << "Failed to initialize the staged render pipeline\n";
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }

    // Each iteration produces one frame for the default window framebuffer.
    while (glfwWindowShouldClose(window) == GLFW_FALSE) {
        glfwPollEvents();
        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
            std::cout << "ESC pressed: requesting window close\n";
            glfwSetWindowShouldClose(window, GLFW_TRUE);
        }

        pipeline.handleInput(window);

        FrameContext frameContext{};
        glfwGetFramebufferSize(window, &frameContext.frameSize.width,
                               &frameContext.frameSize.height);
        frameContext.timeSeconds = static_cast<float>(glfwGetTime());
        pipeline.renderFrame(window, frameContext);

        glfwSwapBuffers(window);
    }

    std::cout << "Main loop ended: window should close was set\n";

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
