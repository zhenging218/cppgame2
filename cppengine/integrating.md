# Adding integration modules

This guide explains how to add a new integration module to `cppengine` without leaking third-party code into the engine, other integrations, tests or the game. Integrations wrap third-party libraries behind engine interfaces.

Testing is covered separately in [`howtotest.md`](howtotest.md). This file links to the relevant sections instead of repeating them.

Placeholders used below:

| Placeholder | Meaning |
|---|---|
| `<name>` / `<NAME>` | The integration module's name, e.g. folder `<name>_integration/`, option `ENGINE_<AREA>_INTEGRATION_<NAME>` |
| `<AREA>` / `<area>` | The engine area the integration implements, e.g. target variable `ENGINE_<AREA>_INTEGRATION_TARGET` |
| `<Area>` | The engine class that owns that area's hook, e.g. `<Area>::createContext()` |
| `<thirdparty>` | The third-party library the integration wraps, and its CMake target |

```
cppengine/
  CMakeLists.txt            ← options, integration selection, combined `cppengine` library
  integrating.md            ← this file
  howtotest.md              ← running and adding tests
  engine/                   ← core engine: no third-party code, ever
  <name>_integration/       ← one folder per integration (one OBJECT target each)
  test/                     ← all test suites, see howtotest.md
```

---

## 1. How the engine and integrations fit together

- **The engine declares, integrations define.** The engine owns the interfaces (e.g. `<Area>Context`) and declares static factory hooks that return them (e.g. `<Area>::createContext()`). An integration implements the interfaces with a third-party library and **defines** those hooks in its own `.cpp` files. The linker joins them.
- **The engine never includes an integration.** Nothing under `engine/` may include integration or third-party headers. The core engine has to build and be tested on its own: see [Running tests](howtotest.md#1-running-tests).
- **Everyone else uses the engine API only.** The game, tests and other modules talk to an integration only through engine types. They never see the integration's headers or its third-party headers.
- **Every module is an OBJECT library.** The combined `cppengine` STATIC library links `engine` publicly and each integration privately. The game links only `cppengine`.

```
game ──► cppengine (STATIC) ──PUBLIC──► engine (OBJECT)                         ← the only API anyone sees
                            ──PRIVATE─► <name>_integration (OBJECT) ──PRIVATE─► <thirdparty>
                            ──PRIVATE─► <other>_integration (OBJECT) ─PRIVATE─► <other thirdparty>
```

---

## 2. Rules for not leaking

`PRIVATE` stops CMake from passing a target's usage requirements on to its dependents. Follow **all** of these rules, because each one closes a different leak:

1. **Scope every `target_*` call.** In an integration's `CMakeLists.txt`:

   | Command | Scope |
   |---|---|
   | `target_link_libraries(... ${ENGINE_TARGET})` | `PUBLIC`. The engine API is the only thing the integration exposes. |
   | `target_link_libraries(...)` for third-party targets | `PRIVATE` |
   | `target_include_directories(...)` for the integration's own `include/` | `PRIVATE` |
   | `target_precompile_headers(...)` | `PRIVATE` |
   | `target_compile_definitions` / `target_compile_options` / `target_link_options` | `PRIVATE` |

   `PRIVATE` libraries of an OBJECT or STATIC library still reach the final link as **link-only** dependencies. The game's executable still links the third-party libraries, but it never gets their include paths or flags.

2. **Never use directory-wide commands.** `include_directories`, `link_libraries`, `add_compile_definitions` and `add_compile_options` ignore scopes, as do edits to `CMAKE_CXX_FLAGS` and similar variables. They affect every target in the folder and its subfolders.

3. **Keep third-party types out of every header someone else includes.** `PRIVATE` controls compiler flags, not `#include` lines. Integration headers (`<name>_integration/include/*.hpp`) may include third-party headers **only** because nothing outside the integration includes them. If outside code needs something, add an engine interface for it in `engine/include` and implement it in the integration.

4. **Keep the engine's public headers clean.** `engine` exposes `cppengine.hpp` publicly as its precompiled header, so anything it includes reaches every module, test and the game. No third-party include may ever be added there or anywhere else under `engine/`.

5. **Don't reuse another module's precompiled header.** `target_precompile_headers(X REUSE_FROM <integration target>)` brings in that integration's precompiled header and the third-party headers it covers.

6. **Define each third-party target once.** Only the integration that owns a third-party library fetches it and defines its target. Never fetch the same library again or redefine its target in another module. CMake fails on duplicate target names, and two copies can disagree on versions.

7. **Link third-party targets deliberately.** A module that genuinely needs a third-party header links that third-party target itself, `PRIVATE`. It never gets the headers indirectly through another integration.

8. **The combined library keeps integrations `PRIVATE`.** In `cppengine/CMakeLists.txt`:

   ```cmake
   target_link_libraries(${PROJECT_NAME}
       PUBLIC ${ENGINE_TARGET}
       PRIVATE <every integration target>)
   ```

---

## 3. Adding a new integration, step by step

### 3.1 Add the engine side (in `engine/`)

1. Declare the interface in `engine/include/<area>/<area>_context.hpp`. It must use **engine types only**:

   ```cpp
   namespace cppengine {
       class <Area>Context {
       public:
           virtual ~<Area>Context() = default;
           // pure virtual operations, engine types only
       };
   }
   ```

2. Declare the factory hook on the engine class that owns the context:

   ```cpp
   class <Area> {
       static ObjectHandle<<Area>Context> createContext();   // defined by an integration
       // ...
   };
   ```

3. Implement everything that isn't third-party in `engine/src/<area>/...`, add the sources to `engine/CMakeLists.txt`, and include the new headers from the area's umbrella header (e.g. `engine/include/<area>/<area>.hpp`, included by `cppengine.hpp`).

> If engine code **calls** the new hook (e.g. an engine `initialise()` calls `<Area>::createContext()`), every test executable now needs a definition for it. Add a stub at the same time: see [Integration hooks and stubs](howtotest.md#4-integration-hooks-and-stubs). If only external code calls the hook, no stub is needed.

### 3.2 Create the integration folder

```
cppengine/<name>_integration/
  CMakeLists.txt
  include/
    <name>_integration.hpp         ← precompiled header (PRIVATE); may include third-party headers
    <name>_<area>_context.hpp      ← implementation class; only included by this module's .cpp files
  src/
    <name>_<area>_context.cpp
    <name>_<area>.cpp              ← defines <Area>::createContext()
```

The hook definition:

```cpp
#include "cppengine.hpp"
#include "<name>_integration.hpp"

namespace cppengine {
    ObjectHandle<<Area>Context> <Area>::createContext() {
        return createHandle<<Name><Area>Context>();
    }
}
```

### 3.3 Write the integration's `CMakeLists.txt`

```cmake
cmake_minimum_required(VERSION 3.24)

if(ENGINE_<AREA>_INTEGRATION_<NAME>)

message(STATUS "<name> integration library selected")

# ─── third-party (defined once, here) ───────────────────────────────────────
include(FetchContent)
FetchContent_Declare(
        <thirdparty>
        GIT_REPOSITORY <repository url>
        GIT_TAG        <pinned tag or commit>       # pin it; don't track a moving branch
)
FetchContent_MakeAvailable(<thirdparty>)
# if the dependency has no CMake target of its own, wrap it in one:
# add_library(<thirdparty> INTERFACE)
# target_include_directories(<thirdparty> INTERFACE ${<thirdparty>_SOURCE_DIR}/include)

# ─── integration ────────────────────────────────────────────────────────────
set(INTEGRATION_SRC_DIR ${CMAKE_CURRENT_SOURCE_DIR}/src)
set(INTEGRATION_INC_DIR ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_library(${ENGINE_<AREA>_INTEGRATION_TARGET} OBJECT
    ${INTEGRATION_SRC_DIR}/<name>_<area>_context.cpp
    ${INTEGRATION_SRC_DIR}/<name>_<area>.cpp
)

# Integration headers, the precompiled header and the third-party library are implementation
# details: keep them PRIVATE. Only the engine API is PUBLIC.
target_include_directories(${ENGINE_<AREA>_INTEGRATION_TARGET} PRIVATE ${INTEGRATION_INC_DIR})
target_precompile_headers(${ENGINE_<AREA>_INTEGRATION_TARGET} PRIVATE ${INTEGRATION_INC_DIR}/<name>_integration.hpp)
target_link_libraries(${ENGINE_<AREA>_INTEGRATION_TARGET}
    PUBLIC ${ENGINE_TARGET}
    PRIVATE <thirdparty>)
add_dependencies(${ENGINE_<AREA>_INTEGRATION_TARGET} ${ENGINE_TARGET})

set_property(GLOBAL PROPERTY ENGINE_<AREA>_INTEGRATION_LINKED 1)

endif()
```

### 3.4 Register it in `cppengine/CMakeLists.txt`

1. **Add an option and a target name** next to the existing ones:

   ```cmake
   option(ENGINE_<AREA>_INTEGRATION_<NAME> "Use <name> integration" ON)
   set(ENGINE_<AREA>_INTEGRATION_TARGET <area>)
   ```

2. **Add it to the runtime**, inside `if(CPPENGINE_BUILD_RUNTIME)`:

   ```cmake
   add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/<name>_integration/")
   ```

3. **Include it in the essential-libraries check** if the game can't run without it:

   ```cmake
   get_property(<AREA>_LINKED GLOBAL PROPERTY ENGINE_<AREA>_INTEGRATION_LINKED)
   if(NOT <existing checks...> OR NOT <AREA>_LINKED)
       # ...
   ```

4. **Add it to the combined library as `PRIVATE`.** Object files only end up in a target that links their OBJECT library directly. If you skip this, the library still builds but the game fails to link with undefined symbols:

   ```cmake
   target_link_libraries(${PROJECT_NAME}
       PUBLIC ${ENGINE_TARGET}
       PRIVATE <existing integration targets...> ${ENGINE_<AREA>_INTEGRATION_TARGET})
   add_dependencies(${PROJECT_NAME} ... ${ENGINE_<AREA>_INTEGRATION_TARGET})
   ```

### 3.5 Tests

- **The integration's own test suite** has a separate option and folder under `test/`, and builds without the runtime. See [Adding a new integration test suite](howtotest.md#3-adding-a-new-integration-test-suite).
- **Stubs**, if engine code calls the new hook, give you the stub/real switch for every suite. See [Adding stubs for a new integration](howtotest.md#adding-stubs-for-a-new-integration).

---

## 4. A module that depends on another integration

Suppose a new module needs functionality that an existing integration already provides with its third-party library.

- **Preferred: use the engine API.** Call the engine hooks or interfaces that the existing integration implements, and depend only on `${ENGINE_TARGET}`. The existing integration provides the implementation when the combined library is linked.
- **If it really needs the third-party headers**, link that `<thirdparty>` target itself, `PRIVATE`, and keep those includes in its own `.cpp` files and private headers. Linking the existing integration's target does **not** give you its third-party headers, by design (rule 7).
- **Guard it on the integration it depends on**, because the `<thirdparty>` target only exists when that integration is enabled:

  ```cmake
  if(NOT ENGINE_<OTHER_AREA>_INTEGRATION_<OTHER_NAME>)
      message(FATAL_ERROR "<name>_integration requires ENGINE_<OTHER_AREA>_INTEGRATION_<OTHER_NAME>")
  endif()
  ```

  In `cppengine/CMakeLists.txt`, add it **after** the integration it depends on.
- **Don't fetch or define the third-party library again** (rule 6).
- **Register it** like any other integration (section 3.4). For its tests, see [Adding a new integration test suite](howtotest.md#3-adding-a-new-integration-test-suite).

---

## 5. Checking for leaks

After adding or changing an integration, check that nothing leaked:

1. **The engine still builds and tests on its own** without fetching any third-party code. See [Running tests](howtotest.md#1-running-tests) for the engine-only configuration.
2. **No third-party include paths reach consumers.** Configure with `-DCMAKE_EXPORT_COMPILE_COMMANDS=ON` and check that the commands for consumer sources (game, other integrations, tests other than this integration's own) don't contain the third-party include folder:

   ```bash
   grep -o -- '-I[^ ]*' build/compile_commands.json | sort -u
   ```

   Alternatively, for a single target, check `build/<path>/CMakeFiles/<target>.dir/flags.make`.
3. **No third-party headers in consumers' precompiled headers.** `build/<path>/CMakeFiles/<target>.dir/cmake_pch.hxx` for the game and the tests should include only `cppengine.hpp`, plus the target's own precompiled header.
4. **The game links**, which proves the integration's objects are in the combined library (section 3.4, step 4).

### Common mistakes

| Symptom | Cause |
|---|---|
| Game fails to link with undefined `<Area>::createContext()` | Integration not linked into the combined `cppengine` library |
| `multiple definition of <Area>::createContext()` in a test | A test links both the stub target and the real integration (see [stubs](howtotest.md#adding-stubs-for-a-new-integration)) |
| Every test executable fails to link after adding a hook | Engine code calls the new hook but no stub exists (see [stubs](howtotest.md#adding-stubs-for-a-new-integration)) |
| `add_library cannot create target "<thirdparty>" because another target with the same name already exists` | A third-party library is fetched or defined twice |
| Consumer can `#include` a third-party header it never asked for | A `PUBLIC`/`INTERFACE` scope, a directory-wide command, or a third-party include in a header consumers include |
| Engine-only build starts fetching a third-party library | Something under `engine/` or the shared test support depends on an integration |
