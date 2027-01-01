#include "test_utils.hpp"
#include "writer.hpp"

#include <gtest/gtest.h>

#include <unistd.h>

class Writer : public testing::Test
{
protected:
    void SetUp() override
    {
        // CTest can run the tests in parallel, every process needs its own directory
        m_dir = std::filesystem::path(testing::TempDir()) / ("gamedata-gen-tests-" + std::to_string(getpid()));
        std::filesystem::create_directories(m_dir);

        m_programInfo = loadFixture();
        m_out = parse(m_programInfo);
    }

    void TearDown() override
    {
        std::filesystem::remove_all(m_dir);
    }

    int write(const std::string &input, const std::string &fileName = "test.txt.in")
    {
        auto inputPath = m_dir / fileName;
        std::ofstream(inputPath) << input;
        return writeGamedataFile(m_out.classes, m_programInfo.vtableFieldDataEntries, {inputPath}, {m_dir / "out"});
    }

    std::string output()
    {
        return readFile(m_dir / "out" / "test.txt");
    }

    std::filesystem::path m_dir;
    ProgramInfo m_programInfo;
    Out m_out;
};

TEST_F(Writer, ReplacesMethodPlaceholders)
{
    ASSERT_EQ(write("\"w\" \"#VTableMethod.Derived::Derived::afterOverride().windows#\"\n"
                    "\"l\" \"#VTableMethod.Derived::Derived::afterOverride().linux#\"\n"), EXIT_SUCCESS);
    EXPECT_EQ(output(), "\"w\" \"3\"\n\"l\" \"4\"\n");
}

TEST_F(Writer, FindsInheritedMethods)
{
    ASSERT_EQ(write("#VTableMethod.Derived::Primary::primary2().linux#\n"), EXIT_SUCCESS);
    EXPECT_EQ(output(), "1\n");
}

TEST_F(Writer, SupportsQualifiedArgumentTypes)
{
    ASSERT_EQ(write("#VTableMethod.Derived::Derived::last(ns::Type).windows#\n"), EXIT_SUCCESS);
    EXPECT_EQ(output(), "4\n");
}

TEST_F(Writer, ReplacesFieldPlaceholders)
{
    ASSERT_EQ(write("#VTableField.Fields::field2#\n"), EXIT_SUCCESS);
    EXPECT_EQ(output(), "28\n");
}

TEST_F(Writer, KeepsOtherLines)
{
    ASSERT_EQ(write("\"Games\"\n{\n\t\"neo\"\n}\n"), EXIT_SUCCESS);
    EXPECT_EQ(output(), "\"Games\"\n{\n\t\"neo\"\n}\n");
}

TEST_F(Writer, MethodMissingOnWindowsHasLinuxIndex)
{
    EXPECT_EQ(write("#VTableMethod.Derived::Derived::overridden().windows#\n"), EXIT_FAILURE);

    ASSERT_EQ(write("#VTableMethod.Derived::Derived::overridden().linux#\n"), EXIT_SUCCESS);
    EXPECT_EQ(output(), "3\n");
}

TEST_F(Writer, FailsOnInvalidPlaceholders)
{
    for (const std::string line : {
        "#",
        "##",
        "#VTableMethod#",
        "#Unknown.Derived::Derived::afterOverride().linux#",
        "#VTableMethod.Missing::Missing::f().linux#",
        "#VTableMethod.Derived::Missing::afterOverride().linux#",
        "#VTableMethod.Derived::Derived::missing().linux#",
        "#VTableField.Fields::missing#",
    })
    {
        EXPECT_EQ(write(line + "\n"), EXIT_FAILURE) << line;
    }
}

TEST_F(Writer, FailsOnWrongInputExtension)
{
    EXPECT_EQ(write("text\n", "test.txt"), EXIT_FAILURE);
}
