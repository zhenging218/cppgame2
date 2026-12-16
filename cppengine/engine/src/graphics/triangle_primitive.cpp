

#include "graphics/triangle_primitive.hpp"

#include "graphics/enum_model_id.hpp"

namespace cppengine {

    std::string_view TrianglePrimitive::getModelName() const {
        return TRIANGLE_PRIMITIVE_NAME;
    }
}
