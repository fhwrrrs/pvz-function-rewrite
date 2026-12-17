// Standalone wire-format regression test. The optional original and legacy
// .dat inputs are read-only; don't commit private saves with this test.
#include "../../../Lawn/System/SaveGameWin32Compat.h"

#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <vector>

using namespace PvzWin32Save;

static const std::uint32_t kOriginalBuildDate = 0xB7EFF6A8U;
static const std::uint32_t kMagic = 0xFEEDDEADU;

static void Check(bool valid, const char* problem)
{
    if (!valid)
        throw std::runtime_error(problem);
}

static std::uint32_t ReadLE(const unsigned char* bytes)
{
    return static_cast<std::uint32_t>(bytes[0]) |
           (static_cast<std::uint32_t>(bytes[1]) << 8) |
           (static_cast<std::uint32_t>(bytes[2]) << 16) |
           (static_cast<std::uint32_t>(bytes[3]) << 24);
}

static std::int32_t AsInt(const unsigned char* bytes)
{
    std::int32_t value;
    std::memcpy(&value, bytes, sizeof(value));
    return value;
}

static void SyntheticTest()
{
    Check(IsCompatibleDate(kOriginalBuildDate, kOriginalBuildDate), "canonical stamp rejected");
    Check(IsCompatibleDate(kOldCppBuildDate, kOriginalBuildDate), "old C++ stamp rejected");
    Check(!IsCompatibleDate(0xDD6034E7U, kOriginalBuildDate), "Linux LP64 stamp accepted");
    Check(!IsCompatibleDate(0U, kOriginalBuildDate), "unrelated stamp accepted");
    Check(!IsChallengeSize(kOriginalChallengeSize - 1) && !IsChallengeSize(kWideChallengeSize + 1),
          "unrecognized wire size accepted");

    OriginalBytes narrow{};
    narrow[kMouseCapture + 1] = 0x7f;
    narrow[kMouseCapture + 2] = 0xff;
    narrow[kMouseCapture + 3] = 0x80;
    narrow[kFirstFlag] = 1;
    narrow[kFirstFlag + kEatenFlags] = 1;
    narrow[kOriginalTail - 1] = 0x99;
    narrow[kOriginalTail] = 0xdb;
    narrow[kOriginalBowlingLine + 1] = 0xc6;
    narrow[kOriginalBowlingLine + 2] = 0xbe;
    narrow[kOriginalBowlingLine + 3] = 0xa5;
    narrow[kOriginalChallengeSize - 1] = 0xeb;

    WideBytes state{};
    state[0] = 0x30;
    state[4] = 0x14;
    Check(DecodeChallenge(narrow.data(), narrow.size(), state), "valid narrow state not decoded");
    Check(state[0] == 0x30 && state[4] == 0x14, "live pointers overwritten");
    Check(AsInt(state.data() + kMouseCapture) == 0, "nonzero padding turned false capture into true");
    Check(AsInt(state.data() + kWideBowlingLine) == 0, "Bowling padding turned false into true");
    Check(AsInt(state.data() + kFirstFlag) == 1, "first eaten flag did not widen");
    Check(AsInt(state.data() + kFirstFlag + sizeof(std::int32_t) * kEatenFlags) == 1,
          "first upgrade flag did not widen");
    Check(state[kWideTail] == 0xdb && state[kWideChallengeSize - 1] == 0xeb, "Challenge tail changed");

    const OriginalBytes encoded = EncodeOriginalChallenge(state);
    Check(encoded[kMouseCapture] == 0 && encoded[kMouseCapture + 3] == 0, "capture or padding not canonical");
    Check(encoded[kOriginalTail - 1] == 0, "flag padding not canonical");
    Check(ReadLE(encoded.data() + kOriginalBowlingLine) == 0, "Bowling flag or padding not canonical");
    Check(encoded[kFirstFlag] == 1 && encoded[kFirstFlag + kEatenFlags] == 1, "flag failed to round-trip");
    Check(encoded[kOriginalTail] == 0xdb && encoded[kOriginalChallengeSize - 1] == 0xeb, "tail did not round-trip");

    narrow[kFirstFlag + 3] = 0xff;
    const WideBytes before(state);
    Check(!DecodeChallenge(narrow.data(), narrow.size(), state) && state == before,
          "invalid compact bool accepted or altered destination");
    Check(!DecodeChallenge(narrow.data(), narrow.size() - 1, state) && state == before,
          "unknown length accepted or altered destination");

    WideBytes oldWide = state;
    oldWide[0] = 0x99;
    const std::int32_t legacyTrue = -1;
    std::memcpy(oldWide.data() + kMouseCapture, &legacyTrue, sizeof(legacyTrue));
    Check(DecodeChallenge(oldWide.data(), oldWide.size(), state) && state[0] == 0x30, "legacy state not decoded");
    StoreWideFlag(state.data() + kWideBowlingLine, true);
    const OriginalBytes migrated = EncodeOriginalChallenge(state);
    Check(migrated[kMouseCapture] == 1, "signed legacy truthiness failed to normalize to 1");
    Check(ReadLE(migrated.data() + kOriginalBowlingLine) == 1, "true Bowling flag failed to round-trip");
    WideBytes widened(state);
    Check(DecodeChallenge(migrated.data(), migrated.size(), widened) &&
          AsInt(widened.data() + kWideBowlingLine) == 1, "true Bowling flag did not widen");
}

static void SuppliedSampleTest(const char* path, bool legacy)
{
    std::ifstream file(path, std::ios::binary);
    Check(static_cast<bool>(file), "could not open optional save sample read-only");
    const std::vector<unsigned char> bytes((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    const std::size_t challengeSize = legacy ? kWideChallengeSize : kOriginalChallengeSize;
    const std::size_t musicSize = 0x4c;
    Check(bytes.size() > 20 + 0x564c + challengeSize + musicSize + 12, "sample too short");
    Check(ReadLE(bytes.data()) == 12 && ReadLE(bytes.data() + 4) == kMagic &&
          ReadLE(bytes.data() + 8) == 2 && ReadLE(bytes.data() + 16) == 0x564c, "incompatible sample header or Board");
    const std::uint32_t date = ReadLE(bytes.data() + 12);
    Check(date == (legacy ? kOldCppBuildDate : kOriginalBuildDate) && IsCompatibleDate(date, kOriginalBuildDate),
          "unexpected sample build-date stamp");
    const std::size_t footer = bytes.size() - 4;
    const std::size_t music = footer - 4 - musicSize;
    const std::size_t challenge = music - 4 - challengeSize;
    Check(ReadLE(bytes.data() + footer) == kMagic && ReadLE(bytes.data() + music) == musicSize &&
          ReadLE(bytes.data() + challenge) == challengeSize, "sample Challenge/Music boundary did not match");

    WideBytes decoded{};
    decoded[0] = 0xc3;  // Simulated live pointer, not the sampled process address.
    Check(DecodeChallenge(bytes.data() + challenge + 4, challengeSize, decoded), "sample Challenge rejected");
    Check(decoded[0] == 0xc3, "sample replaced a live pointer");
    const OriginalBytes output = EncodeOriginalChallenge(decoded);
    Check(output.size() == kOriginalChallengeSize, "write does not emit original Challenge size");
    WideBytes roundTrip(decoded);
    Check(DecodeChallenge(output.data(), output.size(), roundTrip) && roundTrip == decoded, "sample Challenge round-trip changed");
    if (!legacy)
    {
        const auto* source = bytes.data() + challenge + 4;
        Check(std::memcmp(output.data() + kMousePosition, source + kMousePosition,
                          kFirstFlag - kMousePosition + kFlagCount) == 0 &&
              std::memcmp(output.data() + kOriginalTail, source + kOriginalTail,
                          kOriginalBowlingLine - kOriginalTail) == 0 &&
              output[kOriginalBowlingLine] == source[kOriginalBowlingLine] &&
              std::memcmp(output.data() + kOriginalBowlingLine + 4, source + kOriginalBowlingLine + 4,
                          kOriginalChallengeSize - kOriginalBowlingLine - 4) == 0,
              "original semantic payload did not round-trip");
    }
}

int main(int argc, char** argv)
{
    try
    {
        SyntheticTest();
        std::cout << "PASS: compact and legacy Challenge wire contracts, flags, padding, header and invalid lengths\n";
        if (argc == 3)
        {
            SuppliedSampleTest(argv[1], false);
            SuppliedSampleTest(argv[2], true);
            std::cout << "PASS: supplied original and legacy Challenge blocks, read-only decode and compact round-trip\n";
        }
        else
        {
            Check(argc == 1, "pass original and legacy samples together, or pass no samples");
        }
    }
    catch (const std::exception& error)
    {
        std::cerr << "FAIL: " << error.what() << '\n';
        return 1;
    }
}
