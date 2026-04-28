#version 330 core

in vec2 vUv;
out vec4 fragColor;

uniform sampler2D uInputTexture;
uniform float uStrength;

void main() {
    vec4 color = texture(uInputTexture, vUv);
    float luminance = dot(color.rgb, vec3(0.2126, 0.7152, 0.0722));
    vec3 grayscale = vec3(luminance);
    vec3 mixed = mix(color.rgb, grayscale, clamp(uStrength, 0.0, 1.0));
    fragColor = vec4(mixed, color.a);
}
