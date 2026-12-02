#pragma once

#include "GnuPlotScripting/data.hpp"
#include "GnuPlotScripting/export_as.hpp"
#include "GnuPlotScripting/global_config.hpp"
#include "GnuPlotScripting/script_pipe_mode_enum.hpp"

#include "fmt/format.h"

#include <filesystem>
#include <memory>
#include <set>
#include <string>
#include <type_traits>

// Lets fmt::format write any Data as its data block name (its uuid)
//
template <typename DATA>
struct fmt::formatter<DATA, char, std::enable_if_t<std::is_base_of_v<GnuPlotScripting::Data, DATA>>>
    : fmt::formatter<fmt::string_view>
{
  auto
  format(const DATA& data, fmt::format_context& ctx) const
  {
    return fmt::formatter<fmt::string_view>::format(data.uuid(), ctx);
  }
};

namespace GnuPlotScripting
{
  class Script
  {
   public:
    class Interface
    {
      std::set<std::string> _uuid_set;

     public:
      Interface()          = default;
      virtual ~Interface() = default;

      virtual void write(const std::string&) = 0;
      virtual void flush()                   = 0;

      virtual void writeln(const std::string&) final;
      virtual void write(const Data&) final;
    };

   protected:
    using pimpl_type = std::unique_ptr<Interface>;
    pimpl_type _pimpl;

    //////////////// Constructors ////////////////
    //
   protected:
    Script(pimpl_type&& pimpl);
    ~Script();

    // Script_File and Script_Pipe can be moved (returned from a
    // function, stored in a std::vector...), not copied. Protected:
    // blocks object slicing.
    //
    // Moving into a script first finishes the script it held (its
    // file is closed and, depending on its mode, run by gnuplot).
    Script(Script&&) noexcept;
    Script& operator=(Script&&) noexcept;

    //////////////// Methods ////////////////
    //
   public:
    void flush();

    template <typename... ARGS>
    Script&
    free_form(ARGS&&... args)
    {
      auto register_data_if_any = [this](const auto& arg) {
        using arg_type = std::decay_t<decltype(arg)>;
        if constexpr (std::is_base_of_v<Data, arg_type>)
        {
          this->_pimpl->write(arg);
        }
      };
      (register_data_if_any(args), ...);

      _pimpl->writeln(format(args...));

      return *this;
    }

   private:
    // The format string is only known at run time: fmt::runtime
    // skips the compile time check (needed in C++20)
    template <typename FORMAT, typename... ARGS>
    static std::string
    format(const FORMAT& format_string, const ARGS&... args)
    {
      return fmt::format(fmt::runtime(format_string), args...);
    }

   public:

    // NOTE: the right file extension is added for you
    Script& export_as(const Export_As& export_as, const std::filesystem::path& output);
  };

  /////////////////
  // Script_File //
  /////////////////
  //
  // Writes the script to a file
  //
  class Script_File final : public Script
  {
   public:
    Script_File(const std::filesystem::path& filename,
                Script_File_Mode_Enum script_file_mode = Script_File_Mode_Enum::Persistent);
  };

  /////////////////
  // Script_Pipe //
  /////////////////
  //
  // Sends the script to gnuplot through a pipe
  //
  class Script_Pipe final : public Script
  {
   public:
    Script_Pipe(Script_Pipe_Mode_Enum script_pipe_mode = Script_Pipe_Mode_Enum::Persistent);
  };

}  // namespace GnuPlotScripting
