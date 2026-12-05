function(deploy_game_assets TARGET SOURCE_DIR FOLDER_NAME)

    get_property(DEPLOY_MODE GLOBAL PROPERTY CPP_GAME_ASSETS_DEPLOY_MODE)
    if(NOT DEPLOY_MODE)
        message(STATUS "no DEPLOY_MODE defined, falling back to LINK")
        set(DEPLOY_MODE LINK)
    endif()

    if(DEPLOY_MODE STREQUAL "LINK")
        add_custom_command(TARGET ${TARGET} POST_BUILD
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
endfunction()