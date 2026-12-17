#ifndef PVZ_SAVEGAME_WIN32_COMPAT_H
#define PVZ_SAVEGAME_WIN32_COMPAT_H

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace PvzWin32Save
{
constexpr std::uint32_t kOldCppBuildDate = 0x5B8C8F8AU;
constexpr std::size_t kOriginalChallengeSize = 0xBC;
constexpr std::size_t kWideChallengeSize = 0x164;
constexpr std::size_t kMouseCapture = 0x08;
constexpr std::size_t kMousePosition = 0x0C;
constexpr std::size_t kFirstFlag = 0x14;
constexpr std::size_t kEatenFlags = 9 * 6;
constexpr std::size_t kUpgradeFlags = 3;
constexpr std::size_t kFlagCount = kEatenFlags + kUpgradeFlags;
constexpr std::size_t kOriginalTail = 0x50;
constexpr std::size_t kWideTail = 0xF8;
// The original constructor also writes a single byte for mShowBowlingLine.
constexpr std::size_t kOriginalBowlingLine = 0x64;
constexpr std::size_t kWideBowlingLine = kWideTail + kOriginalBowlingLine - kOriginalTail;
constexpr std::size_t kTailSize = kOriginalChallengeSize - kOriginalTail;
using OriginalBytes = std::array<unsigned char, kOriginalChallengeSize>;
using WideBytes = std::array<unsigned char, kWideChallengeSize>;

static_assert(kWideChallengeSize - kWideTail == kTailSize, "Challenge tail size must match");
static_assert(kFirstFlag + kFlagCount * sizeof(std::int32_t) == kWideTail, "Invalid wide flag array layout");

inline bool IsCompatibleDate(std::uint32_t date, std::uint32_t originalDate)
{
    return date == originalDate || date == kOldCppBuildDate;
}

inline bool IsChallengeSize(std::size_t size)
{
    return size == kOriginalChallengeSize || size == kWideChallengeSize;
}

inline unsigned char FlagForOriginal(const unsigned char* state)
{
    std::int32_t value;
    std::memcpy(&value, state, sizeof(value));
    return value != 0 ? 1 : 0;
}

inline void StoreWideFlag(unsigned char* state, bool flag)
{
    const std::int32_t value = flag ? 1 : 0;
    std::memcpy(state, &value, sizeof(value));
}

// The original has one byte per flag, plus padding before the X/Y fields and
// after the two arrays. The current runtime slots are ordinary 32-bit ints.
inline OriginalBytes EncodeOriginalChallenge(const WideBytes& state)
{
    OriginalBytes file{};
    std::memcpy(file.data(), state.data(), kMouseCapture);
    file[kMouseCapture] = FlagForOriginal(state.data() + kMouseCapture);
    std::memcpy(file.data() + kMousePosition, state.data() + kMousePosition, kFirstFlag - kMousePosition);
    for (std::size_t i = 0; i < kFlagCount; ++i)
        file[kFirstFlag + i] = FlagForOriginal(state.data() + kFirstFlag + i * sizeof(std::int32_t));
    std::memcpy(file.data() + kOriginalTail, state.data() + kWideTail, kTailSize);
    file[kOriginalBowlingLine] = FlagForOriginal(state.data() + kWideBowlingLine);
    std::memset(file.data() + kOriginalBowlingLine + 1, 0, 3);
    return file;
}

// The first two words in the old layouts are process pointers. Keep the live
// values already in state, just as FixBoardAfterLoad rebinds them on success.
inline bool DecodeChallenge(const unsigned char* file, std::size_t size, WideBytes& state)
{
    if (size == kWideChallengeSize)
    {
        std::memcpy(state.data() + kMouseCapture, file + kMouseCapture, size - kMouseCapture);
        return true;
    }
    if (size != kOriginalChallengeSize || file[kMouseCapture] > 1 || file[kOriginalBowlingLine] > 1)
        return false;
    for (std::size_t i = 0; i < kFlagCount; ++i)
        if (file[kFirstFlag + i] > 1)
            return false;

    StoreWideFlag(state.data() + kMouseCapture, file[kMouseCapture] != 0);
    std::memcpy(state.data() + kMousePosition, file + kMousePosition, kFirstFlag - kMousePosition);
    for (std::size_t i = 0; i < kFlagCount; ++i)
        StoreWideFlag(state.data() + kFirstFlag + i * sizeof(std::int32_t), file[kFirstFlag + i] != 0);
    std::memcpy(state.data() + kWideTail, file + kOriginalTail, kTailSize);
    StoreWideFlag(state.data() + kWideBowlingLine, file[kOriginalBowlingLine] != 0);
    return true;
}
}

#endif
