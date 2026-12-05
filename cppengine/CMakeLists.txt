cmake_minimum_required(VERSION 3.24)

project(cppengine CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(ENGINE_INTEGRATION_GLFW_GLAD "Use GLFW+GLAD integration" ON)
option(ENGINE_JSON_INTEGRATION_RAPIDJSON "Use rapidjson integration" ON)
option(CPPENGINE_BUILD_RUNTIME "Build the integration libraries and the combined engine runtime library" ON)
option(CPPENGINE_BUILD_TESTS "Build the core engine test suite (links the engine only)" ON)
option(CPPENGINE_BUILD_RAPIDJSON_TESTS "Build the rapidjson integration test suite (does not need the runtime)" OFF)
option(CPPENGINE_BUILD_TEST_STUBS "Build test stubs for integration hooks; OFF links the real integrations into test executables instead" ON)

set(ENGINE_TARGET engine)
set(ENGINE_PLATFORM_INTEGRATION_TARGET platform)
set(ENGINE_ASSET_INTEGRATION_TARGET assets)
set(ENGINE_JSON_INTROSPECTION_INTEGRATION_TARGET introspection)
set(ENGINE_TEST_SUPPORT_TARGET engine_test_support)
set(ENGINE_TEST_PLATFORM_STUBS_TARGET engine_test_platform_stubs)
set(ENGINE_ASSETS_FOLDER_NAME assets)

# what test executables link to satisfy the platform hooks (Window/Input/Renderer::createContext):
# the test stubs, or the real platform integration
if(CPPENGINE_BUILD_TEST_STUBS)
    set(ENGINE_TEST_PLATFORM_TARGET ${ENGINE_TEST_PLATFORM_STUBS_TARGET})
else()
    set(ENGINE_TEST_PLATFORM_TARGET ${ENGINE_PLATFORM_INTEGRATION_TARGET})
endif()

set(CPPENGINE_ANY_TESTS OFF)
if(CPPENGINE_BUILD_TESTS OR CPPENGINE_BUILD_RAPIDJSON_TESTS)
    set(CPPENGINE_ANY_TESTS ON)
endif()

if(CPPENGINE_BUILD_RAPIDJSON_TESTS AND NOT ENGINE_JSON_INTEGRATION_RAPIDJSON)
    message(FATAL_ERROR "CPPENGINE_BUILD_RAPIDJSON_TESTS requires ENGINE_JSON_INTEGRATION_RAPIDJSON")
endif()

# ─── core engine (no third-party integrations) ───────────────────────────────
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/engine/")

get_property(ENGINE_LINKED GLOBAL PROPERTY ENGINE_LINKED)
if(NOT ENGINE_LINKED)
    message(FATAL_ERROR "core engine library could not be configured")
endif()

# ─── integrations + combined runtime library ─────────────────────────────────
if(CPPENGINE_BUILD_RUNTIME)
    add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/glfw_glad_integration/")
    add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/rapidjson_integration/")

    get_property(PLATFORM_LINKED GLOBAL PROPERTY ENGINE_PLATFORM_INTEGRATION_LINKED)
    get_property(INTEGRATION_LINKED GLOBAL PROPERTY ENGINE_JSON_INTROSPECTION_INTEGRATION_LINKED)

    if(NOT PLATFORM_LINKED OR NOT INTEGRATION_LINKED)
        message(FATAL_ERROR "essential libraries could not be linked, please check settings: engine - ${ENGINE_LINKED}, platform - ${PLATFORM_LINKED}, introspection (JSON) - ${INTEGRATION_LINKED}")
    endif()

    add_library(${PROJECT_NAME} STATIC)
    # engine API is the only public surface; integrations are linked in (their objects become
    # part of this library) but expose nothing to consumers beyond link-only dependencies
    target_link_libraries(${PROJECT_NAME}
        PUBLIC ${ENGINE_TARGET}
        PRIVATE ${ENGINE_PLATFORM_INTEGRATION_TARGET} ${ENGINE_JSON_INTROSPECTION_INTEGRATION_TARGET})
    add_dependencies(${PROJECT_NAME} ${ENGINE_TARGET} ${ENGINE_PLATFORM_INTEGRATION_TARGET} ${ENGINE_JSON_INTROSPECTION_INTEGRATION_TARGET})
    set_property(GLOBAL PROPERTY CPP_GAME_ENGINE_LIB ${PROJECT_NAME})
    set_property(GLOBAL PROPERTY CPP_GAME_ASSETS_FOLDER_NAME ${ENGINE_ASSETS_FOLDER_NAME})
else()
    message(STATUS "CPPENGINE_BUILD_RUNTIME is OFF: skipping the platform integration and the combined engine library")

    # integrations needed by the requested tests are still built on their own
    if(CPPENGINE_ANY_TESTS AND NOT CPPENGINE_BUILD_TEST_STUBS)
        add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/glfw_glad_integration/")
    endif()
    if(CPPENGINE_BUILD_RAPIDJSON_TESTS)
        add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/rapidjson_integration/")
    endif()
endif()

if(CPPENGINE_ANY_TESTS AND NOT CPPENGINE_BUILD_TEST_STUBS AND NOT TARGET ${ENGINE_TEST_PLATFORM_TARGET})
    message(FATAL_ERROR "CPPENGINE_BUILD_TEST_STUBS is OFF but no platform integration (${ENGINE_TEST_PLATFORM_TARGET}) is available for the tests; enable ENGINE_INTEGRATION_GLFW_GLAD or turn the stubs back on")
endif()

# ─── tests (all under test/; each suite toggled by its own option) ───────────
if(CPPENGINE_ANY_TESTS)
    enable_testing()
    add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/test")
endif()
