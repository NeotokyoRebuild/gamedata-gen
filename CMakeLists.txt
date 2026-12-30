cmake_minimum_required(VERSION 3.25)

project(gamedata-gen LANGUAGES CXX)

find_package(PkgConfig)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

pkg_check_modules(libelf libelf REQUIRED IMPORTED_TARGET)

add_subdirectory(external/CLI11)
add_subdirectory(external/fmt)

option(GAMEDATA_GEN_BUILD_TESTS "Build unit tests" ${PROJECT_IS_TOP_LEVEL})

add_library(gamedata-gen-lib STATIC)

target_sources(gamedata-gen-lib
    PRIVATE
    src/formatter.cpp
    src/formatter.hpp
    src/parser.cpp
    src/parser.hpp
    src/reader.cpp
    src/reader.hpp
    src/writer.cpp
    src/writer.hpp
)

target_include_directories(gamedata-gen-lib
    PUBLIC
    src
)

target_link_libraries(gamedata-gen-lib
    PUBLIC
    PkgConfig::libelf
    fmt::fmt
)

add_executable(gamedata-gen src/main.cpp)

target_link_libraries(gamedata-gen
    PRIVATE
    gamedata-gen-lib
    CLI11::CLI11
)

if(GAMEDATA_GEN_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

install(
    TARGETS gamedata-gen
)
