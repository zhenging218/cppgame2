//
// Created by Admin on 26/12/2026.
//

#include "ecs/scene_registry.hpp"
#include "memory/object_handle.hpp"

namespace cppengine {
    SceneRegistry::SceneRegistry() {

    }

    SceneRegistry &SceneRegistry::getInstance() {
        static SceneRegistry instance{};
        return instance;
    }

    ObjectHandle<SceneDescriptor> SceneRegistry::getSetup(std::string_view levelName) {
        return nullptr;
    }

    ObjectHandle<SceneDescriptor> SceneRegistry::getSetup(std::uint64_t levelId) {
        return nullptr;
    }
}
