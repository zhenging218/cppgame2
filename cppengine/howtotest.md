# How to test

All engine test suites live under `cppengine/test/`. Each suite is its own executable, has its own CMake option, and is registered with CTest one Catch2 test case at a time.

To add the integration module itself (not its tests), see [`integrating.md`](integrating.md).

```
cppengine/
  howtotest.md              ← this file
  integrating.md            ← adding integration modules
  test/
    CMakeLists.txt            ← adds shared pieces + each enabled suite
    catch2/                   ← Catch2 v3 (amalgamated) + extras/Catch.cmake (catch_discover_tests)
    include/test.hpp          ← common test header (includes Catch2)
    support/                  ← shared test support targets
      CMakeLists.txt
      src/platform_stubs.cpp  ← stand-ins for the platform integration hooks
    engine/                   ← core engine tests (cppengine_test)
    rapidjson_integration/    ← rapidjson integration tests (rapidjson_integration_test)
```

---

## 1. Running tests

### Options

| Option | Default | Effect |
|---|---|---|
| `CPPENGINE_BUILD_RUNTIME` | ON | Builds every integration, the combined `cppengine` library and the game. Turn it OFF for test-only builds. |
| `CPPENGINE_BUILD_TESTS` | ON | Core engine suite (`test/engine`). Links the engine only. |
| `CPPENGINE_BUILD_RAPIDJSON_TESTS` | OFF | rapidjson integration suite (`test/rapidjson_integration`). Builds the rapidjson integration even when the runtime is OFF. |
| `CPPENGINE_BUILD_TEST_STUBS` | ON | Tests link the stubs in `test/support/`. OFF links the real platform integration (GLFW/GLAD) instead. |

### Command line (from the repository root)

Core engine tests only (no integrations are fetched or built):

```bash
cmake -S . -B build-tests -DCPPENGINE_BUILD_RUNTIME=OFF
cmake --build build-tests
ctest --test-dir build-tests --output-on-failure
```

Core engine + rapidjson tests:

```bash
cmake -S . -B build-tests -DCPPENGINE_BUILD_RUNTIME=OFF -DCPPENGINE_BUILD_RAPIDJSON_TESTS=ON
```

rapidjson tests only:

```bash
cmake -S . -B build-json -DCPPENGINE_BUILD_RUNTIME=OFF -DCPPENGINE_BUILD_TESTS=OFF -DCPPENGINE_BUILD_RAPIDJSON_TESTS=ON
```

Useful extras:

- `ctest --test-dir <build> -R "rapidjson: "` runs only one suite (every test name is prefixed with its suite).
- `ctest --test-dir <build> -V` also prints each test's Catch2 output.
- To run an executable directly, use for example `<build>/cppengine/test/engine/cppengine_test`. It accepts Catch2 options such as `--list-tests`, `--success`, or a test-case name.

### CLion

1. Go to **Settings → Build, Execution, Deployment → CMake** and add a profile per build type. Put the options above in **CMake options**.
2. Run **Tools → CMake → Reset Cache and Reload Project** after changing options.
3. Pick the profile and a test target (`cppengine_test`, `rapidjson_integration_test`, …) and run it. Alternatively, add a **CTest Application** run configuration with **All CTest targets** to run every suite the profile builds.
4. If a right-click "Run all" configuration fails without a reason, open **Run → Edit Configurations** and check that its **Target** is set. CLion leaves it blank if the configuration was created while the profile didn't build that target.

---

## 2. Adding tests to an existing suite

1. Create the source file in the suite's `src/` folder, e.g. `test/engine/src/vector_test.cpp`:

   ```cpp
   #include "test.hpp"
   #include "maths/maths.hpp"   // whatever engine headers you need

   SCENARIO("vectors can be added") {
       GIVEN("two vectors") {
           // ...
           THEN("the sum is correct") {
               REQUIRE(/* ... */);
           }
       }
   }
   ```

2. Add the file to the suite's `add_executable(...)` list in its `CMakeLists.txt` (e.g. `test/engine/CMakeLists.txt`).
3. Rebuild. You don't need to reconfigure CMake when you only add or rename test cases: `catch_discover_tests` lists the cases after each build.

Rules for the **core engine suite** (`test/engine`):

- Only include engine headers (`engine/include/...`), never integration headers.
- Don't call code that needs a real integration. The platform stubs return `nullptr` contexts, so for example `Window::getInstance().initialise()` followed by `createWindow(...)` would dereference null. Put such tests in the integration's own suite instead.

---

## 3. Adding a new integration test suite

Use `test/rapidjson_integration/` as the template. The example below adds tests for a hypothetical `foo_integration` that builds the target `${ENGINE_FOO_INTEGRATION_TARGET}`.

### 3.1 Add an option (in `cppengine/CMakeLists.txt`)

```cmake
option(CPPENGINE_BUILD_FOO_TESTS "Build the foo integration test suite (does not need the runtime)" OFF)
```

Then make the three existing places that care about test suites aware of it:

```cmake
# guard: the suite needs the integration enabled
if(CPPENGINE_BUILD_FOO_TESTS AND NOT ENGINE_INTEGRATION_FOO)
    message(FATAL_ERROR "CPPENGINE_BUILD_FOO_TESTS requires ENGINE_INTEGRATION_FOO")
endif()

# CPPENGINE_ANY_TESTS must include the new option
if(CPPENGINE_BUILD_TESTS OR CPPENGINE_BUILD_RAPIDJSON_TESTS OR CPPENGINE_BUILD_FOO_TESTS)
    set(CPPENGINE_ANY_TESTS ON)
endif()

# in the `else()` branch of `if(CPPENGINE_BUILD_RUNTIME)`: build the integration on its own for its tests
if(CPPENGINE_BUILD_FOO_TESTS)
    add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/foo_integration/")
endif()
```

### 3.2 Register the suite (in `cppengine/test/CMakeLists.txt`)

```cmake
if(CPPENGINE_BUILD_FOO_TESTS)
    add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/foo_integration)
endif()
```

### 3.3 Create the suite (`cppengine/test/foo_integration/CMakeLists.txt`)

```cmake
cmake_minimum_required(VERSION 3.24)

set(FOO_TEST_TARGET_NAME foo_integration_test)

add_executable(${FOO_TEST_TARGET_NAME}
    ${CMAKE_CURRENT_SOURCE_DIR}/src/foo_test.cpp
)
target_compile_definitions(${FOO_TEST_TARGET_NAME} PRIVATE CPPENGINE_TEST=1)
# object libraries only contribute their objects when linked directly,
# so list the engine and the integration under test explicitly
target_link_libraries(${FOO_TEST_TARGET_NAME} PRIVATE
    ${ENGINE_TARGET}
    ${ENGINE_FOO_INTEGRATION_TARGET}
    ${ENGINE_TEST_PLATFORM_TARGET}      # stubs or real platform, see section 4
    ${ENGINE_TEST_SUPPORT_TARGET})      # Catch2 + test.hpp

# one CTest test per Catch2 test case
catch_discover_tests(${FOO_TEST_TARGET_NAME} TEST_PREFIX "foo: ")
```

Put the test sources in `cppengine/test/foo_integration/src/`, following section 2.

Checklist:

- [ ] Each test executable links `${ENGINE_TARGET}` **directly**. It's an OBJECT library, and object files are not passed on through other targets.
- [ ] It links a provider for **every** engine hook that the engine's objects reference: `${ENGINE_TEST_PLATFORM_TARGET}` today, plus any new hook targets from section 4. Otherwise it fails to link.
- [ ] It uses a unique `TEST_PREFIX` so suites can be told apart and filtered with `ctest -R`.
- [ ] Update the options table at the top of this file.
- [ ] The integration under test keeps its own headers, precompiled header and third-party dependencies **PRIVATE** (see `rapidjson_integration/CMakeLists.txt`). Only `${ENGINE_TARGET}` is PUBLIC. Linking an integration must never expose its third-party headers: tests and other modules talk to it only through the engine API.

---

## 4. Integration hooks and stubs

### How the engine talks to integrations

The engine **declares** factory hooks and integrations **define** them at link time. For example:

| Hook (declared in `engine/include`) | Real definition |
|---|---|
| `Window::createContext()` (`platform/window.hpp`) | `glfw_glad_integration/src/glfw_window.cpp` |
| `Input::createContext()` (`platform/input.hpp`) | `glfw_glad_integration/src/glfw_input.cpp` |
| `Renderer::createContext()` (`graphics/renderer.hpp`) | `glfw_glad_integration/src/glad_renderer.cpp` |
| `Serialiser::createJsonSerialiser()` (`introspection/serialiser.hpp`) | `rapidjson_integration/src/rapidjson_json_serialiser.cpp` |
| `Deserialiser::createJsonDeserialiser()` (`introspection/deserialiser.hpp`) | `rapidjson_integration/src/rapidjson_json_deserialiser.cpp` |

Because `engine` is an OBJECT library, every engine `.cpp` is linked into each test executable. Any hook that engine code **calls** must therefore be defined, either by a stub or by the real integration, or the link fails. The JSON hooks (`Serialiser::createJsonSerialiser` and `Deserialiser::createJsonDeserialiser`) are only called by tests, not by engine code, so they need no stub. The platform hooks are called from `window.cpp`, `input.cpp` and `renderer.cpp`, so they do.

### How the existing platform stubs are wired

- `test/support/src/platform_stubs.cpp` defines the three platform hooks, each returning `nullptr`.
- `test/support/CMakeLists.txt` builds it as the OBJECT library `${ENGINE_TEST_PLATFORM_STUBS_TARGET}` (`engine_test_platform_stubs`), but only when `CPPENGINE_BUILD_TEST_STUBS` is ON.
- `cppengine/CMakeLists.txt` chooses what tests link:

  ```cmake
  if(CPPENGINE_BUILD_TEST_STUBS)
      set(ENGINE_TEST_PLATFORM_TARGET ${ENGINE_TEST_PLATFORM_STUBS_TARGET})
  else()
      set(ENGINE_TEST_PLATFORM_TARGET ${ENGINE_PLATFORM_INTEGRATION_TARGET})
  endif()
  ```

  With stubs OFF, the real platform integration is built for the tests even when the runtime is OFF. Configuring fails early with a clear message if that integration is disabled.

- Test suites only ever link `${ENGINE_TEST_PLATFORM_TARGET}`, so switching between stubs and real code needs no change in any suite.

### Adding stubs for a new integration

When a new integration adds hooks that **engine code calls**, give it a matching stub/real switch:

1. **Write the stubs** in `test/support/src/<area>_stubs.cpp`, e.g. `test/support/src/audio_stubs.cpp`. Keep the definitions minimal: return `nullptr` or a trivial fake. If a test needs behaviour, write a small fake context class in the same file instead of `nullptr`.

   ```cpp
   #include "engine.hpp"

   namespace cppengine {
       ObjectHandle<AudioContext> Audio::createContext() {
           return nullptr;
       }
   }
   ```

2. **Name the targets** next to the existing ones in `cppengine/CMakeLists.txt`:

   ```cmake
   set(ENGINE_TEST_AUDIO_STUBS_TARGET engine_test_audio_stubs)

   if(CPPENGINE_BUILD_TEST_STUBS)
       set(ENGINE_TEST_AUDIO_TARGET ${ENGINE_TEST_AUDIO_STUBS_TARGET})
   else()
       set(ENGINE_TEST_AUDIO_TARGET ${ENGINE_AUDIO_INTEGRATION_TARGET})
   endif()
   ```

   Use the shared `CPPENGINE_BUILD_TEST_STUBS` switch unless you need to mix stubbed and real integrations in one build. If you do, add a dedicated option such as `CPPENGINE_BUILD_TEST_AUDIO_STUBS`.

3. **Build the stub target** in `test/support/CMakeLists.txt`, inside `if(CPPENGINE_BUILD_TEST_STUBS)`:

   ```cmake
   add_library(${ENGINE_TEST_AUDIO_STUBS_TARGET} OBJECT
       ${CMAKE_CURRENT_SOURCE_DIR}/src/audio_stubs.cpp
   )
   target_link_libraries(${ENGINE_TEST_AUDIO_STUBS_TARGET} PUBLIC ${ENGINE_TARGET})
   ```

   Keep each integration's stubs in their **own** target and file, so one integration can later be swapped to its real implementation without touching the others.

4. **Make the real integration available when stubs are OFF.** In the `else()` branch of `if(CPPENGINE_BUILD_RUNTIME)` in `cppengine/CMakeLists.txt`:

   ```cmake
   if(CPPENGINE_ANY_TESTS AND NOT CPPENGINE_BUILD_TEST_STUBS)
       add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/audio_integration/")
   endif()
   ```

   Then add a matching availability check like the existing platform one:

   ```cmake
   if(CPPENGINE_ANY_TESTS AND NOT CPPENGINE_BUILD_TEST_STUBS AND NOT TARGET ${ENGINE_TEST_AUDIO_TARGET})
       message(FATAL_ERROR "CPPENGINE_BUILD_TEST_STUBS is OFF but no audio integration (${ENGINE_TEST_AUDIO_TARGET}) is available for the tests")
   endif()
   ```

5. **Link `${ENGINE_TEST_AUDIO_TARGET}`** in **every** test suite's `target_link_libraries`: `test/engine`, `test/rapidjson_integration`, and any others. Every suite links all engine objects, so every suite needs every hook that engine code calls.

6. **Add the integration's own test suite** (section 3) for tests that exercise the real implementation. That suite links `${ENGINE_AUDIO_INTEGRATION_TARGET}` directly for the code under test. It still links the other hook providers (`${ENGINE_TEST_PLATFORM_TARGET}`, …) for the remaining hooks.

> **Don't link a stub and the real implementation of the same hook into one executable.** Both define the same symbols, so the link fails with "multiple definition" errors. The `ENGINE_TEST_<AREA>_TARGET` variables exist to guarantee exactly one provider per hook. An integration suite that links the real integration directly must therefore **not** also link that integration's `ENGINE_TEST_<AREA>_TARGET` while stubs are ON. Either leave that variable out of the suite or require stubs OFF for the suite.

### Hooks that only tests call

If a new hook is only ever called by test code (like `Serialiser::createJsonSerialiser` and `Deserialiser::createJsonDeserialiser`), no stub is needed. The engine suite simply doesn't test it, and the integration's own suite links the real integration.
