function(lkf_ekf_configure_openmp)
    if(NOT LKF_EKF_ENABLE_OPENMP)
        message(STATUS "OpenMP disabled by user.")
        return()
    endif()

    find_package(OpenMP QUIET COMPONENTS CXX)

    if(OpenMP_CXX_FOUND)
        message(STATUS "OpenMP found: ${OpenMP_CXX_VERSION}")
    else()
        message(WARNING "OpenMP not found. Sequential CPU builds remain available.")
    endif()
endfunction()
