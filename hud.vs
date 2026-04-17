#version 330 core
layout(location = 0) in vec2 aPos;
uniform vec2 uPos;   // bottom-left corner in NDC [-1,1]
uniform vec2 uSize;  // width/height in NDC
void main() {
    vec2 world = uPos + aPos * uSize;
    gl_Position = vec4(world, 0.0, 1.0);
}
