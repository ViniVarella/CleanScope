// CleanScope — game bridge: the only unit that calls Script Hook RDR2 natives.
// M1: read-only observation. No HUD, control, camera or weapon mutation exists here.
#pragma once

#include "scope_policy.h"

namespace cleanscope {

// Reads one guarded snapshot. Must be called from the script fiber (ScriptMain loop).
// Natives are queried in dependency order; once a guard fails, later fields stay Unknown.
// Not noexcept: the SDK invoke<> path (nativeCaller.h) is declared as potentially throwing.
// A native fault is NOT a C++ exception and cannot be caught here (SPEC.md 5.1.6).
[[nodiscard]] GameSnapshot read_guarded_snapshot();

// Raw value of the SDK getGameVersion() (eGameVersion). Read-only.
[[nodiscard]] int read_sdk_game_version();

} // namespace cleanscope
