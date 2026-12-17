//
// Created by Admin on 31/10/2026.
//

#include "ecs/transform_manager.hpp"

namespace cppengine {
    ObjectHandle<Transform> TransformManager::createTransform() {
        return allocator.createHandle();
    }
}
