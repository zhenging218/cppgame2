//
// Created by Admin on 2/11/2026.
//

#ifndef CPPGAME_SCENE_SETUP_IMPL_HPP
#define CPPGAME_SCENE_SETUP_IMPL_HPP

#include <utility>
#include <cstdint>
#include "ecs/ecs_concepts.hpp"
#include "reflection/field_descriptor.hpp"
#include "scene.hpp"

namespace cppengine {
    template<typename T, typename... Args> requires ComponentType<T>
    ComponentProxy<T> GameObjectProxy::addComponent(Args &&... args) const {
        auto component = sceneSetup->scene->template setupComponent<T>(id, std::forward<Args>(args)...);

        if (component != nullptr || (component = sceneSetup->scene->template getComponentExact<T>(id)) != nullptr) {
            return { id, component, sceneSetup };
        }
        return { 0, nullptr, nullptr };
    }

    template<typename T> requires ComponentType<T>
    ComponentProxy<T> GameObjectProxy::getComponent() const {
        auto component = sceneSetup->scene->template getComponent<T>(id);
        if (component != nullptr) {
            return { id, component, sceneSetup };
        }

        return { 0, nullptr, nullptr };
    }

    template<typename T, typename U>
    bool operator==(ComponentProxy<T> const &lhs, ComponentProxy<U> const &rhs) {
        return lhs.sceneSetup == rhs.sceneSetup && lhs.owner == rhs.owner && lhs.component == rhs.component;
    }

    template<typename T>
    bool operator==(ComponentProxy<T> const &lhs, std::nullptr_t) {
        return lhs.sceneSetup == nullptr && lhs.owner == 0 && lhs.component == nullptr;
    }

    template<typename T> requires ComponentType<T>
    template<typename U>
    FieldDescriptor const & ComponentProxy<T>::findField(std::string_view fieldName) {
        auto fieldList = TypeDescriptor::getTypeDescriptor<T>()->getFields();
        auto it = std::ranges::find_if(fieldList, [&fieldName](auto const &descriptor) {
            return fieldName == descriptor.getName() && TypeDescriptor::getTypeDescriptor<U>() == descriptor.getTypeDescriptor();
        });

        if (it == fieldList.end()) {
            throw MismatchedFieldTypeOperation(
                TypeDescriptor::getTypeDescriptor<T>(),
                TypeDescriptor::getTypeDescriptor<U>(),
                fieldName);
        }

        return *it;
    }

    template<typename T> requires ComponentType<T>
    ComponentProxy<T>::ComponentProxy(std::uint64_t owner_, ObjectHandle<T> component_, SceneSetup const *sceneSetup_)
        : owner(owner_), component(component_), sceneSetup(sceneSetup_) {

    }

    template<typename T> requires ComponentType<T>
    GameObjectProxy ComponentProxy<T>::getGameObject() const {
        const auto [id, name] = sceneSetup->scene->getEntity(owner);

        return { id, sceneSetup };
    }

    template<typename T> requires ComponentType<T>
    template<typename U>
    FieldHandle<U> ComponentProxy<T>::get(std::string_view fieldName) const {
        static_assert(std::same_as<U, std::remove_cvref_t<U>>, "ComponentProxy::get expects an unqualified field type");

        return findField<U>(fieldName).template get<U>(&(*component));
    }

    template<typename T> requires ComponentType<T>
    template<typename U>
    void ComponentProxy<T>::set(std::string_view fieldName, U &&value) const {
        using value_type = std::remove_cvref_t<U>;
        constexpr bool needs_string = !std::same_as<value_type, std::string> && std::is_convertible_v<U, std::string_view>;
        using lookup_type = std::conditional_t<needs_string, std::string, value_type>;

        FieldDescriptor const &field = findField<lookup_type>(fieldName);

        if constexpr (needs_string) {
            field.set(&(*component), std::string(std::string_view{value}));
        } else {
            field.set(&(*component), std::forward<U>(value));
        }
    }
}

#endif //CPPGAME_SCENE_SETUP_IMPL_HPP
