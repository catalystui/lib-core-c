#ifndef CATSILIB_H
#define CATSILIB_H
#include "catalyst.h"

/* -------------------------------------------------------------------------------------------------
 * C API :: SYSTEM IDENTIFICATION
 * ------------------------------------------------------------------------------------------------- */

#if TARGET_PLATFORM_WIN32 && defined(CATSILIB_EXPORTS)
    #define CATSILIB_API __declspec(dllexport)
#elif TARGET_PLATFORM_WIN32 && defined(CATSILIB_USE_DLL)
    #define CATSILIB_API __declspec(dllimport)
#elif !TARGET_PLATFORM_WIN32 && (defined(__GNUC__) || defined(__clang__))
    #define CATSILIB_API __attribute__((visibility("default")))
#else
    #define CATSILIB_API
#endif

/** The operating system family of the compiled target. */
typedef CATALYST_BYTE CATSILIB_SYSTEM;
enum {
    CATSILIB_SYSTEM_UNKNOWN     = 0x00,
    CATSILIB_SYSTEM_WINDOWS     = 0x01,
    CATSILIB_SYSTEM_DARWIN      = 0x02,
    CATSILIB_SYSTEM_LINUX       = 0x03,
    CATSILIB_SYSTEM_UNSUPPORTED = 0xFF
};

/** The instruction-set architecture of the compiled target. */
typedef CATALYST_BYTE CATSILIB_ARCHITECTURE;
enum {
    CATSILIB_ARCHITECTURE_UNKNOWN     = 0x00,
    CATSILIB_ARCHITECTURE_X86         = 0x01,
    CATSILIB_ARCHITECTURE_X64         = 0x02,
    CATSILIB_ARCHITECTURE_ARM         = 0x03,
    CATSILIB_ARCHITECTURE_ARM64       = 0x04,
    CATSILIB_ARCHITECTURE_UNSUPPORTED = 0xFF
};

#ifdef __cplusplus
extern "C" {
#endif

/** Get the operating system family of the compiled target. */
CATSILIB_API CATSILIB_SYSTEM catsi_system_get_type(void);

/** Get the instruction-set architecture of the compiled target. */
CATSILIB_API CATSILIB_ARCHITECTURE catsi_system_get_architecture(void);

/** Retrieve the operating system name of the compiled target. */
CATSILIB_API CATALYST_RESULT catsi_system_get_name(CATALYST_UTF8W output, CATALYST_NUINT capacity, CATALYST_NUINT* required);

/** Retrieve the running system version, using the distribution version on Linux. */
CATSILIB_API CATALYST_RESULT catsi_system_get_version(CATALYST_UTF8W output, CATALYST_NUINT capacity, CATALYST_NUINT* required);

/** Retrieve the running system's distribution name. */
CATSILIB_API CATALYST_RESULT catsi_system_get_distribution(CATALYST_UTF8W output, CATALYST_NUINT capacity, CATALYST_NUINT* required);

#ifdef __cplusplus
}
#endif

#endif /* CATSILIB_H */
