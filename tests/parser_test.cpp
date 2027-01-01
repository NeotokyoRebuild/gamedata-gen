#include "test_utils.hpp"

#include <gtest/gtest.h>

#include <ostream>

struct SplitCase
{
    std::string symbol;
    std::string nameSpace;
    std::string name;
    std::string shortName;
};

static void PrintTo(const SplitCase &splitCase, std::ostream *os)
{
    *os << splitCase.symbol;
}

class SplitDemangledSymbol : public testing::TestWithParam<SplitCase> {};

TEST_P(SplitDemangledSymbol, Splits)
{
    const auto &expected = GetParam();
    auto result = splitDemangledSymbol(expected.symbol);

    EXPECT_EQ(result.nameSpace, expected.nameSpace);
    EXPECT_EQ(result.name, expected.name);
    EXPECT_EQ(result.shortName, expected.shortName);
}

INSTANTIATE_TEST_SUITE_P(Symbols, SplitDemangledSymbol, testing::Values(
    SplitCase{"A::f(int)", "A", "f(int)", "f"},
    SplitCase{"A::f() const", "A", "f() const", "f"},
    SplitCase{"A::~A()", "A", "~A()", "~A"},
    SplitCase{"ns::A::f()", "ns::A", "f()", "f"},
    SplitCase{"A::f(ns::T, ns::U)", "A", "f(ns::T, ns::U)", "f"},
    SplitCase{"A::f(void (*)(ns::T), int) const", "A", "f(void (*)(ns::T), int) const", "f"},
    SplitCase{"A<ns::T>::f(ns::T)", "A<ns::T>", "f(ns::T)", "f"},
    SplitCase{"(anonymous namespace)::A::f()", "(anonymous namespace)::A", "f()", "f"},
    SplitCase{"A::operator<(ns::T const&)", "A", "operator<(ns::T const&)", "operator<"},
    SplitCase{"A::operator->()", "A", "operator->()", "operator->"},
    SplitCase{"A::operator()(ns::T)", "A", "operator()(ns::T)", "operator()"},
    SplitCase{"A::operator ns::T*()", "A", "operator ns::T*()", "operator ns::T*"},
    SplitCase{"A::operatorName(int)", "A", "operatorName(int)", "operatorName"},
    SplitCase{"f(ns::T)", "f(ns::T)", "f(ns::T)", "f"},
    SplitCase{"symbol", "symbol", "symbol", "symbol"}
));

TEST(DemangleSymbol, ReturnsNullForInvalidName)
{
    EXPECT_STREQ(demangleSymbol("_ZN1A1fEv").get(), "A::f()");
    EXPECT_EQ(demangleSymbol("not_mangled"), nullptr);
}

TEST(Parser, ReturnsNothingOnReaderError)
{
    ProgramInfo programInfo{};
    programInfo.error = "error";

    EXPECT_TRUE(parse(programInfo).classes.empty());
}

TEST(Parser, ParsesSecondaryVTableThunks)
{
    auto programInfo = loadFixture();
    auto out = parse(programInfo);
    const auto &vtables = findClass(out, "Derived").vtables;

    ASSERT_EQ(vtables.size(), 2u);
    ASSERT_EQ(vtables[0].functions.size(), 6u);
    ASSERT_EQ(vtables[1].functions.size(), 2u);

    const auto &function = *vtables[0].functions[3];
    const auto &thunk = *vtables[1].functions[0];

    EXPECT_FALSE(function.isThunk);
    EXPECT_TRUE(thunk.isThunk);
    EXPECT_EQ(thunk.name, "overridden()");
    EXPECT_EQ(thunk.name, function.name);
    EXPECT_EQ(thunk.nameSpace, function.nameSpace);
    EXPECT_FALSE(vtables[1].functions[1]->isThunk);
}

TEST(Parser, ParsesPureVirtualFunctions)
{
    auto programInfo = loadFixture();
    auto out = parse(programInfo);
    const ClassInfo &abstract = findClass(out, "Abstract");

    EXPECT_TRUE(abstract.hasMissingFunctions);
    ASSERT_EQ(abstract.vtables.size(), 1u);
    ASSERT_EQ(abstract.vtables[0].functions.size(), 3u);
    EXPECT_EQ(abstract.vtables[0].functions[1]->name, "(pure virtual function)");
    EXPECT_EQ(abstract.vtables[0].functions[2]->name, "last()");
}
