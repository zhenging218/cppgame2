#ifndef RENDERABLE_HPP
#define RENDERABLE_HPP

#include <string_view>
#include "ecs/component.hpp"
#include "reflection/type_descriptor.hpp"

namespace cppengine {
    class DrawContext;

    class Renderable : public Component {
    private:

    protected:

    public:
        [[nodiscard]] virtual std::string_view getModelName() const = 0;

        ~Renderable() override = 0;
    };

    inline Renderable::~Renderable() = default;
}

DECL_TYPE_DESCRIPTOR(cppengine::Renderable, cppengine::Component);

#endif