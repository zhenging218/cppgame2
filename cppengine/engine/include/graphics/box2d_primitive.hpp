#ifndef BOX_2D_PRIMITIVE_HPP
#define BOX_2D_PRIMITIVE_HPP

#include <string_view>
#include "renderable.hpp"
#include "maths/box_2d.hpp"

namespace cppengine {
    class Box2DPrimitive : public Renderable {
    public:
        [[nodiscard]] std::string_view getModelName() const override;

        ~Box2DPrimitive() override = default;
    };
}

DECL_TYPE_DESCRIPTOR(cppengine::Box2DPrimitive, cppengine::Renderable)

#endif