#pragma once
#include <cstddef>
#include <cstdint>

namespace config {
    inline constexpr wchar_t kProcessName[] = L"RobRun.exe";
    inline constexpr wchar_t kWindowTitle[] = L"RobRun";

    // Values transcribed from the supplied RobRun 1.1.0.5 source.
    // These are module-relative offsets, not verified symbols.
    inline constexpr std::uintptr_t kPlayerBaseOffset  = 0x00B2A4E8;
    inline constexpr std::uintptr_t kPlayerCountOffset = 0x00B2A4EC;
    inline constexpr std::uintptr_t kCameraMatrixOffset = 0x00B2A4F0;

    inline constexpr std::uintptr_t kPlayerNameOffset   = 0x28;
    inline constexpr std::uintptr_t kPlayerPosXOffset   = 0x14;
    inline constexpr std::uintptr_t kPlayerPosYOffset   = 0x18;
    inline constexpr std::uintptr_t kPlayerPosZOffset   = 0x1C;
    inline constexpr std::uintptr_t kPlayerHealthOffset = 0x30;
    inline constexpr std::uintptr_t kPlayerTeamOffset   = 0x34;
    inline constexpr std::uintptr_t kPlayerAliveOffset  = 0x38;

    // Preserved from the supplied code. The source treats each entry as a
    // 32-bit pointer spaced 0x54 bytes apart; this layout needs runtime validation.
    inline constexpr std::uintptr_t kPlayerEntryStride = 0x54;

    // The supplied Python code uses read_int() for pointers. This build
    // therefore reads 32-bit target pointers even though this EXE is x64.
    using TargetPointer = std::uint32_t;

    inline constexpr std::uint32_t kMaxPlayers = 99;
    inline constexpr float kMaxDistance = 100.0f;
    inline constexpr unsigned kRefreshIntervalMs = 16;
}
