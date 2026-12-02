#include "GnuPlotScripting/data_array_2.hpp"

#include <gtest/gtest.h>

using namespace GnuPlotScripting;

TEST(Data_Array_2, data)
{
  Array_2 array_2(2, 3, [](std::size_t i, std::size_t j) { return 10. * i + j; });

  Data_Array_2 test(array_2);
  ASSERT_EQ(test.data(), "0 1 2 \n10 11 12 \n");
  ASSERT_EQ(test.I_size(), 2);
  ASSERT_EQ(test.J_size(), 3);
}

TEST(Data_Array_2, full_precision)
{
  Array_2 array_2(1, 2);
  array_2(0, 0) = 3.141592653589793;
  array_2(0, 1) = 1234567.0;

  Data_Array_2 test(array_2);
  ASSERT_EQ(test.data(), "3.141592653589793 1234567 \n");
}

TEST(Data_Array_2, default_constructed_array_is_empty)
{
  Array_2 array_2;
  ASSERT_EQ(array_2.I_size(), 0);
  ASSERT_EQ(array_2.J_size(), 0);

  Data_Array_2 test(array_2);
  ASSERT_EQ(test.data(), "");
}
