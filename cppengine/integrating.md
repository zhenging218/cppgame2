# Adding integration modules

This guide explains how to add a new integration module to `cppengine` without leaking third-party code into the engine, other integrations, tests or the game. Integrations wrap third-party libraries such as GLFW/GLAD or rapidjson behind engine interfaces.

Testing is covered separately in [`howtotest.md`](howtotest.md). This file links to the relevant sections instead of repeating them.

```
cppengine/
  CMakeLists.txt            ← options, integration selection, combined `cppengine` library
  integrating.md            ← this file
  howtotest.md              ← running and adding tests
  engine/                   ← core engine: no third-party code, ever
  glfw_glad_integration/    ← platform integration (target: platform)
  rapidjson_integration/    ← JSON introspection integration (target: introspection)
  test/                     ← all test suites, see howtotest.md
```

---

## 1. How the engine and integrations fit together

- **The engine declares, integrations define.** The engine owns the interfaces, such as `WindowContext`, `RendererContext` and `Serialiser`, and declares static factory hooks that return them, for example `Window::createContext()` and `Serialiser::createJsonSerialiser()`. An integration implements the interfaces with a third-party library and **defines** those hooks in its own `.cpp` files. The linker joins them.
- **The engine never includes an integration.** Nothing under `engine/` may include integration or third-party headers. The core engine has to build and be tested on its own: see [Running tests](howtotest.md#1-running-tests).
- **Everyone else uses the engine API only.** The game, tests and other modules talk to an integration only through engine types. They never see the integration's headers or its third-party headers.
- **Every module is an OBJECT library.** The combined `cppengine` STATIC library links `engine` publicly and each integration privately. The game links only `cppengine`.

```
game ──► cppengine (STATIC) ──PUBLIC──► engine (OBJECT)            ← the only API anyone sees
                            ──PRIVATE─► platform (OBJECT) ──PRIVATE─► glad, glfw
                            ──PRIVATE─► introspection (OBJECT) ─PRIVATE─► rapidjson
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

   `PRIVATE` libraries of an OBJECT or STATIC library still reach the final link as **link-only** dependencies. The game's executable still links GLFW, GLAD and so on, but it never gets their include paths or flags.

2. **Never use directory-wide commands.** `include_directories`, `link_libraries`, `add_compile_definitions` and `add_compile_options` ignore scopes, as do edits to `CMAKE_CXX_FLAGS` and similar variables. They affect every target in the folder and its subfolders.

3. **Keep third-party types out of every header someone else includes.** `PRIVATE` controls compiler flags, not `#include` lines. Integration headers (`<module>/include/*.hpp`) may include third-party headers **only** because nothing outside the integration includes them. If outside code needs something, add an engine interface for it in `engine/include` and implement it in the integration.

4. **Keep the engine's public headers clean.** `engine` exposes `engine.hpp` publicly as its precompiled header, so anything it includes reaches every module, test and the game. No third-party include may ever be added there or anywhere else under `engine/`.

5. **Don't reuse another module's precompiled header.** `target_precompile_headers(X REUSE_FROM <integration>)` brings in that integration's precompiled header and the third-party headers it covers.

6. **Define each third-party target once.** For example, `rapidjson` is defined by `rapidjson_integration`. Never fetch the same library again or redefine its target in another module. CMake fails on duplicate target names, and two copies can disagree on versions.

7. **Link third-party targets deliberately.** A module that genuinely needs a third-party header links that third-party target itself, `PRIVATE`. It never gets the headers indirectly through another integration.

8. **The combined library keeps integrations `PRIVATE`.** In `cppengine/CMakeLists.txt`:

   ```cmake
   target_link_libraries(${PROJECT_NAME}
       PUBLIC ${ENGINE_TARGET}
       PRIVATE ${ENGINE_PLATFORM_INTEGRATION_TARGET} ${ENGINE_JSON_INTROSPECTION_INTEGRATION_TARGET})
   ```

---

## 3. Adding a new integration, step by step

The example below adds a hypothetical audio integration, `miniaudio_integration`, that provides `AudioContext` through `Audio::createContext()`.

### 3.1 Add the engine side (in `engine/`)

1. Declare the interface in `engine/include/audio/audio_context.hpp`. It must use **engine types only**:

   ```cpp
   namespace cppengine {
       class AudioContext {
       public:
           virtual ~AudioContext() = default;
           virtual void play(/* engine types only */) = 0;
       };
   }
   ```

2. Declare the factory hook on the engine class that owns the context, following `Window`, `Input` and `Renderer`:

   ```cpp
   class Audio {
       static ObjectHandle<AudioContext> createContext();   // defined by an integration
       // ...
   };
   ```

3. Implement everything that isn't third-party in `engine/src/...`, add the sources to `engine/CMakeLists.txt`, and include the new headers from the area's umbrella header (for example `engine/include/audio/audio.hpp`, included by `engine.hpp`).

> If engine code **calls** the new hook (as `Window::initialise()` calls `Window::createContext()`), every test executable now needs a definition for it. Add a stub at the same time: see [Integration hooks and stubs](howtotest.md#4-integration-hooks-and-stubs). If only external code calls the hook (as with `Serialiser::createJsonSerialiser`), no stub is needed.

### 3.2 Create the integration folder

```
cppengine/miniaudio_integration/
  CMakeLists.txt
  include/
    miniaudio_integration.hpp      ← precompiled header (PRIVATE); may include third-party headers
    miniaudio_audio_context.hpp    ← implementation class; only included by this module's .cpp files
  src/
    miniaudio_audio_context.cpp
    miniaudio_audio.cpp            ← defines Audio::createContext()
```

The hook definition follows the existing pattern, as in `glfw_glad_integration/src/glfw_window.cpp`:

```cpp
#include "engine.hpp"
#include "miniaudio_integration.hpp"

namespace cppengine {
    ObjectHandle<AudioContext> Audio::createContext() {
        return createHandle<MiniaudioAudioContext>();
    }
}
```

### 3.3 Write the integration's `CMakeLists.txt`

Use `rapidjson_integration/CMakeLists.txt` as the reference:

```cmake
cmake_minimum_required(VERSION 3.24)

if(ENGINE_AUDIO_INTEGRATION_MINIAUDIO)

message(STATUS "miniaudio integration library selected")

# ─── third-party (defined once, here) ───────────────────────────────────────
include(FetchContent)
FetchContent_Declare(
        miniaudio
        GIT_REPOSITORY https://github.com/mackron/miniaudio.git
        GIT_TAG        <pinned tag or commit>       # pin it; don't track a moving branch
)
FetchContent_MakeAvailable(miniaudio)
# if the dependency has no CMake target of its own, wrap it in one:
# add_library(miniaudio INTERFACE)
# target_include_directories(miniaudio INTERFACE ${miniaudio_SOURCE_DIR})

# ─── integration ────────────────────────────────────────────────────────────
set(INTEGRATION_SRC_DIR ${CMAKE_CURRENT_SOURCE_DIR}/src)
set(INTEGRATION_INC_DIR ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_library(${ENGINE_AUDIO_INTEGRATION_TARGET} OBJECT
    ${INTEGRATION_SRC_DIR}/miniaudio_audio_context.cpp
    ${INTEGRATION_SRC_DIR}/miniaudio_audio.cpp
)

# Integration headers, the precompiled header and the third-party library are implementation
# details: keep them PRIVATE. Only the engine API is PUBLIC.
target_include_directories(${ENGINE_AUDIO_INTEGRATION_TARGET} PRIVATE ${INTEGRATION_INC_DIR})
target_precompile_headers(${ENGINE_AUDIO_INTEGRATION_TARGET} PRIVATE ${INTEGRATION_INC_DIR}/miniaudio_integration.hpp)
target_link_libraries(${ENGINE_AUDIO_INTEGRATION_TARGET}
    PUBLIC ${ENGINE_TARGET}
    PRIVATE miniaudio)
add_dependencies(${ENGINE_AUDIO_INTEGRATION_TARGET} ${ENGINE_TARGET})

set_property(GLOBAL PROPERTY ENGINE_AUDIO_INTEGRATION_LINKED 1)

endif()
```

### 3.4 Register it in `cppengine/CMakeLists.txt`

1. **Add an option and a target name** next to the existing ones:

   ```cmake
   option(ENGINE_AUDIO_INTEGRATION_MINIAUDIO "Use miniaudio integration" ON)
   set(ENGINE_AUDIO_INTEGRATION_TARGET audio)
   ```

2. **Add it to the runtime**, inside `if(CPPENGINE_BUILD_RUNTIME)`:

   ```cmake
   add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/miniaudio_integration/")
   ```

3. **Include it in the essential-libraries check** if the game can't run without it:

   ```cmake
   get_property(AUDIO_LINKED GLOBAL PROPERTY ENGINE_AUDIO_INTEGRATION_LINKED)
   if(NOT PLATFORM_LINKED OR NOT INTEGRATION_LINKED OR NOT AUDIO_LINKED)
       # ...
   ```

4. **Add it to the combined library as `PRIVATE`.** Object files only end up in a target that links their OBJECT library directly. If you skip this, the library still builds but the game fails to link with undefined symbols:

   ```cmake
   target_link_libraries(${PROJECT_NAME}
       PUBLIC ${ENGINE_TARGET}
       PRIVATE ${ENGINE_PLATFORM_INTEGRATION_TARGET} ${ENGINE_JSON_INTROSPECTION_INTEGRATION_TARGET} ${ENGINE_AUDIO_INTEGRATION_TARGET})
   add_dependencies(${PROJECT_NAME} ... ${ENGINE_AUDIO_INTEGRATION_TARGET})
   ```

### 3.5 Tests

- **The integration's own test suite** has a separate option and folder under `test/`, and builds without the runtime. See [Adding a new integration test suite](howtotest.md#3-adding-a-new-integration-test-suite).
- **Stubs**, if engine code calls the new hook, give you the stub/real switch for every suite. See [Adding stubs for a new integration](howtotest.md#adding-stubs-for-a-new-integration).

---

## 4. A module that depends on another integration

Suppose a new module needs JSON, for example a scene loader that serialises scenes with rapidjson.

- **Preferred: use the engine API.** Call `Serialiser::createJsonSerialiser` / `Deserialiser::createJsonDeserialiser` and depend only on `${ENGINE_TARGET}`. The rapidjson integration provides the implementation when the combined library is linked.
- **If it really needs rapidjson headers**, link the `rapidjson` target itself, `PRIVATE`, and keep those includes in its own `.cpp` files and private headers. Linking `introspection` does **not** give you rapidjson's headers, by design (rule 7).
- **Guard it on the integration it depends on**, because the `rapidjson` target only exists when `ENGINE_JSON_INTEGRATION_RAPIDJSON` is ON:

  ```cmake
  if(NOT ENGINE_JSON_INTEGRATION_RAPIDJSON)
      message(FATAL_ERROR "scene_json_integration requires ENGINE_JSON_INTEGRATION_RAPIDJSON")
  endif()
  ```

  In `cppengine/CMakeLists.txt`, add it **after** the integration it depends on.
- **Don't fetch or define rapidjson again** (rule 6).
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
3. **No third-party headers in consumers' precompiled headers.** `build/<path>/CMakeFiles/<target>.dir/cmake_pch.hxx` for the game and the tests should include only `engine.hpp`, plus the target's own precompiled header.
4. **The game links**, which proves the integration's objects are in the combined library (section 3.4, step 4).

### Common mistakes

| Symptom | Cause |
|---|---|
| Game fails to link with undefined `Audio::createContext()` | Integration not linked into the combined `cppengine` library |
| `multiple definition of Audio::createContext()` in a test | A test links both the stub target and the real integration (see [stubs](howtotest.md#adding-stubs-for-a-new-integration)) |
| Every test executable fails to link after adding a hook | Engine code calls the new hook but no stub exists (see [stubs](howtotest.md#adding-stubs-for-a-new-integration)) |
| `add_library cannot create target "rapidjson" because another target with the same name already exists` | A third-party library is fetched or defined twice |
| Consumer can `#include` a third-party header it never asked for | A `PUBLIC`/`INTERFACE` scope, a directory-wide command, or a third-party include in a header consumers include |
| Engine-only build starts fetching a third-party library | Something under `engine/` or the shared test support depends on an integration |
