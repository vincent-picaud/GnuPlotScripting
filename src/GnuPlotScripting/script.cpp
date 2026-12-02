#include "GnuPlotScripting/script.hpp"
#include "GnuPlotScripting/global_config.hpp"

#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <set>
#include <stdexcept>

#if !defined(_WIN32)
#include <pthread.h>
#include <signal.h>
#endif

namespace GnuPlotScripting
{
  ////////////
  // Script //
  ////////////

  //////////////// Script::Interface ////////////////
  //
  void
  Script::Interface::writeln(const std::string& s)
  {
    write(s);
    write("\n");
  }

  void
  Script::Interface::write(const Data& d)
  {
    if (_uuid_set.find(d.uuid()) == _uuid_set.end())
    {
      write(fmt::format("{} << EOD\n", d.uuid()));
      write(d.data());
      writeln("EOD");
      _uuid_set.insert(d.uuid());
    }
  }

  //////////////// Script ////////////////
  //
  Script::Script(pimpl_type&& pimpl) : _pimpl(std::move(pimpl)) {}

  Script::~Script()
  {
    if (_pimpl)
    {
      // A destructor must not throw (flush() throws if gnuplot stopped)
      try
      {
        flush();
      }
      catch (...)
      {
      }
    }
  }

  Script::Script(Script&&) noexcept = default;

  Script&
  Script::operator=(Script&& other) noexcept
  {
    if (this != &other)
    {
      // finishes the current script, as the destructor would
      Script finished(std::move(_pimpl));
      _pimpl = std::move(other._pimpl);
    }
    return *this;
  }

  void
  Script::flush()
  {
    _pimpl->flush();
  }

  Script&
  Script::export_as(const Export_As& export_as_, const std::filesystem::path& output)
  {
    _pimpl->write(export_as_.export_as(output));

    return *this;
  }

  /////////////////
  // Script_File //
  /////////////////

  namespace
  {
    // Quotes a file name for the shell that std::system() runs
    std::string
    shell_quoted(const std::filesystem::path& filename)
    {
      const std::string name = filename.string();
#if defined(_WIN32)
      // cmd.exe: a file name cannot contain a double quote
      return "\"" + name + "\"";
#else
      // POSIX shell: nothing is interpreted between single quotes,
      // and a single quote is written as '\''
      std::string quoted = "'";
      for (const char c : name)
      {
        if (c == '\'')
          quoted += "'\\''";
        else
          quoted += c;
      }
      quoted += '\'';
      return quoted;
#endif
    }

    struct Script_File_Interface_Impl : public Script::Interface
    {
      std::filesystem::path _filename;
      Script_File_Mode_Enum _script_file_mode;
      std::ofstream _file;

      void
      write(const std::string& s)
      {
        _file << s;
      }

      void
      flush()
      {
        _file << std::flush;
      }

      Script_File_Interface_Impl(const std::filesystem::path& filename,
                                 Script_File_Mode_Enum script_file_mode)
          : _filename(filename), _script_file_mode(script_file_mode), _file{_filename}
      {
        if (!_file.is_open())
        {
          throw std::runtime_error(
              fmt::format("GnuPlotScripting: cannot create the script file {}", _filename.string()));
        }
      }
      ~Script_File_Interface_Impl()
      {
        _file.close();

        // A destructor must not throw
        try
        {
          run_gnuplot();
        }
        catch (...)
        {
        }
      }

      void
      run_gnuplot() const
      {

        std::optional<Script_File_Mode_Enum> script_file_mode = _script_file_mode;
        if (global_config().script_file_mode().has_value())
        {
          // The global mode, when set, overrides our local one
          script_file_mode = *global_config().script_file_mode();
        }
        assert(script_file_mode.has_value());
        std::string command;
        switch (*script_file_mode)
        {
          case Script_File_Mode_Enum::Persistent:
            command = fmt::format("{} -p {}", global_config().gnuplot_exe(), shell_quoted(_filename));
            break;
          case Script_File_Mode_Enum::Silent:
            command = fmt::format("{} {}", global_config().gnuplot_exe(), shell_quoted(_filename));
            break;
          default:
            return;
        }

        if (global_config().has_logger())
        {
          global_config().set_log_message(fmt::format("Running  : {}", command).c_str());
        }
        int error = std::system(command.c_str());
        if (error)
        {
          if (global_config().has_logger())
          {
            global_config().set_log_message(fmt::format("Got error code : {}", error).c_str());
          }
        }
      }
    };

  }

  Script_File::Script_File(const std::filesystem::path& filename,
                           const Script_File_Mode_Enum script_file_mode)
      : Script(std::make_unique<Script_File_Interface_Impl>(filename, script_file_mode))
  {
    if (global_config().has_logger())
    {
      global_config().set_log_message(fmt::format("Created  : {}", filename.string()).c_str());
    }
  }

  /////////////////
  // Script_Pipe //
  /////////////////
  //
  // NOTE: the _WIN32 branches below have never been run
  //      - _pclose(fp)
  //      - _popen("gnuplot.exe", "w")
  // etc... see https://stackoverflow.com/a/8249232/2001017
  //

  namespace
  {
#if !defined(_WIN32)
    // Writing to a pipe whose reader (gnuplot) stopped raises SIGPIPE,
    // which kills the program by default. While this guard lives,
    // SIGPIPE is blocked in the current thread, so the write fails
    // with EPIPE instead. A SIGPIPE raised meanwhile is then consumed,
    // and the signal mask restored. The program's own SIGPIPE handling
    // is left untouched.
    class Sigpipe_Guard
    {
      sigset_t _sigpipe;
      sigset_t _old_mask;
      bool _was_pending;

      static bool
      is_pending()
      {
        sigset_t pending;
        sigpending(&pending);
        return sigismember(&pending, SIGPIPE) == 1;
      }

     public:
      Sigpipe_Guard()
      {
        sigemptyset(&_sigpipe);
        sigaddset(&_sigpipe, SIGPIPE);
        _was_pending = is_pending();
        pthread_sigmask(SIG_BLOCK, &_sigpipe, &_old_mask);
      }
      ~Sigpipe_Guard()
      {
        if (!_was_pending && is_pending())
        {
          int signal;
          sigwait(&_sigpipe, &signal);
        }
        pthread_sigmask(SIG_SETMASK, &_old_mask, nullptr);
      }
      Sigpipe_Guard(const Sigpipe_Guard&) = delete;
      Sigpipe_Guard& operator=(const Sigpipe_Guard&) = delete;
    };
#else
    // No SIGPIPE on Windows
    struct Sigpipe_Guard
    {
    };
#endif

    [[noreturn]] void
    throw_cannot_write()
    {
      throw std::runtime_error("GnuPlotScripting: cannot write to gnuplot (has it stopped?)");
    }

    struct Script_Pipe_Interface_Impl : public Script::Interface
    {
      static void
      close_pipe(std::FILE* fp)
      {
        // pclose() writes what is left in the buffer
        Sigpipe_Guard guard;
#if defined(_WIN32)
        _pclose(fp);
#else
        pclose(fp);
#endif
      }
      static std::FILE*
      open_gnuplot_pipe(const Script_Pipe_Mode_Enum persistent)
      {
        assert((persistent == Script_Pipe_Mode_Enum::Persistent) ||
               (persistent == Script_Pipe_Mode_Enum::Not_Persistent));

        std::FILE* fp;
        std::string cmd = global_config().gnuplot_exe();
        if (persistent == Script_Pipe_Mode_Enum::Persistent)
        {
          cmd += " -p";
        }

#if defined(_WIN32)
        fp = _popen(cmd.c_str(), "w");
#else
        fp = popen(cmd.c_str(), "w");
#endif

        if (fp == nullptr)
        {
          throw std::runtime_error(
              fmt::format("GnuPlotScripting: cannot start gnuplot with: {}", cmd));
        }
        return fp;
      }

      Script_Pipe_Mode_Enum _script_pipe_mode;
      std::unique_ptr<FILE, decltype(&close_pipe)> _pipe;

      void
      write(const std::string& s)
      {
        assert(_pipe);
        Sigpipe_Guard guard;
        if (std::fputs(s.c_str(), _pipe.get()) == EOF) throw_cannot_write();
      }

      void
      flush()
      {
        assert(_pipe);
        Sigpipe_Guard guard;
        if (std::fflush(_pipe.get()) == EOF) throw_cannot_write();
      }

      Script_Pipe_Interface_Impl(Script_Pipe_Mode_Enum script_pipe_mode)
          : _script_pipe_mode(script_pipe_mode),
            _pipe{open_gnuplot_pipe(_script_pipe_mode), &close_pipe}
      {
        assert(_pipe);
      }
      ~Script_Pipe_Interface_Impl()
      {
        if (global_config().has_logger())
        {
          global_config().set_log_message("Closed   : GnuPlot pipe");
        }
      }
    };

  }

  Script_Pipe::Script_Pipe(Script_Pipe_Mode_Enum script_pipe_mode)
      : Script(std::make_unique<Script_Pipe_Interface_Impl>(script_pipe_mode))
  {
    if (global_config().has_logger())
    {
      global_config().set_log_message("Created  : GnuPlot pipe");
    }
  }

}
