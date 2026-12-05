function(deploy_game_assets TARGET SOURCE_DIR FOLDER_NAME)

    get_property(DEPLOY_MODE GLOBAL PROPERTY CPP_GAME_ASSET_DEPLOY_MODE)
    cmake_parse_arguments(PARSE_ARGV 3 DEPLOY "" "" "AFTER;BEFORE")

    set(DEPLOY_TARGET ${TARGET}_deploy_assets)

    if(NOT DEPLOY_MODE)
        message(STATUS "no DEPLOY_MODE defined, falling back to LINK")
        set(DEPLOY_MODE LINK)
    endif()

    if(DEPLOY_MODE STREQUAL "LINK")
        add_custom_target(${DEPLOY_TARGET}
            COMMAND ${CMAKE_COMMAND}
                -DSOURCE_DIR=${SOURCE_DIR}
                -DDESTINATION=$<TARGET_FILE_DIR:${TARGET}>/${FOLDER_NAME}
                -P ${CMAKE_CURRENT_FUNCTION_LIST_DIR}/link_assets.cmake
                COMMENT "Linking game assets"
                VERBATIM
        )
    elseif(DEPLOY_MODE STREQUAL "BUNDLE")
        message(FATAL_ERROR "asset deploying mode BUNDLE not yet supported")
    else()
        message(FATAL_ERROR "unknown asset deploy mode: ${DEPLOY_MODE}")
    endif()

    # link up the custom target in order
    if(DEPLOY_AFTER)
        add_dependencies(${DEPLOY_TARGET} ${DEPLOY_AFTER})
    endif()
    if(NOT DEPLOY_BEFORE)
        set(DEPLOY_BEFORE ${TARGET})
        foreach(BEFORE_TARGET IN LISTS DEPLOY_BEFORE)
            add_dependencies(${BEFORE_TARGET} ${DEPLOY_TARGET})
        endforeach()
    endif()
endfunction()