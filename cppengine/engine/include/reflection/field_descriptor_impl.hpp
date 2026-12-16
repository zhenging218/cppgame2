//
// Created by Admin on 14/11/2026.
//

#ifndef CPPGAME_FIELD_DESCRIPTOR_IMPL_HPP
#define CPPGAME_FIELD_DESCRIPTOR_IMPL_HPP

#include <stdexcept>
#include <string>
#include <string_view>

#include "reflection/type_descriptor.hpp"
#include "reflection/field_handle.hpp"
#include "mismatched_field_type_operation.hpp"

namespace cppengine {
    template<typename T>
    void FieldDescriptor::checkType() const {
        if (TypeDescriptor::getTypeDescriptor<T>() != descriptor) {
            throw MismatchedFieldTypeOperation(owner, TypeDescriptor::getTypeDescriptor<T>(), name);
        }
    }

    template<typename T>
    FieldHandle<T> FieldDescriptor::get(void const *src) const {

        checkType<T>();

        if (referenceGetter != nullptr) {
            return FieldHandle<T>(*static_cast<T const *>(referenceGetter(src)));
        }

        alignas(T) std::byte storage[sizeof(T)];
        valueGetter(src, storage);
        T *copy = std::launder(reinterpret_cast<T *>(storage));

        auto result = FieldHandle<T>(std::move(*copy));
        std::destroy_at(copy);
        return result;
    }

    template<typename T>
    void FieldDescriptor::set(void *dest, T &&value) const {
        checkType<T>();

        if constexpr (std::is_rvalue_reference_v<T &&> && !std::is_const_v<std::remove_reference_t<T>>) {
            rvalueSetter(dest, static_cast<void *>(std::addressof(value)));
        } else {
            lvalueSetter(dest, static_cast<void const *>(std::addressof(value)));
        }
    }
}

#endif //CPPGAME_FIELD_DESCRIPTOR_IMPL_HPP
