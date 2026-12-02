#include "GnuPlotScripting/export_as.hpp"

#include <gtest/gtest.h>

using namespace GnuPlotScripting;

TEST(Export_As, PNG)
{
  PNG png;
  char ans[] =
      "set terminal push\nset terminal png \nset output 'file.png'\nreplot\nset terminal "
      "pop\n";

  EXPECT_EQ(png.export_as("file.png"), ans);
}

TEST(Export_As, Export_Movable_and_Copyable)
{
  // movable
  PNG png;
  png = PNG();
  png = std::move(PNG());

  // copyable
  PNG png2 = PNG().set_enhanced(true);

  char ans[] =
      "set terminal push\nset terminal png enhanced \nset output 'file.png'\nreplot\nset terminal "
      "pop\n";

  EXPECT_EQ(png2.export_as("file.png"), ans);
}

TEST(Export_As, filename_with_single_quote)
{
  // a single quote is doubled inside a gnuplot single quoted string
  char ans[] =
      "set terminal push\nset terminal png \nset output 'l''essai.png'\nreplot\nset terminal "
      "pop\n";

  EXPECT_EQ(PNG().export_as("l'essai.png"), ans);
}

TEST(Export_As, EPSLATEX_no_header)
{
  char ans[] =
      "set terminal push\nset terminal epslatex noheader \nset output 'file.tex'\nreplot\nset "
      "terminal pop\n";

  EXPECT_EQ(EPSLATEX().export_as("file"), ans);
  EXPECT_EQ(EPSLATEX().set_header("\\usepackage{amsmath}").set_header().export_as("file"), ans);
}

TEST(Export_As, EPSLATEX_header)
{
  // backslashes are kept: the header is single quoted
  char ans[] =
      "set terminal push\nset terminal epslatex header '\\usepackage{amsmath} \\newcommand{\\it}{l''x}' "
      "\nset output 'file.tex'\nreplot\nset terminal pop\n";

  EXPECT_EQ(EPSLATEX().set_header("\\usepackage{amsmath} \\newcommand{\\it}{l'x}").export_as("file"),
            ans);
}

TEST(Export_As, extension_is_replaced_and_directory_kept)
{
  char ans[] =
      "set terminal push\nset terminal png \nset output 'out/dir/file.png'\nreplot\nset terminal "
      "pop\n";

  EXPECT_EQ(PNG().export_as("out/dir/file.dat"), ans);
}
