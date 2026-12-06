//
// Created by Admin on 6/12/2026.
//

#ifndef CPPGAME_MEMORY_CONTROL_BLOCK_IMPL_HPP
#define CPPGAME_MEMORY_CONTROL_BLOCK_IMPL_HPP

#include "memory/memory_control_block.hpp"
#include "memory/reference_counter_impl.hpp"

namespace cppengine {
    template <typename T>
    ControlBlock ControlBlockHelper::makeHeapControlBlock(T *object) {
        if (object != nullptr) {
            return new HeapControlBlock{
                .counter = {},
                .object = object,
                .deallocator = [](void *pointer) { delete static_cast<T*>(pointer); }
            };
        }

        return makeEmptyControlBlock();
    }

    inline ReferenceCounter *ControlBlockHelper::CounterVisitor::operator()(EmptyControlBlock const &) const {
        return nullptr;
    }

    inline ReferenceCounter *ControlBlockHelper::CounterVisitor::operator()(HeapControlBlock *block) const {
        return &block->counter;
    }

    inline ReferenceCounter *ControlBlockHelper::CounterVisitor::operator()(MemoryControlBlock *block) const {
        return &block->getCounter();
    }

    inline void ControlBlockHelper::ReleasingVisitor::operator()(EmptyControlBlock const &) const {}

    inline void ControlBlockHelper::ReleasingVisitor::operator()(HeapControlBlock *block) const {
        delete block;
    }

    inline void ControlBlockHelper::ReleasingVisitor::operator()(MemoryControlBlock *block) const {
        block->getDeallocator()(block, DeallocationPhase::RELEASE);
    }

    inline void ControlBlockHelper::DestroyingVisitor::operator()(EmptyControlBlock const &) const {}

    inline void ControlBlockHelper::DestroyingVisitor::operator()(HeapControlBlock *block) const {
        block->deallocator(block->object);
    }

    inline void ControlBlockHelper::DestroyingVisitor::operator()(MemoryControlBlock *block) const {
        block->getDeallocator()(block, DeallocationPhase::DESTROY);
    }

    inline ControlBlock ControlBlockHelper::makeEmptyControlBlock() {
        return EmptyControlBlock{};
    }

    inline bool ControlBlockHelper::isEmptyBlock(ControlBlock const &c) {
        return std::holds_alternative<EmptyControlBlock>(c);
    }

    inline ReferenceCounter * ControlBlockHelper::getReferenceCounter(ControlBlock &c) {
        return std::visit(CounterVisitor{}, c);
    }

    inline ReferenceCounter const * ControlBlockHelper::getReferenceCounter(ControlBlock const &c) {
        return std::visit(CounterVisitor{}, c);
    }

    inline ReferenceCounter::value_type ControlBlockHelper::getCount(ControlBlock const &c) {
        if (isEmptyBlock(c)) {
            return 0;
        }
        return getReferenceCounter(c)->getAcquireCount();
    }

    inline ReferenceCounter::value_type ControlBlockHelper::getWeakCount(ControlBlock const &c) {
        if (isEmptyBlock(c)) {
            return 0;
        }
        return getReferenceCounter(c)->getWeakAcquireCount();
    }

    inline void ControlBlockHelper::acquire(ControlBlock &c) {
        if (!isEmptyBlock(c)) {
            getReferenceCounter(c)->acquire();
        }
    }

    inline void ControlBlockHelper::weakAcquire(ControlBlock &c) {
        if (!isEmptyBlock(c)) {
            getReferenceCounter(c)->weakAcquire();
        }
    }

    inline void ControlBlockHelper::release(ControlBlock &c) {
        if (!isEmptyBlock(c)) {
            auto counter = getReferenceCounter(c);
            counter->release();

            if (counter->getAcquireCount() <= 0) {
                counter->weakAcquire();
                std::visit(DestroyingVisitor{}, c);
                counter->weakRelease();

                if (counter->getWeakAcquireCount() <= 0) {
                    std::visit(ReleasingVisitor{}, c);
                }
            }
        }
    }

    inline void ControlBlockHelper::weakRelease(ControlBlock &c) {
        if (!isEmptyBlock(c)) {
            auto counter = getReferenceCounter(c);
            counter->weakRelease();
            if (counter->getAcquireCount() <= 0 && counter->getWeakAcquireCount() <= 0) {
                std::visit(ReleasingVisitor{}, c);
            }
        }
    }

    inline ReferenceCounter const & MemoryControlBlock::getCounter() const {
        return counter;
    }

    inline ReferenceCounter & MemoryControlBlock::getCounter() {
        return counter;
    }

    inline std::size_t MemoryControlBlock::getAcquireCount() const {
        return counter.getAcquireCount();
    }

    inline std::size_t MemoryControlBlock::getWeakAcquireCount() const {
        return counter.getWeakAcquireCount();
    }

    inline void MemoryControlBlock::acquire() {
        counter.acquire();
    }

    inline void MemoryControlBlock::release() {
        counter.release();
    }

    inline void MemoryControlBlock::weakAcquire() {
        counter.weakAcquire();
    }

    inline void MemoryControlBlock::weakRelease() {
        counter.weakRelease();
    }

}

#endif //CPPGAME_MEMORY_CONTROL_BLOCK_IMPL_HPP
