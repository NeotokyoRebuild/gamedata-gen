include(FetchContent)

set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.17.0.tar.gz
    URL_HASH SHA256=65fab701d9829d38cb77c14acdc431d2108bfdbf8979e40eb8ae567edf10b27c
    DOWNLOAD_EXTRACT_TIMESTAMP FALSE
)

FetchContent_MakeAvailable(googletest)

# Library that the tests read vtables and member offsets from
add_library(fixture SHARED fixtures/fixture.cpp)

# -O0: optimizations can merge identical functions, which makes their names ambiguous
target_compile_options(fixture PRIVATE -O0)

# -Bsymbolic: x86-64 relocations aren't supported, so the addresses must be stored in the vtables
target_link_options(fixture PRIVATE -Wl,-Bsymbolic)

add_executable(gamedata-gen-tests
    formatter_test.cpp
    parser_test.cpp
    reader_test.cpp
    test_utils.hpp
    writer_test.cpp
)

target_compile_definitions(gamedata-gen-tests
    PRIVATE
    FIXTURE_PATH="$<TARGET_FILE:fixture>"
)

target_link_libraries(gamedata-gen-tests
    PRIVATE
    gamedata-gen-lib
    GTest::gtest_main
)

add_dependencies(gamedata-gen-tests fixture)

include(GoogleTest)
gtest_discover_tests(gamedata-gen-tests)

# Command line checks, a crash doesn't print the expected message
add_test(
    NAME CommandLine.InputFilesRequireOutputDirs
    COMMAND gamedata-gen --library $<TARGET_FILE:fixture> --dump_offsets --input_files ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/fixture.txt.in
)
set_tests_properties(CommandLine.InputFilesRequireOutputDirs PROPERTIES
    PASS_REGULAR_EXPRESSION "--input_files requires --output_dirs"
)

add_test(
    NAME CommandLine.DumpOffsets
    COMMAND gamedata-gen --library $<TARGET_FILE:fixture> --dump_offsets
)
set_tests_properties(CommandLine.DumpOffsets PROPERTIES
    PASS_REGULAR_EXPRESSION "Derived::afterOverride\\(\\) +4 3"
)
