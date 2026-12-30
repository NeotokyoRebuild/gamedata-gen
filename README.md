# gamedata-gen

* SourceMod gamedata generator
* Based on https://github.com/asherkin/vtable

## Tests

```sh
cmake --preset linux-debug
cmake --build --preset linux-debug
ctest --preset linux-debug
```

GoogleTest is downloaded during configuration. Use `-DGAMEDATA_GEN_BUILD_TESTS=OFF` to skip the tests.
