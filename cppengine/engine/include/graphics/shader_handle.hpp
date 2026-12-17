#ifndef SHADER_HANDLE_HPP
#define SHADER_HANDLE_HPP
#include <string>
#include <cstdint>

#include "enum_shader_id.hpp"
#include "memory/object_handle.hpp"
#include "texture_handle.hpp"

namespace cppengine {
    struct Colour;
    class Vector2;
    class Vector3;
    class Vector4;
    class Matrix2x2;
    class Matrix3x3;
    class Matrix4x4;

    class ShaderHandle {
    private:

    public:
        [[nodiscard]] virtual ShaderID getId() const = 0;

        virtual void bindShader() = 0;

        virtual void setUniform(std::string const &name, const std::int32_t value) = 0;
        virtual void setUniform(std::string const &name, const std::uint32_t value) = 0;
        virtual void setUniform(std::string const &name, const float value) = 0;
        virtual void setUniform(std::string const &name, Colour const & value) = 0;
        virtual void setUniform(std::string const &name, Vector2 const & value) = 0;
        virtual void setUniform(std::string const &name, Vector3 const & value) = 0;
        virtual void setUniform(std::string const &name, Vector4 const & value) = 0;
        virtual void setUniform(std::string const &name, Matrix2x2 const & value) = 0;
        virtual void setUniform(std::string const &name, Matrix3x3 const & value) = 0;
        virtual void setUniform(std::string const &name, Matrix4x4 const & value) = 0;
        virtual void setUniform(std::string const &name, ObjectHandle<TextureHandle> value) = 0;

        virtual void unbindShader() = 0;

        virtual ~ShaderHandle() = 0;
    };

    inline ShaderHandle::~ShaderHandle() = default;
}

#endif