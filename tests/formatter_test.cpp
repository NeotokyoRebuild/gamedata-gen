#include "formatter.hpp"
#include "test_utils.hpp"

#include <gtest/gtest.h>

#include <ostream>

struct Row
{
    std::string name;
    std::optional<int> linuxIndex;
    std::optional<int> windowsIndex;

    bool operator==(const Row &) const = default;
};

static void PrintTo(const Row &row, std::ostream *os)
{
    auto index = [](const std::optional<int> &i) { return i ? std::to_string(*i) : "none"; };
    *os << row.name << " linux=" << index(row.linuxIndex) << " windows=" << index(row.windowsIndex);
}

static std::vector<Row> formatFixtureClass(const std::string &name)
{
    auto programInfo = loadFixture();
    auto out = parse(programInfo);

    std::vector<Row> rows;
    for (const auto &function : formatVTable(findClass(out, name)))
    {
        rows.push_back({function.name, function.linuxIndex, function.windowsIndex});
    }

    return rows;
}

// MSVC has one destructor instead of two and reverses the order of overloads
TEST(Formatter, DestructorAndOverloads)
{
    EXPECT_EQ(formatFixtureClass("Overloads"), (std::vector<Row>{
        {"~Overloads()", 0, 0},
        {"~Overloads()", 1, std::nullopt},
        {"first()", 2, 1},
        {"overloaded(int)", 3, 4},
        {"overloaded(float)", 4, 3},
        {"overloaded(ns::Type)", 5, 2},
        {"last()", 6, 5},
    }));
}

// MSVC doesn't put overrides of secondary base functions into the primary vtable
TEST(Formatter, MultipleInheritance)
{
    EXPECT_EQ(formatFixtureClass("Derived"), (std::vector<Row>{
        {"primary1()", 0, 0},
        {"primary2()", 1, 1},
        {"beforeOverride()", 2, 2},
        {"overridden()", 3, std::nullopt},
        {"afterOverride()", 4, 3},
        {"last(ns::Type)", 5, 4},
    }));
}

TEST(Formatter, PureVirtualFunctionsTakeSlots)
{
    EXPECT_EQ(formatFixtureClass("Abstract"), (std::vector<Row>{
        {"implemented()", 0, 0},
        {"(pure virtual function)", 1, 1},
        {"last()", 2, 2},
    }));
}
