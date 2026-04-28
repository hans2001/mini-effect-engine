#version 330 core

in vec2 vUv;
out vec4 fragColor;

void main() {
    vec3 debugColor = vec3(vUv, 0.0);

    float gridScale = 10.0;
    vec2 gridCell = abs(fract(vUv * gridScale) - 0.5);
    float gridLine = step(0.45, max(gridCell.x, gridCell.y));

    float centerMarker = 1.0 - step(0.03, distance(vUv, vec2(0.5)));
    vec3 markerColor = vec3(1.0);

    vec3 finalColor = mix(debugColor, vec3(0.05), gridLine);
    finalColor = mix(finalColor, markerColor, centerMarker);

    fragColor = vec4(finalColor, 1.0);
}
