#include "main.hpp"

namespace AI {
    using namespace OpenPL;
    using namespace glm;

    void vshader(const Shader::VS_ShaderIn *In, Shader::VS_ShaderOut *out, void *uniform) {
        const auto pos = *reinterpret_cast<vec2 *>(In->attributes[0].data);
        const auto uv = *reinterpret_cast<vec2 *>(In->attributes[1].data);

        const auto gl_Position = vec4(vec3(pos, 1.0f), 1.0f);

        out->position = gl_Position;
        out->inv_w = 1.0f / gl_Position.w;

        out->varyings[0] = out->inv_w;
        out->varyings[1] = uv.x / gl_Position.w;
        out->varyings[2] = uv.y / gl_Position.w;

        out->used_mask = 0b111;
        out->flat_mask = ~0b111;
    }

    bool frshader(const Shader::FR_ShaderIN *In, Shader::FS_ShaderOut *out, void *uniform) {
        const float w = 1.0f / In->varyings[0];
        const vec2 uv = {In->varyings[1]*w, In->varyings[2]*w};

        if (uv.x < 2.0f)
            out->color = texture_image.geti8(uv.x, uv.y);
        else
            out->color = texture_out.geti8(uv.x-2.0f, uv.y-2.0f);
        return true;
    }
}
