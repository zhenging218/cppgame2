cmake_minimum_required(VERSION 3.24)
project(cppgame CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

enable_testing()

add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/cppengine)

get_property(ENGINE_LIB GLOBAL PROPERTY CPP_GAME_ENGINE_LIB)
get_property(CPP_GAME_ASSET_FOLDER_NAME GLOBAL PROPERTY CPP_GAME_ASSET_FOLDER_NAME)

if("${ENGINE_LIB}" STREQUAL "")
    if(NOT CPPENGINE_BUILD_RUNTIME)
        message(STATUS "CPPENGINE_BUILD_RUNTIME is OFF: skipping game targets (engine-only build)")
    else()
        message(FATAL_ERROR "essential libraries could not be linked, please check settings.")
    endif()
else()

add_subdirectory("${CMAKE_SOURCE_DIR}/game")

get_property(CPP_GAME_TARGET_NAME GLOBAL PROPERTY CPP_GAME_TARGET_NAME)
get_property(CPP_GAME_ASSET_PHYS_LOCATION GLOBAL PROPERTY CPP_GAME_ASSET_PHYS_LOCATION)

add_executable(${CMAKE_PROJECT_NAME} $<TARGET_OBJECTS:${CPP_GAME_TARGET_NAME}>)
target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE ${CPP_GAME_TARGET_NAME})

add_custom_target(copy_assets ALL
        COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different
        "${CPP_GAME_ASSET_PHYS_LOCATION}"
        "$<TARGET_FILE_DIR:${CMAKE_PROJECT_NAME}>/${CPP_GAME_ASSET_FOLDER_NAME}"
        COMMENT "Updating assets")
add_dependencies(${CMAKE_PROJECT_NAME} copy_assets)
endif()