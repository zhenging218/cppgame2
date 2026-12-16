
#include "memory/memory_deallocator.hpp"

namespace cppengine
{
    void MemoryDeallocator::operator()(void* object, DeallocationPhase phase) const
    {
        deallocator(context, object, phase);
    }
}
