#include <gtest/gtest.h>

#include <string>
#include <vector>
#include <IO/WriteHelpers.h>

using namespace DB;

TEST(WriteHelpersTest, DecimalFractionalPaddingBounds)
{
    constexpr UInt32 capacity = std::numeric_limits<UInt256>::digits10;
    WriteBufferFromOwnString output;
    writeText(Decimal32(1), 1, output, true, true, capacity);
    EXPECT_EQ(output.str(), "0.1" + std::string(capacity - 1, '0'));

    WriteBufferFromOwnString too_wide;
    EXPECT_THROW(writeText(Decimal32(1), 1, too_wide, true, true, capacity + 1), Exception);
}

TEST(WriteHelpersTest, ToStringWithFinalSeparatorTest)
{
    {
        std::vector<std::string> v;
        EXPECT_EQ(toStringWithFinalSeparator(v, " or "), "");
    }
    {
        std::vector<std::string> v = {"AAA"};
        EXPECT_EQ(toStringWithFinalSeparator(v, " or "), "'AAA'");
    }
    {
        std::vector<std::string> v = {"AAA", "BBB"};
        EXPECT_EQ(toStringWithFinalSeparator(v, " or "), "'AAA' or 'BBB'");
    }
    {
        std::vector<std::string> v = {"AAA", "BBB", "CCC"};
        EXPECT_EQ(toStringWithFinalSeparator(v, " or "), "'AAA', 'BBB' or 'CCC'");
    }
    {
        std::vector<std::string> v = {"AAA", "BBB", "CCC", "DDD"};
        EXPECT_EQ(toStringWithFinalSeparator(v, " or "), "'AAA', 'BBB', 'CCC' or 'DDD'");
    }
}
