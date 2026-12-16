

#include "graphics/box2d_primitive.hpp"
#include "graphics/enum_model_id.hpp"

namespace cppengine {

    std::string_view Box2DPrimitive::getModelName() const {
        return BOX2D_PRIMITIVE_NAME;
    }
}
