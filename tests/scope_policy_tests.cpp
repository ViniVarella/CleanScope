// CleanScope — policy and diagnostics tests (SPEC.md §9.1). No SDK, no game.
// CHECK does not depend on assert/NDEBUG, so tests are valid in Release.

#include "diagnostics.h"
#include "scope_policy.h"
#include "signal_rules.h"

#include <cstdio>
#include <cstring>

using namespace cleanscope;

namespace {

// Test-harness counters (single-threaded test binary).
int g_failures = 0; // NOLINT(cppcoreguidelines-avoid-non-const-global-variables)
int g_checks = 0;   // NOLINT(cppcoreguidelines-avoid-non-const-global-variables)

#define CHECK(cond)                                                                    \
    do {                                                                               \
        ++g_checks;                                                                    \
        if (!(cond)) {                                                                 \
            ++g_failures;                                                              \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);                \
        }                                                                              \
    } while (0)

void expect_blocked(const PolicyConfig& cfg, const GameSnapshot& snap, Reason why, int line) {
    ++g_checks;
    const Decision d = decide(cfg, snap);
    if (d.action != Action::NoMutation || d.reason != why) {
        ++g_failures;
        std::printf("FAIL line %d: action=%d reason %s, expected none/%s\n", line, static_cast<int>(d.action),
                    reason_name(d.reason), reason_name(why));
    }
}

// Thin macro only to capture the caller's line (no std::source_location in C++17).
#define CHECK_BLOCKED(cfg, snap, why) expect_blocked((cfg), (snap), (why), __LINE__) // NOLINT(cppcoreguidelines-macro-usage)

// ---------------------------------------------------------------------------
// Fixtures
// ---------------------------------------------------------------------------

// A backend approved in-game (only reachable in tests during M1).
PolicyConfig approved_backend() {
    PolicyConfig c;
    c.diagnostic_only = false;
    c.effect_compiled = true;
    c.backend_available = true;
    c.backend_validated = true;
    return c;
}

// Fully known, eligible scope view.
GameSnapshot eligible_scope_view() {
    GameSnapshot s;
    s.story_session = Tri::True;
    s.loading_screen = Tri::False;
    s.screen_faded_out = Tri::False;
    s.screen_fading = Tri::False;
    s.pause_menu = Tri::False;
    s.player_valid = Tri::True;
    s.player_dead = Tri::False;
    s.player_control = Tri::True;
    s.weapon_scope_view = Tri::True;
    s.weapon_wheel_open = Tri::False;
    s.non_weapon_optic = Tri::False;
    s.dead_eye = Tri::False;
    s.eagle_eye = Tri::False;
    return s;
}

GameSnapshot eligible_with(Tri GameSnapshot::*field, Tri value) {
    GameSnapshot s = eligible_scope_view();
    s.*field = value;
    return s;
}

bool hides(const PolicyConfig& c, const GameSnapshot& s) {
    return decide(c, s).action == Action::HideRedundantReticleThisFrame;
}

struct MockEffect final : EffectPort {
    int calls = 0;
    void hide_redundant_reticle_this_frame() noexcept override { ++calls; }
};

struct RecordingSink final : LineSink {
    int lines = 0;
    LogLine last{};
    void write_line(const char* text) noexcept override {
        ++lines;
        std::snprintf(last.data(), last.size(), "%s", text);
    }
    [[nodiscard]] bool last_starts_with(const char* prefix) const {
        return std::strncmp(last.data(), prefix, std::strlen(prefix)) == 0;
    }
    [[nodiscard]] bool last_contains(const char* text) const { return std::strstr(last.data(), text) != nullptr; }
};

// ---------------------------------------------------------------------------
// Policy: build / backend gates
// ---------------------------------------------------------------------------

void test_eligible_scope_view_hides() {
    const Decision d = decide(approved_backend(), eligible_scope_view());
    CHECK(d.action == Action::HideRedundantReticleThisFrame);
    CHECK(d.reason == Reason::Eligible);
}

void test_default_config_is_diagnostic_only() {
    CHECK_BLOCKED(PolicyConfig{}, eligible_scope_view(), Reason::DiagnosticOnly);
}

void test_each_build_gate_blocks() {
    struct Case {
        bool PolicyConfig::*flag;
        bool value;
        Reason reason;
    };
    const Case cases[] = {
        {&PolicyConfig::diagnostic_only, true, Reason::DiagnosticOnly},
        {&PolicyConfig::effect_compiled, false, Reason::EffectNotCompiled},
        {&PolicyConfig::backend_available, false, Reason::BackendUnavailable},
        {&PolicyConfig::backend_validated, false, Reason::BackendNotValidated},
        {&PolicyConfig::error_latched, true, Reason::ErrorLatched},
    };
    for (const Case& c : cases) {
        PolicyConfig config = approved_backend();
        config.*c.flag = c.value;
        CHECK_BLOCKED(config, eligible_scope_view(), c.reason);
    }
}

// ---------------------------------------------------------------------------
// Policy: game state guards
// ---------------------------------------------------------------------------

void test_no_scope_blocks_even_with_first_person_aim() {
    GameSnapshot s = eligible_with(&GameSnapshot::weapon_scope_view, Tri::False);
    s.tel_first_person_aim_cam = Tri::True; // first-person aim alone is never enough
    s.tel_full_first_person = Tri::True;
    s.tel_free_aiming = Tri::True;
    s.tel_weapon_hash = 0x12345678U;
    s.tel_aim_zoom = 4.0F; // zoom/FOV are telemetry only
    CHECK_BLOCKED(approved_backend(), s, Reason::NotInScope);
}

void test_empty_snapshot_blocks() {
    CHECK_BLOCKED(approved_backend(), GameSnapshot{}, Reason::NotStorySession);
}

void test_every_guard_unknown_blocks() {
    Tri GameSnapshot::* const guards[] = {
        &GameSnapshot::story_session,     &GameSnapshot::loading_screen,   &GameSnapshot::screen_faded_out,
        &GameSnapshot::screen_fading,     &GameSnapshot::pause_menu,       &GameSnapshot::player_valid,
        &GameSnapshot::player_dead,       &GameSnapshot::player_control,   &GameSnapshot::weapon_scope_view,
        &GameSnapshot::weapon_wheel_open, &GameSnapshot::non_weapon_optic, &GameSnapshot::dead_eye,
        &GameSnapshot::eagle_eye,
    };
    for (const auto guard : guards) {
        CHECK(!hides(approved_backend(), eligible_with(guard, Tri::Unknown)));
    }
}

void test_each_known_blocker_reports_its_reason() {
    struct Case {
        Tri GameSnapshot::*field;
        Tri value;
        Reason reason;
    };
    const Case cases[] = {
        {&GameSnapshot::story_session, Tri::False, Reason::NotStorySession},
        {&GameSnapshot::loading_screen, Tri::True, Reason::Loading},
        {&GameSnapshot::screen_faded_out, Tri::True, Reason::ScreenFaded},
        {&GameSnapshot::screen_fading, Tri::True, Reason::Transition},
        {&GameSnapshot::pause_menu, Tri::True, Reason::Paused},
        {&GameSnapshot::player_valid, Tri::False, Reason::PlayerInvalid},
        {&GameSnapshot::player_dead, Tri::True, Reason::PlayerDead},
        {&GameSnapshot::player_control, Tri::False, Reason::NoControl}, // cutscene / control loss
        {&GameSnapshot::weapon_wheel_open, Tri::True, Reason::WeaponWheel},
        {&GameSnapshot::non_weapon_optic, Tri::True, Reason::NonWeaponOptic}, // binoculars / camera
        {&GameSnapshot::eagle_eye, Tri::True, Reason::EagleEye},
    };
    for (const Case& c : cases) {
        CHECK_BLOCKED(approved_backend(), eligible_with(c.field, c.value), c.reason);
    }
}

// ---------------------------------------------------------------------------
// Policy: Dead Eye
// ---------------------------------------------------------------------------

void test_dead_eye_outside_scope_blocks() {
    GameSnapshot s = eligible_with(&GameSnapshot::weapon_scope_view, Tri::False);
    s.dead_eye = Tri::True;
    CHECK_BLOCKED(approved_backend(), s, Reason::NotInScope);
}

void test_dead_eye_in_scope_needs_dead_eye_validation() {
    CHECK_BLOCKED(approved_backend(), eligible_with(&GameSnapshot::dead_eye, Tri::True),
                  Reason::DeadEyeNotValidated);
}

void test_dead_eye_in_scope_with_validation_hides() {
    PolicyConfig c = approved_backend();
    c.backend_validated_dead_eye = true;
    CHECK(hides(c, eligible_with(&GameSnapshot::dead_eye, Tri::True)));
}

void test_unknown_dead_eye_never_hides() {
    PolicyConfig c = approved_backend();
    c.backend_validated_dead_eye = true;
    CHECK(!hides(c, eligible_with(&GameSnapshot::dead_eye, Tri::Unknown)));
}

// ---------------------------------------------------------------------------
// Policy: tick integration with a mock effect
// ---------------------------------------------------------------------------

void test_scope_wheel_scope_exit_sequence() {
    MockEffect fx;
    const PolicyConfig c = approved_backend();
    GameSnapshot s = eligible_scope_view();
    run_tick(c, s, &fx);
    CHECK(fx.calls == 1);
    s.weapon_wheel_open = Tri::True;
    run_tick(c, s, &fx);
    CHECK(fx.calls == 1); // stops on the very first wheel frame
    s.weapon_wheel_open = Tri::False;
    run_tick(c, s, &fx);
    CHECK(fx.calls == 2);
    s.weapon_scope_view = Tri::False;
    run_tick(c, s, &fx);
    run_tick(c, s, &fx);
    CHECK(fx.calls == 2);
}

void test_scope_then_invalid_frame_stops_immediately() {
    Tri GameSnapshot::* const fields[] = {&GameSnapshot::player_dead, &GameSnapshot::loading_screen};
    for (const auto field : fields) {
        MockEffect fx;
        run_tick(approved_backend(), eligible_scope_view(), &fx);
        run_tick(approved_backend(), eligible_with(field, Tri::True), &fx); // death / loading
        CHECK(fx.calls == 1);
    }
}

void test_at_most_one_effect_call_per_tick() {
    MockEffect fx;
    for (int i = 0; i < 100; ++i) run_tick(approved_backend(), eligible_scope_view(), &fx);
    CHECK(fx.calls == 100);
}

void test_blocked_ticks_never_call_effect() {
    MockEffect fx;
    for (int i = 0; i < 100; ++i) run_tick(PolicyConfig{}, eligible_scope_view(), &fx);
    CHECK(fx.calls == 0);
}

void test_null_effect_port_is_safe() {
    const Decision d = run_tick(approved_backend(), eligible_scope_view(), nullptr);
    CHECK(d.action == Action::HideRedundantReticleThisFrame);
}

// ---------------------------------------------------------------------------
// Change detection and the shared field table
// ---------------------------------------------------------------------------

void test_float_changes_are_not_state_changes() {
    const GameSnapshot a = eligible_scope_view();
    GameSnapshot b = a;
    b.tel_aim_zoom = 3.5F;
    b.tel_final_fov = 12.0F;
    CHECK(!discrete_state_changed(a, b));
}

void test_every_tri_field_is_a_state_change() {
    const GameSnapshot a = eligible_scope_view();
    for (const TriField& field : tri_fields()) {
        GameSnapshot b = a;
        b.*field.member = a.*field.member == Tri::Unknown ? Tri::True : Tri::Unknown;
        CHECK(discrete_state_changed(a, b));
    }
}

void test_hash_changes_are_state_changes() {
    const GameSnapshot a = eligible_scope_view();
    GameSnapshot weapon = a;
    weapon.tel_weapon_hash = 1U;
    GameSnapshot wheel = a;
    wheel.tel_wheel_highlighted = 1U;
    CHECK(discrete_state_changed(a, weapon));
    CHECK(discrete_state_changed(a, wheel));
}

void test_field_table_names_are_unique() {
    const auto& fields = tri_fields();
    for (std::size_t i = 0; i < fields.size(); ++i) {
        for (std::size_t j = i + 1; j < fields.size(); ++j) {
            CHECK(std::strcmp(fields.at(i).log_name, fields.at(j).log_name) != 0);
            CHECK(fields.at(i).member != fields.at(j).member);
        }
    }
}

// ---------------------------------------------------------------------------
// Log formatting
// ---------------------------------------------------------------------------

StateLine sample_state_line() {
    StateLine line;
    line.tag = "SCOPE_ENTER";
    line.stamp = TickStamp{1.5, 42};
    line.snapshot = eligible_scope_view();
    line.actual = decide(PolicyConfig{}, line.snapshot);
    line.shadow = decide(approved_backend(), line.snapshot);
    return line;
}

void test_state_line_keeps_documented_layout() {
    const LogLine text = format_state_line(sample_state_line());
    CHECK(std::strncmp(text.data(), "SCOPE_ENTER t=1.500 f=42 story=1 load=0", 39) == 0);
    CHECK(std::strstr(text.data(), " | pvalid=1 dead=0 ctrl=1 | SCOPE=1 wheel=0") != nullptr);
    CHECK(std::strstr(text.data(), "nsess=? weapon=0x00000000 wheelsel=0x00000000 zoom=? fov=?") != nullptr);
    CHECK(std::strstr(text.data(), " | action=none reason=diagnostic_only shadow=eligible") != nullptr);
}

void test_state_line_with_null_tag_uses_state() {
    StateLine line = sample_state_line();
    line.tag = nullptr;
    CHECK(std::strncmp(format_state_line(line).data(), "STATE ", 6) == 0);
}

void test_state_line_prints_camera_floats_when_valid() {
    StateLine line = sample_state_line();
    line.snapshot.tel_cam_floats_valid = true;
    line.snapshot.tel_aim_zoom = 2.5F;
    line.snapshot.tel_final_fov = 15.25F;
    CHECK(std::strstr(format_state_line(line).data(), "zoom=2.500 fov=15.25") != nullptr);
}

void test_scope_tag() {
    const GameSnapshot in_scope = eligible_scope_view();
    const GameSnapshot out_of_scope = eligible_with(&GameSnapshot::weapon_scope_view, Tri::False);
    CHECK(std::strcmp(scope_tag(nullptr, in_scope), "STATE") == 0);
    CHECK(std::strcmp(scope_tag(&in_scope, in_scope), "STATE") == 0);
    CHECK(std::strcmp(scope_tag(&in_scope, out_of_scope), "SCOPE_EXIT") == 0);
    CHECK(std::strcmp(scope_tag(&out_of_scope, in_scope), "SCOPE_ENTER") == 0);
}

void test_scope_tag_ignores_unknown_outside_scope() { // M1 run 2, t=271.472: death while not scoped
    const GameSnapshot out_of_scope = eligible_with(&GameSnapshot::weapon_scope_view, Tri::False);
    const GameSnapshot unknown = eligible_with(&GameSnapshot::weapon_scope_view, Tri::Unknown);
    const GameSnapshot in_scope = eligible_scope_view();
    CHECK(std::strcmp(scope_tag(&out_of_scope, unknown), "STATE") == 0);
    CHECK(std::strcmp(scope_tag(&unknown, out_of_scope), "STATE") == 0);
    CHECK(std::strcmp(scope_tag(&in_scope, unknown), "SCOPE_EXIT") == 0);
    CHECK(std::strcmp(scope_tag(&unknown, in_scope), "SCOPE_ENTER") == 0);
}

// ---------------------------------------------------------------------------
// Rate limiter and state-change logger
// ---------------------------------------------------------------------------

void test_rate_limiter_caps_lines_per_window() {
    LineRateLimiter limiter;
    int acquired = 0;
    for (int i = 0; i < kMaxLinesPerSecond + 10; ++i) acquired += limiter.try_acquire() ? 1 : 0;
    CHECK(acquired == kMaxLinesPerSecond);
}

void test_rate_limiter_window_boundary() {
    LineRateLimiter limiter;
    for (int i = 0; i < kMaxLinesPerSecond + 3; ++i) (void)limiter.try_acquire();
    CHECK(limiter.close_window_if_elapsed(kRateWindowSeconds - 0.001) == 0); // still open
    CHECK(limiter.close_window_if_elapsed(kRateWindowSeconds) == 3);         // closes exactly at 1 s
    CHECK(limiter.try_acquire());
}

void test_logger_writes_first_observation() {
    RecordingSink sink;
    StateChangeLogger logger(sink, approved_backend());
    logger.observe(TickStamp{0.0, 0}, eligible_scope_view(), Decision{});
    CHECK(sink.lines == 1);
}

void test_logger_ignores_float_only_changes() {
    RecordingSink sink;
    StateChangeLogger logger(sink, approved_backend());
    GameSnapshot s = eligible_scope_view();
    logger.observe(TickStamp{0.0, 0}, s, Decision{});
    s.tel_aim_zoom = 2.0F;
    logger.observe(TickStamp{0.1, 1}, s, Decision{});
    CHECK(sink.lines == 1);
}

void test_logger_tags_scope_exit_with_shadow_reason() {
    RecordingSink sink;
    StateChangeLogger logger(sink, approved_backend());
    logger.observe(TickStamp{0.0, 0}, eligible_scope_view(), Decision{});
    logger.observe(TickStamp{0.2, 2}, eligible_with(&GameSnapshot::weapon_scope_view, Tri::False), Decision{});
    CHECK(sink.lines == 2);
    CHECK(sink.last_starts_with("SCOPE_EXIT"));
    CHECK(sink.last_contains("shadow=not_in_scope"));
}

void test_logger_flicker_guard_reports_dropped_lines() {
    RecordingSink sink;
    StateChangeLogger logger(sink, approved_backend());
    GameSnapshot s = eligible_scope_view();
    for (int i = 0; i < 100; ++i) { // 100 changes within the same second
        s.weapon_scope_view = i % 2 == 0 ? Tri::True : Tri::False;
        logger.observe(TickStamp{0.5, static_cast<std::uint64_t>(i)}, s, Decision{});
    }
    CHECK(sink.lines == kMaxLinesPerSecond);
    s.weapon_scope_view = Tri::Unknown; // next window: summary + the new line
    logger.observe(TickStamp{1.6, 100}, s, Decision{});
    CHECK(sink.lines == kMaxLinesPerSecond + 2);
    CHECK(sink.last_starts_with("STATE")); // last state was out of scope: 0 -> ? is not an exit
}

// ---------------------------------------------------------------------------
// Signal rules (M1 in-game evidence, docs/VALIDATION.md)
// ---------------------------------------------------------------------------

constexpr std::uint32_t kLancasterRepeater = 0xA84762ECU; // WEAPON_REPEATER_WINCHESTER
constexpr std::uint32_t kRollingBlock = 0xE1D2B317U;      // WEAPON_SNIPERRIFLE_ROLLINGBLOCK
constexpr std::uint32_t kUnarmed = 0xA2719263U;           // WEAPON_UNARMED

void test_scope_view_needs_native_and_scope_camera() {
    CHECK(derive_weapon_scope_view(Tri::True, Tri::True) == Tri::True);
    CHECK(derive_weapon_scope_view(Tri::True, Tri::False) == Tri::False); // rifle still being raised
    CHECK(derive_weapon_scope_view(Tri::False, Tri::True) == Tri::False);
    CHECK(derive_weapon_scope_view(Tri::False, Tri::False) == Tri::False);
}

void test_scope_view_unknown_inputs() {
    CHECK(derive_weapon_scope_view(Tri::Unknown, Tri::True) == Tri::Unknown);
    CHECK(derive_weapon_scope_view(Tri::True, Tri::Unknown) == Tri::Unknown);
    CHECK(derive_weapon_scope_view(Tri::Unknown, Tri::False) == Tri::False); // a known "no" is enough
}

void test_binoculars_and_camera_are_non_weapon_optics() {
    CHECK(derive_non_weapon_optic(true, kWeaponKitBinoculars) == Tri::True);
    CHECK(derive_non_weapon_optic(true, kWeaponKitCamera) == Tri::True);
}

void test_optic_variants_from_game_scripts() {
    CHECK(derive_non_weapon_optic(true, kWeaponKitBinocularsImproved) == Tri::True); // Refined Binoculars
    CHECK(derive_non_weapon_optic(true, kWeaponKitCameraAdvanced) == Tri::True);     // Advanced Camera
}

void test_scoped_weapons_are_not_non_weapon_optics() {
    CHECK(derive_non_weapon_optic(true, kLancasterRepeater) == Tri::False);
    CHECK(derive_non_weapon_optic(true, kRollingBlock) == Tri::False);
}

void test_unknown_weapon_keeps_optic_unknown() {
    CHECK(derive_non_weapon_optic(false, 0) == Tri::Unknown);
    CHECK(derive_non_weapon_optic(false, kWeaponKitBinoculars) == Tri::Unknown);
}

void test_wheel_open_from_highlighted_item() {
    CHECK(derive_weapon_wheel_open(0) == Tri::False);
    CHECK(derive_weapon_wheel_open(kUnarmed) == Tri::True); // wheel opened while unarmed
    CHECK(derive_weapon_wheel_open(kRollingBlock) == Tri::True);
}

// Builds a snapshot the way the bridge does, from raw M1-log values.
GameSnapshot from_raw(Tri in_scope, Tri fp_aim, std::uint32_t weapon, std::uint32_t wheel_highlighted) {
    GameSnapshot s = eligible_scope_view();
    s.tel_in_scope_native = in_scope;
    s.tel_first_person_aim_cam = fp_aim;
    s.tel_weapon_hash = weapon;
    s.tel_wheel_highlighted = wheel_highlighted;
    s.weapon_scope_view = derive_weapon_scope_view(in_scope, fp_aim);
    s.non_weapon_optic = derive_non_weapon_optic(weapon != 0, weapon);
    s.weapon_wheel_open = derive_weapon_wheel_open(wheel_highlighted);
    return s;
}

void test_m1_log_lancaster_scope_view_is_eligible() { // t=222.188: SCOPE=1 fpaim=1 fov=19.46
    CHECK(hides(approved_backend(), from_raw(Tri::True, Tri::True, kLancasterRepeater, 0)));
}

void test_m1_log_raising_rifle_is_not_scope_view() { // t=96.091: SCOPE=1 fpaim=0 fov=40.02
    CHECK_BLOCKED(approved_backend(), from_raw(Tri::True, Tri::False, kLancasterRepeater, 0), Reason::NotInScope);
}

void test_m1_log_binoculars_are_blocked() { // t=139.303: SCOPE=1 fpaim=1 weapon=binoculars
    CHECK_BLOCKED(approved_backend(), from_raw(Tri::True, Tri::True, kWeaponKitBinoculars, 0),
                  Reason::NonWeaponOptic);
}

void test_m1_log_wheel_from_scope_is_blocked() { // t=189.744: SCOPE=1 fpaim=1 wheelsel=ROLLINGBLOCK
    CHECK_BLOCKED(approved_backend(), from_raw(Tri::True, Tri::True, kRollingBlock, kRollingBlock),
                  Reason::WeaponWheel);
}

// ---------------------------------------------------------------------------
// Timing
// ---------------------------------------------------------------------------

void test_perf_reporter_waits_for_period() {
    RecordingSink sink;
    PerfReporter perf(sink);
    perf.record(1.0, 3.0);
    CHECK(sink.lines == 0);
    perf.record(kPerfReportSeconds, 3.0);
    CHECK(sink.lines == 1);
    CHECK(sink.last_contains("PERF ticks=2"));
}

void test_tick_timer_percentiles() {
    TickTimer t;
    for (int i = 0; i < 95; ++i) t.add(3.0);
    for (int i = 0; i < 5; ++i) t.add(700.0);
    CHECK(t.count() == 100);
    CHECK(t.percentile_us(0.95) <= TickTimer::kBucketWidthUs);
    CHECK(t.percentile_us(0.99) >= 700.0);
    CHECK(t.max_us() >= 700.0);
}

void test_tick_timer_boundaries() {
    TickTimer t;
    CHECK(t.percentile_us(0.95) == 0.0); // empty
    t.add(-1.0);                         // negative clamps to the first bucket
    CHECK(t.percentile_us(1.0) == TickTimer::kBucketWidthUs);
    t.reset();
    const double overflow_start = static_cast<double>(TickTimer::kBuckets - 1) * TickTimer::kBucketWidthUs;
    t.add(overflow_start); // exactly 500 us lands in the overflow bucket -> reports max
    CHECK(t.percentile_us(1.0) == overflow_start);
    t.reset();
    CHECK(t.count() == 0 && t.max_us() == 0.0);
}

} // namespace

int main() {
    test_eligible_scope_view_hides();
    test_default_config_is_diagnostic_only();
    test_each_build_gate_blocks();
    test_no_scope_blocks_even_with_first_person_aim();
    test_empty_snapshot_blocks();
    test_every_guard_unknown_blocks();
    test_each_known_blocker_reports_its_reason();
    test_dead_eye_outside_scope_blocks();
    test_dead_eye_in_scope_needs_dead_eye_validation();
    test_dead_eye_in_scope_with_validation_hides();
    test_unknown_dead_eye_never_hides();
    test_scope_wheel_scope_exit_sequence();
    test_scope_then_invalid_frame_stops_immediately();
    test_at_most_one_effect_call_per_tick();
    test_blocked_ticks_never_call_effect();
    test_null_effect_port_is_safe();
    test_float_changes_are_not_state_changes();
    test_every_tri_field_is_a_state_change();
    test_hash_changes_are_state_changes();
    test_field_table_names_are_unique();
    test_state_line_keeps_documented_layout();
    test_state_line_with_null_tag_uses_state();
    test_state_line_prints_camera_floats_when_valid();
    test_scope_tag();
    test_scope_tag_ignores_unknown_outside_scope();
    test_rate_limiter_caps_lines_per_window();
    test_rate_limiter_window_boundary();
    test_logger_writes_first_observation();
    test_logger_ignores_float_only_changes();
    test_logger_tags_scope_exit_with_shadow_reason();
    test_logger_flicker_guard_reports_dropped_lines();
    test_scope_view_needs_native_and_scope_camera();
    test_scope_view_unknown_inputs();
    test_binoculars_and_camera_are_non_weapon_optics();
    test_optic_variants_from_game_scripts();
    test_scoped_weapons_are_not_non_weapon_optics();
    test_unknown_weapon_keeps_optic_unknown();
    test_wheel_open_from_highlighted_item();
    test_m1_log_lancaster_scope_view_is_eligible();
    test_m1_log_raising_rifle_is_not_scope_view();
    test_m1_log_binoculars_are_blocked();
    test_m1_log_wheel_from_scope_is_blocked();
    test_perf_reporter_waits_for_period();
    test_tick_timer_percentiles();
    test_tick_timer_boundaries();
    std::printf("%d checks, %d failures\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
