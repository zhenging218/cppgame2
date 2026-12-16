//
// Created by Admin on 6/12/2026.
//

#ifndef CPPGAME_HANDLE_TRAITS_HPP
#define CPPGAME_HANDLE_TRAITS_HPP

#include <concepts>

namespace cppengine {
    template <typename T, typename U>
    concept ConvertibleHandles = std::convertible_to<U*, T*>;

    template <typename T, typename U>
    concept ComparableHandles = ConvertibleHandles<T, U> || ConvertibleHandles<U, T>;
}

#endif //CPPGAME_HANDLE_TRAITS_HPP
