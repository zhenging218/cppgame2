//
// Created by Admin on 6/12/2026.
//

#ifndef CPPGAME_OBJECT_ALLOCATOR_IMPL_HPP
#define CPPGAME_OBJECT_ALLOCATOR_IMPL_HPP

#include "memory/object_allocator.hpp"
#include <cstdlib>
#include <cstdint>

namespace cppengine {

    template <typename T, std::size_t SuggestedPageSize> requires (!std::is_reference_v<T> && !std::is_const_v<T>)
    std::size_t ObjectAllocator<T, SuggestedPageSize>::getMemoryPadding(void * memory) noexcept {
        const auto address = reinterpret_cast<std::uintptr_t>(memory);
        return (MEMORY_ALIGN - address % MEMORY_ALIGN) % MEMORY_ALIGN;
    }

    template <typename T, std::size_t SuggestedPageSize> requires (!std::is_reference_v<T> && !std::is_const_v<T>)
    void ObjectAllocator<T, SuggestedPageSize>::deallocatePolymorphicObject(void *allocator, void* data, DeallocationPhase phase) {
        auto* instance = static_cast<ObjectAllocator*>(allocator);
        auto* block = reinterpret_cast<MemoryBlockInfo*>(static_cast<MemoryControlBlock*>(data));
        auto target = reinterpret_cast<object_pointer_type>(
            reinterpret_cast<byte_pointer_type>(block) + BLOCK_HEADER_SIZE + BLOCK_PADDING);
        switch (phase) {
            case DeallocationPhase::DESTROY:
                target->~object_type();
                block->controlBlock.active = false;
                break;
            case DeallocationPhase::RELEASE:
                block->next = instance->freeList;
                instance->freeList = block;
                --instance->allocated;
                ++instance->available;
                break;
            default:
                break;
        }
    }

    template <typename T, std::size_t SuggestedPageSize> requires (!std::is_reference_v<T> && !std::is_const_v<T>)
    void ObjectAllocator<T, SuggestedPageSize>::destroyPage(PageInfo* page) {
        auto memory = page->top;
        auto block = page->blocks;

        for (std::size_t i = 0; i < TOTAL_BLOCK_COUNT; ++i) {
            if (block->controlBlock.active) {
                reinterpret_cast<object_pointer_type>(reinterpret_cast<byte_pointer_type>(block) + BLOCK_HEADER_SIZE + BLOCK_PADDING)->~object_type();
            }
            auto next = reinterpret_cast<MemoryBlockInfo *>(reinterpret_cast<byte_pointer_type>(block) + BLOCK_SIZE);
            block->~MemoryBlockInfo();
            block = next;
        }
        page->~PageInfo();
        std::free(memory);
    }

    template <typename T, std::size_t SuggestedPageSize> requires (!std::is_reference_v<T> && !std::is_const_v<T>)
    void ObjectAllocator<T, SuggestedPageSize>::createPage() {
        void *memory = std::malloc(TOTAL_TO_ALLOCATE);

        if (memory == nullptr) {
            throw std::bad_alloc();
        }

        auto memoryPadding = getMemoryPadding(memory);

        auto page = reinterpret_cast<PageInfo*>(static_cast<byte_pointer_type>(memory) + memoryPadding);

        if (reinterpret_cast<std::uintptr_t>(page) % MEMORY_ALIGN != 0
            || reinterpret_cast<byte_pointer_type>(page) + SuggestedPageSize > static_cast<byte_pointer_type>(memory) + TOTAL_TO_ALLOCATE) {
            std::free(memory);
            throw std::bad_alloc();
            }

        new (page) PageInfo{ .top = memory, .next = nullptr, .blocks = reinterpret_cast<MemoryBlockInfo*>(reinterpret_cast<byte_pointer_type>(page) + PAGE_HEADER_SIZE + PAGE_PADDING) };

        auto block = page->blocks;

        for (std::size_t i = 0; i < TOTAL_BLOCK_COUNT; ++i) {
            new (block) MemoryBlockInfo{ .controlBlock = MemoryControlBlock(MemoryDeallocator{ .context = this, .deallocator = &deallocatePolymorphicObject}), .next = nullptr };

            if (i + 1 < TOTAL_BLOCK_COUNT) {
                auto next = reinterpret_cast<MemoryBlockInfo*>(reinterpret_cast<byte_pointer_type>(block) + BLOCK_SIZE);
                block->next = next;
                block = next;
            }
        }

        block->next = freeList;
        page->next = pages;

        pages = page;
        freeList = page->blocks;
        totalPages++;
        available += TOTAL_BLOCK_COUNT;
    }

    template <typename T, std::size_t SuggestedPageSize> requires (!std::is_reference_v<T> && !std::is_const_v<T>)
    ObjectAllocator<T, SuggestedPageSize>::ObjectAllocator() : totalPages(0), allocated(0), available(0), pages(nullptr), freeList(nullptr) {}

    template <typename T, std::size_t SuggestedPageSize> requires (!std::is_reference_v<T> && !std::is_const_v<T>)
    ObjectAllocator<T, SuggestedPageSize>::~ObjectAllocator() {
        while (pages != nullptr) {
            auto next = pages->next;
            auto page = pages;
            destroyPage(page);
            pages = next;
        }
    }

    template <typename T, std::size_t SuggestedPageSize> requires (!std::is_reference_v<T> && !std::is_const_v<T>)
    template<typename ... Args>
    ObjectHandle<typename ObjectAllocator<T, SuggestedPageSize>::object_type> ObjectAllocator<T, SuggestedPageSize>::createHandle(Args &&... args) {
        if (freeList == nullptr) {
            createPage();
        }

        auto result = freeList;
        auto object = new (reinterpret_cast<object_pointer_type>(reinterpret_cast<byte_pointer_type>(result) + BLOCK_HEADER_SIZE + BLOCK_PADDING)) object_type(std::forward<Args>(args)...);
        auto handle = ObjectHandle<object_type>(object, &result->controlBlock);
        result->controlBlock.active = true;

        freeList = freeList->next;
        ++allocated;
        --available;

        return handle;
    }

    template <typename T, std::size_t SuggestedPageSize> requires (!std::is_reference_v<T> && !std::is_const_v<T>)
    std::size_t ObjectAllocator<T, SuggestedPageSize>::getTotalPages() const {
        return totalPages;
    }

    template <typename T, std::size_t SuggestedPageSize> requires (!std::is_reference_v<T> && !std::is_const_v<T>)
    std::size_t ObjectAllocator<T, SuggestedPageSize>::getAvailableBlockCount() const {
        return available;
    }

    template <typename T, std::size_t SuggestedPageSize> requires (!std::is_reference_v<T> && !std::is_const_v<T>)
    std::size_t ObjectAllocator<T, SuggestedPageSize>::getAllocatedBlockCount() const {
        return allocated;
    }

    template <typename T, std::size_t SuggestedPageSize> requires (!std::is_reference_v<T> && !std::is_const_v<T>)
    template <typename U> requires CallableType<T, U>
        void ObjectAllocator<T, SuggestedPageSize>::visit(U &&visitor) {
        auto page = pages;

        while (page != nullptr) {
            auto block = reinterpret_cast<byte_pointer_type>(page) + PAGE_HEADER_SIZE + PAGE_PADDING;

            for (std::size_t i = 0; i < TOTAL_BLOCK_COUNT; ++i) {
                if (reinterpret_cast<MemoryBlockInfo*>(block)->controlBlock.active) {
                    auto object = reinterpret_cast<object_pointer_type>(block + BLOCK_HEADER_SIZE + BLOCK_PADDING);
                    std::invoke(visitor, *object);
                }

                block = block + BLOCK_SIZE;
            }
            page = page->next;
        }
    }
}

#endif //CPPGAME_OBJECT_ALLOCATOR_IMPL_HPP
