#include "scope_policy.h"

#include <optional>

namespace cleanscope {

const char* tri_name(Tri value) noexcept {
    switch (value) {
    case Tri::True: return "1";
    case Tri::False: return "0";
    case Tri::Unknown: break;
    }
    return "?";
}

const char* reason_name(Reason reason) noexcept {
    switch (reason) {
    case Reason::Eligible: return "eligible";
    case Reason::DiagnosticOnly: return "diagnostic_only";
    case Reason::EffectNotCompiled: return "effect_not_compiled";
    case Reason::BackendUnavailable: return "backend_unavailable";
    case Reason::BackendNotValidated: return "backend_not_validated";
    case Reason::ErrorLatched: return "error_latched";
    case Reason::NotStorySession: return "not_story_session";
    case Reason::Loading: return "loading";
    case Reason::ScreenFaded: return "screen_faded";
    case Reason::Transition: return "transition";
    case Reason::Paused: return "paused";
    case Reason::PlayerInvalid: return "player_invalid";
    case Reason::PlayerDead: return "player_dead";
    case Reason::NoControl: return "no_control";
    case Reason::NotInScope: return "not_in_scope";
    case Reason::WeaponWheel: return "weapon_wheel";
    case Reason::NonWeaponOptic: return "non_weapon_optic";
    case Reason::EagleEye: return "eagle_eye";
    case Reason::DeadEyeNotValidated: return "dead_eye_not_validated";
    }
    return "unknown_reason";
}

const std::array<TriField, kTriFieldCount>& tri_fields() noexcept {
    using S = GameSnapshot;
    static constexpr std::array<TriField, kTriFieldCount> kFields{{
        {"story", &S::story_session, false},
        {"load", &S::loading_screen, false},
        {"faded", &S::screen_faded_out, false},
        {"fading", &S::screen_fading, false},
        {"pause", &S::pause_menu, false},
        {"pvalid", &S::player_valid, true},
        {"dead", &S::player_dead, false},
        {"ctrl", &S::player_control, false},
        {"SCOPE", &S::weapon_scope_view, true},
        {"wheel", &S::weapon_wheel_open, false},
        {"optic", &S::non_weapon_optic, false},
        {"deadeye", &S::dead_eye, false},
        {"eagle", &S::eagle_eye, false},
        {"inscope", &S::tel_in_scope_native, true},
        {"fpaim", &S::tel_first_person_aim_cam, false},
        {"fullfp", &S::tel_full_first_person, false},
        {"freeaim", &S::tel_free_aiming, false},
        {"gcam", &S::tel_gameplay_cam_rendering, false},
        {"ngame", &S::tel_net_game_in_progress, false},
        {"nsess", &S::tel_net_session_started, false},
    }};
    return kFields;
}

namespace {

using Block = std::optional<Reason>;

// A guard passes only when its value is known and equals the required value.
constexpr bool is_true(Tri value) noexcept { return value == Tri::True; }
constexpr bool is_false(Tri value) noexcept { return value == Tri::False; }

// Build / backend gates: diagnostics never mutate.
Block build_block(const PolicyConfig& config) noexcept {
    if (config.diagnostic_only) return Reason::DiagnosticOnly;
    if (!config.effect_compiled) return Reason::EffectNotCompiled;
    if (!config.backend_available) return Reason::BackendUnavailable;
    if (!config.backend_validated) return Reason::BackendNotValidated;
    if (config.error_latched) return Reason::ErrorLatched;
    return std::nullopt;
}

// Session and global UI state. Unknown counts as blocked.
Block world_block(const GameSnapshot& snapshot) noexcept {
    if (!is_true(snapshot.story_session)) return Reason::NotStorySession;
    if (!is_false(snapshot.loading_screen)) return Reason::Loading;
    if (!is_false(snapshot.screen_faded_out)) return Reason::ScreenFaded;
    if (!is_false(snapshot.screen_fading)) return Reason::Transition;
    if (!is_false(snapshot.pause_menu)) return Reason::Paused;
    return std::nullopt;
}

Block player_block(const GameSnapshot& snapshot) noexcept {
    if (!is_true(snapshot.player_valid)) return Reason::PlayerInvalid;
    if (!is_false(snapshot.player_dead)) return Reason::PlayerDead;
    if (!is_true(snapshot.player_control)) return Reason::NoControl;
    return std::nullopt;
}

// Scope view and UI blockers.
Block scope_block(const GameSnapshot& snapshot) noexcept {
    if (!is_true(snapshot.weapon_scope_view)) return Reason::NotInScope;
    if (!is_false(snapshot.weapon_wheel_open)) return Reason::WeaponWheel;
    if (!is_false(snapshot.non_weapon_optic)) return Reason::NonWeaponOptic;
    if (!is_false(snapshot.eagle_eye)) return Reason::EagleEye;
    return std::nullopt;
}

// Dead Eye: only with a backend validated for that combination; unknown never passes.
Block dead_eye_block(const PolicyConfig& config, const GameSnapshot& snapshot) noexcept {
    if (is_false(snapshot.dead_eye)) return std::nullopt;
    if (is_true(snapshot.dead_eye) && config.backend_validated_dead_eye) return std::nullopt;
    return Reason::DeadEyeNotValidated;
}

constexpr Decision blocked(Reason reason) noexcept { return Decision{Action::NoMutation, reason}; }

} // namespace

Decision decide(const PolicyConfig& config, const GameSnapshot& snapshot) noexcept {
    if (const Block b = build_block(config)) return blocked(*b);
    if (const Block b = world_block(snapshot)) return blocked(*b);
    if (const Block b = player_block(snapshot)) return blocked(*b);
    if (const Block b = scope_block(snapshot)) return blocked(*b);
    if (const Block b = dead_eye_block(config, snapshot)) return blocked(*b);
    return Decision{Action::HideRedundantReticleThisFrame, Reason::Eligible};
}

Decision run_tick(const PolicyConfig& config, const GameSnapshot& snapshot, EffectPort* effect) noexcept {
    const Decision decision = decide(config, snapshot);
    if (decision.action == Action::HideRedundantReticleThisFrame && effect != nullptr) {
        effect->hide_redundant_reticle_this_frame();
    }
    return decision;
}

bool discrete_state_changed(const GameSnapshot& a, const GameSnapshot& b) noexcept {
    for (const TriField& field : tri_fields()) {
        if (a.*field.member != b.*field.member) return true;
    }
    return a.tel_weapon_hash != b.tel_weapon_hash || a.tel_wheel_highlighted != b.tel_wheel_highlighted;
}

} // namespace cleanscope
