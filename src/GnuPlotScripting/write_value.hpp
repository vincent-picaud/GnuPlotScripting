#pragma once

#include <array>
#include <cassert>
#include <charconv>
#include <ostream>
#include <system_error>
#include <type_traits>

namespace GnuPlotScripting::detail
{
  // Writes a value into a data block.
  //
  // Floating point values are written with the shortest representation
  // that reads back to the same value (std::to_chars), so no precision
  // is lost: operator<< would only keep 6 significant digits.
  //
  // Other types (integers, chars, ...) use operator<<.
  //
  template <typename T>
  void
  write_value(std::ostream& out, const T& value)
  {
    if constexpr (std::is_floating_point_v<T>)
    {
      std::array<char, 64> buffer;
      const auto [end, error] = std::to_chars(buffer.data(), buffer.data() + buffer.size(), value);
      assert(error == std::errc());
      out.write(buffer.data(), end - buffer.data());
    }
    else
    {
      out << value;
    }
  }
}
