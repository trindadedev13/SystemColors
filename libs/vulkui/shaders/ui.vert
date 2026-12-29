#version 450
// SPDX-License-Identifier: GPL-3.0-only
layout(push_constant) uniform PC { vec2 scale; } pc;

layout(location = 0) in vec2 pos;     // pixels
layout(location = 1) in vec2 uv;      // atlas, or offset from the shape center
layout(location = 2) in vec4 shape;   // half width, half height, radius, border
layout(location = 3) in vec4 color;
layout(location = 4) in uint mode;

layout(location = 0) out vec2 o_uv;
layout(location = 1) flat out vec4 o_shape;
layout(location = 2) out vec4 o_color;
layout(location = 3) flat out uint o_mode;

void main()
{
        gl_Position = vec4(pos * pc.scale - 1.0, 0.0, 1.0);
        o_uv = uv;
        o_shape = shape;
        o_color = color;
        o_mode = mode;
}
