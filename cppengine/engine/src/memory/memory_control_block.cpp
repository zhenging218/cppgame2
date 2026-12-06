#include "memory/objects.hpp"

namespace cppengine {
	MemoryControlBlock::MemoryControlBlock(MemoryDeallocator deallocator_)
		: active(false), counter(), deallocator(deallocator_) {}

	MemoryControlBlock::deallocator_type MemoryControlBlock::getDeallocator() const {
		return deallocator;
	}
}
