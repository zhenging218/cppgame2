#ifndef MEMORY_CONTROL_BLOCK_HPP
#define MEMORY_CONTROL_BLOCK_HPP

#include <variant>

#include "memory_deallocator.hpp"
#include "reference_counter.hpp"

namespace cppengine {

    struct EmptyControlBlock {
        friend bool operator==(EmptyControlBlock const &lhs, EmptyControlBlock const &rhs);
    };

    inline bool operator==(EmptyControlBlock const &lhs, EmptyControlBlock const &rhs) = default;

    struct HeapControlBlock {
        ReferenceCounter counter;
        void *object = nullptr;
        void (*deallocator)(void *) = nullptr;
    };

    struct MemoryControlBlock {
    private:
        using deallocator_type = MemoryDeallocator;

        template<typename T, std::size_t> requires (!std::is_reference_v<T> && !std::is_const_v<T>)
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

    using ControlBlock = std::variant<EmptyControlBlock, HeapControlBlock*, MemoryControlBlock*>;

    namespace ControlBlockHelper {
        ControlBlock makeEmptyControlBlock();

        template <typename T>
        ControlBlock makeHeapControlBlock(T *object);

        [[nodiscard]] bool isEmptyBlock(ControlBlock const &c);
        [[nodiscard]] ReferenceCounter *getReferenceCounter(ControlBlock &c);
        [[nodiscard]] ReferenceCounter const *getReferenceCounter(ControlBlock const &c);
        [[nodiscard]] ReferenceCounter::value_type getCount(ControlBlock const &c);
        [[nodiscard]] ReferenceCounter::value_type getWeakCount(ControlBlock const &c);
        void acquire(ControlBlock &c);
        void weakAcquire(ControlBlock &c);
        void release(ControlBlock &c);
        void weakRelease(ControlBlock &c);
    }

}

#endif