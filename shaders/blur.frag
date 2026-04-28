#version 330 core

in vec2 vUv;
out vec4 fragColor;

uniform sampler2D uInputTexture;
uniform vec2 uTexelSize;
uniform int uKernelRadius;

void main() {
    vec3 accumulated = vec3(0.0);
    float weightCount = 0.0;

    for (int y = -2; y <= 2; ++y) {
        for (int x = -2; x <= 2; ++x) {
            if (abs(x) > uKernelRadius || abs(y) > uKernelRadius) {
                continue;
            }

            vec2 offset = vec2(float(x), float(y)) * uTexelSize;
            accumulated += texture(uInputTexture, vUv + offset).rgb;
            weightCount += 1.0;
        }
    }

    fragColor = vec4(accumulated / weightCount, 1.0);
}
