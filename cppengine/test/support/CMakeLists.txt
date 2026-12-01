cmake_minimum_required(VERSION 3.24)

# Shared by every test module (engine and integration tests):
#  - Catch2 + the common test.hpp header
#  - stand-ins for the platform hooks the engine declares but platform integrations define,
#    so test executables can link without a platform integration

message(STATUS "configuring shared test support ${ENGINE_TEST_SUPPORT_TARGET}")

get_property(TEST_SUITE_LINKED GLOBAL PROPERTY TEST_SUITE_LINKED)
if(NOT TEST_SUITE_LINKED)
    message(FATAL_ERROR "test suite backing library dependency could not be linked, please check settings")
endif()
get_property(TEST_SUITE_NAME GLOBAL PROPERTY TEST_SUITE_NAME)

add_library(${ENGINE_TEST_SUPPORT_TARGET} OBJECT
    ${CMAKE_CURRENT_SOURCE_DIR}/src/platform_stubs.cpp
)
target_include_directories(${ENGINE_TEST_SUPPORT_TARGET} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/../include)
target_link_libraries(${ENGINE_TEST_SUPPORT_TARGET} PUBLIC ${ENGINE_TARGET} ${TEST_SUITE_NAME})
