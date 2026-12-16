//
// Created by Admin on 1/12/2026.
//

#ifndef CPPGAME_FIELD_HANDLE_IMPL_HPP
#define CPPGAME_FIELD_HANDLE_IMPL_HPP

#include "reflection/field_handle.hpp"

namespace cppengine {
    template<typename T>
    FieldHandle<T>::FieldHandle(T const &reference) : value(std::in_place_index<0>, reference) {

    }

    template<typename T>
    FieldHandle<T>::FieldHandle(T &&rvalue) : value(std::in_place_index<1>, std::move(rvalue)) {
    }

    template<typename T>
    bool FieldHandle<T>::isReference() const {
        return value.index() == 0;
    }

    template<typename T>
    bool FieldHandle<T>::isValue() const {
        return value.index() == 1;
    }

    template<typename T>
    T const & FieldHandle<T>::get() const {
        return std::visit(FieldGetters{
            [](reference_handle_type reference)->T const & {  return reference.get(); },
            [](value_handle_type const &rvalue)->T const & { return rvalue; }
        }, value);
    }

    template<typename T>
    FieldHandle<T>::const_reference_type FieldHandle<T>::operator*() const {
        return get();
    }

    template<typename T>
    FieldHandle<T>::const_pointer_type FieldHandle<T>::operator->() const {
        return &get();
    }
}

#endif //CPPGAME_FIELD_HANDLE_IMPL_HPP
