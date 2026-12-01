//
// Test-only definitions of the platform hooks that the engine declares and
// platform integrations (e.g. glfw_glad_integration) normally provide.
// They let the test executables link against the core engine alone.
//

#include "engine.hpp"

namespace cppengine {
    ObjectHandle<WindowContext> Window::createContext() {
        return nullptr;
    }

    ObjectHandle<InputContext> Input::createContext() {
        return nullptr;
    }

    ObjectHandle<RendererContext> Renderer::createContext() {
        return nullptr;
    }
}
