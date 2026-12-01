cmake_minimum_required(VERSION 3.24)

# core engine tests: link only the engine (plus shared test support), no integrations

message(STATUS "configuring engine test suite against ${ENGINE_TARGET}")

set(ENGINE_TEST_TARGET_NAME ${PROJECT_NAME}_test)
set(ENGINE_TEST_SRC_DIR ${CMAKE_CURRENT_SOURCE_DIR}/src)

add_executable(${ENGINE_TEST_TARGET_NAME}
    ${ENGINE_TEST_SRC_DIR}/member_descriptor_test.cpp
    ${ENGINE_TEST_SRC_DIR}/object_handle_test.cpp
    ${ENGINE_TEST_SRC_DIR}/object_allocator_test.cpp
)
target_compile_definitions(${ENGINE_TEST_TARGET_NAME} PRIVATE CPPENGINE_TEST=1)
# object libraries only contribute their objects when linked directly
target_link_libraries(${ENGINE_TEST_TARGET_NAME} PRIVATE
    ${ENGINE_TARGET}
    ${ENGINE_TEST_PLATFORM_TARGET}
    ${ENGINE_TEST_SUPPORT_TARGET})
# one CTest test per Catch2 test case
catch_discover_tests(${ENGINE_TEST_TARGET_NAME} TEST_PREFIX "engine: ")
