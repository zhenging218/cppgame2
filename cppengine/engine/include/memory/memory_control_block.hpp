#ifndef MEMORY_CONTROL_BLOCK_HPP
#define MEMORY_CONTROL_BLOCK_HPP

#include <cstddef>
#include <type_traits>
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

    class MemoryControlBlock {
    private:
        using deallocator_type = MemoryDeallocator;

        template<typename T, std::size_t> requires (!std::is_reference_v<T> && !std::is_const_v<T>)
        friend class ObjectAllocator;

        bool active;
        ReferenceCounter counter;
        deallocator_type deallocator;

        MemoryControlBlock(deallocator_type deallocator_);

    public:
        [[nodiscard]] inline ReferenceCounter const &getCounter() const;
        [[nodiscard]] inline ReferenceCounter &getCounter();
        [[nodiscard]] inline std::size_t getAcquireCount() const;
        [[nodiscard]] inline std::size_t getWeakAcquireCount() const;
        [[nodiscard]] deallocator_type getDeallocator() const;

        inline void acquire();
        inline void release();

        inline void weakAcquire();
        inline void weakRelease();
    };

    using ControlBlock = std::variant<EmptyControlBlock, HeapControlBlock*, MemoryControlBlock*>;

    namespace ControlBlockHelper {
        struct CounterVisitor {
            inline ReferenceCounter *operator()(EmptyControlBlock const &) const;
            inline ReferenceCounter *operator()(HeapControlBlock *block) const;
            inline ReferenceCounter *operator()(MemoryControlBlock *block) const;
        };

        struct ReleasingVisitor {
            inline void operator()(EmptyControlBlock const &) const;
            inline void operator()(HeapControlBlock *block) const;
            inline void operator()(MemoryControlBlock *block) const;
        };

        struct DestroyingVisitor {
            inline void operator()(EmptyControlBlock const &) const;
            inline void operator()(HeapControlBlock *block) const;
            inline void operator()(MemoryControlBlock *block) const;
        };

        inline ControlBlock makeEmptyControlBlock();

        template <typename T>
        ControlBlock makeHeapControlBlock(T *object);

        [[nodiscard]] inline bool isEmptyBlock(ControlBlock const &c);
        [[nodiscard]] inline ReferenceCounter *getReferenceCounter(ControlBlock &c);
        [[nodiscard]] inline ReferenceCounter const *getReferenceCounter(ControlBlock const &c);
        [[nodiscard]] inline ReferenceCounter::value_type getCount(ControlBlock const &c);
        [[nodiscard]] inline ReferenceCounter::value_type getWeakCount(ControlBlock const &c);
        inline void acquire(ControlBlock &c);
        inline void weakAcquire(ControlBlock &c);
        inline void release(ControlBlock &c);
        inline void weakRelease(ControlBlock &c);
    }
}

#include "memory/memory_control_block_impl.hpp"

#endif