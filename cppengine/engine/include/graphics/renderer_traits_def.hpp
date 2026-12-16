//
// Created by Admin on 16/12/2026.
//

#ifndef CPPGAME_RENDERER_TRAITS_DEF_HPP
#define CPPGAME_RENDERER_TRAITS_DEF_HPP

#include <cstddef>

#include "reflection/string_literal.hpp"
#include "reflection/reflection_traits.hpp"

#endif //CPPGAME_RENDERER_TRAITS_DEF_HPP

#define DECL_RENDER_TYPE(TYPE_NAME) \
    template <> \
    struct TypeTraits<TYPE_NAME> { \
        using type = TYPE_NAME; \
        using super_type = TYPE_NAME; \
        static constexpr std::size_t size = sizeof(TYPE_NAME); \
        static constexpr StringLiteral name{ #TYPE_NAME };\
        static constexpr char const *getName() { return name.data(); } \
        static constexpr bool defined_trait_v = true; \
        static constexpr bool pod_type_v = false; \
        static constexpr bool container_type_v = false; \
        static constexpr  bool non_trivial_type_v = false; \
    }
