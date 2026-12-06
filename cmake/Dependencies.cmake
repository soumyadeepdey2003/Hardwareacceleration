function(lkf_ekf_find_dependencies)
    find_package(Threads REQUIRED)

    message(STATUS "Threads dependency: ${CMAKE_THREAD_LIBS_INIT}")

    if(Threads_FOUND)
        message(STATUS "Threads found.")
    else()
        message(FATAL_ERROR "Threads dependency was not found.")
    endif()
endfunction()
