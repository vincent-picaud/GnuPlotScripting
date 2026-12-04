# googletest
if(NOT GNUPLOTSCRIPTING_FETCH_DEPS STREQUAL "ALWAYS")
  if(GNUPLOTSCRIPTING_FETCH_DEPS STREQUAL "NEVER")
    find_package(GTest REQUIRED)
  else()
    find_package(GTest QUIET)
  endif()
endif()
if(NOT GTest_FOUND AND NOT TARGET GTest::gtest_main)
  message(STATUS "GnuPlotScripting: downloading googletest 1.18.0")
  set(INSTALL_GTEST OFF)
  # MSVC: same runtime library as the tests
  set(gtest_force_shared_crt ON)
  FetchContent_Declare(googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.18.0.tar.gz
    URL_HASH SHA256=6e3191c1455468b3fc35a417fb565c1c5071aee1b7e7f85e30cf48a98d37d8b5
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
  FetchContent_MakeAvailable(googletest)
endif()

set(GnuPlotScripting_tests
  data
  data_vector
  data_array_2
  export_as
  global_config
  data_supervised
  script
  gnuplot
)

foreach(test IN LISTS GnuPlotScripting_tests)
  add_executable(${test}_exe ${test}.cpp)
  target_link_libraries(${test}_exe PRIVATE GnuPlotScripting::GnuPlotScripting GTest::gtest_main)
  add_test(NAME ${test}_test
    COMMAND ${test}_exe
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
endforeach()
