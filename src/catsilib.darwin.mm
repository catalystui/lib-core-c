#include "cmakecfg.h"
#if TARGET_PLATFORM_DARWIN
#include "catsilib.internal.hpp"
#include <errno.h>
#include <sys/utsname.h>

using namespace catalyst;

/* uname provides a terminated Darwin release; match known macOS release families. */
static UTF8 system_id_macos_release_name(UTF8 release) {
    if (release[0] < '1' || release[0] > '9') return 0;
    if (release[1] < '0' || release[1] > '9' || release[2] != '.') return 0;
    BYTE major = (BYTE) ((BYTE) (release[0] - '0') * (BYTE) 10 + (BYTE) (release[1] - '0'));
    switch (major) {
        case 16: return (UTF8) "Sierra";
        case 17: return (UTF8) "High Sierra";
        case 18: return (UTF8) "Mojave";
        case 19: return (UTF8) "Catalina";
        case 20: return (UTF8) "Big Sur";
        case 21: return (UTF8) "Monterey";
        case 22: return (UTF8) "Ventura";
        case 23: return (UTF8) "Sonoma";
        case 24: return (UTF8) "Sequoia";
        case 25: return (UTF8) "Tahoe";
        case 27: return (UTF8) "Golden Gate";
        default: return 0;
    }
}

CATALYST_RESULT system_id_platform_get(SYSTEM_ID_FIELD field, UTF8W output, NUINT capacity, NUINT* required) {
    struct utsname system;
    if (uname(&system) != 0) return RESULT(system_id_errno_status(errno), field, 0x19, 0);
    UTF8 release = (UTF8) system.release;
    if (field == SYSTEM_ID_FIELD_RELEASE) {
        UTF8 name = system_id_macos_release_name(release);
        if (name == 0) return RESULT(STATUS_CODE_ERROR_NOT_FOUND, field, 0x1A, 0);
        return system_id_copy(field, name, output, capacity, required);
    }
    return system_id_copy(field, release, output, capacity, required);
}
#endif /* TARGET_PLATFORM_DARWIN */
