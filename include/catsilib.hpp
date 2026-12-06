#ifndef CATSILIB_HPP
#define CATSILIB_HPP
#include "catalyst.hpp"
#include "catsilib.h"

namespace catalyst {

/* -------------------------------------------------------------------------------------------------
 * C++ API :: SYSTEM IDENTIFICATION
 * ------------------------------------------------------------------------------------------------- */

/** The operating system family of the compiled target. */
typedef ::CATSILIB_SYSTEM SYSTEM;
/** The instruction-set architecture of the compiled target. */
typedef ::CATSILIB_ARCHITECTURE ARCHITECTURE;
static const SYSTEM SYSTEM_UNKNOWN = CATSILIB_SYSTEM_UNKNOWN;
static const SYSTEM SYSTEM_WINDOWS = CATSILIB_SYSTEM_WINDOWS;
static const SYSTEM SYSTEM_DARWIN = CATSILIB_SYSTEM_DARWIN;
static const SYSTEM SYSTEM_LINUX = CATSILIB_SYSTEM_LINUX;
static const SYSTEM SYSTEM_UNSUPPORTED = CATSILIB_SYSTEM_UNSUPPORTED;
static const ARCHITECTURE ARCHITECTURE_UNKNOWN = CATSILIB_ARCHITECTURE_UNKNOWN;
static const ARCHITECTURE ARCHITECTURE_X86 = CATSILIB_ARCHITECTURE_X86;
static const ARCHITECTURE ARCHITECTURE_X64 = CATSILIB_ARCHITECTURE_X64;
static const ARCHITECTURE ARCHITECTURE_ARM = CATSILIB_ARCHITECTURE_ARM;
static const ARCHITECTURE ARCHITECTURE_ARM64 = CATSILIB_ARCHITECTURE_ARM64;
static const ARCHITECTURE ARCHITECTURE_UNSUPPORTED = CATSILIB_ARCHITECTURE_UNSUPPORTED;

/** Get the operating system family of the compiled target. */
inline SYSTEM system_get_type(void) {
    return ::catsi_system_get_type();
}

/** Get the instruction-set architecture of the compiled target. */
inline ARCHITECTURE system_get_architecture(void) {
    return ::catsi_system_get_architecture();
}

/** Retrieve the operating system name of the compiled target. */
inline RESULT system_get_name(UTF8W output, NUINT capacity, NUINT* required) {
    return ::catsi_system_get_name(output, capacity, required);
}

/** Retrieve the running system version, using the distribution version on Linux. */
inline RESULT system_get_version(UTF8W output, NUINT capacity, NUINT* required) {
    return ::catsi_system_get_version(output, capacity, required);
}

/** Retrieve the running system's distribution name. */
inline RESULT system_get_distribution(UTF8W output, NUINT capacity, NUINT* required) {
    return ::catsi_system_get_distribution(output, capacity, required);
}

} /* namespace catalyst */
#endif /* CATSILIB_HPP */
