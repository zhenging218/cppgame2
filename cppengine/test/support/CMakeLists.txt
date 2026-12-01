cmake_minimum_required(VERSION 3.24)

# Shared by every test module (engine and integration tests):
#  - ${ENGINE_TEST_SUPPORT_TARGET}: Catch2 + the common test.hpp header (always built with tests)
#  - ${ENGINE_TEST_PLATFORM_STUBS_TARGET}: stand-ins for the platform hooks the engine declares but
#    platform integrations define (only with CPPENGINE_BUILD_TEST_STUBS; otherwise test executables
#    link the real platform integration through ${ENGINE_TEST_PLATFORM_TARGET})

message(STATUS "configuring shared test support ${ENGINE_TEST_SUPPORT_TARGET}")

get_property(TEST_SUITE_LINKED GLOBAL PROPERTY TEST_SUITE_LINKED)
if(NOT TEST_SUITE_LINKED)
    message(FATAL_ERROR "test suite backing library dependency could not be linked, please check settings")
endif()
get_property(TEST_SUITE_NAME GLOBAL PROPERTY TEST_SUITE_NAME)

add_library(${ENGINE_TEST_SUPPORT_TARGET} INTERFACE)
target_include_directories(${ENGINE_TEST_SUPPORT_TARGET} INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/../include)
target_link_libraries(${ENGINE_TEST_SUPPORT_TARGET} INTERFACE ${TEST_SUITE_NAME})

if(CPPENGINE_BUILD_TEST_STUBS)
    message(STATUS "configuring test platform stubs ${ENGINE_TEST_PLATFORM_STUBS_TARGET}")

    add_library(${ENGINE_TEST_PLATFORM_STUBS_TARGET} OBJECT
        ${CMAKE_CURRENT_SOURCE_DIR}/src/platform_stubs.cpp
    )
    target_link_libraries(${ENGINE_TEST_PLATFORM_STUBS_TARGET} PUBLIC ${ENGINE_TARGET})
else()
    message(STATUS "CPPENGINE_BUILD_TEST_STUBS is OFF: tests link the platform integration ${ENGINE_TEST_PLATFORM_TARGET}")
endif()
