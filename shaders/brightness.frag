#version 330 core

in vec2 vUv;
out vec4 fragColor;

uniform sampler2D uInputTexture;
uniform float uStrength;

void main() {
    vec4 color = texture(uInputTexture, vUv);
    vec3 brightened = color.rgb * (1.0 + 0.35 * uStrength);
    fragColor = vec4(brightened, color.a);
}
