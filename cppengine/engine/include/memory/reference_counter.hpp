//
// Created by Admin on 6/12/2026.
//

#ifndef CPPGAME_REFERENCE_COUNTER_HPP
#define CPPGAME_REFERENCE_COUNTER_HPP

#include <cstddef>

namespace cppengine {
    class ReferenceCounter {
    public:
        using value_type = std::size_t;

    private:
        value_type strongCount = 0;
        value_type weakCount = 0;

    public:
        inline void acquire();
        inline void release();
        inline void weakAcquire();
        inline void weakRelease();

        [[nodiscard]] inline value_type getAcquireCount() const;
        [[nodiscard]] inline value_type getWeakAcquireCount() const;
    };
}

#include "memory/reference_counter_impl.hpp"

#endif //CPPGAME_REFERENCE_COUNTER_HPP
