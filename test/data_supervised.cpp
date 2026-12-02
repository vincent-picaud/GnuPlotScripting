#include "GnuPlotScripting/data_supervised.hpp"
#include <gtest/gtest.h>
#include <array>
#include <sstream>
#include <vector>

using namespace GnuPlotScripting;

TEST(Data_Supervised, labels)
{
  std::array<double, 10> X_1 = {0.1, 0.3, 0.1, 0.6, 0.4, 0.6, 0.5, 0.9, 0.4, 0.7};  // X_1 feature
  std::array<double, 10> X_2 = {0.1, 0.4, 0.5, 0.9, 0.2, 0.3, 0.6, 0.2, 0.4, 0.6};  // X_2 feature
  std::array<int, 10> Y      = {1, 3, 1, 1, 1, 0, 2, 0, 0, 2};  // category (=label)

  Data_Supervised test(Y, X_1, X_2);  // note: the category vector Y is always the _first_ argument

  ASSERT_EQ(test.data(),
            "0.6 0.3 0 \n0.9 0.2 0 \n0.4 0.4 0 \n\n\n0.1 0.1 1 \n0.1 0.5 1 \n0.6 0.9 1 \n0.4 0.2 1 "
            "\n\n\n0.5 0.6 2 \n0.7 0.6 2 \n\n\n0.3 0.4 3 \n");

  ASSERT_EQ(test.I_size(), 10);
  ASSERT_EQ(test.J_size(), 2);      // CAVEAT: J_size counts the X columns only (2, not 3)
  ASSERT_EQ(test.index_size(), 4);  // 4 categories: 0,1,2,3
}

TEST(Data_Supervised, full_precision)
{
  std::vector<double> X = {3.141592653589793, 1234567.0};
  std::vector<int> Y    = {1, 0};

  Data_Supervised test(Y, X);

  ASSERT_EQ(test.data(), "1234567 0 \n\n\n3.141592653589793 1 \n");
}

TEST(Data_Supervised, samples_of_a_category_keep_their_order)
{
  // enough samples for std::sort not to be a stable insertion sort
  const std::size_t n = 200;
  std::vector<int> X(n), Y(n);
  for (std::size_t i = 0; i < n; ++i)
  {
    X[i] = int(i);
    Y[i] = int((7 * i) % 3);
  }

  Data_Supervised test(Y, X);

  std::stringstream expected;
  for (int category = 0; category < 3; ++category)
  {
    if (category > 0) expected << "\n\n";
    for (std::size_t i = 0; i < n; ++i)
    {
      if (Y[i] == category) expected << X[i] << " " << Y[i] << " \n";
    }
  }
  ASSERT_EQ(test.data(), expected.str());
  ASSERT_EQ(test.index_size(), 3);
}
