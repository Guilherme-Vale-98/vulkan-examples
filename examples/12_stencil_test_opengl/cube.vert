#version 460
#extension GL_EXT_scalar_block_layout : require
struct Vertex {
    vec3 pos;
    vec2 uv;
};

layout(set = 0, binding = 0, scalar) readonly buffer VertexBuffer {
    Vertex vertices[];
};

layout(set = 0, binding = 1, scalar) uniform Push {
    mat4 mvp;
} push;

layout(location = 0) out vec2 uv;

void main() {
    Vertex v    = vertices[gl_VertexIndex];
    gl_Position = push.mvp * vec4(v.pos, 1.0);
    uv          = v.uv;
}
