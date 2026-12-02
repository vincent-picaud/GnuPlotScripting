#include "GnuPlotScripting/data_vector.hpp"
#include "GnuPlotScripting/global_config.hpp"
#include "GnuPlotScripting/script.hpp"

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace GnuPlotScripting;

namespace
{
  std::string
  read_file(const std::filesystem::path& filename)
  {
    std::ifstream file(filename);
    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
  }

  std::size_t
  count(const std::string& text, const std::string& pattern)
  {
    std::size_t n = 0;
    for (auto pos = text.find(pattern); pos != std::string::npos;
         pos      = text.find(pattern, pos + pattern.size()))
    {
      ++n;
    }
    return n;
  }
}

TEST(Script_File, data_is_embedded_only_once)
{
  const std::filesystem::path filename = "script_test_data_once.gp";
  {
    std::vector<double> v = {1, 2, 3};
    Data_Vector data(v);

    Script_File script(filename, Script_File_Mode_Enum::None);
    script.free_form("plot {} u 1", data);
    script.free_form("replot {} u 1", data);
  }
  const std::string script = read_file(filename);
  std::filesystem::remove(filename);

  EXPECT_EQ(count(script, "<< EOD"), 1);
  EXPECT_EQ(count(script, "plot $D"), 2);
}

TEST(Script_File, throws_if_the_file_cannot_be_created)
{
  EXPECT_THROW(Script_File("no_such_directory/script.gp", Script_File_Mode_Enum::None),
               std::runtime_error);
}

#if !defined(_WIN32)
TEST(Script_File, file_name_is_quoted_for_the_shell)
{
  // "test -f" stands for gnuplot: it succeeds only if the shell
  // receives the file name unchanged
  const std::filesystem::path filename = "l'essai $HOME `false`.gp";

  std::vector<std::string> log;
  global_config().set_logger([&log](const char* const msg) { log.push_back(msg); });
  global_config().set_gnuplot_exe("test -f");
  {
    Script_File script(filename, Script_File_Mode_Enum::Silent);
    script.free_form("plot sin(x)");
  }
  global_config().set_gnuplot_exe("gnuplot");
  global_config().set_default_logger();
  std::filesystem::remove(filename);

  ASSERT_EQ(log.size(), 2);
  EXPECT_EQ(log[1], "Running  : test -f 'l'\\''essai $HOME `false`.gp'");
}
#endif

#if !defined(_WIN32)
TEST(Script_Pipe, throws_instead_of_dying_when_gnuplot_stops)
{
  // "true" stands for a gnuplot that stops at once: writing to the
  // pipe raises SIGPIPE, which must not kill the program
  global_config().set_logger();
  global_config().set_gnuplot_exe("true");
  {
    Script_Pipe pipe(Script_Pipe_Mode_Enum::Not_Persistent);

    // more than a pipe buffer (64 KiB): the writes must reach the
    // closed pipe
    const std::string line(1000, 'x');
    EXPECT_THROW(
        {
          for (int i = 0; i < 1000; ++i) pipe.free_form(line);
          pipe.flush();
        },
        std::runtime_error);
  }  // the destructor must neither throw nor die
  global_config().set_gnuplot_exe("gnuplot");
  global_config().set_default_logger();
}
#endif
