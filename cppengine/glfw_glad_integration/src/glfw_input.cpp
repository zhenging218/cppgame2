
#include "gg_integration.hpp"
#include "platform/input.hpp"

namespace cppengine {
    ObjectHandle<InputContext> Input::createContext() {
        return GGContextManager::getInputContext();
    }
}
