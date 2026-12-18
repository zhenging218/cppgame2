#ifndef TEST_COMPONENT_2_HPP
#define TEST_COMPONENT_2_HPP

#include "memory/object_handle.hpp"
#include "maths/transform.hpp"
#include "ecs/component.hpp"

namespace cppgame {
    class TestComponent2 : public cppengine::Component {
    private:
        cppengine::ObjectHandle<cppengine::Transform> transform;
    public:
        void init();
        void update();
    };
}

DECL_TYPE_DESCRIPTOR(cppgame::TestComponent2, cppengine::Component)

#endif