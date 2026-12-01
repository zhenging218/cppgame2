cmake_minimum_required(VERSION 3.24)

# All engine test suites live here. Each suite is toggled by its own option:
#   CPPENGINE_BUILD_TESTS            -> engine/                 (core engine only)
#   CPPENGINE_BUILD_RAPIDJSON_TESTS  -> rapidjson_integration/  (rapidjson integration)
# Shared pieces (Catch2, test.hpp, optional platform stubs) are built for any enabled suite.

add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/catch2)
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/support)

if(CPPENGINE_BUILD_TESTS)
    add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/engine)
endif()

if(CPPENGINE_BUILD_RAPIDJSON_TESTS)
    add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/rapidjson_integration)
endif()
