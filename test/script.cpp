#include "GnuPlotScripting/data_vector.hpp"
#include "GnuPlotScripting/global_config.hpp"
#include "GnuPlotScripting/script.hpp"

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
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

namespace
{
  Script_File
  make_script(const std::filesystem::path& filename)
  {
    Script_File script(filename, Script_File_Mode_Enum::None);
    script.free_form("first line");
    return script;
  }
}

TEST(Script_File, can_be_moved_not_copied)
{
  static_assert(std::is_nothrow_move_constructible_v<Script_File>);
  static_assert(std::is_nothrow_move_assignable_v<Script_File>);
  static_assert(!std::is_copy_constructible_v<Script_File>);
  static_assert(!std::is_copy_assignable_v<Script_File>);
  static_assert(std::is_nothrow_move_constructible_v<Script_Pipe>);
  static_assert(!std::is_copy_constructible_v<Script_Pipe>);
}

TEST(Script_File, returned_from_a_function_and_stored_in_a_vector)
{
  const std::filesystem::path filename_1 = "script_test_move_1.gp";
  const std::filesystem::path filename_2 = "script_test_move_2.gp";
  {
    std::vector<Script_File> scripts;
    scripts.push_back(make_script(filename_1));
    scripts.push_back(make_script(filename_2));  // may move scripts[0]
    scripts[0].free_form("second line 1");
    scripts[1].free_form("second line 2");
  }
  EXPECT_EQ(read_file(filename_1), "first line\nsecond line 1\n");
  EXPECT_EQ(read_file(filename_2), "first line\nsecond line 2\n");
  std::filesystem::remove(filename_1);
  std::filesystem::remove(filename_2);
}

TEST(Script_File, move_assignment_finishes_the_previous_script)
{
  const std::filesystem::path filename_1 = "script_test_assign_1.gp";
  const std::filesystem::path filename_2 = "script_test_assign_2.gp";
  {
    Script_File script(filename_1, Script_File_Mode_Enum::None);
    script.free_form("to file 1");

    script = make_script(filename_2);

    // the first script is finished: its file is complete
    EXPECT_EQ(read_file(filename_1), "to file 1\n");

    script.free_form("to file 2");
  }
  EXPECT_EQ(read_file(filename_2), "first line\nto file 2\n");
  std::filesystem::remove(filename_1);
  std::filesystem::remove(filename_2);
}
