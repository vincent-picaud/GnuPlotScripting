// These tests run the generated scripts through gnuplot, to catch
// what the other tests cannot see: a script that gnuplot rejects.
//
// They are skipped when gnuplot is not installed, and a format is
// skipped when gnuplot has no terminal for it.

#include "GnuPlotScripting/GnuPlotScripting.hpp"

#include <gtest/gtest.h>

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

using namespace GnuPlotScripting;

namespace
{
#if defined(_WIN32)
  const char* const silent = " >NUL 2>&1";
#else
  const char* const silent = " >/dev/null 2>&1";
#endif

  // The terminals of the installed gnuplot, as " png svg ... ", or an
  // empty string if gnuplot cannot be run
  const std::string&
  gnuplot_terminals()
  {
    static const std::string terminals = [] {
      // gnuplot's print writes to stderr
      const std::string command = std::string(global_config().gnuplot_exe()) +
                                  " -e \"print GPVAL_TERMINALS\" 2>&1";
#if defined(_WIN32)
      std::unique_ptr<std::FILE, int (*)(std::FILE*)> pipe(_popen(command.c_str(), "r"), _pclose);
#else
      std::unique_ptr<std::FILE, int (*)(std::FILE*)> pipe(popen(command.c_str(), "r"), pclose);
#endif
      std::string output;
      if (pipe)
      {
        char buffer[256];
        while (std::fgets(buffer, sizeof(buffer), pipe.get())) output += buffer;
      }
      if (output.find("png") == std::string::npos) return std::string();  // no gnuplot

      std::string spaced = " ";
      for (const char c : output) spaced += (c == '\n' ? ' ' : c);
      return spaced + " ";
    }();
    return terminals;
  }

  bool
  has_terminal(const std::string& terminal)
  {
    return gnuplot_terminals().find(" " + terminal + " ") != std::string::npos;
  }

  // Runs a script that plots some data and exports it, and returns
  // gnuplot's exit code
  int
  run_gnuplot(const std::filesystem::path& directory,
              const Export_As& export_as,
              const std::string& output)
  {
    std::filesystem::remove_all(directory);
    std::filesystem::create_directory(directory);
    const std::filesystem::path script_name = directory / "script.gp";
    {
      std::vector<double> x = {0, 1, 2, 3}, y = {0.5, 1.25, 0.75, 3.141592653589793};
      Data_Vector data(x, y);

      Script_File script(script_name, Script_File_Mode_Enum::None);
      script.free_form("set terminal unknown");
      script.free_form("set title 'GnuPlotScripting'");
      script.free_form("plot {} using 1:2 with linespoints title 'data'", data);
      script.free_form("replot {} using 1:($2*2) with lines title 'twice'", data);
      script.export_as(export_as, directory / output);
    }
    return std::system((std::string(global_config().gnuplot_exe()) + " \"" +
                        script_name.string() + "\"" + silent)
                           .c_str());
  }

  // Exports in a format, and checks that gnuplot accepts the script
  // and creates the output file, which must contain expected_text if
  // it is not empty
  void
  check_export(const std::string& terminal,
               const Export_As& export_as,
               const std::string& output_file,
               const std::string& expected_text = "")
  {
    if (gnuplot_terminals().empty()) GTEST_SKIP() << "gnuplot is not installed";
    if (!has_terminal(terminal)) GTEST_SKIP() << "gnuplot has no " << terminal << " terminal";

    const std::filesystem::path directory = "gnuplot_test_" + terminal;
    // the name holds a single quote, which must be escaped
    ASSERT_EQ(run_gnuplot(directory, export_as, "l'export"), 0);

    const std::filesystem::path output = directory / output_file;
    ASSERT_TRUE(std::filesystem::exists(output)) << output;
    EXPECT_GT(std::filesystem::file_size(output), 0);

    if (!expected_text.empty())
    {
      std::ifstream file(output, std::ios::binary);
      std::stringstream content;
      content << file.rdbuf();
      EXPECT_NE(content.str().find(expected_text), std::string::npos)
          << output << " does not contain: " << expected_text;
    }

    std::filesystem::remove_all(directory);
  }
}

TEST(GnuPlot, rejects_an_invalid_script)
{
  // makes sure that the other tests can see a failure
  if (gnuplot_terminals().empty()) GTEST_SKIP() << "gnuplot is not installed";

  const std::filesystem::path script_name = "gnuplot_test_invalid.gp";
  {
    Script_File script(script_name, Script_File_Mode_Enum::None);
    script.free_form("this is not a gnuplot command");
  }
  const int exit_code = std::system(
      (std::string(global_config().gnuplot_exe()) + " " + script_name.string() + silent).c_str());
  std::filesystem::remove(script_name);

  EXPECT_NE(exit_code, 0);
}

TEST(GnuPlot, PNG)
{
  check_export("png",
               PNG().set_size(320, 240).set_enhanced(true).set_transparent(true).set_interlace(false),
               "l'export.png");
}

TEST(GnuPlot, EPSLATEX)
{
  check_export(
      "epslatex",
      EPSLATEX().set_size(4, 3).set_standalone(true).set_color(true).set_clip(false).set_header(
          "\\usepackage{amsmath} % l'x"),
      "l'export.tex",
      "\\usepackage{amsmath} % l'x");
}

TEST(GnuPlot, SVG)
{
  check_export("svg", SVG().set_size(320, 240).set_fixed().set_dashed().set_enhanced(false), "l'export.svg");
}

TEST(GnuPlot, TGIF)
{
  check_export("tgif", TGIF().set_landscape().set_solid().set_color(true), "l'export.obj");
}

TEST(GnuPlot, PNGCairo)
{
  check_export("pngcairo",
               PNGCairo().set_size(320, 240).set_enhanced(true).set_transparent(true).set_crop(true).set_color(false),
               "l'export.png");
}

TEST(GnuPlot, PDFCairo)
{
  check_export("pdfcairo", PDFCairo().set_size(4.5, 3).set_enhanced(false).set_color(true), "l'export.pdf");
}
