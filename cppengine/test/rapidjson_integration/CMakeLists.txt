cmake_minimum_required(VERSION 3.24)

message(STATUS "configuring rapidjson integration test suite against ${ENGINE_JSON_INTROSPECTION_INTEGRATION_TARGET}")

set(RAPIDJSON_TEST_TARGET_NAME rapidjson_integration_test)
set(RAPIDJSON_TEST_SRC_DIR ${CMAKE_CURRENT_SOURCE_DIR}/src)

add_executable(${RAPIDJSON_TEST_TARGET_NAME}
    ${RAPIDJSON_TEST_SRC_DIR}/json_serialisation_test.cpp
)
target_compile_definitions(${RAPIDJSON_TEST_TARGET_NAME} PRIVATE CPPENGINE_TEST=1)
# object libraries only contribute their objects when linked directly
target_link_libraries(${RAPIDJSON_TEST_TARGET_NAME} PRIVATE
    ${ENGINE_TARGET}
    ${ENGINE_JSON_INTROSPECTION_INTEGRATION_TARGET}
    ${ENGINE_TEST_PLATFORM_TARGET}
    ${ENGINE_TEST_SUPPORT_TARGET})
# one CTest test per Catch2 test case
catch_discover_tests(${RAPIDJSON_TEST_TARGET_NAME} TEST_PREFIX "rapidjson: ")
