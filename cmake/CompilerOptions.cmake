function(lkf_ekf_configure_compiler)
    if(MSVC)
        add_compile_options(/W4 /permissive-)
    else()
        add_compile_options(-Wall -Wextra -Wpedantic)
    endif()

    message(STATUS "Compiler warning options configured.")
endfunction()
