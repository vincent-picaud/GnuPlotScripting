#pragma once

#include <memory>
#include <string>

namespace GnuPlotScripting
{
  class Data
  {
   public:
    struct Interface
    {
      virtual const std::string& uuid() const = 0;
      virtual const std::string& data() const = 0;

      virtual ~Interface() = default;
    };

   protected:
    using pimpl_type = std::shared_ptr<const Interface>;
    pimpl_type _pimpl;

    Data(std::string&& embedded_data);
    Data(const std::string& embedded_data);

    // protected copy: blocks object slicing (Data d = data_vector;)
    Data(const Data&)            = default;
    Data& operator=(const Data&) = default;

   public:
    const std::string& uuid() const;
    const std::string& data() const;

    // kept for compatibility: fmt::format uses the fmt::formatter
    // defined in script.hpp
    operator const char*() const { return uuid().c_str(); };
  };

}
