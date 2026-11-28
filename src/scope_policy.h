// CleanScope — pure decision policy (SPEC.md §5.2).
// No SDK or game headers here: this unit is compiled and tested without RDR2.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace cleanscope {

// Tri-state signal: "Unknown" is never interpreted as a valid/safe value.
enum class Tri : std::uint8_t { Unknown = 0, False = 1, True = 2 };

constexpr Tri tri_from_bool(bool value) noexcept { return value ? Tri::True : Tri::False; }
const char* tri_name(Tri value) noexcept;

// One observation of the game per script tick. Filled only by the game bridge.
// Every field that the bridge could not read safely stays Unknown.
// The tel_ prefix marks telemetry: logged for diagnosis, never used by decide().
struct GameSnapshot {
    // Session / global state
    Tri story_session = Tri::Unknown;     // true = story mode recognised (not online)
    Tri loading_screen = Tri::Unknown;
    Tri screen_faded_out = Tri::Unknown;
    Tri screen_fading = Tri::Unknown;     // fading in or out (transition)
    Tri pause_menu = Tri::Unknown;

    // Player
    Tri player_valid = Tri::Unknown;      // ped exists and player is playing
    Tri player_dead = Tri::Unknown;
    Tri player_control = Tri::Unknown;    // false in cutscenes / scripted control loss

    // Scope / UI (derived in signal_rules.h from M1 in-game evidence)
    Tri weapon_scope_view = Tri::Unknown; // _IS_PLAYER_IN_SCOPE AND first-person aim camera
    Tri weapon_wheel_open = Tri::Unknown; // highlighted wheel item != 0
    Tri non_weapon_optic = Tri::Unknown;  // current weapon is binoculars / photo camera

    // Abilities
    Tri dead_eye = Tri::Unknown;          // candidate: _IS_SPECIAL_ABILITY_ACTIVE
    Tri eagle_eye = Tri::Unknown;         // candidate: _IS_SECONDARY_SPECIAL_ABILITY_ACTIVE

    // Telemetry (raw inputs of the derived fields above are kept for the log)
    Tri tel_in_scope_native = Tri::Unknown; // raw _IS_PLAYER_IN_SCOPE
    Tri tel_first_person_aim_cam = Tri::Unknown;
    Tri tel_full_first_person = Tri::Unknown;
    Tri tel_free_aiming = Tri::Unknown;
    Tri tel_gameplay_cam_rendering = Tri::Unknown;
    Tri tel_net_game_in_progress = Tri::Unknown;
    Tri tel_net_session_started = Tri::Unknown;
    std::uint32_t tel_weapon_hash = 0;         // 0 = unknown / none
    std::uint32_t tel_wheel_highlighted = 0;   // 0 = unknown / none
    float tel_aim_zoom = 0.0F;
    float tel_final_fov = 0.0F;
    bool tel_cam_floats_valid = false;
};

// Single list of the snapshot's tri-state fields, in log order. Change detection and
// log formatting both iterate it, so a new field is added in exactly one place.
struct TriField {
    const char* log_name;
    Tri GameSnapshot::*member;
    bool starts_log_group; // log prints "|" before this field
};

constexpr std::size_t kTriFieldCount = 20;
const std::array<TriField, kTriFieldCount>& tri_fields() noexcept;

// Build/session configuration of the effect. All defaults are the safe ones.
struct PolicyConfig {
    bool diagnostic_only = true;          // M1: always true
    bool effect_compiled = false;         // CLEANSCOPE_ENABLE_EXPERIMENTAL_HUD
    bool backend_available = false;       // an effect backend exists in this build
    bool backend_validated = false;       // in-game evidence approved (M2 gate)
    bool backend_validated_dead_eye = false; // approved preserving Dead Eye marks
    bool error_latched = false;           // a known error disabled the effect
};

enum class Action : std::uint8_t { NoMutation = 0, HideRedundantReticleThisFrame = 1 };

// First reason that blocked the mutation (for diagnostics and tests).
enum class Reason : std::uint8_t {
    Eligible = 0,
    DiagnosticOnly,
    EffectNotCompiled,
    BackendUnavailable,
    BackendNotValidated,
    ErrorLatched,
    NotStorySession,
    Loading,
    ScreenFaded,
    Transition,
    Paused,
    PlayerInvalid,
    PlayerDead,
    NoControl,
    NotInScope,
    WeaponWheel,
    NonWeaponOptic,
    EagleEye,
    DeadEyeNotValidated,
};

const char* reason_name(Reason reason) noexcept;

struct Decision {
    Action action = Action::NoMutation;
    Reason reason = Reason::DiagnosticOnly;
};

// Pure, allocation-free decision. Any Unknown guard => NoMutation.
[[nodiscard]] Decision decide(const PolicyConfig& config, const GameSnapshot& snapshot) noexcept;

// Minimal effect port so integration can be tested with a mock.
class EffectPort {
public:
    virtual void hide_redundant_reticle_this_frame() noexcept = 0;

protected:
    EffectPort() = default;
    ~EffectPort() = default; // not deletable through the interface
    EffectPort(const EffectPort&) = default;
    EffectPort& operator=(const EffectPort&) = default;
    EffectPort(EffectPort&&) = default;
    EffectPort& operator=(EffectPort&&) = default;
};

// One tick: decide and, only if eligible and a port is present, call the effect once.
Decision run_tick(const PolicyConfig& config, const GameSnapshot& snapshot, EffectPort* effect) noexcept;

// True if any discrete (non-float) field differs. Floats are logged, not compared,
// to avoid per-frame log spam.
[[nodiscard]] bool discrete_state_changed(const GameSnapshot& a, const GameSnapshot& b) noexcept;

} // namespace cleanscope
