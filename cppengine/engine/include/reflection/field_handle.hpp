//
// Created by Admin on 1/12/2026.
//

#ifndef CPPGAME_FIELD_HANDLE_HPP
#define CPPGAME_FIELD_HANDLE_HPP

#include <functional>
#include <variant>

namespace cppengine {

    template <typename T>
    class FieldHandle {
    private:

        using const_reference_type = T const &;
        using const_value_type = const T;
        using const_pointer_type = const_value_type *;

        using reference_handle_type = std::reference_wrapper<const T>;
        using value_handle_type = T;

        template <typename ... Getters>
        struct FieldGetters : Getters... {
            using Getters::operator()...;
        };

        // deduction guide
        template <typename ... Getters>
        FieldGetters(Getters ...) -> FieldGetters<Getters...>;

        std::variant<reference_handle_type, value_handle_type> value;

    public:

        explicit FieldHandle(T const &reference);
        explicit FieldHandle(T &&rvalue);

        [[nodiscard]] bool isReference() const;
        [[nodiscard]] bool isValue() const;
        [[nodiscard]] T const &get() const;

        [[nodiscard]] const_reference_type operator*() const;
        [[nodiscard]] const_pointer_type operator->() const;
    };
}

#include "reflection/field_handle_impl.hpp"

#endif //CPPGAME_FIELD_HANDLE_HPP
