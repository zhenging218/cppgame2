//
// Created by Admin on 6/12/2026.
//

#include "memory/objects.hpp"

namespace cppengine {

    void ReferenceCounter::acquire() {
        ++strongCount;
    }

    void ReferenceCounter::release() {
        --strongCount;
    }

    void ReferenceCounter::weakAcquire() {
        ++weakCount;
    }

    void ReferenceCounter::weakRelease() {
        --weakCount;
    }

    ReferenceCounter::value_type ReferenceCounter::getAcquireCount() const {
        return strongCount;
    }

    ReferenceCounter::value_type ReferenceCounter::getWeakAcquireCount() const {
        return weakCount;
    }
}
