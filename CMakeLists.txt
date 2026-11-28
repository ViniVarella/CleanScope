cmake_minimum_required(VERSION 3.24)

project(CleanScope VERSION 0.1.2 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Static MSVC runtime (as in the SDK samples: /MT). Avoids a VC++ redistributable dependency.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# ---------------------------------------------------------------------------
# Options (SPEC.md section 7)
# ---------------------------------------------------------------------------
if(WIN32)
    set(_cleanscope_plugin_default ON)
else()
    set(_cleanscope_plugin_default OFF)
endif()
option(CLEANSCOPE_BUILD_PLUGIN "Build CleanScope.asi (requires the Script Hook RDR2 SDK)" ${_cleanscope_plugin_default})
option(CLEANSCOPE_BUILD_TESTS "Build the policy tests (no SDK, no game)" ON)
option(CLEANSCOPE_DIAGNOSTICS "Diagnostic build: change-driven log next to the .asi (prototypes only)" ON)
option(CLEANSCOPE_ENABLE_EXPERIMENTAL_HUD "Experimental HUD effect backend (M2+, opt-in)" OFF)
set(SCRIPT_HOOK_RDR2_SDK "${CMAKE_CURRENT_SOURCE_DIR}/sdk" CACHE PATH
    "Root of the official Script Hook RDR2 SDK (contains inc/ and lib/)")

if(CLEANSCOPE_ENABLE_EXPERIMENTAL_HUD)
    message(FATAL_ERROR
        "CLEANSCOPE_ENABLE_EXPERIMENTAL_HUD=ON is not available: no effect backend exists before the "
        "M1 in-game detection gate is approved (SPEC.md section 8). Reconfigure with OFF.")
endif()

# ---------------------------------------------------------------------------
# Warnings for own code only
# ---------------------------------------------------------------------------
function(cleanscope_warnings target)
    if(MSVC)
        # SDK headers come in as SYSTEM includes: CMake adds -external:I and -external:W0 itself.
        target_compile_options(${target} PRIVATE /W4 /WX /permissive- /utf-8)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Werror)
    endif()
endfunction()

# ---------------------------------------------------------------------------
# Pure policy core (no SDK)
# ---------------------------------------------------------------------------
add_library(cleanscope_core STATIC
    src/scope_policy.cpp
    src/signal_rules.cpp
    src/diagnostics.cpp
)
target_include_directories(cleanscope_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
cleanscope_warnings(cleanscope_core)

# ---------------------------------------------------------------------------
# Tests
# ---------------------------------------------------------------------------
if(CLEANSCOPE_BUILD_TESTS)
    enable_testing()
    add_executable(scope_policy_tests tests/scope_policy_tests.cpp)
    target_link_libraries(scope_policy_tests PRIVATE cleanscope_core)
    cleanscope_warnings(scope_policy_tests)
    add_test(NAME scope_policy_tests COMMAND scope_policy_tests)
endif()

# ---------------------------------------------------------------------------
# Plugin (.asi = x64 DLL)
# ---------------------------------------------------------------------------
if(CLEANSCOPE_BUILD_PLUGIN)
    if(NOT WIN32 OR NOT MSVC)
        message(FATAL_ERROR "CleanScope.asi requires Windows + MSVC. Use -DCLEANSCOPE_BUILD_PLUGIN=OFF for tests only.")
    endif()
    if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
        message(FATAL_ERROR "CleanScope.asi must be built for x64 (CMAKE_SIZEOF_VOID_P=${CMAKE_SIZEOF_VOID_P}). "
                            "Use the MSVC x64 (amd64) toolchain.")
    endif()

    set(_sdk_inc "${SCRIPT_HOOK_RDR2_SDK}/inc")
    set(_sdk_lib "${SCRIPT_HOOK_RDR2_SDK}/lib/ScriptHookRDR2.lib")
    foreach(_required IN ITEMS "${_sdk_inc}/main.h" "${_sdk_inc}/natives.h" "${_sdk_inc}/types.h"
                               "${_sdk_inc}/nativeCaller.h" "${_sdk_lib}")
        if(NOT EXISTS "${_required}")
            message(FATAL_ERROR
                "Script Hook RDR2 SDK file not found: ${_required}\n"
                "Set -DSCRIPT_HOOK_RDR2_SDK=<SDK root containing inc/ and lib/>, "
                "or build tests only with -DCLEANSCOPE_BUILD_PLUGIN=OFF.")
        endif()
    endforeach()

    # Import library only: IMPORTED_LOCATION would be the .dll, which lives in the game folder
    # and is never shipped or referenced at build time (optional on Windows per CMake docs).
    add_library(ScriptHookRDR2 SHARED IMPORTED)
    set_target_properties(ScriptHookRDR2 PROPERTIES IMPORTED_IMPLIB "${_sdk_lib}")
    target_include_directories(ScriptHookRDR2 SYSTEM INTERFACE "${_sdk_inc}")

    add_library(CleanScope SHARED
        src/entry.cpp
        src/game_bridge.cpp
    )
    target_link_libraries(CleanScope PRIVATE cleanscope_core ScriptHookRDR2 version)
    target_compile_definitions(CleanScope PRIVATE
        WIN32_LEAN_AND_MEAN NOMINMAX
        CLEANSCOPE_VERSION="${PROJECT_VERSION}"
        CLEANSCOPE_BUILD_CONFIG="$<CONFIG>"
        $<$<BOOL:${CLEANSCOPE_DIAGNOSTICS}>:CLEANSCOPE_DIAGNOSTICS=1>)
    cleanscope_warnings(CleanScope)
    set_target_properties(CleanScope PROPERTIES
        PREFIX ""
        OUTPUT_NAME "CleanScope"
        SUFFIX ".asi")

    if(NOT CLEANSCOPE_DIAGNOSTICS)
        message(WARNING "CLEANSCOPE_DIAGNOSTICS=OFF: in M1 the plugin has no effect backend, so it would only "
                        "observe without logging.")
    endif()
endif()

message(STATUS "CleanScope ${PROJECT_VERSION}: plugin=${CLEANSCOPE_BUILD_PLUGIN} tests=${CLEANSCOPE_BUILD_TESTS} "
               "diagnostics=${CLEANSCOPE_DIAGNOSTICS} experimental_hud=${CLEANSCOPE_ENABLE_EXPERIMENTAL_HUD}")
