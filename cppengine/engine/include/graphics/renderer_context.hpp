#ifndef GRAPHICS_CONTEXT_HPP
#define GRAPHICS_CONTEXT_HPP

#include "memory/object_handle.hpp"
#include "shader_context.hpp"
#include "texture_context.hpp"
#include "maths/rectangle_2d.hpp"

#include <utility>

namespace cppengine {
    class DrawContext;
    class ModelContext;
    class ShaderContext;

    struct Rectangle2D;
    class Matrix4x4;

    class RendererContext {
    public:
        virtual void beginDraw() = 0;

        virtual ObjectHandle<DrawContext> createDrawContext(Rectangle2D const &absoluteViewport, Matrix4x4 const &transform) = 0;

        virtual ObjectHandle<TextureContext> getTextureContext() const = 0;
        virtual ObjectHandle<ModelContext> getModelContext() const = 0;
        virtual ObjectHandle<ShaderContext> getShaderContext() const = 0;

        virtual void endDraw() = 0;

        virtual std::pair<int, int> getFrameBufferSize() const = 0;

        virtual ~RendererContext() = 0;
    };

    inline RendererContext::~RendererContext() = default;
}

#endif