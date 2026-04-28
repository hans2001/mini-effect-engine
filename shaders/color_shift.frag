#version 330 core

in vec2 vUv;
out vec4 fragColor;

uniform sampler2D uInputTexture;
uniform vec2 uTexelSize;
uniform float uStrength;

void main() {
    vec2 shift = vec2(3.0 * uStrength, 0.0) * uTexelSize;
    float r = texture(uInputTexture, vUv + shift).r;
    float g = texture(uInputTexture, vUv).g;
    float b = texture(uInputTexture, vUv - shift).b;
    fragColor = vec4(r, g, b, 1.0);
}
