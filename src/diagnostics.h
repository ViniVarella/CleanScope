// CleanScope — bounded, change-driven diagnostic log (SPEC.md NFR-06). Diagnostic builds only.
#pragma once

#include "scope_policy.h"

#include <array>
#include <cstddef>
#include <cstdint>

namespace cleanscope {

constexpr std::size_t kLogLimitBytes = std::size_t{2} * 1024 * 1024; // 2 MiB per session
constexpr int kMaxLinesPerSecond = 40;      // flicker guard
constexpr double kRateWindowSeconds = 1.0;
constexpr double kPerfReportSeconds = 60.0;
constexpr std::size_t kLogLineCapacity = 1024;

using LogLine = std::array<char, kLogLineCapacity>;

// When and in which frame something was observed.
struct TickStamp {
    double seconds = 0.0;
    std::uint64_t frame = 0;
};

// Everything one state line reports (parameter object for format_state_line).
struct StateLine {
    const char* tag = "STATE";
    TickStamp stamp{};
    GameSnapshot snapshot{};
    Decision actual{};
    Decision shadow{};
};

// Destination of diagnostic lines (file in the plugin, mock in tests).
class LineSink {
public:
    virtual void write_line(const char* text) noexcept = 0;

protected:
    LineSink() = default;
    ~LineSink() = default;
    LineSink(const LineSink&) = default;
    LineSink& operator=(const LineSink&) = default;
    LineSink(LineSink&&) = default;
    LineSink& operator=(LineSink&&) = default;
};

// Tag of a state line: SCOPE_ENTER / SCOPE_EXIT when the scope signal changed, else STATE.
const char* scope_tag(const GameSnapshot* previous, const GameSnapshot& current) noexcept;

// Pure formatting; always NUL-terminated (truncates if needed).
LogLine format_state_line(const StateLine& line) noexcept;

// File sink next to the .asi. Opened from ScriptMain (never from DllMain).
// Failures are deliberately silent and turn logging off: logging must never affect
// the game (SPEC.md NFR-05/NFR-06), so there is nobody to report them to.
class DiagnosticLog final : public LineSink {
public:
    DiagnosticLog() = default;
    ~DiagnosticLog() { close(); }
    DiagnosticLog(const DiagnosticLog&) = delete;
    DiagnosticLog& operator=(const DiagnosticLog&) = delete;
    DiagnosticLog(DiagnosticLog&&) = delete;
    DiagnosticLog& operator=(DiagnosticLog&&) = delete;

    bool open(void* module_handle) noexcept;              // HMODULE of CleanScope.asi
    void write_line(const char* text) noexcept override; // text + CRLF, honours the size limit
    void close() noexcept;
    [[nodiscard]] bool is_open() const noexcept { return handle_ != nullptr; }

private:
    void* handle_ = nullptr;
    std::size_t written_ = 0;
    bool limit_reached_ = false;
};

// Caps lines per time window. Pure bookkeeping, no output.
class LineRateLimiter {
public:
    // Starts a new window when the current one has elapsed and returns how many lines
    // were dropped in the window that just closed (0 otherwise).
    std::uint64_t close_window_if_elapsed(double now) noexcept;
    // Claims one line slot in the current window; false (and counted as dropped) when full.
    bool try_acquire() noexcept;

private:
    double window_start_ = 0.0;
    int lines_in_window_ = 0;
    std::uint64_t dropped_ = 0;
};

// Writes one line per discrete state change, rate-limited.
class StateChangeLogger {
public:
    // `shadow_config` is evaluated only when a line is written, to show which guard
    // would still block if a validated backend existed.
    StateChangeLogger(LineSink& sink, const PolicyConfig& shadow_config) noexcept;
    void observe(const TickStamp& stamp, const GameSnapshot& snapshot, const Decision& actual) noexcept;

private:
    void write_dropped_summary(double now, std::uint64_t dropped) noexcept;
    void write_state(const TickStamp& stamp, const GameSnapshot& snapshot, const Decision& actual) noexcept;

    LineSink* sink_; // never null; pointer keeps the class assignable
    PolicyConfig shadow_config_;
    LineRateLimiter limiter_;
    GameSnapshot previous_{};
    bool have_previous_ = false;
};

// Fixed-size per-tick timing histogram (no allocation). 5 us buckets up to 500 us.
class TickTimer {
public:
    void add(double microseconds) noexcept;
    [[nodiscard]] std::uint64_t count() const noexcept { return count_; }
    [[nodiscard]] double max_us() const noexcept { return max_; }
    [[nodiscard]] double percentile_us(double p) const noexcept; // upper bucket bound
    void reset() noexcept;

    static constexpr std::size_t kBuckets = 101; // last bucket = overflow (>= 500 us)
    static constexpr double kBucketWidthUs = 5.0;

private:
    std::array<std::uint64_t, kBuckets> buckets_{};
    std::uint64_t count_ = 0;
    double max_ = 0.0;
};

// Collects per-tick processing time and writes a PERF summary every kPerfReportSeconds.
class PerfReporter {
public:
    explicit PerfReporter(LineSink& sink) noexcept;
    void record(double now, double microseconds) noexcept;

private:
    LineSink* sink_; // never null
    TickTimer timer_;
    double next_report_ = kPerfReportSeconds;
};

} // namespace cleanscope
