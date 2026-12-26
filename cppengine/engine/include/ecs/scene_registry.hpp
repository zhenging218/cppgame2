//
// Created by Admin on 26/12/2026.
//

#ifndef CPPGAME_SCENE_REGISTRY_HPP
#define CPPGAME_SCENE_REGISTRY_HPP

#include "ecs_concepts.hpp"

#include <string_view>
#include <cstdint>

namespace cppengine {

    template <typename T>
    class ObjectHandle;

    class SceneRegistry {
    private:
        SceneRegistry();

    public:
        SceneRegistry(SceneRegistry const &) = delete;
        SceneRegistry(SceneRegistry &&) noexcept = delete;
        SceneRegistry &operator=(SceneRegistry const &) = delete;
        SceneRegistry &operator=(SceneRegistry &&) noexcept = delete;

        static SceneRegistry &getInstance();

        template <typename T> requires SceneSetupType<T>
        static void registerLevel(std::string_view levelName, std::uint64_t levelId);

        static ObjectHandle<SceneSetup> getSetup(std::string_view levelName);
        static ObjectHandle<SceneSetup> getSetup(std::uint64_t levelId);

    };
}

#include "scene_registry_impl.hpp"

#endif //CPPGAME_SCENE_REGISTRY_HPP