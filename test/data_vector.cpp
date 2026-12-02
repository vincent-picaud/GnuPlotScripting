#include "GnuPlotScripting/data_vector.hpp"

#include <gtest/gtest.h>

using namespace GnuPlotScripting;

TEST(Data_Std_Vector, uuid)
{
  std::vector<double> v1(2, 5);
  Data_Vector test_1(v1);
  Data_Vector test_2(v1);

  ASSERT_FALSE(test_1.uuid() == test_2.uuid());

  ASSERT_EQ(test_1.data(), "5 \n5 \n");
}

TEST(Data_Std_Vector, vector)
{
  std::vector<double> v1(4, 3);
  std::vector<int> v2(4, 4);

  Data_Vector test_1(v1, v2);
  ASSERT_EQ(test_1.data(), "3 4 \n3 4 \n3 4 \n3 4 \n");
  ASSERT_EQ(test_1.I_size(), 4);
  ASSERT_EQ(test_1.J_size(), 2);
}

TEST(Data_Std_Vector, copy)
{
  std::vector<double> v1(2, 3);
  std::vector<int> v2(2, 4);

  Data_Vector test_1(v1, v2);
  Data_Vector test_2(v2, v1);
  ASSERT_EQ(test_1.data(), "3 4 \n3 4 \n");

  test_2 = test_1;  // check that copy is supported

  ASSERT_EQ(test_1.data(), "3 4 \n3 4 \n");
  ASSERT_EQ(test_2.data(), "3 4 \n3 4 \n");
  ASSERT_EQ(test_1.uuid(), test_2.uuid());
}

TEST(Data_Std_Vector, full_precision)
{
  // floating point values must be written without loss of precision
  std::vector<double> v1 = {1234567.0, 0.1, 3.141592653589793, 1e-20};
  std::vector<float> v2  = {0.1f, 1.5f, 123456.79f, -2.0f};

  Data_Vector test(v1, v2);
  ASSERT_EQ(test.data(),
            "1234567 0.1 \n0.1 1.5 \n3.141592653589793 123456.79 \n1e-20 -2 \n");
}
