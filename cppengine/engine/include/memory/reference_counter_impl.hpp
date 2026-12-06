//
// Created by Admin on 6/12/2026.
//

#ifndef CPPGAME_REFERENCE_COUNTER_IMPL_HPP
#define CPPGAME_REFERENCE_COUNTER_IMPL_HPP

#include "memory/reference_counter.hpp"

namespace cppengine {
    inline void ReferenceCounter::acquire() {
        ++strongCount;
    }

    inline void ReferenceCounter::release() {
        --strongCount;
    }

    inline void ReferenceCounter::weakAcquire() {
        ++weakCount;
    }

    inline void ReferenceCounter::weakRelease() {
        --weakCount;
    }

    inline ReferenceCounter::value_type ReferenceCounter::getAcquireCount() const {
        return strongCount;
    }

    inline ReferenceCounter::value_type ReferenceCounter::getWeakAcquireCount() const {
        return weakCount;
    }
}


#endif //CPPGAME_REFERENCE_COUNTER_IMPL_HPP
