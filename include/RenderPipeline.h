#pragma once

#include "Framebuffer.h"
#include "MiniMath.h"
#include "Shader.h"
#include "Texture.h"

#include <array>

struct GLFWwindow;

/**
 * @brief Current framebuffer dimensions in pixels.
 *
 * The render pipeline needs this every frame so it can:
 * - update resolution uniforms
 * - restore the default framebuffer viewport during the final screen pass
 */
struct FrameSize {
    int width = 0;
    int height = 0;
};

/**
 * @brief CPU-side inputs prepared freshly for the current frame.
 *
 * This groups together the small pieces of data that change every frame and
 * get consumed by the render pipeline during scene, post-process, and present.
 */
struct FrameContext {
    float timeSeconds = 0.0f;
    FrameSize frameSize{};
};

/**
 * @brief Owns the staged Day 1-10 rendering path for the teaching project.
 *
 * The pipeline is intentionally explicit:
 * 1. Render the animated scene into an offscreen framebuffer.
 * 2. Run zero or more post-process passes by ping-ponging between two FBOs.
 * 3. Present the last produced texture to the default framebuffer.
 *
 * This class hides resource plumbing from `main.cpp`, but keeps the rendering
 * steps readable and close to the OpenGL concepts being learned.
 */
class RenderPipeline {
public:
    /**
     * @brief Create all render resources used by the staged demo.
     *
     * @param render_width  Width of the offscreen render targets.
     * @param render_height Height of the offscreen render targets.
     */
    RenderPipeline(int render_width, int render_height);
    ~RenderPipeline();

    RenderPipeline(const RenderPipeline&) = delete;
    RenderPipeline& operator=(const RenderPipeline&) = delete;

    /**
     * @brief Report whether all shaders, textures, FBOs, and geometry loaded correctly.
     */
    bool isValid() const;

    /**
     * @brief Read keyboard state and update CPU-side effect parameters.
     *
     * This is the CPU control entry point for uniforms and pass toggles.
     */
    void handleInput(GLFWwindow* window);

    /**
     * @brief Render one frame through the full staged pipeline.
     *
     * @param window       Used for title updates that report FPS and pass state.
     * @param frame_context Per-frame CPU data prepared by the app loop.
     */
    void renderFrame(GLFWwindow* window, const FrameContext& frame_context);

private:
    struct SceneParameters {
        float distortionStrength = 1.0f;
        float pulseStrength = 1.0f;
    };

    /**
     * @brief Minimal scene-side data needed to draw one layered quad.
     *
     * This is intentionally small: it separates "what this layer is" from
     * "how the render pipeline submits it to the GPU".
     */
    struct SceneLayer {
        float offsetX = 0.0f;
        float offsetY = 0.0f;
        float offsetZ = 0.0f;
        float scale = 1.0f;
        float rotationSpeed = 0.0f;
        float tintR = 1.0f;
        float tintG = 1.0f;
        float tintB = 1.0f;
        float alpha = 1.0f;
    };

    struct PostProcessSettings {
        int activePassCount = 4;
        float grayscaleStrength = 1.0f;
        float brightnessStrength = 0.75f;
        float colorShiftStrength = 1.0f;
        int blurKernelRadius = 1;
    };

    struct RuntimeStats {
        double lastTitleUpdateTime = 0.0;
        int framesSinceTitleUpdate = 0;
        bool depthToggleKeyWasDown = false;
    };

    struct EffectPassUniforms {
        GLint time = -1;
        GLint resolution = -1;
        GLint parameters = -1;
        GLint model = -1;
        GLint tint = -1;
        GLint alpha = -1;
    };

    struct StrengthPassUniforms {
        GLint inputTexture = -1;
        GLint model = -1;
        GLint strength = -1;
    };

    struct TexelStrengthPassUniforms {
        GLint inputTexture = -1;
        GLint model = -1;
        GLint texelSize = -1;
        GLint strength = -1;
    };

    struct BlurPassUniforms {
        GLint inputTexture = -1;
        GLint model = -1;
        GLint texelSize = -1;
        GLint kernelRadius = -1;
    };

    struct ScreenPassUniforms {
        GLint inputTexture = -1;
        GLint model = -1;
    };

    /** Allocate the shared quad geometry used by the scene and screen-space passes. */
    void initializeFullscreenQuad();
    /** Point each sampler uniform at texture unit 0 so later draw calls stay simple. */
    void configureSamplerUniforms();
    /** Cache uniform locations once instead of re-querying them every frame. */
    void cacheUniformLocations();
    /** Show live runtime state in the window title. */
    void updateWindowTitle(GLFWwindow* window, double current_time);

    /**
     * Render the "world" pass into an offscreen framebuffer.
     *
     * This is the only pass that currently draws layered scene geometry and
     * therefore the only pass that benefits from depth testing.
     */
    void renderScenePass(const FrameContext& frame_context);
    /**
     * Apply screen-space effects by repeatedly sampling one texture and writing
     * the result into another framebuffer.
     */
    GLuint runPostProcessPipeline();
    /** Present the final texture to the default window framebuffer. */
    void renderScreenPass(GLuint final_texture_id, const FrameContext& frame_context);
    /** Draw one scene layer using the already-bound scene shader and quad geometry. */
    void drawSceneLayer(const mini::Mat4& model_matrix, float tint_r, float tint_g,
                        float tint_b, float alpha);
    /** Build the CPU-side scene description for the current frame. */
    std::array<SceneLayer, 3> buildSceneLayers() const;

    void renderStrengthPostProcessPass(Framebuffer& output_framebuffer,
                                       Shader& pass_shader, GLuint input_texture_id,
                                       const StrengthPassUniforms& uniforms,
                                       float effect_strength);
    void renderTexelStrengthPostProcessPass(Framebuffer& output_framebuffer,
                                            Shader& pass_shader, GLuint input_texture_id,
                                            const TexelStrengthPassUniforms& uniforms,
                                            float effect_strength);
    void renderBlurPostProcessPass(Framebuffer& output_framebuffer,
                                   Shader& blur_shader, GLuint input_texture_id,
                                   const BlurPassUniforms& uniforms,
                                   int kernel_radius);

    bool isValid_ = false;

    GLuint vertexArrayObject_ = 0;
    GLuint vertexBufferObject_ = 0;
    GLuint elementBufferObject_ = 0;
    GLsizei indexCount_ = 0;

    Shader sceneShader_;
    Shader screenShader_;
    Shader grayscaleShader_;
    Shader brightnessShader_;
    Shader colorShiftShader_;
    Shader blurShader_;
    Texture sourceTexture_;
    Framebuffer sceneFramebuffer_;
    Framebuffer pingPongFramebuffer_;

    SceneParameters sceneParameters_{};
    PostProcessSettings postProcessSettings_{};
    bool depthTestEnabled_ = true;
    RuntimeStats runtimeStats_{};
    EffectPassUniforms effectPassUniforms_{};
    StrengthPassUniforms grayscaleUniforms_{};
    StrengthPassUniforms brightnessUniforms_{};
    TexelStrengthPassUniforms colorShiftUniforms_{};
    BlurPassUniforms blurUniforms_{};
    ScreenPassUniforms screenPassUniforms_{};
};
