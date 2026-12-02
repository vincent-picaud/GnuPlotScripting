#pragma once

#include <cstddef>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace GnuPlotScripting
{
  ///////////////
  // Export_As //
  ///////////////
  //
  // Base class of the export formats. It holds the gnuplot terminal,
  // the file extension and the terminal options, in the order in
  // which they are written. Each format only defines its options.
  //
  class Export_As
  {
    const char* _terminal;
    const char* _extension;
    std::string _free_form;
    std::string _size;                  // empty: gnuplot's default
    std::vector<std::string> _options;  // an empty option is not written

   protected:
    Export_As(const char* terminal, const char* extension, std::size_t option_count);

    void set_free_form_option(const std::string& free_form);
    // throws std::invalid_argument if width or height is not positive
    void set_size_option(double width, double height);
    void reset_size_option();
    void set_option(std::size_t option, const std::string& value);
    // yes_no empty: back to gnuplot's default
    void set_option(std::size_t option,
                    const std::optional<bool>& yes_no,
                    const char* yes,
                    const char* no);

   public:
    // Generates the commands that export the current plot, for example:
    //
    // set terminal push
    // set terminal png
    // set output 'filename.png'
    // replot
    // set terminal pop
    //
    std::string export_as(const std::filesystem::path& filename) const;
  };

  namespace detail
  {
    // Gives each format a set_free_form() that returns the format
    // itself, so that calls can be chained
    template <typename FORMAT>
    class Export_As_Format : public Export_As
    {
     protected:
      using Export_As::Export_As;

     public:
      FORMAT&
      set_free_form(const std::string& free_form = "")
      {
        set_free_form_option(free_form);
        return static_cast<FORMAT&>(*this);
      }
    };

    // Adds set_size() to the formats whose terminal has a size option
    template <typename FORMAT>
    class Export_As_Format_With_Size : public Export_As_Format<FORMAT>
    {
     protected:
      using Export_As_Format<FORMAT>::Export_As_Format;

     public:
      // The unit is the one of the terminal: pixels for PNG, PNGCairo
      // and SVG, inches for EPSLATEX and PDFCairo.
      //
      // Throws std::invalid_argument if width or height is not
      // positive.
      FORMAT&
      set_size(double width, double height)
      {
        this->set_size_option(width, height);
        return static_cast<FORMAT&>(*this);
      }
      FORMAT&
      set_size()  // back to gnuplot's default
      {
        this->reset_size_option();
        return static_cast<FORMAT&>(*this);
      }
    };
  }

  /////////
  // PNG //
  /////////
  //
  class PNG : public detail::Export_As_Format_With_Size<PNG>
  {
   public:
    PNG();

    PNG& set_enhanced(bool yes_no);
    PNG& set_enhanced();  // back to gnuplot's default

    PNG& set_transparent(bool yes_no);
    PNG& set_transparent();  // back to gnuplot's default

    PNG& set_interlace(bool yes_no);
    PNG& set_interlace();  // back to gnuplot's default
  };

  //////////////
  // EPSLATEX //
  //////////////
  //
  class EPSLATEX : public detail::Export_As_Format_With_Size<EPSLATEX>
  {
   public:
    EPSLATEX();

    EPSLATEX& set_standalone(bool yes_no);
    EPSLATEX& set_standalone();  // back to gnuplot's default

    EPSLATEX& set_color(bool yes_no);
    EPSLATEX& set_color();  // back to gnuplot's default

    EPSLATEX& set_clip(bool yes_no);
    EPSLATEX& set_clip();  // back to gnuplot's default

    EPSLATEX& set_header(const std::string& header = "");  // empty: no header
  };

  /////////
  // SVG //
  /////////
  //
  class SVG : public detail::Export_As_Format_With_Size<SVG>
  {
   public:
    SVG();

    SVG& set_dynamic();
    SVG& set_fixed();

    SVG& set_solid();
    SVG& set_dashed();

    SVG& set_enhanced(bool yes_no);
    SVG& set_enhanced();  // back to gnuplot's default
  };

  //////////
  // TGIF //
  //////////
  //
  // see http://bourbon.usc.edu/tgif/
  //
  // Note: the tgif terminal has no size option.
  //
  class TGIF : public detail::Export_As_Format<TGIF>
  {
   public:
    TGIF();

    TGIF& set_portrait();
    TGIF& set_landscape();

    TGIF& set_solid();
    TGIF& set_dashed();

    TGIF& set_color(bool yes_no);
    TGIF& set_color();  // back to gnuplot's default
  };

  //////////////
  // PNGCairo //
  //////////////
  //
  class PNGCairo : public detail::Export_As_Format_With_Size<PNGCairo>
  {
   public:
    PNGCairo();

    PNGCairo& set_enhanced(bool yes_no);
    PNGCairo& set_enhanced();  // back to gnuplot's default

    PNGCairo& set_transparent(bool yes_no);
    PNGCairo& set_transparent();  // back to gnuplot's default

    PNGCairo& set_crop(bool yes_no);
    PNGCairo& set_crop();  // back to gnuplot's default

    PNGCairo& set_color(bool yes_no);
    PNGCairo& set_color();  // back to gnuplot's default
  };

  //////////////
  // PDFCairo //
  //////////////
  //
  class PDFCairo : public detail::Export_As_Format_With_Size<PDFCairo>
  {
   public:
    PDFCairo();

    PDFCairo& set_enhanced(bool yes_no);
    PDFCairo& set_enhanced();  // back to gnuplot's default

    PDFCairo& set_color(bool yes_no);
    PDFCairo& set_color();  // back to gnuplot's default
  };
}
