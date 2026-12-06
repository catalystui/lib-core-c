#include "catsilib.internal.hpp"
#include <errno.h>
#include <sys/utsname.h>

using namespace catalyst;

CATALYST_RESULT system_id_platform_get(SYSTEM_ID_FIELD field, UTF8W output, NUINT capacity, NUINT* required) {
    struct utsname system;
    if (uname(&system) != 0) return RESULT(system_id_errno_status(errno), field, 0x19, 0);
    return system_id_copy(field, (UTF8) system.release, output, capacity, required);
}
