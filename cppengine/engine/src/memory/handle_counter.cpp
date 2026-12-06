#include "memory/objects.hpp"

namespace cppengine {
    void dummyDeallocator(void*, void*, DeallocationPhase) {}

    HandleCounter::HandleCounter() = default;
    HandleCounter::~HandleCounter() = default;
}
