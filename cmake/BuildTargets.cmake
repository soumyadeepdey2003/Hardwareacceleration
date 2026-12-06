function(lkf_ekf_configure_targets)
    message(STATUS "Checking application source availability.")

    set(APP_SOURCE_DIR "${PROJECT_SOURCE_DIR}/apps")

    if(NOT EXISTS "${APP_SOURCE_DIR}")
        message(WARNING "Application directory does not exist.")
        return()
    endif()

    message(WARNING
        "Application targets have not been registered yet. "
        "They will be added after source files are verified."
    )
endfunction()
