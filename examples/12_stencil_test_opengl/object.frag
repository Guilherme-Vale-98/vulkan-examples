#version 460

layout(set = 0, binding = 2) uniform sampler2D Texture;

layout(location = 0) in vec2 uv;

layout(location = 0) out vec4 outColor;

void main() {
    outColor = texture(Texture, uv);
}
