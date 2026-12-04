# density_plot reads its data from the directory where it runs
configure_file(density_plot_data.txt density_plot_data.txt COPYONLY)

set(GnuPlotScripting_examples
  array_2
  matrix
  filled_curves
  graph
  histogram
  pipe
  plot
  global_config
  available_export_formats
  density_plot
)

foreach(example IN LISTS GnuPlotScripting_examples)
  add_executable(${example} ${example}.cpp)
  target_link_libraries(${example} PRIVATE GnuPlotScripting::GnuPlotScripting)
endforeach()
