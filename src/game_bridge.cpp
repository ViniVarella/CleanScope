// Every native used here was checked against (a) the local SDK natives.h (hash and
// argument count) and (b) the alloc8or RDR3 NativeDB (name and signature).
// See docs/NATIVE_EVIDENCE.md. Hash-only SDK names (_0x...) are annotated with the
// catalogued community name. Only read-only natives are called.

#include "game_bridge.h"
#include "signal_rules.h"

#include <main.h>
#include <natives.h>
#include <types.h>

namespace cleanscope {

namespace {

Tri to_tri(BOOL value) noexcept { return tri_from_bool(value != FALSE); }

// GET_CURRENT_PED_WEAPON arguments. p2/p4 have no documented semantics (NativeDB);
// the attach point is WEAPON_ATTACH_POINT_HAND_PRIMARY from eWeaponAttachPoint.
constexpr BOOL kCurrentWeaponP2 = TRUE;
constexpr int kAttachPointHandPrimary = 0;
constexpr BOOL kCurrentWeaponP4 = FALSE;

// Reads one snapshot in dependency order. Each read_* step only runs after the
// previous guard allows it; fields of skipped steps stay Unknown.
class SnapshotReader {
public:
    GameSnapshot read() {
        read_session();
        if (!in_story_mode()) return snapshot_; // never go further outside story mode
        read_ui_state();
        if (!loading_finished()) return snapshot_;
        read_player_state();
        if (!player_alive()) return snapshot_;
        read_scope_and_abilities(); // camera/scope natives only for a valid, alive player
        read_weapon_and_wheel();
        read_telemetry();
        derive_guards();
        return snapshot_;
    }

private:
    // Session (FR-10): story mode = no network game/session in progress.
    // Semantics in story mode to be confirmed by the M1 log.
    void read_session() {
        const BOOL net_game = NETWORK::NETWORK_IS_GAME_IN_PROGRESS();   // 0x10FAB35428CCC9D7
        const BOOL net_session = NETWORK::NETWORK_IS_SESSION_STARTED(); // 0x9DE624D2FC4B603F
        snapshot_.tel_net_game_in_progress = to_tri(net_game);
        snapshot_.tel_net_session_started = to_tri(net_session);
        snapshot_.story_session = tri_from_bool(net_game == FALSE && net_session == FALSE);
    }

    void read_ui_state() {
        snapshot_.loading_screen = to_tri(DLC2::GET_IS_LOADING_SCREEN_ACTIVE()); // 0x71D4BF5890659B0C
        snapshot_.screen_faded_out = to_tri(CAM::IS_SCREEN_FADED_OUT());          // 0xF5472C80DF2FF847
        snapshot_.screen_fading = tri_from_bool(CAM::IS_SCREEN_FADING_OUT() != FALSE || // 0x02F39BEFE7B88D00
                                                CAM::IS_SCREEN_FADING_IN() != FALSE);   // 0x0CECCC63FFA2EF24
        snapshot_.pause_menu = to_tri(UI::IS_PAUSE_MENU_ACTIVE());                // 0x535384D6067BA42E
    }

    // Pattern from the SDK sample Pools/script.cpp.
    void read_player_state() {
        player_ = PLAYER::PLAYER_ID();     // 0x217E9DC48139933D
        ped_ = PLAYER::PLAYER_PED_ID();    // 0x096275889B8E0EE0
        if (ENTITY::DOES_ENTITY_EXIST(ped_) == FALSE) { // 0xD42BD6EB2E0F1677
            snapshot_.player_valid = Tri::False;
            return;
        }
        snapshot_.player_valid = to_tri(PLAYER::IS_PLAYER_PLAYING(player_));      // 0xBFFB35986CAAE58C
        snapshot_.player_dead = to_tri(ENTITY::IS_ENTITY_DEAD(ped_));             // 0x7D5B1F88E7504BBA
        snapshot_.player_control = to_tri(PLAYER::IS_PLAYER_CONTROL_ON(player_)); // 0x7964097FCE4C244B
    }

    void read_scope_and_abilities() {
        const auto player_arg = static_cast<DWORD>(player_);
        snapshot_.tel_in_scope_native = to_tri(PLAYER::_0x04D7F33640662FA2(player_arg));    // _IS_PLAYER_IN_SCOPE
        snapshot_.tel_first_person_aim_cam = to_tri(CAM::IS_FIRST_PERSON_AIM_CAM_ACTIVE()); // 0xF63134C54B6EC212
        snapshot_.dead_eye = to_tri(PLAYER::_0xB16223CB7DA965F0(player_arg));          // _IS_SPECIAL_ABILITY_ACTIVE
        snapshot_.eagle_eye = to_tri(PLAYER::_0x45AB66D02B601FA7(player_arg)); // _IS_SECONDARY_SPECIAL_ABILITY_ACTIVE
    }

    void read_weapon_and_wheel() {
        snapshot_.tel_weapon_hash = read_current_weapon();
        snapshot_.tel_wheel_highlighted =
            static_cast<std::uint32_t>(UI::_0x9C409BBC492CB5B1()); // _HUD_GET_INVENTORY_WHEEL_CURRENTLY_HIGHLIGHTED
    }

    void read_telemetry() {
        snapshot_.tel_full_first_person = tri_from_bool(CAM::_0xD1BA66940E94C547() != 0); // _IS_IN_FULL_FIRST_PERSON_MODE
        snapshot_.tel_free_aiming = to_tri(PLAYER::IS_PLAYER_FREE_AIMING(player_));         // 0x936F967D4BE1CE9D
        snapshot_.tel_gameplay_cam_rendering = to_tri(CAM::IS_GAMEPLAY_CAM_RENDERING());   // 0x8660EA714834E412
        snapshot_.tel_aim_zoom = CAM::_GET_GAMEPLAY_CAM_ZOOM(); // 0xB4132CA1B0EE1365 GET_FIRST_PERSON_AIM_CAM_ZOOM_FACTOR
        snapshot_.tel_final_fov = CAM::_0x04AF77971E508F6A();   // GET_FINAL_RENDERED_CAM_FOV
        snapshot_.tel_cam_floats_valid = true;
    }

    // Policy guards from raw signals; the rules and their evidence live in signal_rules.h.
    void derive_guards() noexcept {
        snapshot_.weapon_scope_view =
            derive_weapon_scope_view(snapshot_.tel_in_scope_native, snapshot_.tel_first_person_aim_cam);
        snapshot_.non_weapon_optic = derive_non_weapon_optic(snapshot_.tel_weapon_hash != 0, snapshot_.tel_weapon_hash);
        snapshot_.weapon_wheel_open = derive_weapon_wheel_open(snapshot_.tel_wheel_highlighted);
    }

    [[nodiscard]] std::uint32_t read_current_weapon() const {
        Hash weapon = 0;
        const BOOL found = WEAPON::GET_CURRENT_PED_WEAPON(ped_, &weapon, kCurrentWeaponP2, kAttachPointHandPrimary,
                                                          kCurrentWeaponP4); // 0x3A87E44BB9A01D54
        return found != FALSE ? static_cast<std::uint32_t>(weapon) : 0U;
    }

    [[nodiscard]] bool in_story_mode() const noexcept { return snapshot_.story_session == Tri::True; }
    [[nodiscard]] bool loading_finished() const noexcept { return snapshot_.loading_screen == Tri::False; }
    [[nodiscard]] bool player_alive() const noexcept {
        return snapshot_.player_valid == Tri::True && snapshot_.player_dead == Tri::False;
    }

    GameSnapshot snapshot_{};
    Player player_ = 0;
    Ped ped_ = 0;
};

} // namespace

int read_sdk_game_version() {
    return static_cast<int>(getGameVersion());
}

GameSnapshot read_guarded_snapshot() {
    return SnapshotReader{}.read();
}

} // namespace cleanscope
