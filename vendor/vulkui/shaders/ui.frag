#version 450
// SPDX-License-Identifier: GPL-3.0-only
layout(set = 0, binding = 0) uniform sampler2D atlas;

layout(location = 0) in vec2 uv;
layout(location = 1) flat in vec4 shape;
layout(location = 2) in vec4 color;
layout(location = 3) flat in uint mode;

layout(location = 0) out vec4 o;

vec3 hue(float h)
{
        return clamp(abs(fract(h + vec3(0.0, 2.0, 1.0) / 3.0) * 6.0 - 3.0) - 1.0, 0.0, 1.0);
}

void main()
{
        // modes: see enum vulkui_mode in src/internal.h
        if (mode == 1u) {
                o = vec4(color.rgb, color.a * texture(atlas, uv).r);
                return;
        }

        // distance to the edge of the rounded rectangle
        vec2 q = abs(uv) - shape.xy + shape.z;
        float d = min(max(q.x, q.y), 0.0) + length(max(q, 0.0)) - shape.z;
        float a = clamp(0.5 - d, 0.0, 1.0);
        if (shape.w > 0.0)
                a *= clamp(d + shape.w + 0.5, 0.0, 1.0);

        vec2 t = clamp(uv / (2.0 * shape.xy) + 0.5, 0.0, 1.0);
        vec3 c = color.rgb;
        if (mode == 2u)
                c = mix(vec3(1.0), c, t.x) * (1.0 - t.y);
        else if (mode == 3u)
                c = hue(clamp((uv.x + shape.x - shape.z) / (2.0 * (shape.x - shape.z)), 0.0, 1.0));
        o = vec4(c, color.a * a);
}
