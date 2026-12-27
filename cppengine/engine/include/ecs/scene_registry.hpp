//
// Created by Admin on 26/12/2026.
//

#ifndef CPPGAME_SCENE_REGISTRY_HPP
#define CPPGAME_SCENE_REGISTRY_HPP

#include "ecs_concepts.hpp"

#include <string_view>
#include <cstdint>
#include <unordered_map>

namespace cppengine {

    template <typename T>
    class ObjectHandle;

    class SceneDescriptor;

    class SceneRegistry {
    private:
        std::unordered_map<std::uint64_t, ObjectHandle<const SceneDescriptor>> registeredLevels;

        SceneRegistry();

    public:
        SceneRegistry(SceneRegistry const &) = delete;
        SceneRegistry(SceneRegistry &&) noexcept = delete;
        SceneRegistry &operator=(SceneRegistry const &) = delete;
        SceneRegistry &operator=(SceneRegistry &&) noexcept = delete;

        static SceneRegistry &getInstance();

        template <typename T, typename ... Args> requires SceneRegistryType<T, Args...>
        static void registerLevel(std::string_view levelName, std::uint64_t levelId, Args &&... args);

        [[nodiscard]] static ObjectHandle<const SceneDescriptor> getSetup(std::string_view levelName);
        [[nodiscard]] static ObjectHandle<const SceneDescriptor> getSetup(std::uint64_t levelId);

    };
}

#include "scene_registry_impl.hpp"

#endif //CPPGAME_SCENE_REGISTRY_HPP