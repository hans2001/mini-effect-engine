#include "RenderPipeline.h"

#include "MiniMath.h"

#include <glad/gl.h>
#include <GLFW/glfw3.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <iostream>

namespace {

/**
 * @brief Build one animated model matrix for a scene layer in clip-space-friendly 2D.
 *
 * The project is still in its early staged form, so the "scene" is two quads
 * moving directly in the space consumed by the vertex shader. This helper keeps
 * the per-layer transform math readable inside the scene pass.
 */
mini::Mat4 buildLayerModelMatrix(float timeSeconds, float offsetX, float offsetY,
                                 float offsetZ, float scaleFactor, float rotationSpeed) {
    const float fakeAnchorX = 0.25f * std::sin(timeSeconds * 0.7f) + offsetX;
    const float fakeAnchorY = 0.18f * std::cos(timeSeconds * 0.5f) + offsetY;
    mini::Mat4 modelMatrix = mini::Mat4::identity();
    modelMatrix = mini::scale(modelMatrix, scaleFactor, scaleFactor, 1.0f);
    modelMatrix = mini::rotateZ(modelMatrix, timeSeconds * rotationSpeed);
    modelMatrix = mini::translate(modelMatrix, fakeAnchorX, fakeAnchorY, offsetZ);
    return modelMatrix;
}

/**
 * @brief Bind a texture to a caller-selected texture unit.
 *
 * The render passes all sample one input texture at a time, so this helper
 * keeps the CPU-side texture binding step visually separate from the draw call.
 */
void bindTextureId(GLuint textureId, GLenum textureUnit) {
    glActiveTexture(textureUnit);
    glBindTexture(GL_TEXTURE_2D, textureId);
}

} // namespace

/**
 * @brief Create all GPU resources used by the staged teaching pipeline.
 *
 * After construction, the pipeline owns:
 * - one quad mesh for both scene and screen-space passes
 * - shaders for the scene, post-process steps, and final presentation
 * - one source texture
 * - one scene framebuffer with depth
 * - one ping-pong framebuffer for post-process output
 */
RenderPipeline::RenderPipeline(int render_width, int render_height)
    : sceneShader_("shaders/fullscreen_quad.vert", "shaders/texture_display.frag"),
      screenShader_("shaders/fullscreen_quad.vert", "shaders/screen_texture.frag"),
      grayscaleShader_("shaders/fullscreen_quad.vert", "shaders/grayscale.frag"),
      brightnessShader_("shaders/fullscreen_quad.vert", "shaders/brightness.frag"),
      colorShiftShader_("shaders/fullscreen_quad.vert", "shaders/color_shift.frag"),
      blurShader_("shaders/fullscreen_quad.vert", "shaders/blur.frag"),
      sourceTexture_("assets/test_pattern.ppm"),
      sceneFramebuffer_(render_width, render_height, true),
      pingPongFramebuffer_(render_width, render_height) {
    initializeFullscreenQuad();
    cacheUniformLocations();
    configureSamplerUniforms();

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);

    isValid_ = sceneShader_.isValid() && screenShader_.isValid() && grayscaleShader_.isValid() &&
               brightnessShader_.isValid() && colorShiftShader_.isValid() &&
               blurShader_.isValid() && sourceTexture_.isValid() &&
               sceneFramebuffer_.isValid() && pingPongFramebuffer_.isValid() &&
               vertexArrayObject_ != 0;
}

/**
 * @brief Release the quad geometry owned directly by the pipeline.
 */
RenderPipeline::~RenderPipeline() {
    if (elementBufferObject_ != 0) {
        glDeleteBuffers(1, &elementBufferObject_);
    }
    if (vertexBufferObject_ != 0) {
        glDeleteBuffers(1, &vertexBufferObject_);
    }
    if (vertexArrayObject_ != 0) {
        glDeleteVertexArrays(1, &vertexArrayObject_);
    }
}

bool RenderPipeline::isValid() const {
    return isValid_;
}

/**
 * @brief Handle CPU-side controls that affect later GPU draw calls.
 *
 * This function does not render anything by itself. It only updates values that
 * will later be uploaded as uniforms or used to decide which passes run.
 */
void RenderPipeline::handleInput(GLFWwindow* window) {
    const bool isDepthTogglePressed = glfwGetKey(window, GLFW_KEY_T) == GLFW_PRESS;
    if (isDepthTogglePressed && !runtimeStats_.depthToggleKeyWasDown) {
        depthTestEnabled_ = !depthTestEnabled_;
        std::cout << "Depth toggle: " << (depthTestEnabled_ ? "On" : "Off") << '\n';
    }
    runtimeStats_.depthToggleKeyWasDown = isDepthTogglePressed;

    if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS) {
        sceneParameters_.distortionStrength =
            std::max(0.0f, sceneParameters_.distortionStrength - 0.02f);
    }
    if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS) {
        sceneParameters_.distortionStrength =
            std::min(3.0f, sceneParameters_.distortionStrength + 0.02f);
    }
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) {
        sceneParameters_.pulseStrength =
            std::max(0.0f, sceneParameters_.pulseStrength - 0.02f);
    }
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) {
        sceneParameters_.pulseStrength =
            std::min(3.0f, sceneParameters_.pulseStrength + 0.02f);
    }

    if (glfwGetKey(window, GLFW_KEY_0) == GLFW_PRESS) {
        postProcessSettings_.activePassCount = 0;
    }
    if (glfwGetKey(window, GLFW_KEY_1) == GLFW_PRESS) {
        postProcessSettings_.activePassCount = 1;
    }
    if (glfwGetKey(window, GLFW_KEY_2) == GLFW_PRESS) {
        postProcessSettings_.activePassCount = 2;
    }
    if (glfwGetKey(window, GLFW_KEY_3) == GLFW_PRESS) {
        postProcessSettings_.activePassCount = 3;
    }
    if (glfwGetKey(window, GLFW_KEY_4) == GLFW_PRESS) {
        postProcessSettings_.activePassCount = 4;
    }

    if (glfwGetKey(window, GLFW_KEY_Z) == GLFW_PRESS) {
        postProcessSettings_.grayscaleStrength =
            std::max(0.0f, postProcessSettings_.grayscaleStrength - 0.02f);
    }
    if (glfwGetKey(window, GLFW_KEY_X) == GLFW_PRESS) {
        postProcessSettings_.grayscaleStrength =
            std::min(1.0f, postProcessSettings_.grayscaleStrength + 0.02f);
    }
    if (glfwGetKey(window, GLFW_KEY_C) == GLFW_PRESS) {
        postProcessSettings_.brightnessStrength =
            std::max(0.0f, postProcessSettings_.brightnessStrength - 0.02f);
    }
    if (glfwGetKey(window, GLFW_KEY_V) == GLFW_PRESS) {
        postProcessSettings_.brightnessStrength =
            std::min(3.0f, postProcessSettings_.brightnessStrength + 0.02f);
    }
    if (glfwGetKey(window, GLFW_KEY_B) == GLFW_PRESS) {
        postProcessSettings_.colorShiftStrength =
            std::max(0.0f, postProcessSettings_.colorShiftStrength - 0.02f);
    }
    if (glfwGetKey(window, GLFW_KEY_N) == GLFW_PRESS) {
        postProcessSettings_.colorShiftStrength =
            std::min(3.0f, postProcessSettings_.colorShiftStrength + 0.02f);
    }
    if (glfwGetKey(window, GLFW_KEY_J) == GLFW_PRESS) {
        postProcessSettings_.blurKernelRadius = 1;
    }
    if (glfwGetKey(window, GLFW_KEY_K) == GLFW_PRESS) {
        postProcessSettings_.blurKernelRadius = 2;
    }
}

/**
 * @brief Produce one frame from scene rendering through presentation.
 *
 * This is the high-level frame graph for the current project:
 * 1. render the scene into an offscreen framebuffer
 * 2. optionally run screen-space post-process passes
 * 3. draw the final texture to the default framebuffer
 */
void RenderPipeline::renderFrame(GLFWwindow* window, const FrameContext& frame_context) {
    updateWindowTitle(window, frame_context.timeSeconds);
    renderScenePass(frame_context);
    const GLuint finalTextureId = runPostProcessPipeline();
    renderScreenPass(finalTextureId, frame_context);
}

/**
 * @brief Create the shared quad geometry used throughout the pipeline.
 *
 * CPU-side data flow:
 * - upload positions and UVs to the VBO
 * - upload indices to the EBO
 * - teach the VAO how to interpret the packed vertex format
 *
 * GPU-side consequence:
 * - later draw calls can reuse one VAO binding and issue `glDrawElements`
 */
void RenderPipeline::initializeFullscreenQuad() {
    const float quadVertices[] = {
        -1.0f, -1.0f, 0.0f, 0.0f,
         1.0f, -1.0f, 1.0f, 0.0f,
         1.0f,  1.0f, 1.0f, 1.0f,
        -1.0f,  1.0f, 0.0f, 1.0f,
    };
    const unsigned int quadIndices[] = {
        0, 1, 2,
        2, 3, 0,
    };

    glGenVertexArrays(1, &vertexArrayObject_);
    glGenBuffers(1, &vertexBufferObject_);
    glGenBuffers(1, &elementBufferObject_);
    indexCount_ = 6;

    glBindVertexArray(vertexArrayObject_);
    glBindBuffer(GL_ARRAY_BUFFER, vertexBufferObject_);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quadVertices), quadVertices, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, elementBufferObject_);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(quadIndices), quadIndices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float),
                          static_cast<void*>(nullptr));
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float),
                          reinterpret_cast<void*>(2 * sizeof(float)));
    glEnableVertexAttribArray(1);
}

/**
 * @brief Fix every sampler uniform to texture unit 0.
 *
 * This avoids reassigning sampler slots every frame. Later passes only need to
 * bind a different texture object onto texture unit 0 before drawing.
 */
void RenderPipeline::configureSamplerUniforms() {
    sceneShader_.use();
    glUniform1i(glGetUniformLocation(sceneShader_.id(), "uTexture"), 0);

    screenShader_.use();
    glUniform1i(screenPassUniforms_.inputTexture, 0);

    grayscaleShader_.use();
    glUniform1i(grayscaleUniforms_.inputTexture, 0);

    brightnessShader_.use();
    glUniform1i(brightnessUniforms_.inputTexture, 0);

    colorShiftShader_.use();
    glUniform1i(colorShiftUniforms_.inputTexture, 0);

    blurShader_.use();
    glUniform1i(blurUniforms_.inputTexture, 0);
}

/**
 * @brief Cache uniform locations after shader linkage so per-frame code stays cleaner.
 */
void RenderPipeline::cacheUniformLocations() {
    effectPassUniforms_ = {
        .time = glGetUniformLocation(sceneShader_.id(), "uTime"),
        .resolution = glGetUniformLocation(sceneShader_.id(), "uResolution"),
        .parameters = glGetUniformLocation(sceneShader_.id(), "uParameters"),
        .model = glGetUniformLocation(sceneShader_.id(), "uModel"),
        .tint = glGetUniformLocation(sceneShader_.id(), "uTint"),
        .alpha = glGetUniformLocation(sceneShader_.id(), "uAlpha"),
    };

    grayscaleUniforms_ = {
        .inputTexture = glGetUniformLocation(grayscaleShader_.id(), "uInputTexture"),
        .model = glGetUniformLocation(grayscaleShader_.id(), "uModel"),
        .strength = glGetUniformLocation(grayscaleShader_.id(), "uStrength"),
    };

    brightnessUniforms_ = {
        .inputTexture = glGetUniformLocation(brightnessShader_.id(), "uInputTexture"),
        .model = glGetUniformLocation(brightnessShader_.id(), "uModel"),
        .strength = glGetUniformLocation(brightnessShader_.id(), "uStrength"),
    };

    colorShiftUniforms_ = {
        .inputTexture = glGetUniformLocation(colorShiftShader_.id(), "uInputTexture"),
        .model = glGetUniformLocation(colorShiftShader_.id(), "uModel"),
        .texelSize = glGetUniformLocation(colorShiftShader_.id(), "uTexelSize"),
        .strength = glGetUniformLocation(colorShiftShader_.id(), "uStrength"),
    };

    blurUniforms_ = {
        .inputTexture = glGetUniformLocation(blurShader_.id(), "uInputTexture"),
        .model = glGetUniformLocation(blurShader_.id(), "uModel"),
        .texelSize = glGetUniformLocation(blurShader_.id(), "uTexelSize"),
        .kernelRadius = glGetUniformLocation(blurShader_.id(), "uKernelRadius"),
    };

    screenPassUniforms_ = {
        .inputTexture = glGetUniformLocation(screenShader_.id(), "uScreenTexture"),
        .model = glGetUniformLocation(screenShader_.id(), "uModel"),
    };
}

/**
 * @brief Update the window title with runtime state that is useful while learning.
 */
void RenderPipeline::updateWindowTitle(GLFWwindow* window, double current_time) {
    runtimeStats_.framesSinceTitleUpdate += 1;
    const double elapsed = current_time - runtimeStats_.lastTitleUpdateTime;
    if (elapsed < 0.5) {
        return;
    }

    const double fps = static_cast<double>(runtimeStats_.framesSinceTitleUpdate) / elapsed;
    char titleBuffer[256];
    std::snprintf(titleBuffer, sizeof(titleBuffer),
                  "Mini Effect Engine | FPS %.1f | Depth %s | Passes %d | Blur %dx%d",
                  fps, depthTestEnabled_ ? "On" : "Off",
                  postProcessSettings_.activePassCount,
                  (postProcessSettings_.blurKernelRadius * 2) + 1,
                  (postProcessSettings_.blurKernelRadius * 2) + 1);
    glfwSetWindowTitle(window, titleBuffer);
    runtimeStats_.framesSinceTitleUpdate = 0;
    runtimeStats_.lastTitleUpdateTime = current_time;
}

/**
 * @brief Render layered scene geometry into the offscreen scene framebuffer.
 *
 * This is the only pass in the current project that behaves like a real scene
 * render:
 * - it draws multiple overlapping objects
 * - it uses depth testing to resolve visibility
 * - it writes color into a texture that later post-process passes will sample
 */
void RenderPipeline::renderScenePass(const FrameContext& frame_context) {
    if (depthTestEnabled_) {
        glEnable(GL_DEPTH_TEST);
    } else {
        glDisable(GL_DEPTH_TEST);
    }
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    sceneFramebuffer_.bind();
    glViewport(0, 0, sceneFramebuffer_.width(), sceneFramebuffer_.height());
    glClearColor(0.08f, 0.10f + 0.05f * std::sin(frame_context.timeSeconds), 0.14f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    sceneShader_.use();
    glUniform1f(effectPassUniforms_.time, frame_context.timeSeconds);
    glUniform2f(effectPassUniforms_.resolution,
                static_cast<float>(frame_context.frameSize.width),
                static_cast<float>(frame_context.frameSize.height));
    glUniform2f(effectPassUniforms_.parameters, sceneParameters_.distortionStrength,
                sceneParameters_.pulseStrength);

    sourceTexture_.bind(GL_TEXTURE0);
    glBindVertexArray(vertexArrayObject_);

    const std::array<SceneLayer, 3> sceneLayers = buildSceneLayers();

    // Draw the nearer layer first, then the farther one second. With depth
    // testing disabled, the second draw will incorrectly overwrite the first.
    for (const SceneLayer& layer : sceneLayers) {
        const mini::Mat4 modelMatrix =
            buildLayerModelMatrix(frame_context.timeSeconds, layer.offsetX, layer.offsetY, layer.offsetZ,
                                  layer.scale, layer.rotationSpeed);
        drawSceneLayer(modelMatrix, layer.tintR, layer.tintG, layer.tintB, layer.alpha);
    }
}

/**
 * @brief Build the CPU-side scene description that the scene pass will consume.
 *
 * This is the smallest useful separation between update/data preparation and
 * render submission in the current project.
 */
std::array<RenderPipeline::SceneLayer, 3> RenderPipeline::buildSceneLayers() const {
    return {{
        {
            .offsetX = -0.10f,
            .offsetY = 0.08f,
            .offsetZ = -0.20f,
            .scale = 0.78f,
            .rotationSpeed = 0.75f,
            .tintR = 1.0f,
            .tintG = 0.82f,
            .tintB = 0.82f,
            .alpha = 1.0f,
        },
        {
            .offsetX = 0.12f,
            .offsetY = -0.05f,
            .offsetZ = 0.20f,
            .scale = 0.62f,
            .rotationSpeed = -0.55f,
            .tintR = 0.78f,
            .tintG = 0.86f,
            .tintB = 1.0f,
            .alpha = 1.0f,
        },
        {
            .offsetX = 0.03f,
            .offsetY = 0.00f,
            .offsetZ = -0.05f,
            .scale = 0.52f,
            .rotationSpeed = 1.10f,
            .tintR = 0.55f,
            .tintG = 1.0f,
            .tintB = 0.62f,
            .alpha = 0.45f,
        },
    }};
}

/**
 * @brief Upload one layer's transform and tint, then submit the shared quad draw.
 *
 * By the time this function runs, the scene shader, texture, VAO, and target
 * framebuffer are already bound. This helper only changes the per-layer inputs.
 */
void RenderPipeline::drawSceneLayer(const mini::Mat4& model_matrix, float tint_r,
                                    float tint_g, float tint_b, float alpha) {
    glUniformMatrix4fv(effectPassUniforms_.model, 1, GL_FALSE,
                       mini::valuePtr(model_matrix));
    glUniform3f(effectPassUniforms_.tint, tint_r, tint_g, tint_b);
    glUniform1f(effectPassUniforms_.alpha, alpha);
    glDrawElements(GL_TRIANGLES, indexCount_, GL_UNSIGNED_INT, nullptr);
}

/**
 * @brief Run one strength-controlled full-screen post-process pass.
 *
 * Unlike the scene pass, this operates on an already-rendered image texture.
 * The quad now represents "the whole screen" rather than an object in a scene.
 */
void RenderPipeline::renderStrengthPostProcessPass(Framebuffer& output_framebuffer,
                                                   Shader& pass_shader,
                                                   GLuint input_texture_id,
                                                   const StrengthPassUniforms& uniforms,
                                                   float effect_strength) {
    // Post-process passes draw one full-screen quad in 2D screen space, so
    // there is no layered scene geometry for depth testing to resolve.
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    output_framebuffer.bind();
    glViewport(0, 0, output_framebuffer.width(), output_framebuffer.height());
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    pass_shader.use();
    glUniform1f(uniforms.strength, effect_strength);
    glUniformMatrix4fv(uniforms.model, 1, GL_FALSE, mini::valuePtr(mini::Mat4::identity()));
    bindTextureId(input_texture_id, GL_TEXTURE0);
    glBindVertexArray(vertexArrayObject_);
    glDrawElements(GL_TRIANGLES, indexCount_, GL_UNSIGNED_INT, nullptr);
}

/**
 * @brief Run a post-process pass that needs both texel size and a strength control.
 */
void RenderPipeline::renderTexelStrengthPostProcessPass(
    Framebuffer& output_framebuffer, Shader& pass_shader, GLuint input_texture_id,
    const TexelStrengthPassUniforms& uniforms, float effect_strength) {
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    output_framebuffer.bind();
    glViewport(0, 0, output_framebuffer.width(), output_framebuffer.height());
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    pass_shader.use();
    glUniform2f(uniforms.texelSize, 1.0f / static_cast<float>(output_framebuffer.width()),
                1.0f / static_cast<float>(output_framebuffer.height()));
    glUniform1f(uniforms.strength, effect_strength);
    glUniformMatrix4fv(uniforms.model, 1, GL_FALSE, mini::valuePtr(mini::Mat4::identity()));
    bindTextureId(input_texture_id, GL_TEXTURE0);
    glBindVertexArray(vertexArrayObject_);
    glDrawElements(GL_TRIANGLES, indexCount_, GL_UNSIGNED_INT, nullptr);
}

/**
 * @brief Run the blur pass on the current full-screen input texture.
 */
void RenderPipeline::renderBlurPostProcessPass(Framebuffer& output_framebuffer,
                                               Shader& blur_shader, GLuint input_texture_id,
                                               const BlurPassUniforms& uniforms,
                                               int kernel_radius) {
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    output_framebuffer.bind();
    glViewport(0, 0, output_framebuffer.width(), output_framebuffer.height());
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    blur_shader.use();
    glUniform2f(uniforms.texelSize, 1.0f / static_cast<float>(output_framebuffer.width()),
                1.0f / static_cast<float>(output_framebuffer.height()));
    glUniform1i(uniforms.kernelRadius, kernel_radius);
    glUniformMatrix4fv(uniforms.model, 1, GL_FALSE, mini::valuePtr(mini::Mat4::identity()));
    bindTextureId(input_texture_id, GL_TEXTURE0);
    glBindVertexArray(vertexArrayObject_);
    glDrawElements(GL_TRIANGLES, indexCount_, GL_UNSIGNED_INT, nullptr);
}

/**
 * @brief Execute the enabled post-process passes in sequence and return the last output texture.
 *
 * The two offscreen framebuffers alternate roles:
 * - one supplies the input texture for the current pass
 * - the other receives the new output image
 */
GLuint RenderPipeline::runPostProcessPipeline() {
    GLuint currentInputTextureId = sceneFramebuffer_.colorTextureId();
    Framebuffer* currentOutputFramebuffer = &pingPongFramebuffer_;
    const int activePassCount = std::clamp(postProcessSettings_.activePassCount, 0, 4);

    // Each pass reads the texture produced by the previous pass and writes a
    // new full-screen image into the other framebuffer.
    for (int passIndex = 0; passIndex < activePassCount; ++passIndex) {
        switch (passIndex) {
        case 0:
            renderStrengthPostProcessPass(*currentOutputFramebuffer, grayscaleShader_,
                                          currentInputTextureId, grayscaleUniforms_,
                                          postProcessSettings_.grayscaleStrength);
            break;
        case 1:
            renderStrengthPostProcessPass(*currentOutputFramebuffer, brightnessShader_,
                                          currentInputTextureId, brightnessUniforms_,
                                          postProcessSettings_.brightnessStrength);
            break;
        case 2:
            renderTexelStrengthPostProcessPass(*currentOutputFramebuffer, colorShiftShader_,
                                               currentInputTextureId, colorShiftUniforms_,
                                               postProcessSettings_.colorShiftStrength);
            break;
        case 3:
            renderBlurPostProcessPass(*currentOutputFramebuffer, blurShader_,
                                      currentInputTextureId, blurUniforms_,
                                      postProcessSettings_.blurKernelRadius);
            break;
        default:
            break;
        }

        currentInputTextureId = currentOutputFramebuffer->colorTextureId();
        currentOutputFramebuffer = currentOutputFramebuffer == &pingPongFramebuffer_
                                       ? &sceneFramebuffer_
                                       : &pingPongFramebuffer_;
    }

    return currentInputTextureId;
}

/**
 * @brief Present the final processed image to the window's default framebuffer.
 *
 * At this point the scene has already been rendered and post-processed. This
 * pass is only responsible for showing the final texture on screen.
 */
void RenderPipeline::renderScreenPass(GLuint final_texture_id,
                                      const FrameContext& frame_context) {
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    Framebuffer::bindDefault();
    glViewport(0, 0, frame_context.frameSize.width, frame_context.frameSize.height);
    glClearColor(0.02f, 0.02f, 0.03f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    screenShader_.use();
    glUniformMatrix4fv(screenPassUniforms_.model, 1, GL_FALSE,
                       mini::valuePtr(mini::Mat4::identity()));
    bindTextureId(final_texture_id, GL_TEXTURE0);
    glBindVertexArray(vertexArrayObject_);
    glDrawElements(GL_TRIANGLES, indexCount_, GL_UNSIGNED_INT, nullptr);
}
