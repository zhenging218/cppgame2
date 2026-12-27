# How to test

All engine test suites live under `cppengine/test/`. Each suite is its own executable, has its own CMake option, and is registered with CTest one Catch2 test case at a time.

To add the integration module itself (not its tests), see [`integrating.md`](integrating.md).

Placeholders used below:

| Placeholder | Meaning |
|---|---|
| `<name>` / `<NAME>` | An integration module's name, e.g. folder `<name>_integration/`, option `CPPENGINE_BUILD_<NAME>_TESTS` |
| `<AREA>` / `<area>` | The engine area whose hooks an integration implements, e.g. `ENGINE_<AREA>_INTEGRATION_TARGET` |
| `<Area>` | The engine class that owns that area's hook, e.g. `<Area>::createContext()` |

```
cppengine/
  howtotest.md                ← this file
  integrating.md              ← adding integration modules
  test/
    CMakeLists.txt            ← adds shared pieces + each enabled suite
    catch2/                   ← Catch2 v3 (amalgamated) + extras/Catch.cmake (catch_discover_tests)
    include/test.hpp          ← common test header (includes Catch2)
    support/                  ← shared test support targets
      CMakeLists.txt
      src/<area>_stubs.cpp    ← stand-ins for one area's integration hooks (one file per area)
    engine/                   ← core engine suite (cppengine_test)
    <name>_integration/       ← one suite per integration (<name>_integration_test)
```

---

## 1. Running tests

### Options

| Option | Default | Effect |
|---|---|---|
| `CPPENGINE_BUILD_RUNTIME` | ON | Builds every integration, the combined `cppengine` library and the game. Turn it OFF for test-only builds. |
| `CPPENGINE_BUILD_TESTS` | ON | Core engine suite (`test/engine`). Links the engine only. |
| `CPPENGINE_BUILD_<NAME>_TESTS` | OFF | One per integration suite (`test/<name>_integration`). Builds that integration even when the runtime is OFF. |
| `CPPENGINE_BUILD_TEST_STUBS` | ON | Tests link the stubs in `test/support/`. OFF links the real integrations instead. |

See `cppengine/CMakeLists.txt` for the integration suite options that currently exist.

### Command line (from the repository root)

Core engine tests only (no integrations are fetched or built):

```bash
cmake -S . -B build-tests -DCPPENGINE_BUILD_RUNTIME=OFF
cmake --build build-tests
ctest --test-dir build-tests --output-on-failure
```

Core engine and one integration's tests:

```bash
cmake -S . -B build-tests -DCPPENGINE_BUILD_RUNTIME=OFF -DCPPENGINE_BUILD_<NAME>_TESTS=ON
```

One integration's tests only:

```bash
cmake -S . -B build-<name> -DCPPENGINE_BUILD_RUNTIME=OFF -DCPPENGINE_BUILD_TESTS=OFF -DCPPENGINE_BUILD_<NAME>_TESTS=ON
```

Useful extras:

- `ctest --test-dir <build> -R "<name>: "` runs only one suite (every test name is prefixed with its suite).
- `ctest --test-dir <build> -V` also prints each test's Catch2 output.
- To run an executable directly, use for example `<build>/cppengine/test/engine/cppengine_test`. It accepts Catch2 options such as `--list-tests`, `--success`, or a test-case name.

### CLion

1. Go to **Settings → Build, Execution, Deployment → CMake** and add a profile per build type. Put the options above in **CMake options**.
2. Run **Tools → CMake → Reset Cache and Reload Project** after changing options.
3. Pick the profile and a test target (`cppengine_test`, `<name>_integration_test`, …) and run it. Alternatively, add a **CTest Application** run configuration with **All CTest targets** to run every suite the profile builds.
4. If a right-click "Run all" configuration fails without a reason, open **Run → Edit Configurations** and check that its **Target** is set. CLion leaves it blank if the configuration was created while the profile didn't build that target.

---

## 2. Adding tests to an existing suite

1. Create the source file in the suite's `src/` folder, e.g. `test/engine/src/<feature>_test.cpp`:

   ```cpp
   #include "test.hpp"
   #include "<engine area>/<header>.hpp"   // whatever engine headers you need

   SCENARIO("<behaviour being tested>") {
       GIVEN("<initial state>") {
           // ...
           THEN("<expected outcome>") {
               REQUIRE(/* ... */);
           }
       }
   }
   ```

2. Add the file to the suite's `add_executable(...)` list in its `CMakeLists.txt` (e.g. `test/engine/CMakeLists.txt`).
3. Rebuild. You don't need to reconfigure CMake when you only add or rename test cases: `catch_discover_tests` lists the cases after each build.

Rules for the **core engine suite** (`test/engine`):

- Only include engine headers (`engine/include/...`), never integration or third-party headers.
- Don't call code that needs a real integration. Stubs return `nullptr` or trivial fakes, so engine code that initialises an area and then uses its context would dereference null. Put such tests in the integration's own suite instead.

---

## 3. Adding a new integration test suite

The steps below add a suite for an integration `<name>_integration` that builds the target `${ENGINE_<AREA>_INTEGRATION_TARGET}`. Copy an existing integration suite under `test/` as the starting point.

### 3.1 Add an option (in `cppengine/CMakeLists.txt`)

```cmake
option(CPPENGINE_BUILD_<NAME>_TESTS "Build the <name> integration test suite (does not need the runtime)" OFF)
```

Then make the three existing places that care about test suites aware of it:

```cmake
# guard: the suite needs the integration enabled
if(CPPENGINE_BUILD_<NAME>_TESTS AND NOT ENGINE_<AREA>_INTEGRATION_<NAME>)
    message(FATAL_ERROR "CPPENGINE_BUILD_<NAME>_TESTS requires ENGINE_<AREA>_INTEGRATION_<NAME>")
endif()

# CPPENGINE_ANY_TESTS must include the new option
if(CPPENGINE_BUILD_TESTS OR <existing suite options...> OR CPPENGINE_BUILD_<NAME>_TESTS)
    set(CPPENGINE_ANY_TESTS ON)
endif()

# in the `else()` branch of `if(CPPENGINE_BUILD_RUNTIME)`: build the integration on its own for its tests
if(CPPENGINE_BUILD_<NAME>_TESTS)
    add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/<name>_integration/")
endif()
```

### 3.2 Register the suite (in `cppengine/test/CMakeLists.txt`)

```cmake
if(CPPENGINE_BUILD_<NAME>_TESTS)
    add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/<name>_integration)
endif()
```

### 3.3 Create the suite (`cppengine/test/<name>_integration/CMakeLists.txt`)

```cmake
cmake_minimum_required(VERSION 3.24)

set(<NAME>_TEST_TARGET_NAME <name>_integration_test)

add_executable(${<NAME>_TEST_TARGET_NAME}
    ${CMAKE_CURRENT_SOURCE_DIR}/src/<name>_test.cpp
)
target_compile_definitions(${<NAME>_TEST_TARGET_NAME} PRIVATE CPPENGINE_TEST=1)
# object libraries only contribute their objects when linked directly,
# so list the engine and the integration under test explicitly
target_link_libraries(${<NAME>_TEST_TARGET_NAME} PRIVATE
    ${ENGINE_TARGET}
    ${ENGINE_<AREA>_INTEGRATION_TARGET}          # the integration under test
    <one hook provider per other stubbed area>   # ${ENGINE_TEST_<OTHER_AREA>_TARGET}, see section 4
    ${ENGINE_TEST_SUPPORT_TARGET})               # Catch2 + test.hpp

# one CTest test per Catch2 test case
catch_discover_tests(${<NAME>_TEST_TARGET_NAME} TEST_PREFIX "<name>: ")
```

Put the test sources in `cppengine/test/<name>_integration/src/`, following section 2. Tests should exercise the integration through the engine API, such as the engine's interfaces and hook functions, not through the integration's own headers.

Checklist:

- [ ] Each test executable links `${ENGINE_TARGET}` **directly**. It's an OBJECT library, and object files are not passed on through other targets.
- [ ] It links exactly one provider for **every** hook that engine code calls: the integration under test for its own area, and `${ENGINE_TEST_<OTHER_AREA>_TARGET}` for every other area. Otherwise it fails to link.
- [ ] It uses a unique `TEST_PREFIX` so suites can be told apart and filtered with `ctest -R`.
- [ ] The integration under test keeps its own headers, precompiled header and third-party dependencies **PRIVATE**, with only `${ENGINE_TARGET}` PUBLIC (see [`integrating.md`](integrating.md#2-rules-for-not-leaking)). Linking an integration must never expose its third-party headers to the suite.

---

## 4. Integration hooks and stubs

### How the engine talks to integrations

The engine **declares** factory hooks and integrations **define** them at link time:

| | Where |
|---|---|
| Interface (e.g. `<Area>Context`) | `engine/include/<area>/...`, engine types only |
| Hook declaration (e.g. `static ObjectHandle<<Area>Context> <Area>::createContext();`) | `engine/include/<area>/...` |
| Real hook definition | `<name>_integration/src/...` |
| Stub hook definition | `test/support/src/<area>_stubs.cpp` |

Because `engine` is an OBJECT library, every engine `.cpp` is linked into each test executable. So:

- **Engine code calls the hook** (for example, an engine `initialise()` calls `<Area>::createContext()`): every test executable needs a definition, either the stub or the real integration. The area **needs a stub**.
- **Only external code calls the hook** (the game, other modules or tests, never engine `.cpp` files): test executables that don't call it link fine without a definition. **No stub is needed.** The integration's own suite links the real integration.

To check, search `engine/src` for calls to the hook.

### How stubs are wired

For each stubbed area:

- `test/support/src/<area>_stubs.cpp` defines that area's hooks with minimal behaviour.
- `test/support/CMakeLists.txt` builds it as the OBJECT library `${ENGINE_TEST_<AREA>_STUBS_TARGET}`, but only when `CPPENGINE_BUILD_TEST_STUBS` is ON.
- `cppengine/CMakeLists.txt` chooses what tests link for that area:

  ```cmake
  if(CPPENGINE_BUILD_TEST_STUBS)
      set(ENGINE_TEST_<AREA>_TARGET ${ENGINE_TEST_<AREA>_STUBS_TARGET})
  else()
      set(ENGINE_TEST_<AREA>_TARGET ${ENGINE_<AREA>_INTEGRATION_TARGET})
  endif()
  ```

  With stubs OFF, the real integration is built for the tests even when the runtime is OFF. Configuring fails early with a clear message if that integration is disabled.

- Test suites only ever link `${ENGINE_TEST_<AREA>_TARGET}`, so switching between stubs and real code needs no change in any suite.

### Adding stubs for a new integration

When a new integration adds hooks that **engine code calls**, give its area a matching stub/real switch:

1. **Write the stubs** in `test/support/src/<area>_stubs.cpp`. Keep the definitions minimal: return `nullptr` or a trivial fake. If a test needs behaviour, write a small fake context class in the same file instead of `nullptr`.

   ```cpp
   #include "cppengine.hpp"

   namespace cppengine {
       ObjectHandle<<Area>Context> <Area>::createContext() {
           return nullptr;
       }
   }
   ```

2. **Name the targets** next to the existing ones in `cppengine/CMakeLists.txt`:

   ```cmake
   set(ENGINE_TEST_<AREA>_STUBS_TARGET engine_test_<area>_stubs)

   if(CPPENGINE_BUILD_TEST_STUBS)
       set(ENGINE_TEST_<AREA>_TARGET ${ENGINE_TEST_<AREA>_STUBS_TARGET})
   else()
       set(ENGINE_TEST_<AREA>_TARGET ${ENGINE_<AREA>_INTEGRATION_TARGET})
   endif()
   ```

   Use the shared `CPPENGINE_BUILD_TEST_STUBS` switch unless you need to mix stubbed and real integrations in one build. If you do, add a dedicated option such as `CPPENGINE_BUILD_TEST_<AREA>_STUBS`.

3. **Build the stub target** in `test/support/CMakeLists.txt`, inside `if(CPPENGINE_BUILD_TEST_STUBS)`:

   ```cmake
   add_library(${ENGINE_TEST_<AREA>_STUBS_TARGET} OBJECT
       ${CMAKE_CURRENT_SOURCE_DIR}/src/<area>_stubs.cpp
   )
   target_link_libraries(${ENGINE_TEST_<AREA>_STUBS_TARGET} PUBLIC ${ENGINE_TARGET})
   ```

   Keep each area's stubs in their **own** target and file, so one area can later be swapped to its real implementation without touching the others.

4. **Make the real integration available when stubs are OFF.** In the `else()` branch of `if(CPPENGINE_BUILD_RUNTIME)` in `cppengine/CMakeLists.txt`:

   ```cmake
   if(CPPENGINE_ANY_TESTS AND NOT CPPENGINE_BUILD_TEST_STUBS)
       add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/<name>_integration/")
   endif()
   ```

   Then add an availability check:

   ```cmake
   if(CPPENGINE_ANY_TESTS AND NOT CPPENGINE_BUILD_TEST_STUBS AND NOT TARGET ${ENGINE_TEST_<AREA>_TARGET})
       message(FATAL_ERROR "CPPENGINE_BUILD_TEST_STUBS is OFF but no <area> integration (${ENGINE_TEST_<AREA>_TARGET}) is available for the tests")
   endif()
   ```

5. **Link `${ENGINE_TEST_<AREA>_TARGET}`** in **every** test suite's `target_link_libraries`: `test/engine` and every integration suite. Every suite links all engine objects, so every suite needs every hook that engine code calls.

6. **Add the integration's own test suite** (section 3) for tests that exercise the real implementation.

> **Don't link a stub and the real implementation of the same hook into one executable.** Both define the same symbols, so the link fails with "multiple definition" errors. The `ENGINE_TEST_<AREA>_TARGET` variables exist to guarantee exactly one provider per hook. An integration suite that links its real integration directly must therefore **not** also link `${ENGINE_TEST_<AREA>_TARGET}` for that same area while stubs are ON. Either leave that variable out of the suite or require stubs OFF for the suite.
