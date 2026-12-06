#include "memory/objects.hpp"

namespace cppengine {
	MemoryControlBlock::MemoryControlBlock(MemoryDeallocator deallocator_)
		: active(false), counter(), deallocator(deallocator_) {}

	ReferenceCounter const & MemoryControlBlock::getCounter() const {
		return counter;
	}

	ReferenceCounter & MemoryControlBlock::getCounter() {
		return counter;
	}

	std::size_t MemoryControlBlock::getAcquireCount() const {
		return counter.getAcquireCount();
	}

	std::size_t MemoryControlBlock::getWeakAcquireCount() const {
		return counter.getWeakAcquireCount();
	}

	MemoryControlBlock::deallocator_type MemoryControlBlock::getDeallocator() const {
		return deallocator;
	}

	void MemoryControlBlock::acquire() {
		counter.acquire();
	}

	void MemoryControlBlock::release() {
		counter.release();
	}

	void MemoryControlBlock::weakAcquire() {
		counter.weakAcquire();
	}

	void MemoryControlBlock::weakRelease() {
		counter.weakRelease();
	}
}