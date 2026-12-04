cmake_minimum_required(VERSION 3.21)

project(GnuPlotScripting
  VERSION 1.3.0
  DESCRIPTION "Easy creation of gnuplot scripts from C++"
  HOMEPAGE_URL "https://github.com/vincent-picaud/GnuPlotScripting"
  LANGUAGES CXX)

include(GNUInstallDirs)

# Tests and examples are only built by default when GnuPlotScripting
# is the main project (not when it is added with add_subdirectory()
# or FetchContent)
option(GNUPLOTSCRIPTING_BUILD_TESTS "Build the tests" ${PROJECT_IS_TOP_LEVEL})
option(GNUPLOTSCRIPTING_BUILD_EXAMPLES "Build the examples" ${PROJECT_IS_TOP_LEVEL})
option(GNUPLOTSCRIPTING_INSTALL "Install the library and its CMake package" ${PROJECT_IS_TOP_LEVEL})
# Like meson's --wrap-mode: download {fmt} and googletest when they are
# not found on the system (AUTO), always (ALWAYS) or never (NEVER)
set(GNUPLOTSCRIPTING_FETCH_DEPS "AUTO" CACHE STRING "Download fmt and googletest: AUTO, ALWAYS or NEVER")
set_property(CACHE GNUPLOTSCRIPTING_FETCH_DEPS PROPERTY STRINGS AUTO ALWAYS NEVER)

if(NOT DEFINED CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 17)
endif()
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Same versions as the wraps of subprojects/
include(FetchContent)

if(MSVC)
  # {fmt} needs /utf-8, and some sources hold UTF-8 characters.
  # Set before the FetchContent calls so that it also applies to fmt
  # and googletest.
  add_compile_options(/utf-8)
endif()

# {fmt}
if(NOT GNUPLOTSCRIPTING_FETCH_DEPS STREQUAL "ALWAYS")
  if(GNUPLOTSCRIPTING_FETCH_DEPS STREQUAL "NEVER")
    find_package(fmt 8.0 REQUIRED)
  else()
    find_package(fmt 8.0 QUIET)
  endif()
endif()
if(NOT fmt_FOUND AND NOT TARGET fmt::fmt)
  message(STATUS "GnuPlotScripting: downloading {fmt} 12.0.0")
  # fmt installs itself with GnuPlotScripting, which depends on it
  set(FMT_INSTALL ${GNUPLOTSCRIPTING_INSTALL})
  FetchContent_Declare(fmt
    URL https://github.com/fmtlib/fmt/archive/12.0.0.tar.gz
    URL_HASH SHA256=aa3e8fbb6a0066c03454434add1f1fc23299e85758ceec0d7d2d974431481e40
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
  FetchContent_MakeAvailable(fmt)
endif()

# pthread_sigmask() (SIGPIPE handling of Script_Pipe)
find_package(Threads REQUIRED)

add_subdirectory(src/GnuPlotScripting)

if(GNUPLOTSCRIPTING_BUILD_TESTS)
  enable_testing()
  add_subdirectory(test)
endif()

if(GNUPLOTSCRIPTING_BUILD_EXAMPLES)
  add_subdirectory(examples)
endif()

if(GNUPLOTSCRIPTING_INSTALL)
  include(CMakePackageConfigHelpers)

  set(GNUPLOTSCRIPTING_CMAKE_DIR ${CMAKE_INSTALL_LIBDIR}/cmake/GnuPlotScripting)

  install(EXPORT GnuPlotScriptingTargets
    NAMESPACE GnuPlotScripting::
    DESTINATION ${GNUPLOTSCRIPTING_CMAKE_DIR})

  configure_package_config_file(
    cmake/GnuPlotScriptingConfig.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/GnuPlotScriptingConfig.cmake
    INSTALL_DESTINATION ${GNUPLOTSCRIPTING_CMAKE_DIR})

  write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/GnuPlotScriptingConfigVersion.cmake
    COMPATIBILITY SameMajorVersion)

  install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/GnuPlotScriptingConfig.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/GnuPlotScriptingConfigVersion.cmake
    DESTINATION ${GNUPLOTSCRIPTING_CMAKE_DIR})
endif()
