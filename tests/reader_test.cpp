#include "test_utils.hpp"

#include <gtest/gtest.h>

static LargeNumber makeNumber(unsigned long long value)
{
    LargeNumber number;
    number = value;
    return number;
}

TEST(LargeNumber, KeepsAll64Bits)
{
    auto number = makeNumber(0x123456789abcdef0);

    EXPECT_EQ(number.high, 0x12345678u);
    EXPECT_EQ(number.low, 0x9abcdef0u);
    EXPECT_EQ(static_cast<unsigned long long>(number), 0x123456789abcdef0);
}

TEST(LargeNumber, NotEqual)
{
    EXPECT_FALSE(makeNumber(5) != makeNumber(5));
    EXPECT_FALSE(makeNumber(0x500000001) != makeNumber(0x500000001));
    EXPECT_TRUE(makeNumber(5) != makeNumber(6));
    EXPECT_TRUE(makeNumber(0x500000001) != makeNumber(0x600000001));
}

TEST(Reader, RejectsNonElfInput)
{
    std::string image = "This is not an ELF file";

    EXPECT_FALSE(process(image.data(), image.size()).error.empty());
}

TEST(Reader, ReadsFixture)
{
    auto programInfo = loadFixture();

    EXPECT_EQ(programInfo.error, "");
    EXPECT_EQ(programInfo.addressSize, 8);
    EXPECT_FALSE(programInfo.symbols.empty());
}

TEST(Reader, ReadsMemberOffsets)
{
    auto entries = loadFixture().vtableFieldDataEntries;
    std::sort(entries.begin(), entries.end(), [](const auto &a, const auto &b) { return a.offset < b.offset; });

    ASSERT_EQ(entries.size(), 2u);
    EXPECT_EQ(entries[0].className, "Fields");
    EXPECT_EQ(entries[0].memberName, "field1");
    EXPECT_EQ(entries[0].offset, 24u);
    EXPECT_EQ(entries[1].className, "Fields");
    EXPECT_EQ(entries[1].memberName, "field2");
    EXPECT_EQ(entries[1].offset, 28u);
}
