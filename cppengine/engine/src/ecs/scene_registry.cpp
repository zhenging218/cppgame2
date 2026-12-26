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

    ObjectHandle<SceneSetup> SceneRegistry::getSetup(std::string_view levelName) {

    }

    ObjectHandle<SceneSetup> SceneRegistry::getSetup(std::uint64_t levelId) {

    }
}
