//
// Created by Admin on 26/12/2026.
//

#include "ecs/scene_registry.hpp"
#include "memory/object_handle.hpp"

namespace cppengine {
    SceneRegistry::SceneRegistry() = default;

    SceneRegistry &SceneRegistry::getInstance() {
        static SceneRegistry instance{};
        return instance;
    }

    ObjectHandle<const SceneDescriptor> SceneRegistry::getSetup(std::string_view levelName) {
        auto &instance = getInstance();
        auto result = std::ranges::find_if(instance.registeredLevels, [levelName](auto const &registeredLevel) {
            return registeredLevel.second->getLevelName() == levelName;
        });

        return result != instance.registeredLevels.end() ? result->second : nullptr;
    }

    ObjectHandle<const SceneDescriptor> SceneRegistry::getSetup(std::uint64_t levelId) {
        auto &instance = getInstance();
        auto result = instance.registeredLevels.find(levelId);
        return result != instance.registeredLevels.end() ? result->second : nullptr;
    }
}
