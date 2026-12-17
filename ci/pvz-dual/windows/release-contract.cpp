// Compile-only attestation for the actual Windows Release configuration.
#include <vector>

#if !defined(_MSC_VER) || !defined(_M_IX86) || !defined(NDEBUG) || defined(_DEBUG)
#error Windows distribution requires an MSVC x86 non-Debug Release build.
#endif

#if !defined(_MT) || defined(_DLL) || !defined(PVZ_WINDOWS_RELEASE_COMPAT)
#error Windows distribution requires the static retail CRT and compatibility flags.
#endif
static_assert(_ITERATOR_DEBUG_LEVEL == 0, "Windows distribution must use retail STL.");
