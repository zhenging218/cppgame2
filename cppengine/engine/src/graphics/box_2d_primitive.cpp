#include "engine.hpp"

namespace cppengine {

    std::string_view Box2DPrimitive::getModelName() const {
        return BOX2D_PRIMITIVE_NAME;
    }
}
