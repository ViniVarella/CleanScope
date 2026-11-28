// CleanScope — rules that turn raw game signals into policy guards.
// Pure functions (no SDK), derived from the M1 in-game evidence in docs/VALIDATION.md.
#pragma once

#include "scope_policy.h"

#include <cstdint>

namespace cleanscope {

// Weapon hashes observed in the M1 log (2026-11-27, RDR2 1.0.1491.50) and matching the
// JOAAT of their community names. Only optics actually seen in game are listed.
constexpr std::uint32_t kWeaponKitBinoculars = 0xF6687C5AU; // WEAPON_KIT_BINOCULARS
constexpr std::uint32_t kWeaponKitCamera = 0xC3662B7DU;     // WEAPON_KIT_CAMERA

// Weapon scope view = _IS_PLAYER_IN_SCOPE AND the first-person aim camera is rendering.
// Evidence: the native turns true ~0.2-0.3 s before the scope camera while the rifle is
// raised (and for ~0.1 s on quick aim taps that never open the scope); both fall on the
// same frame on exit. Requiring both delays entry only, never exit.
[[nodiscard]] Tri derive_weapon_scope_view(Tri in_scope_native, Tri first_person_aim_cam) noexcept;

// Non-weapon optic (binoculars / photo camera), from the current weapon.
// Evidence: binoculars set _IS_PLAYER_IN_SCOPE (and the aim camera) exactly like a rifle scope.
// An unknown weapon stays Unknown, which keeps the policy blocked.
[[nodiscard]] Tri derive_non_weapon_optic(bool weapon_known, std::uint32_t weapon_hash) noexcept;

// Weapon wheel open, from the highlighted wheel item (0 when the wheel is closed).
// Evidence: opening the wheel did NOT clear _IS_PLAYER_IN_SCOPE; the highlighted item was
// non-zero only while the wheel was open (it starts at the current weapon, even unarmed).
[[nodiscard]] Tri derive_weapon_wheel_open(std::uint32_t highlighted_item) noexcept;

} // namespace cleanscope
