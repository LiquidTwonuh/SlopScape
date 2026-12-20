#pragma once

namespace Road {
// Physical gap closers play at 85% speed. Do not extend invulnerability,
// cooldowns, teleport recovery, locomotion or basic combo clocks.
inline constexpr float MovePlayback = .85f;
inline constexpr float BranchStepDuration = .215f / MovePlayback;
}
