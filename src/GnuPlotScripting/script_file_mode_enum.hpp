#pragma once

namespace GnuPlotScripting
{
  enum class Script_File_Mode_Enum
  {
    None,       // never run the generated script
    Silent,     // run the generated script silently
    Persistent  // run the generated script with gnuplot in persistent mode
  };

}
