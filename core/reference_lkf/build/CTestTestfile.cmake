# CMake generated Testfile for 
# Source directory: E:/LKF--EKF/core/reference_lkf
# Build directory: E:/LKF--EKF/core/reference_lkf/build
# 
# This file includes the relevant testing commands required for 
# testing this directory and lists subdirectories to be tested as well.
if(CTEST_CONFIGURATION_TYPE MATCHES "^([Dd][Ee][Bb][Uu][Gg])$")
  add_test([=[reference_lkf_tests]=] "E:/LKF--EKF/core/reference_lkf/build/Debug/test_reference_lkf.exe")
  set_tests_properties([=[reference_lkf_tests]=] PROPERTIES  _BACKTRACE_TRIPLES "E:/LKF--EKF/core/reference_lkf/CMakeLists.txt;26;add_test;E:/LKF--EKF/core/reference_lkf/CMakeLists.txt;0;")
elseif(CTEST_CONFIGURATION_TYPE MATCHES "^([Rr][Ee][Ll][Ee][Aa][Ss][Ee])$")
  add_test([=[reference_lkf_tests]=] "E:/LKF--EKF/core/reference_lkf/build/Release/test_reference_lkf.exe")
  set_tests_properties([=[reference_lkf_tests]=] PROPERTIES  _BACKTRACE_TRIPLES "E:/LKF--EKF/core/reference_lkf/CMakeLists.txt;26;add_test;E:/LKF--EKF/core/reference_lkf/CMakeLists.txt;0;")
elseif(CTEST_CONFIGURATION_TYPE MATCHES "^([Mm][Ii][Nn][Ss][Ii][Zz][Ee][Rr][Ee][Ll])$")
  add_test([=[reference_lkf_tests]=] "E:/LKF--EKF/core/reference_lkf/build/MinSizeRel/test_reference_lkf.exe")
  set_tests_properties([=[reference_lkf_tests]=] PROPERTIES  _BACKTRACE_TRIPLES "E:/LKF--EKF/core/reference_lkf/CMakeLists.txt;26;add_test;E:/LKF--EKF/core/reference_lkf/CMakeLists.txt;0;")
elseif(CTEST_CONFIGURATION_TYPE MATCHES "^([Rr][Ee][Ll][Ww][Ii][Tt][Hh][Dd][Ee][Bb][Ii][Nn][Ff][Oo])$")
  add_test([=[reference_lkf_tests]=] "E:/LKF--EKF/core/reference_lkf/build/RelWithDebInfo/test_reference_lkf.exe")
  set_tests_properties([=[reference_lkf_tests]=] PROPERTIES  _BACKTRACE_TRIPLES "E:/LKF--EKF/core/reference_lkf/CMakeLists.txt;26;add_test;E:/LKF--EKF/core/reference_lkf/CMakeLists.txt;0;")
else()
  add_test([=[reference_lkf_tests]=] NOT_AVAILABLE)
endif()
