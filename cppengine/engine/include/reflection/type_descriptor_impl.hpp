#ifndef TYPE_DESCRIPTOR_IMPL_HPP
#define TYPE_DESCRIPTOR_IMPL_HPP

#include <type_traits>
#include <vector>

#include "illegal_field_operation.hpp"
#include "field_descriptor.hpp"
#include "reflection_traits.hpp"
#include "member_descriptor.hpp"

namespace cppengine {

    template <typename T>
    struct FieldDescriptorCreator;

    template <typename T, StringLiteral name, typename U, U T::* member, auto getter, auto setter>
    struct FieldDescriptorCreator<MemberDescriptor<T, name, U, member, getter, setter>> {
        static constexpr bool is_const_member = std::is_const<U>::value;
        using member_descriptor_type = MemberDescriptor<T, name, U, member, getter, setter>;
        using owner_type = typename member_descriptor_type::owner_type;
        using value_type = std::remove_cvref_t<U>;
        using get_result_type = decltype(member_descriptor_type::get(std::declval<owner_type const &>()));
        static constexpr bool returns_reference = std::is_lvalue_reference_v<get_result_type>;

        using reference_getter = FieldDescriptor::reference_getter;
        using value_getter = FieldDescriptor::value_getter;
        using lvalue_setter = FieldDescriptor::lvalue_setter;
        using rvalue_setter = FieldDescriptor::rvalue_setter;

        [[noreturn]] static void throwIllegalSet() {
            throw IllegalFieldOperation(TypeDescriptor::getTypeDescriptor<T>(), TypeDescriptor::getTypeDescriptor<U>(), name.data());
        }

        static constexpr reference_getter getReferenceGetter() {
            if constexpr (returns_reference) {
                return [](void const *owner)->void const * {
                    return std::addressof(member_descriptor_type::get(*static_cast<owner_type const *>(owner)));
                };
            } else {
                return nullptr;
            }
        }

        static constexpr value_getter getValueGetter() {
            if constexpr (returns_reference) {
                // reference-registered fields are never copied out
                return nullptr;
            } else {
                // constructs the getter's result directly into the caller's storage
                return [](void const *owner, void *storage) {
                    ::new (storage) value_type(member_descriptor_type::get(*static_cast<owner_type const *>(owner)));
                };
            }
        }

        static constexpr lvalue_setter getCopySetter() {
            if constexpr (is_const_member) {
                return [](void *, void const *) { throwIllegalSet(); };
            } else {
                return [](void *owner, void const *data) {
                    member_descriptor_type::set(*static_cast<owner_type *>(owner), *static_cast<value_type const *>(data));
                };
            }
        }

        static constexpr rvalue_setter getMoveSetter() {
            if constexpr (is_const_member) {
                return [](void *, void *) { throwIllegalSet(); };
            } else {
                return [](void *owner, void *data) {
                    member_descriptor_type::set(*static_cast<owner_type *>(owner), std::move(*static_cast<value_type *>(data)));
                };
            }
        }


        static FieldDescriptor createFieldDescriptor(TypeDescriptor const *owner) {

            return FieldDescriptor(
                member_descriptor_type::getName(),
                owner,
                TypeDescriptor::getTypeDescriptor<std::remove_cvref_t<typename member_descriptor_type::field_type>>()
                    , getReferenceGetter()
                    , getValueGetter()
                    , getCopySetter()
                    , getMoveSetter());
        }
    };

    template <typename T>
    std::vector<FieldDescriptor> createFieldList(TypeDescriptor const * owner, T &&) = delete;

    template <typename ... MemberDescriptors>
    std::vector<FieldDescriptor> createFieldList(TypeDescriptor const * owner, ArgumentList<MemberDescriptors...> &&) {
        return { FieldDescriptorCreator<MemberDescriptors>::createFieldDescriptor(owner)... };
    }

    template <typename T> requires std::same_as<T, std::remove_cvref_t<T>>
    TypeDescriptor const * TypeDescriptorImpl<T>::getSuperType() const {
        return TypeDescriptor::getTypeDescriptor<typename TypeTraits<typename std::remove_cvref<T>::type>::super_type>();
    }

    template<typename T> requires std::same_as<T, std::remove_cvref_t<T>>
    std::span<const FieldDescriptor> TypeDescriptorImpl<T>::getFields() const {
        static const std::vector<FieldDescriptor> fields = createFieldList(this, typename TypeMemberTraits<T>::members());

        return std::span{ fields };
    }

    template <typename T> requires std::same_as<T, std::remove_cvref_t<T>>
    TypeDescriptorImpl<T>::~TypeDescriptorImpl() = default;

    template <typename T> requires std::same_as<T, std::remove_cvref_t<T>>
    std::string_view TypeDescriptorImpl<T>::getName() const {
        return TypeTraits<typename std::remove_cvref<T>::type>::getName();
    }

    template<typename T>
    TypeDescriptor const *TypeDescriptor::getTypeDescriptor() {
        return TypeDescriptorImpl<std::remove_cvref_t<T>>::getTypeDescriptor();
    }

    template <typename T>
    bool TypeDescriptor::isSuperType(TypeDescriptor const *subType) {
        TypeDescriptor const *superType = TypeDescriptor::getTypeDescriptor<T>();
        return isSuperType(superType, subType);
    }

    template<typename T> requires std::same_as<T, std::remove_cvref_t<T>>
    TypeDescriptor const *TypeDescriptorImpl<T>::getTypeDescriptor() {
        static TypeDescriptorImpl descriptor;
        return &descriptor;
    }

    template <typename T>
    TypeDescriptor const *TypeDescriptor::getRootDescriptor() {
        auto descriptor = TypeDescriptor::getTypeDescriptor<T>();

        while (descriptor->getSuperType() != descriptor) {
            descriptor = descriptor->getSuperType();
        }

        return descriptor;
    }
}

#endif