//
// Created by Admin on 27/12/2026.
//

#ifndef CPPGAME_SCENE_DESCRIPTOR_IMPL_HPP
#define CPPGAME_SCENE_DESCRIPTOR_IMPL_HPP

#include <type_traits>
#include <tuple>
#include <string>
#include <utility>

#include "memory/object_handle.hpp"
#include "scene_setup.hpp"

namespace cppengine {
    template <typename T, typename ... Args> requires SceneSetupType<T>
    class SceneDescriptorImpl : public SceneDescriptor {
    private:

        friend class SceneDescriptor;

        std::string levelName;
        std::uint64_t levelId;
        std::tuple<Args...> parameters;

        template<typename... V> requires std::is_constructible_v<std::tuple<Args...>, decltype(std::forward<V>(std::declval<V&&>()))...>
        SceneDescriptorImpl(std::string_view levelName_, std::uint64_t levelId_, V &&... args);
    public:

        [[nodiscard]] std::string_view getLevelName() const override;
        [[nodiscard]] std::uint64_t getLevelId() const override;
        [[nodiscard]] ObjectHandle<SceneSetup> createSetup() const override;

    };

    template<typename T, typename... Args> requires SceneRegistryType<T, Args...>
    ObjectHandle<SceneDescriptor> SceneDescriptor::createSceneDescriptor(std::string_view levelName, std::uint64_t levelId, Args &&... args) {
        return ObjectHandle<SceneDescriptorImpl<T, std::decay_t<Args>...>>(new SceneDescriptorImpl<T, std::decay_t<Args>...>(levelName, levelId, std::forward<Args>(args)...));
    }

    template<typename T, typename... Args> requires SceneSetupType<T>
    template<typename... V> requires std::is_constructible_v<std::tuple<Args...>, decltype(std::forward<V>(std::declval<V&&>()))...>
    SceneDescriptorImpl<T, Args...>::SceneDescriptorImpl(std::string_view levelName_, std::uint64_t levelId_, V &&... args)
        : levelName(levelName_), levelId(levelId_), parameters(std::make_tuple(std::forward<V>(args)...)) {

    }

    template<typename T, typename... Args> requires SceneSetupType<T>
    std::string_view SceneDescriptorImpl<T, Args...>::getLevelName() const {
        return levelName;
    }

    template<typename T, typename... Args> requires SceneSetupType<T>
    std::uint64_t SceneDescriptorImpl<T, Args...>::getLevelId() const {
        return levelId;
    }

    template<typename T, typename... Args> requires SceneSetupType<T>
    ObjectHandle<SceneSetup> SceneDescriptorImpl<T, Args...>::createSetup() const {
        auto ctor = [](Args const &... args) {
            return ObjectHandle<T>(new T(args...));
        };

        return static_handle_cast<SceneSetup>(std::apply(ctor, parameters));
    }
}

#endif //CPPGAME_SCENE_DESCRIPTOR_IMPL_HPP