cmake_minimum_required(VERSION 3.24)

message(STATUS "configuration main engine sources ${ENGINE_TARGET}")

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(ENGINE_SRC_DIR ${CMAKE_CURRENT_SOURCE_DIR}/src)
set(ENGINE_INC_DIR ${CMAKE_CURRENT_SOURCE_DIR}/include)

set(ENGINE_REFLECTION_SRCS
	${ENGINE_SRC_DIR}/reflection/type_descriptor.cpp
	${ENGINE_SRC_DIR}/reflection/field_descriptor.cpp
	${ENGINE_SRC_DIR}/reflection/illegal_field_operation.cpp
	${ENGINE_SRC_DIR}/reflection/mismatched_field_type_operation.cpp
)

set(ENGINE_INTROSPECTION_SRCS
	${ENGINE_SRC_DIR}/introspection/ostream_serialiser.cpp
)

set(ENGINE_MEMORY_SRCS
	${ENGINE_SRC_DIR}/memory/memory_deallocator.cpp
	${ENGINE_SRC_DIR}/memory/memory_control_block.cpp

)

set(ENGINE_MATH_SRCS
	${ENGINE_SRC_DIR}/maths/vector2.cpp
	${ENGINE_SRC_DIR}/maths/vector3.cpp
	${ENGINE_SRC_DIR}/maths/vector4.cpp
	${ENGINE_SRC_DIR}/maths/quaternion.cpp
	${ENGINE_SRC_DIR}/maths/matrix2x2.cpp
	${ENGINE_SRC_DIR}/maths/matrix3x3.cpp
	${ENGINE_SRC_DIR}/maths/matrix4x4.cpp
	${ENGINE_SRC_DIR}/maths/box_2d.cpp
	${ENGINE_SRC_DIR}/maths/triangle.cpp
	${ENGINE_SRC_DIR}/maths/rectangle_2d.cpp
	${ENGINE_SRC_DIR}/maths/transform.cpp
	${ENGINE_SRC_DIR}/maths/math_helper.cpp
)

set(ENGINE_ECS_SRCS
	${ENGINE_SRC_DIR}/ecs/generators.cpp
	${ENGINE_SRC_DIR}/ecs/enum_component_state.cpp
	${ENGINE_SRC_DIR}/ecs/enum_scene_state.cpp
	${ENGINE_SRC_DIR}/ecs/component.cpp
	${ENGINE_SRC_DIR}/ecs/component_pool.cpp
	${ENGINE_SRC_DIR}/ecs/transform_manager.cpp
	${ENGINE_SRC_DIR}/ecs/component_manager.cpp
	${ENGINE_SRC_DIR}/ecs/game_object.cpp
	${ENGINE_SRC_DIR}/ecs/scene.cpp
	${ENGINE_SRC_DIR}/ecs/scene_setup.cpp
	${ENGINE_SRC_DIR}/ecs/scene_manager.cpp
	${ENGINE_SRC_DIR}/ecs/scene_descriptor.cpp
	${ENGINE_SRC_DIR}/ecs/scene_registry.cpp
)

set(ENGINE_GRAPHICS_SRCS
	${ENGINE_SRC_DIR}/graphics/hash_helper.cpp
	${ENGINE_SRC_DIR}/graphics/colour.cpp
	${ENGINE_SRC_DIR}/graphics/texture.cpp
	${ENGINE_SRC_DIR}/graphics/shader_helper.cpp
	${ENGINE_SRC_DIR}/graphics/material.cpp
	${ENGINE_SRC_DIR}/graphics/renderable.cpp
	${ENGINE_SRC_DIR}/graphics/enum_camera_mode.cpp
	${ENGINE_SRC_DIR}/graphics/camera.cpp
	${ENGINE_SRC_DIR}/graphics/camera_2d.cpp
	${ENGINE_SRC_DIR}/graphics/box_2d_primitive.cpp
	${ENGINE_SRC_DIR}/graphics/triangle_primitive.cpp
	${ENGINE_SRC_DIR}/graphics/renderer.cpp
)

set(ENGINE_PLATFORM_SRCS
	${ENGINE_SRC_DIR}/platform/time.cpp
	${ENGINE_SRC_DIR}/platform/window.cpp
	${ENGINE_SRC_DIR}/platform/input.cpp
)

set(ENGINE_SRCS
	${ENGINE_SRC_DIR}/engine/engine.cpp
)

add_library(${ENGINE_TARGET} OBJECT
	${ENGINE_REFLECTION_SRCS}
	${ENGINE_INTROSPECTION_SRCS}
	${ENGINE_MEMORY_SRCS}
	${ENGINE_MATH_SRCS}
	${ENGINE_ECS_SRCS}
	${ENGINE_GRAPHICS_SRCS}
	${ENGINE_PLATFORM_SRCS}
	${ENGINE_SRCS}
)

target_include_directories(${ENGINE_TARGET} PUBLIC ${ENGINE_INC_DIR})
target_precompile_headers(${ENGINE_TARGET} PRIVATE ${ENGINE_INC_DIR}/cppengine.hpp)

set_property(GLOBAL PROPERTY ENGINE_LINKED 1)