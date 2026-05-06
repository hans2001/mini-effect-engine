#version 330 core

in vec2 vUv;
out vec4 fragColor;

uniform sampler2D uTexture;
uniform float uTime;
uniform vec2 uResolution;
uniform vec2 uParameters;
// A small teaching aid so overlapping layers are easier to distinguish.
uniform vec3 uTint;
uniform float uAlpha;

void main() {
    vec2 centeredUv = vUv - 0.5;
    float aspect = uResolution.x / uResolution.y;
    centeredUv.x *= aspect;

    float wave = sin((vUv.y * 10.0) + (uTime * 2.0));
    vec2 animatedUv = vUv + vec2(wave * 0.02 * uParameters.x, 0.0);

    vec4 sampledColor = texture(uTexture, animatedUv);

    float distanceFromCenter = length(centeredUv);
    float pulse = 0.5 + 0.5 * sin((uTime * 3.0) - (distanceFromCenter * 12.0));
    float brightness = 1.0 + (pulse * 0.2 * uParameters.y);

    fragColor = vec4(sampledColor.rgb * brightness * uTint, uAlpha);
}
