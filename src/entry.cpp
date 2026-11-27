// CleanScope — plugin entry (lifecycle copied from the SDK samples: NativeTrainer/Pools main.cpp).
// M1 diagnostic build: observes and logs; never mutates HUD, controls, camera or weapons.

#include "diagnostics.h"
#include "game_bridge.h"
#include "scope_policy.h"

#include <main.h>

#include <array>
#include <cstdio>

#ifndef CLEANSCOPE_VERSION
#define CLEANSCOPE_VERSION "0.0.0"
#endif
#ifndef CLEANSCOPE_BUILD_CONFIG
#define CLEANSCOPE_BUILD_CONFIG "unknown"
#endif

#ifdef CLEANSCOPE_EXPERIMENTAL_HUD
#error "Experimental HUD backend is not implemented before the M1 in-game gate (SPEC.md section 8)."
#endif

namespace {

// Set once in DllMain and read by ScriptMain: the SDK callback has no context parameter.
HMODULE g_module = nullptr; // NOLINT(cppcoreguidelines-avoid-non-const-global-variables)

using VersionText = std::array<char, 48>;

// Reads VS_FIXEDFILEINFO of a loaded module. Called once at script start, never per frame.
VersionText module_version(HMODULE module) noexcept {
    VersionText out{};
    std::snprintf(out.data(), out.size(), "unknown");
    std::array<wchar_t, MAX_PATH> path{};
    const DWORD len = GetModuleFileNameW(module, path.data(), MAX_PATH);
    if (len == 0 || len >= MAX_PATH) return out;
    DWORD dummy = 0;
    constexpr DWORD kMaxVersionInfo = 64 * 1024;
    const DWORD size = GetFileVersionInfoSizeW(path.data(), &dummy);
    if (size == 0 || size > kMaxVersionInfo) return out;
    static std::array<BYTE, kMaxVersionInfo> buffer{}; // static: no heap allocation
    if (GetFileVersionInfoW(path.data(), 0, size, buffer.data()) == FALSE) return out;
    VS_FIXEDFILEINFO* info = nullptr;
    UINT info_len = 0;
    // VerQueryValueW returns the block through a void** out-parameter (Win32 API contract).
    if (VerQueryValueW(buffer.data(), L"\\", reinterpret_cast<void**>(&info), // NOLINT(cppcoreguidelines-pro-type-reinterpret-cast)
                       &info_len) == FALSE ||
        info == nullptr) {
        return out;
    }
    std::snprintf(out.data(), out.size(), "%u.%u.%u.%u", HIWORD(info->dwFileVersionMS),
                  LOWORD(info->dwFileVersionMS), HIWORD(info->dwFileVersionLS), LOWORD(info->dwFileVersionLS));
    return out;
}

void log_header(cleanscope::LineSink& sink) {
    const VersionText game_ver = module_version(nullptr); // host executable (RDR2.exe)
    const HMODULE hook = GetModuleHandleW(L"ScriptHookRDR2.dll");
    VersionText hook_ver{};
    if (hook != nullptr) {
        hook_ver = module_version(hook);
    } else {
        std::snprintf(hook_ver.data(), hook_ver.size(), "not_found");
    }
    std::array<char, 512> line{};
    std::snprintf(line.data(), line.size(),
                  "CleanScope %s (%s) M1 DIAGNOSTIC build - read-only, no HUD mutation, no effect backend",
                  CLEANSCOPE_VERSION, CLEANSCOPE_BUILD_CONFIG);
    sink.write_line(line.data());
    std::snprintf(line.data(), line.size(), "host_exe_version=%s scripthook_version=%s sdk_getGameVersion=%d",
                  game_ver.data(), hook_ver.data(), cleanscope::read_sdk_game_version());
    sink.write_line(line.data());
    sink.write_line("legend: 1=true 0=false ?=unknown/not queried; one line per discrete state change; "
                    "shadow=reason the policy would block if a validated backend existed");
}

// What the policy would decide with a validated backend (diagnosis only, never applied).
constexpr cleanscope::PolicyConfig shadow_config() noexcept {
    cleanscope::PolicyConfig c{};
    c.diagnostic_only = false;
    c.effect_compiled = true;
    c.backend_available = true;
    c.backend_validated = true;
    return c;
}

class Clock {
public:
    Clock() noexcept {
        QueryPerformanceFrequency(&freq_);
        QueryPerformanceCounter(&start_);
    }
    [[nodiscard]] double seconds() const noexcept { return elapsed_ticks() / static_cast<double>(freq_.QuadPart); }
    [[nodiscard]] double micros_since(double start_seconds) const noexcept {
        return (seconds() - start_seconds) * 1e6;
    }

private:
    [[nodiscard]] double elapsed_ticks() const noexcept {
        LARGE_INTEGER now{};
        QueryPerformanceCounter(&now);
        return static_cast<double>(now.QuadPart - start_.QuadPart);
    }
    LARGE_INTEGER freq_{};
    LARGE_INTEGER start_{};
};

[[noreturn]] void script_main_loop() {
    cleanscope::DiagnosticLog log;
#ifdef CLEANSCOPE_DIAGNOSTICS
    if (log.open(g_module)) log_header(log);
#endif
    // M1: diagnostic only. No backend exists, so the effect port is null.
    const cleanscope::PolicyConfig config{};
    cleanscope::StateChangeLogger state_logger(log, shadow_config());
    cleanscope::PerfReporter perf(log);
    const Clock clock;

    for (std::uint64_t frame = 0;; ++frame) {
        const cleanscope::TickStamp stamp{clock.seconds(), frame};
        const cleanscope::GameSnapshot snapshot = cleanscope::read_guarded_snapshot();
        const cleanscope::Decision decision = cleanscope::run_tick(config, snapshot, nullptr);
        if (log.is_open()) {
            state_logger.observe(stamp, snapshot, decision);
            perf.record(stamp.seconds, clock.micros_since(stamp.seconds));
        }
        WAIT(0);
    }
}

void ScriptMain() {
    script_main_loop();
}

} // namespace

// Entry point resolved by the CRT/loader: must keep external linkage.
BOOL APIENTRY DllMain(HMODULE instance, DWORD reason, LPVOID /*reserved*/) { // NOLINT(misc-use-internal-linkage)
    switch (reason) {
    case DLL_PROCESS_ATTACH:
        g_module = instance;
        scriptRegister(instance, ScriptMain);
        break;
    case DLL_PROCESS_DETACH:
        scriptUnregister(instance);
        break;
    default:
        break;
    }
    return TRUE;
}
