#include "diagnostics.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <string_view>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX // keep std::min/std::max usable
#endif
#include <windows.h>
#endif

namespace cleanscope {

const char* scope_tag(const GameSnapshot* previous, const GameSnapshot& current) noexcept {
    // Only a change into or out of a confirmed scope view is tagged; 0 <-> ? is not an
    // enter/exit (e.g. the player becoming invalid on death while not scoped).
    const bool was_in_scope = previous != nullptr && previous->weapon_scope_view == Tri::True;
    const bool is_in_scope = current.weapon_scope_view == Tri::True;
    if (previous == nullptr || was_in_scope == is_in_scope) return "STATE";
    return is_in_scope ? "SCOPE_ENTER" : "SCOPE_EXIT";
}

namespace {

// Tracks the write position in a LogLine. Callers format with std::snprintf and a
// literal format string (checked by the compiler) at cursor(), then advance().
// The buffer stays NUL-terminated and is never overrun; overflow truncates.
class LineBuilder {
public:
    explicit LineBuilder(LogLine& out) noexcept : out_(&out) { out.front() = '\0'; }

    [[nodiscard]] char* cursor() noexcept { return &(*out_)[used_]; }
    [[nodiscard]] std::size_t remaining() const noexcept { return out_->size() - used_; }
    void advance(int written) noexcept {
        if (written > 0) used_ = std::min(used_ + static_cast<std::size_t>(written), out_->size() - 1);
    }

private:
    LogLine* out_;
    std::size_t used_ = 0;
};

void append_tri_fields(LineBuilder& builder, const GameSnapshot& snapshot) noexcept {
    for (const TriField& field : tri_fields()) {
        builder.advance(std::snprintf(builder.cursor(), builder.remaining(), "%s%s=%s",
                                      field.starts_log_group ? " | " : " ", field.log_name,
                                      tri_name(snapshot.*field.member)));
    }
}

void append_telemetry_values(LineBuilder& builder, const GameSnapshot& snapshot) noexcept {
    builder.advance(std::snprintf(builder.cursor(), builder.remaining(), " weapon=0x%08X wheelsel=0x%08X",
                                  static_cast<unsigned>(snapshot.tel_weapon_hash),
                                  static_cast<unsigned>(snapshot.tel_wheel_highlighted)));
    if (snapshot.tel_cam_floats_valid) {
        builder.advance(std::snprintf(builder.cursor(), builder.remaining(), " zoom=%.3f fov=%.2f",
                                      static_cast<double>(snapshot.tel_aim_zoom),
                                      static_cast<double>(snapshot.tel_final_fov)));
    } else {
        builder.advance(std::snprintf(builder.cursor(), builder.remaining(), " zoom=? fov=?"));
    }
}

const char* action_name(Action action) noexcept {
    return action == Action::HideRedundantReticleThisFrame ? "HIDE" : "none";
}

} // namespace

LogLine format_state_line(const StateLine& line) noexcept {
    LogLine out{};
    LineBuilder builder(out);
    builder.advance(std::snprintf(builder.cursor(), builder.remaining(), "%s t=%.3f f=%llu",
                                  line.tag != nullptr ? line.tag : "STATE", line.stamp.seconds,
                                  static_cast<unsigned long long>(line.stamp.frame)));
    append_tri_fields(builder, line.snapshot);
    append_telemetry_values(builder, line.snapshot);
    builder.advance(std::snprintf(builder.cursor(), builder.remaining(), " | action=%s reason=%s shadow=%s",
                                  action_name(line.actual.action), reason_name(line.actual.reason),
                                  reason_name(line.shadow.reason)));
    return out;
}

#ifdef _WIN32

bool DiagnosticLog::open(void* module_handle) noexcept {
    close();
    std::array<wchar_t, MAX_PATH> path{};
    const DWORD len = GetModuleFileNameW(static_cast<HMODULE>(module_handle), path.data(), MAX_PATH);
    if (len == 0 || len >= MAX_PATH) return false;
    // Replace the extension (.asi) with .log; the log lives next to the plugin.
    const std::wstring_view full(path.data(), len);
    const std::size_t dot = full.rfind(L'.');
    const std::size_t slash = full.rfind(L'\\');
    if (dot == std::wstring_view::npos || (slash != std::wstring_view::npos && dot < slash)) return false;
    if (wcscpy_s(&path[dot], path.size() - dot, L".log") != 0) return false;

    // Overwritten on every session start: the log is not persistent across sessions.
    // Share write/delete so a Script Hook reload (Ctrl+R in dev mode) can reopen it.
    HANDLE h = CreateFileW(path.data(), GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                           nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    handle_ = h;
    written_ = 0;
    limit_reached_ = false;
    return true;
}

void DiagnosticLog::write_line(const char* text) noexcept {
    if (handle_ == nullptr || limit_reached_ || text == nullptr) return;
    static constexpr char kLimitMsg[] = "LOG LIMIT REACHED (2 MiB) - logging stopped for this session\r\n";
    static constexpr std::size_t kLimitMsgLen = sizeof kLimitMsg - 1;
    const std::size_t len = std::strlen(text);
    DWORD out = 0;
    if (written_ + len + 2 + kLimitMsgLen > kLogLimitBytes) {
        WriteFile(static_cast<HANDLE>(handle_), kLimitMsg, static_cast<DWORD>(kLimitMsgLen), &out, nullptr);
        limit_reached_ = true;
        return;
    }
    if (WriteFile(static_cast<HANDLE>(handle_), text, static_cast<DWORD>(len), &out, nullptr) == FALSE ||
        WriteFile(static_cast<HANDLE>(handle_), "\r\n", 2, &out, nullptr) == FALSE) {
        close(); // logging failure never affects game behaviour
        return;
    }
    written_ += len + 2;
}

void DiagnosticLog::close() noexcept {
    if (handle_ != nullptr) {
        CloseHandle(static_cast<HANDLE>(handle_));
        handle_ = nullptr;
    }
}

#else

bool DiagnosticLog::open(void* /*module_handle*/) noexcept { return false; }
void DiagnosticLog::write_line(const char* /*text*/) noexcept {}
void DiagnosticLog::close() noexcept {}

#endif

std::uint64_t LineRateLimiter::close_window_if_elapsed(double now) noexcept {
    if (now - window_start_ < kRateWindowSeconds) return 0;
    const std::uint64_t dropped = dropped_;
    window_start_ = now;
    lines_in_window_ = 0;
    dropped_ = 0;
    return dropped;
}

bool LineRateLimiter::try_acquire() noexcept {
    if (lines_in_window_ >= kMaxLinesPerSecond) {
        ++dropped_;
        return false;
    }
    ++lines_in_window_;
    return true;
}

StateChangeLogger::StateChangeLogger(LineSink& sink, const PolicyConfig& shadow_config) noexcept
    : sink_(&sink), shadow_config_(shadow_config) {}

void StateChangeLogger::observe(const TickStamp& stamp, const GameSnapshot& snapshot,
                                const Decision& actual) noexcept {
    const bool changed = !have_previous_ || discrete_state_changed(previous_, snapshot);
    if (changed) {
        const std::uint64_t dropped = limiter_.close_window_if_elapsed(stamp.seconds);
        if (dropped > 0) write_dropped_summary(stamp.seconds, dropped);
        if (limiter_.try_acquire()) write_state(stamp, snapshot, actual);
    }
    previous_ = snapshot;
    have_previous_ = true;
}

void StateChangeLogger::write_dropped_summary(double now, std::uint64_t dropped) noexcept {
    LogLine line{};
    std::snprintf(line.data(), line.size(), "t=%.3f suppressed %llu change lines (flicker guard)", now,
                  static_cast<unsigned long long>(dropped));
    sink_->write_line(line.data());
}

void StateChangeLogger::write_state(const TickStamp& stamp, const GameSnapshot& snapshot,
                                    const Decision& actual) noexcept {
    StateLine line;
    line.tag = scope_tag(have_previous_ ? &previous_ : nullptr, snapshot);
    line.stamp = stamp;
    line.snapshot = snapshot;
    line.actual = actual;
    line.shadow = decide(shadow_config_, snapshot);
    sink_->write_line(format_state_line(line).data());
}

void TickTimer::add(double microseconds) noexcept {
    microseconds = std::max(microseconds, 0.0);
    const auto bucket = static_cast<std::size_t>(microseconds / kBucketWidthUs);
    ++buckets_[std::min(bucket, kBuckets - 1)]; // index clamped
    ++count_;
    max_ = std::max(max_, microseconds);
}

double TickTimer::percentile_us(double p) const noexcept {
    if (count_ == 0) return 0.0;
    const double target = p * static_cast<double>(count_);
    std::uint64_t accumulated = 0;
    for (std::size_t i = 0; i < kBuckets; ++i) {
        accumulated += buckets_[i];
        if (static_cast<double>(accumulated) >= target) {
            return i == kBuckets - 1 ? max_ : static_cast<double>(i + 1) * kBucketWidthUs;
        }
    }
    return max_;
}

void TickTimer::reset() noexcept {
    buckets_.fill(0);
    count_ = 0;
    max_ = 0.0;
}

PerfReporter::PerfReporter(LineSink& sink) noexcept : sink_(&sink) {}

void PerfReporter::record(double now, double microseconds) noexcept {
    timer_.add(microseconds);
    if (now < next_report_) return;
    LogLine line{};
    std::snprintf(line.data(), line.size(), "t=%.3f PERF ticks=%llu p50<=%.0fus p95<=%.0fus p99<=%.0fus max=%.1fus",
                  now, static_cast<unsigned long long>(timer_.count()), timer_.percentile_us(0.50),
                  timer_.percentile_us(0.95), timer_.percentile_us(0.99), timer_.max_us());
    sink_->write_line(line.data());
    timer_.reset();
    next_report_ = now + kPerfReportSeconds;
}

} // namespace cleanscope
