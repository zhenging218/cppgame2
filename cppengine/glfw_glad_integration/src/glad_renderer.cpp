
#include "gg_integration.hpp"
#include "graphics/renderer.hpp"

namespace cppengine {
    ObjectHandle<RendererContext> Renderer::createContext() {
        return ObjectHandle<GladRendererContext>(new GladRendererContext());
    }
}
