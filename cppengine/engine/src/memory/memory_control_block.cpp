#include "memory/objects.hpp"

namespace {
	using namespace cppengine;

	struct CounterVisitor {
		ReferenceCounter *operator()(EmptyControlBlock const &) const {
			return nullptr;
		}

		ReferenceCounter *operator()(HeapControlBlock *block) const {
			return &block->counter;
		}

		ReferenceCounter *operator()(MemoryControlBlock *block) const {
			return &block->getCounter();
		}
	};

	struct ReleasingVisitor {
		void operator()(EmptyControlBlock const &) const {}

		void operator()(HeapControlBlock *block) const {
			delete block;
		}

		void operator()(MemoryControlBlock *block) const {
			block->getDeallocator()(block, DeallocationPhase::RELEASE);
		}
	};

	struct DestroyingVisitor {
		void operator()(EmptyControlBlock const &) const {}

		void operator()(HeapControlBlock *block) const {
			block->deallocator(block->object);
		}

		void operator()(MemoryControlBlock *block) const {
			block->getDeallocator()(block, DeallocationPhase::DESTROY);
		}
	};
}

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

	ControlBlock ControlBlockHelper::makeEmptyControlBlock() {
		return EmptyControlBlock{};
	}

	bool ControlBlockHelper::isEmptyBlock(ControlBlock const &c) {
		return std::holds_alternative<EmptyControlBlock>(c);
	}

	ReferenceCounter * ControlBlockHelper::getReferenceCounter(ControlBlock &c) {
		return std::visit(CounterVisitor{}, c);
	}

	ReferenceCounter * ControlBlockHelper::getReferenceCounter(ControlBlock const &c) {
		return std::visit(CounterVisitor{}, c);
	}

	ReferenceCounter::value_type ControlBlockHelper::getCount(ControlBlock const &c) {
		const auto counter = getReferenceCounter(c);
		if (counter == nullptr) {
			return 0;
		}
		return counter->getAcquireCount();
	}

	ReferenceCounter::value_type ControlBlockHelper::getWeakCount(ControlBlock const &c) {
		const auto counter = getReferenceCounter(c);
		if (counter == nullptr) {
			return 0;
		}
		return counter->getWeakAcquireCount();
	}

	void ControlBlockHelper::acquire(ControlBlock &c) {
		if (auto counter = getReferenceCounter(c); counter != nullptr) {
			counter->acquire();
		}
	}

	void ControlBlockHelper::weakAcquire(ControlBlock &c) {
		if (auto counter = getReferenceCounter(c); counter != nullptr) {
			counter->weakAcquire();
		}
	}

	void ControlBlockHelper::release(ControlBlock &c) {
		auto counter = getReferenceCounter(c);
		if (counter != nullptr) {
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

	void ControlBlockHelper::weakRelease(ControlBlock &c) {
		auto counter = getReferenceCounter(c);
		if (counter != nullptr) {
			counter->weakRelease();
			if (counter->getAcquireCount() <= 0 && counter->getWeakAcquireCount() <= 0) {
				std::visit(ReleasingVisitor{}, c);
			}
		}
	}
}
