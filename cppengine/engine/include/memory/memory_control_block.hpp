#ifndef MEMORY_CONTROL_BLOCK_HPP
#define MEMORY_CONTROL_BLOCK_HPP

#include "memory_deallocator.hpp"

#include "reference_counter.hpp"

namespace cppengine {

    struct MemoryControlBlock {
    private:
        using deallocator_type = MemoryDeallocator;

        template<typename T, std::size_t>
        friend class ObjectAllocator;

        bool active;
        ReferenceCounter counter;
        deallocator_type deallocator;

        MemoryControlBlock(deallocator_type deallocator_);

    public:
        [[nodiscard]] ReferenceCounter const &getCounter() const;
        [[nodiscard]] ReferenceCounter &getCounter();
        [[nodiscard]] std::size_t getAcquireCount() const;
        [[nodiscard]] std::size_t getWeakAcquireCount() const;
        [[nodiscard]] deallocator_type getDeallocator() const;

        void acquire();
        void release();

        void weakAcquire();
        void weakRelease();
    };
}

#endif