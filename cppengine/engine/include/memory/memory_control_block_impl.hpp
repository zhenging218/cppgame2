//
// Created by Admin on 6/12/2026.
//

#ifndef CPPGAME_MEMORY_CONTROL_BLOCK_IMPL_HPP
#define CPPGAME_MEMORY_CONTROL_BLOCK_IMPL_HPP

#include "memory/memory_control_block.hpp"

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
}

#endif //CPPGAME_MEMORY_CONTROL_BLOCK_IMPL_HPP
