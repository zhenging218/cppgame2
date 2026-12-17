#ifndef RENDERER_HPP
#define RENDERER_HPP

#include "memory/object_handle.hpp"
#include "enum_model_id.hpp"
#include "enum_shader_id.hpp"

#include <cstdint>
#include <string_view>

namespace cppengine {
    class RendererContext;
    class Vector3;
    class Texture;

    class Renderer {
    private:
        static ObjectHandle<RendererContext> createContext();
        ObjectHandle<RendererContext> context;
    public:
        Renderer();
        Renderer(Renderer const &) = delete;
        Renderer(Renderer &&) = delete;
        Renderer &operator=(Renderer const &) = delete;
        Renderer &operator=(Renderer &&) = delete;

        void initialise();
        void shutdown();

        void draw();

        static Renderer &getInstance();

        static ModelID loadModel(std::string_view name, Vector3 const *vertices, std::uint32_t vertex_count, std::uint32_t const *indices, std::uint32_t index_count);
        static ShaderID loadShader(std::string_view name);
        static Texture loadTexture(std::string_view path);
    };
}

#endif