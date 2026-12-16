
#include "gg_integration.hpp"
#include "platform/window.hpp"

namespace cppengine {
    ObjectHandle<WindowContext> Window::createContext() {
        return GGContextManager::getWindowContext();
    }
}
