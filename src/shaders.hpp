#pragma once
// GLSL sources, embedded as strings so the executable is self-contained

namespace shaders {

// Fullscreen triangle generated from gl_VertexID (no vertex buffer needed)
inline constexpr const char* vertex = R"(#version 330 core
out vec2 vUV;
void main() {
    vec2 p = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2);
    vUV = p;
    gl_Position = vec4(p * 2.0 - 1.0, 0.0, 1.0);
}
)";

// One Gray-Scott time step. State texture: r = U, g = V. Edges wrap (GL_REPEAT)
inline constexpr const char* step = R"(#version 330 core
in vec2 vUV;
out vec4 outState;

uniform sampler2D uState;
uniform vec2  uTexel;           // 1 / grid size
uniform float uF, uK, uDu, uDv, uDt;
uniform vec3  uBrush;           // xy = position in [0,1]^2, z = radius (<= 0: off)

vec2 at(vec2 offset) { return texture(uState, vUV + offset * uTexel).rg; }

void main() {
    vec2 c = at(vec2(0.0));
    // 9-point Laplacian: 0.2 for edge neighbours, 0.05 for corners, -1 centre
    vec2 lap = 0.2  * (at(vec2( 1, 0)) + at(vec2(-1, 0)) + at(vec2(0,  1)) + at(vec2(0, -1)))
             + 0.05 * (at(vec2( 1, 1)) + at(vec2(-1, 1)) + at(vec2(1, -1)) + at(vec2(-1, -1)))
             - c;

    float uvv = c.x * c.y * c.y;
    float u = c.x + uDt * (uDu * lap.x - uvv + uF * (1.0 - c.x));
    float v = c.y + uDt * (uDv * lap.y + uvv - (uF + uK) * c.y);

    if (uBrush.z > 0.0) {
        vec2 d = abs(vUV - uBrush.xy);
        d = min(d, 1.0 - d);    // distance on a wrapping grid
        if (dot(d, d) < uBrush.z * uBrush.z) { u = 0.5; v = 0.25; }
    }
    outState = vec4(clamp(u, 0.0, 1.0), clamp(v, 0.0, 1.0), 0.0, 1.0);
}
)";

// Maps V to a colour ramp: ink + teal + pale gold
inline constexpr const char* display = R"(#version 330 core
in vec2 vUV;
out vec4 outColor;
uniform sampler2D uState;

vec3 ramp(float t) {
    vec3 a = vec3(0.047, 0.071, 0.125);
    vec3 b = vec3(0.094, 0.361, 0.439);
    vec3 c = vec3(0.471, 0.769, 0.722);
    vec3 d = vec3(0.965, 0.910, 0.667);
    if (t < 0.35) return mix(a, b, t / 0.35);
    if (t < 0.70) return mix(b, c, (t - 0.35) / 0.35);
    return mix(c, d, (t - 0.70) / 0.30);
}

void main() {
    float v = texture(uState, vUV).g;
    outColor = vec4(ramp(clamp(v * 2.2, 0.0, 1.0)), 1.0);
}
)";

}
