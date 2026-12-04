set(GnuPlotScripting_headers
  GnuPlotScripting.hpp
  array_2.hpp
  data.hpp
  data_ascii.hpp
  data_array_2.hpp
  data_supervised.hpp
  data_vector.hpp
  detection_idiom.hpp
  export_as.hpp
  global_config.hpp
  script.hpp
  script_file_mode_enum.hpp
  script_pipe_mode_enum.hpp
  write_value.hpp
)
set(GnuPlotScripting_sources
  data.cpp
  data_array_2.cpp
  export_as.cpp
  global_config.cpp
  script.cpp
)

# Static or shared, according to BUILD_SHARED_LIBS (static by default).
# On Windows, keep it static: the library exports no symbol
# (no __declspec(dllexport)), so a DLL would be of no use.
add_library(GnuPlotScripting ${GnuPlotScripting_sources} ${GnuPlotScripting_headers})
add_library(GnuPlotScripting::GnuPlotScripting ALIAS GnuPlotScripting)

target_include_directories(GnuPlotScripting PUBLIC
  $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/src>
  $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)

target_compile_features(GnuPlotScripting PUBLIC cxx_std_17)

target_link_libraries(GnuPlotScripting PUBLIC fmt::fmt Threads::Threads)

set_target_properties(GnuPlotScripting PROPERTIES
  VERSION ${PROJECT_VERSION}
  SOVERSION ${PROJECT_VERSION_MAJOR})

if(GNUPLOTSCRIPTING_INSTALL)
  install(TARGETS GnuPlotScripting
    EXPORT GnuPlotScriptingTargets
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

  install(FILES ${GnuPlotScripting_headers}
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/GnuPlotScripting)
endif()
