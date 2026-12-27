//
// Created by Admin on 26/12/2026.
//

#ifndef CPPGAME_SCENE_REGISTRY_IMPL_HPP
#define CPPGAME_SCENE_REGISTRY_IMPL_HPP

#include <stdexcept>
#include <format>
#include <algorithm>

#include "scene_descriptor.hpp"

namespace cppengine {
    template<typename T, typename... Args> requires SceneRegistryType<T, Args...>
    void SceneRegistry::registerLevel(std::string_view levelName, std::uint64_t levelId, Args &&... args) {
        auto &instance = getInstance();
        if (std::ranges::find_if(instance.registeredLevels, [levelName](auto const &registeredLevel){ return registeredLevel.second->getLevelName() == levelName; }) != instance.registeredLevels.end()) {
            throw std::invalid_argument(std::format("duplicate level name {}", levelName));
        }

        auto [it, inserted] = instance.registeredLevels.try_emplace(levelId, SceneDescriptor::createSceneDescriptor<T>(levelName, levelId, std::forward<Args>(args)...));

        if (!inserted) {
            throw std::invalid_argument(std::format("duplicate level id {}", levelId));
        }
    }
}

#endif //CPPGAME_SCENE_REGISTRY_IMPL_HPP