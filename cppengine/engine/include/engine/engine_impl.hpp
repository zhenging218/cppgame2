//
// Created by Admin on 26/12/2026.
//

#ifndef CPPGAME_ENGINE_IMPL_HPP
#define CPPGAME_ENGINE_IMPL_HPP

#include <utility>

#include "ecs/scene_registry.hpp"

namespace cppengine {
    template<typename T, typename... Args> requires SceneRegistryType<T, Args...>
    void Engine::registerLevel(std::string_view levelName, std::uint64_t levelId, Args &&... args) {
        SceneRegistry::registerLevel<T>(levelName, levelId, std::forward<Args>(args)...);
    }
}

#endif //CPPGAME_ENGINE_IMPL_HPP