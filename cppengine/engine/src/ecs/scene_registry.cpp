//
// Created by Admin on 26/12/2026.
//

#include <algorithm>

#include "ecs/scene_registry.hpp"
#include "memory/object_handle.hpp"

namespace cppengine {
    SceneRegistry::SceneRegistry() : defaultLevel(nullptr), registeredLevels() {}

    SceneRegistry &SceneRegistry::getInstance() {
        static SceneRegistry instance{};
        return instance;
    }

    void SceneRegistry::clear() {
        auto &instance = getInstance();
        instance.registeredLevels.clear();
        instance.defaultLevel = nullptr;
    }

    void SceneRegistry::setDefaultLevel(std::string_view levelName) {
        auto &instance = getInstance();
        auto result = std::ranges::find_if(instance.registeredLevels, [levelName](auto const &registeredLevel) {
            return registeredLevel.second->getLevelName() == levelName;
        });

        if (result != instance.registeredLevels.end()) {
            instance.defaultLevel = result->second;
        } else {
            throw std::invalid_argument(std::format("The level with name {} does not exist", levelName));
        }
    }

    void SceneRegistry::setDefaultLevel(std::uint64_t levelId) {
        auto &instance = getInstance();
        auto result = instance.registeredLevels.find(levelId);

        if (result != instance.registeredLevels.end()) {
            instance.defaultLevel = result->second;
        } else {
            throw std::invalid_argument(std::format("The level with id {} does not exist", levelId));
        }
    }

    ObjectHandle<const SceneDescriptor> SceneRegistry::getDefaultDescriptor() {
        return getInstance().defaultLevel;
    }

    ObjectHandle<const SceneDescriptor> SceneRegistry::getDescriptor(std::string_view levelName) {
        auto &instance = getInstance();
        auto result = std::ranges::find_if(instance.registeredLevels, [levelName](auto const &registeredLevel) {
            return registeredLevel.second->getLevelName() == levelName;
        });

        return result != instance.registeredLevels.end() ? result->second : nullptr;
    }

    ObjectHandle<const SceneDescriptor> SceneRegistry::getDescriptor(std::uint64_t levelId) {
        auto &instance = getInstance();
        auto result = instance.registeredLevels.find(levelId);
        return result != instance.registeredLevels.end() ? result->second : nullptr;
    }
}
