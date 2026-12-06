#ifndef RECTANGLE_2D_HPP
#define RECTANGLE_2D_HPP

#include "reflection/type_descriptor.hpp"

namespace cppengine {
    struct Rectangle2D {
        float x, y, width, height;

        constexpr Rectangle2D() : x(0), y(0), width(1), height(1) {}
        constexpr Rectangle2D(const float x_, const float y_, const float width_, const float height_)
            : x(x_), y(y_), width(width_), height(height_) {}

        friend bool operator==(Rectangle2D const &lhs, Rectangle2D const &rhs);
    };
}

DECL_TYPE_DESCRIPTOR(cppengine::Rectangle2D);

DECL_TYPE_MEMBERS(cppengine::Rectangle2D)
    DECL_TYPE_MEMBER_FIELD(x),
    DECL_TYPE_MEMBER_FIELD(y),
    DECL_TYPE_MEMBER_FIELD(width),
    DECL_TYPE_MEMBER_FIELD(height)
END_DECL_TYPE_MEMBERS();

#endif