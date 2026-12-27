//
// Created by Admin on 31/10/2026.
//

#ifndef CPPGAME_ECS_CONCEPTS_HPP
#define CPPGAME_ECS_CONCEPTS_HPP
#include <concepts>
#include <type_traits>

namespace cppengine {
    class Transform;
    class Component;
    class SceneSetup;

    template <typename T>
    concept ComponentType = std::derived_from<T, Component>;

    template <typename T>
    concept TransformType = std::same_as<T, Transform>;

    template <typename T>
    concept InitialisableComponentType = ComponentType<T> && requires(T &t) { { t.init() } -> std::same_as<void>; };

    template <typename T>
    concept UpdatableComponentType = ComponentType<T> && requires(T &t) { { t.update() } -> std::same_as<void>; };

    template <typename T>
    concept DisposableComponentType = ComponentType<T> && requires(T &t) { { t.dispose() } -> std::same_as<void>; };

    template <typename T>
    concept SceneSetupType = std::derived_from<T, SceneSetup>;

    template <typename T, typename ... Args>
    concept SceneRegistryType = SceneSetupType<T> && std::is_constructible_v<T, std::decay_t<Args> const &...>;
}

#endif //CPPGAME_ECS_CONCEPTS_HPP
