//
// Test-only definitions of the platform hooks that the engine declares and
// platform integrations (e.g. glfw_glad_integration) normally provide.
// They let the test executables link against the core engine alone.
//


#include "graphics/renderer.hpp"
#include "graphics/renderer_context.hpp"
#include "memory/object_handle.hpp"
#include "platform/input.hpp"
#include "platform/input_context.hpp"
#include "platform/window.hpp"
#include "platform/window_context.hpp"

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
