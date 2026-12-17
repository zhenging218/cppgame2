#ifndef SHADER_CONTEXT_HPP
#define SHADER_CONTEXT_HPP
#include "enum_shader_id.hpp"
#include "shader_handle.hpp"
#include "memory/object_handle.hpp"

#include <string_view>

namespace cppengine {
    class ShaderContext {
    private:

    protected:


    public:

        virtual ShaderID loadShader(std::string_view shaderName) = 0;
        virtual ObjectHandle<ShaderHandle> getShader(std::string_view shaderName) = 0;

        virtual ~ShaderContext() = 0;
    };

    inline ShaderContext::~ShaderContext() = default;
}

#endif