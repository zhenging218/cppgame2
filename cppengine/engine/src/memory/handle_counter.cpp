#include "memory/objects.hpp"

namespace cppengine {
    void dummyDeallocator(void*, void*, DeallocationPhase) {}

    HandleCounter::HandleCounter() {}
    HandleCounter::~HandleCounter() {}

    EmptyHandleCounter *EmptyHandleCounter::getEmptyHandleCounter() {
        static EmptyHandleCounter emptyHandleCounter;
        return &emptyHandleCounter;
    }

    void HandleCounter::destroyHandleCounter(HandleCounter *counter) {
        if (counter != EmptyHandleCounter::getEmptyHandleCounter() && counter != nullptr) {
            delete counter;
        }
    }



    EmptyHandleCounter::EmptyHandleCounter()
        : count(0), weakCount(0) {

    }

    void EmptyHandleCounter::acquire() {

    }

    void EmptyHandleCounter::release() {

    }

    void EmptyHandleCounter::weakAcquire() {

    }

    void EmptyHandleCounter::weakRelease() {

    }

    void* EmptyHandleCounter::getData() const {
        return nullptr;
    }

    std::size_t EmptyHandleCounter::getCount() const {
        return count;
    }

    std::size_t EmptyHandleCounter::getWeakCount() const {
        return weakCount;
    }

    HandleCounter::deallocator_type EmptyHandleCounter::getDeallocator() const {
        return {.context = nullptr, .deallocator = &dummyDeallocator};
    }
}
