#include "GnuPlotScripting/export_as.hpp"
#include "GnuPlotScripting/global_config.hpp"

#include <fmt/format.h>

#include <cassert>
#include <stdexcept>

namespace GnuPlotScripting
{
  //////////////////
  // Some helpers //
  //////////////////
  //
  namespace
  {
    // Replaces the extension of filename (or removes it if
    // new_extension is empty). The directory is kept.
    //
    // Note: filename is taken by value, as replace_extension()
    // modifies it
    std::filesystem::path
    change_filename_extension(std::filesystem::path filename, const std::string& new_extension)
    {
      return filename.replace_extension(new_extension);
    }

    // Quotes a string for gnuplot with single quotes: backslashes are
    // kept as they are, and a single quote is written twice.
    std::string
    single_quoted(const std::string& s)
    {
      std::string quoted = "'";
      for (const char c : s)
      {
        if (c == '\'') quoted += '\'';
        quoted += c;
      }
      quoted += '\'';
      return quoted;
    }
  }

  ///////////////
  // Export_As //
  ///////////////
  //
  Export_As::Export_As(const char* terminal, const char* extension, std::size_t option_count)
      : _terminal(terminal), _extension(extension), _options(option_count)
  {
  }

  void
  Export_As::set_free_form_option(const std::string& free_form)
  {
    _free_form = free_form;
  }

  void
  Export_As::set_size_option(double width, double height)
  {
    if (!(width > 0 && height > 0))
    {
      throw std::invalid_argument(
          fmt::format("GnuPlotScripting: invalid size {}x{}, must be positive", width, height));
    }
    _size = fmt::format("size {},{}", width, height);
  }

  void
  Export_As::reset_size_option()
  {
    _size.clear();
  }

  void
  Export_As::set_option(std::size_t option, const std::string& value)
  {
    assert(option < _options.size());
    _options[option] = value;
  }

  void
  Export_As::set_option(std::size_t option,
                        const std::optional<bool>& yes_no,
                        const char* yes,
                        const char* no)
  {
    set_option(option, yes_no.has_value() ? (*yes_no ? yes : no) : "");
  }

  std::string
  Export_As::export_as(const std::filesystem::path& filename) const
  {
    // each option is followed by a space
    std::string options;
    if (!_free_form.empty()) options += _free_form + " ";
    if (!_size.empty()) options += _size + " ";
    for (const auto& option : _options)
    {
      if (!option.empty()) options += option + " ";
    }

    const std::filesystem::path filename_ext = change_filename_extension(filename, _extension);

    if (global_config().has_logger())
    {
      global_config().set_log_message(fmt::format("Exported : {}", filename_ext.string()).c_str());
    }

    return fmt::format(
        "set terminal push\n"
        "set terminal {} {}\n"
        "set output {}\n"
        "replot\n"
        "set terminal pop\n",
        _terminal,
        options,
        single_quoted(filename_ext.string()));
  }

  // Defines set_NAME(bool) and set_NAME() (back to gnuplot's default)
  // for an option written YES or NO
#define GNUPLOTSCRIPTING_YES_NO_SETTER(FORMAT, NAME, OPTION, YES, NO) \
  FORMAT& FORMAT::set_##NAME(bool yes_no)                             \
  {                                                                   \
    set_option(OPTION, yes_no, YES, NO);                              \
    return *this;                                                     \
  }                                                                   \
  FORMAT& FORMAT::set_##NAME()                                        \
  {                                                                   \
    set_option(OPTION, std::nullopt, YES, NO);                        \
    return *this;                                                     \
  }

  // Defines set_NAME(), which writes VALUE for an option
#define GNUPLOTSCRIPTING_VALUE_SETTER(FORMAT, NAME, OPTION, VALUE) \
  FORMAT& FORMAT::set_##NAME()                                     \
  {                                                                \
    set_option(OPTION, VALUE);                                     \
    return *this;                                                  \
  }

  // The options of each format, in the order in which gnuplot gets
  // them
  namespace
  {
    namespace PNG_Option
    {
      enum : std::size_t
      {
        enhanced,
        transparent,
        interlace,
        count
      };
    }
    namespace EPSLATEX_Option
    {
      enum : std::size_t
      {
        standalone,
        color,
        clip,
        header,
        count
      };
    }
    namespace SVG_Option
    {
      enum : std::size_t
      {
        dynamic_fixed,
        solid_dashed,
        enhanced,
        count
      };
    }
    namespace TGIF_Option
    {
      enum : std::size_t
      {
        portrait_landscape,
        solid_dashed,
        color,
        count
      };
    }
    namespace PNGCairo_Option
    {
      enum : std::size_t
      {
        enhanced,
        transparent,
        crop,
        color,
        count
      };
    }
    namespace PDFCairo_Option
    {
      enum : std::size_t
      {
        enhanced,
        color,
        count
      };
    }
  }

  /////////
  // PNG //
  /////////
  //
  PNG::PNG() : Export_As_Format_With_Size("png", "png", PNG_Option::count) {}

  GNUPLOTSCRIPTING_YES_NO_SETTER(PNG, enhanced, PNG_Option::enhanced, "enhanced", "noenhanced")
  GNUPLOTSCRIPTING_YES_NO_SETTER(
      PNG, transparent, PNG_Option::transparent, "transparent", "notransparent")
  GNUPLOTSCRIPTING_YES_NO_SETTER(PNG, interlace, PNG_Option::interlace, "interlace", "nointerlace")

  //////////////
  // EPSLATEX //
  //////////////
  //
  EPSLATEX::EPSLATEX() : Export_As_Format_With_Size("epslatex", "tex", EPSLATEX_Option::count)
  {
    set_header();
  }

  GNUPLOTSCRIPTING_YES_NO_SETTER(
      EPSLATEX, standalone, EPSLATEX_Option::standalone, "standalone", "input")
  GNUPLOTSCRIPTING_YES_NO_SETTER(EPSLATEX, color, EPSLATEX_Option::color, "color", "monochrome")
  GNUPLOTSCRIPTING_YES_NO_SETTER(EPSLATEX, clip, EPSLATEX_Option::clip, "clip", "noclip")

  // An empty header means no header. The header is single quoted, as
  // a LaTeX header holds backslashes that gnuplot would interpret in a
  // double quoted string.
  EPSLATEX&
  EPSLATEX::set_header(const std::string& header)
  {
    set_option(EPSLATEX_Option::header,
               header.empty() ? std::string("noheader") : "header " + single_quoted(header));
    return *this;
  }

  /////////
  // SVG //
  /////////
  //
  SVG::SVG() : Export_As_Format_With_Size("svg", "svg", SVG_Option::count) {}

  GNUPLOTSCRIPTING_VALUE_SETTER(SVG, dynamic, SVG_Option::dynamic_fixed, "dynamic")
  GNUPLOTSCRIPTING_VALUE_SETTER(SVG, fixed, SVG_Option::dynamic_fixed, "fixed")
  GNUPLOTSCRIPTING_VALUE_SETTER(SVG, solid, SVG_Option::solid_dashed, "solid")
  GNUPLOTSCRIPTING_VALUE_SETTER(SVG, dashed, SVG_Option::solid_dashed, "dashed")
  GNUPLOTSCRIPTING_YES_NO_SETTER(SVG, enhanced, SVG_Option::enhanced, "enhanced", "noenhanced")

  //////////
  // TGIF //
  //////////
  //
  TGIF::TGIF() : Export_As_Format("tgif", "obj", TGIF_Option::count) {}

  GNUPLOTSCRIPTING_VALUE_SETTER(TGIF, portrait, TGIF_Option::portrait_landscape, "portrait")
  GNUPLOTSCRIPTING_VALUE_SETTER(TGIF, landscape, TGIF_Option::portrait_landscape, "landscape")
  GNUPLOTSCRIPTING_VALUE_SETTER(TGIF, solid, TGIF_Option::solid_dashed, "solid")
  GNUPLOTSCRIPTING_VALUE_SETTER(TGIF, dashed, TGIF_Option::solid_dashed, "dashed")
  GNUPLOTSCRIPTING_YES_NO_SETTER(TGIF, color, TGIF_Option::color, "color", "monochrome")

  //////////////
  // PNGCairo //
  //////////////
  //
  PNGCairo::PNGCairo() : Export_As_Format_With_Size("pngcairo", "png", PNGCairo_Option::count) {}

  GNUPLOTSCRIPTING_YES_NO_SETTER(
      PNGCairo, enhanced, PNGCairo_Option::enhanced, "enhanced", "noenhanced")
  GNUPLOTSCRIPTING_YES_NO_SETTER(
      PNGCairo, transparent, PNGCairo_Option::transparent, "transparent", "notransparent")
  GNUPLOTSCRIPTING_YES_NO_SETTER(PNGCairo, crop, PNGCairo_Option::crop, "crop", "nocrop")
  GNUPLOTSCRIPTING_YES_NO_SETTER(PNGCairo, color, PNGCairo_Option::color, "color", "mono")

  //////////////
  // PDFCairo //
  //////////////
  //
  PDFCairo::PDFCairo() : Export_As_Format_With_Size("pdfcairo", "pdf", PDFCairo_Option::count) {}

  GNUPLOTSCRIPTING_YES_NO_SETTER(
      PDFCairo, enhanced, PDFCairo_Option::enhanced, "enhanced", "noenhanced")
  GNUPLOTSCRIPTING_YES_NO_SETTER(PDFCairo, color, PDFCairo_Option::color, "color", "mono")

#undef GNUPLOTSCRIPTING_YES_NO_SETTER
#undef GNUPLOTSCRIPTING_VALUE_SETTER
}
