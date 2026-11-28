#include "signal_rules.h"

namespace cleanscope {

Tri derive_weapon_scope_view(Tri in_scope_native, Tri first_person_aim_cam) noexcept {
    if (in_scope_native == Tri::False || first_person_aim_cam == Tri::False) return Tri::False;
    if (in_scope_native == Tri::True && first_person_aim_cam == Tri::True) return Tri::True;
    return Tri::Unknown;
}

Tri derive_non_weapon_optic(bool weapon_known, std::uint32_t weapon_hash) noexcept {
    if (!weapon_known) return Tri::Unknown;
    switch (weapon_hash) {
    case kWeaponKitBinoculars:
    case kWeaponKitBinocularsImproved:
    case kWeaponKitCamera:
    case kWeaponKitCameraAdvanced:
        return Tri::True;
    default:
        return Tri::False;
    }
}

Tri derive_weapon_wheel_open(std::uint32_t highlighted_item) noexcept {
    return tri_from_bool(highlighted_item != 0);
}

} // namespace cleanscope
