#pragma once

#include "parser.hpp"
#include "reader.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <string_view>

inline std::string readFile(const std::filesystem::path &path)
{
    std::ifstream stream(path, std::ios::binary);
    if (!stream)
    {
        throw std::runtime_error("Failed to open " + path.string());
    }

    return {std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>()};
}

inline ProgramInfo loadFixture()
{
    auto image = readFile(FIXTURE_PATH);
    return process(image.data(), image.size());
}

inline const ClassInfo &findClass(const Out &out, std::string_view name)
{
    auto it = std::find_if(out.classes.begin(), out.classes.end(), [&name](const ClassInfo &c) { return c.name == name; });
    if (it == out.classes.end())
    {
        throw std::runtime_error("Failed to find class " + std::string(name));
    }

    return *it;
}
