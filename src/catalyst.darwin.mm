#include "catalyst.internal.hpp"
#include <errno.h>
#include <sys/utsname.h>

using namespace catalyst;

static STATUS_CODE system_id_errno_status(int error) {
    switch (error) {
        case EACCES:
        case EPERM: return STATUS_CODE_ERROR_ACCESS_DENIED;
        case ENOENT: return STATUS_CODE_ERROR_NOT_FOUND;
        case ENOSYS: return STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED;
        case EINTR: return STATUS_CODE_ERROR_INTERRUPTED;
        case ENOMEM: return STATUS_CODE_ERROR_ALLOCATION_FAILED;
        default: return STATUS_CODE_ERROR_IO_ERROR;
    }
}

CATALYST_RESULT system_id_platform_get(SYSTEM_ID_FIELD field, UTF8W output, NUINT capacity, NUINT* required) {
    struct utsname system;
    if (uname(&system) != 0) return RESULT(system_id_errno_status(errno), field, 0x19, 0);
    return system_id_copy(field, (UTF8) system.release, output, capacity, required);
}
