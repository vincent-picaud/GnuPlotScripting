#include "GnuPlotScripting/data_ascii.hpp"

#include <gtest/gtest.h>

#include <cctype>
#include <string>
#include <type_traits>

using namespace GnuPlotScripting;

TEST(Data, data_is_kept_as_is)
{
  Data_Ascii test("1 2\n3 4\n");
  ASSERT_EQ(test.data(), "1 2\n3 4\n");
}

TEST(Data, uuid_is_a_gnuplot_datablock_name)
{
  Data_Ascii test("hello");
  const std::string& uuid = test.uuid();

  // "$D" followed by 10 hexadecimal digits
  ASSERT_EQ(uuid.size(), 12);
  ASSERT_EQ(uuid.substr(0, 2), "$D");
  for (std::size_t i = 2; i < uuid.size(); ++i)
  {
    EXPECT_TRUE(std::isxdigit(static_cast<unsigned char>(uuid[i]))) << uuid;
  }
}

TEST(Data, each_data_has_its_own_uuid)
{
  Data_Ascii test_1("hello");
  Data_Ascii test_2("hello");
  ASSERT_NE(test_1.uuid(), test_2.uuid());
}

TEST(Data, copies_share_the_uuid)
{
  Data_Ascii test_1("hello");
  Data_Ascii test_2(test_1);
  ASSERT_EQ(test_1.uuid(), test_2.uuid());
  ASSERT_EQ(test_2.data(), "hello");
}

TEST(Data, cannot_be_sliced)
{
  // Data d = data_ascii; must not compile, while copying a
  // Data_Ascii is fine
  static_assert(!std::is_constructible_v<Data, const Data_Ascii&>);
  static_assert(!std::is_assignable_v<Data&, const Data_Ascii&>);
  static_assert(std::is_copy_constructible_v<Data_Ascii>);
  static_assert(std::is_copy_assignable_v<Data_Ascii>);
}
