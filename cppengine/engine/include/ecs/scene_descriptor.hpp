//
// Created by Admin on 27/12/2026.
//

#ifndef CPPGAME_SCENE_DESCRIPTOR_HPP
#define CPPGAME_SCENE_DESCRIPTOR_HPP

#include <cstdint>
#include <string_view>

#include "ecs_concepts.hpp"

namespace cppengine {

    template <typename T>
    class ObjectHandle;
    class SceneSetup;

    class SceneDescriptor {
    private:
    public:
        [[nodiscard]] virtual std::string_view getLevelName() const = 0;
        [[nodiscard]] virtual std::uint64_t getLevelId() const = 0;
        [[nodiscard]] virtual ObjectHandle<SceneSetup> createSetup() const = 0;

        virtual ~SceneDescriptor() = 0;

        template <typename T, typename ... Args> requires SceneRegistryType<T, Args...>
        static ObjectHandle<SceneDescriptor> createSceneDescriptor(std::string_view levelName, std::uint64_t levelId, Args &&... args);
    };
}

#include "scene_descriptor_impl.hpp"

#endif //CPPGAME_SCENE_DESCRIPTOR_HPP