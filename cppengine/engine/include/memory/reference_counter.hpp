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
        void acquire();
        void release();
        void weakAcquire();
        void weakRelease();

        [[nodiscard]] value_type getAcquireCount() const;
        [[nodiscard]] value_type getWeakAcquireCount() const;
    };


}

#endif //CPPGAME_REFERENCE_COUNTER_HPP
