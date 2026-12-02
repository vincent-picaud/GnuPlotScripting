#include "GnuPlotScripting/export_as.hpp"

#include <gtest/gtest.h>

#include <stdexcept>
#include <string>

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

namespace
{
  std::string
  expected(const std::string& terminal_and_options, const std::string& output)
  {
    return "set terminal push\nset terminal " + terminal_and_options + "\nset output '" + output +
           "'\nreplot\nset terminal pop\n";
  }
}

TEST(Export_As, PNG_options)
{
  EXPECT_EQ(PNG()
                .set_free_form("size 800,600")
                .set_enhanced(false)
                .set_transparent(true)
                .set_interlace(true)
                .export_as("file"),
            expected("png size 800,600 noenhanced transparent interlace ", "file.png"));

  // back to gnuplot's default
  EXPECT_EQ(PNG().set_transparent(true).set_transparent().export_as("file"),
            expected("png ", "file.png"));
}

TEST(Export_As, EPSLATEX_options)
{
  EXPECT_EQ(EPSLATEX().set_standalone(false).set_color(false).set_clip(true).export_as("file"),
            expected("epslatex input monochrome clip noheader ", "file.tex"));
}

TEST(Export_As, SVG_options)
{
  EXPECT_EQ(SVG().export_as("file"), expected("svg ", "file.svg"));
  EXPECT_EQ(SVG().set_dynamic().set_solid().set_enhanced(true).export_as("file"),
            expected("svg dynamic solid enhanced ", "file.svg"));
  EXPECT_EQ(SVG().set_fixed().set_dashed().set_enhanced(false).export_as("file"),
            expected("svg fixed dashed noenhanced ", "file.svg"));
}

TEST(Export_As, TGIF_options)
{
  EXPECT_EQ(TGIF().export_as("file"), expected("tgif ", "file.obj"));
  EXPECT_EQ(TGIF().set_portrait().set_solid().set_color(true).export_as("file"),
            expected("tgif portrait solid color ", "file.obj"));
  EXPECT_EQ(TGIF().set_landscape().set_dashed().set_color(false).export_as("file"),
            expected("tgif landscape dashed monochrome ", "file.obj"));
}

TEST(Export_As, PNGCairo_options)
{
  EXPECT_EQ(PNGCairo().export_as("file"), expected("pngcairo ", "file.png"));
  EXPECT_EQ(PNGCairo()
                .set_enhanced(true)
                .set_transparent(false)
                .set_crop(true)
                .set_color(false)
                .export_as("file"),
            expected("pngcairo enhanced notransparent crop mono ", "file.png"));
}

TEST(Export_As, PDFCairo_options)
{
  EXPECT_EQ(PDFCairo().export_as("file"), expected("pdfcairo ", "file.pdf"));
  EXPECT_EQ(PDFCairo().set_enhanced(false).set_color(true).export_as("file"),
            expected("pdfcairo noenhanced color ", "file.pdf"));
}

TEST(Export_As, copies_are_independent)
{
  PNG png_1 = PNG().set_transparent(true);
  PNG png_2 = png_1;
  png_2.set_transparent(false);

  EXPECT_EQ(png_1.export_as("file"), expected("png transparent ", "file.png"));
  EXPECT_EQ(png_2.export_as("file"), expected("png notransparent ", "file.png"));
}

TEST(Export_As, size)
{
  EXPECT_EQ(PNG().set_size(800, 600).set_transparent(true).export_as("file"),
            expected("png size 800,600 transparent ", "file.png"));
  EXPECT_EQ(PDFCairo().set_size(4.5, 3).export_as("file"),
            expected("pdfcairo size 4.5,3 ", "file.pdf"));

  // the free form comes first, as before
  EXPECT_EQ(SVG().set_free_form("font 'Arial,12'").set_size(640, 480).export_as("file"),
            expected("svg font 'Arial,12' size 640,480 ", "file.svg"));

  // back to gnuplot's default
  EXPECT_EQ(PNGCairo().set_size(800, 600).set_size().export_as("file"),
            expected("pngcairo ", "file.png"));
  EXPECT_EQ(EPSLATEX().set_size(5, 3).export_as("file"),
            expected("epslatex size 5,3 noheader ", "file.tex"));
}

TEST(Export_As, size_must_be_positive)
{
  EXPECT_THROW(PNG().set_size(0, 600), std::invalid_argument);
  EXPECT_THROW(PNG().set_size(800, -1), std::invalid_argument);
}
