#include "catsilib.internal.hpp"
#if TARGET_PLATFORM_LINUX || TARGET_PLATFORM_DARWIN
#include <errno.h>
#include "cattelib.h"
#endif

using namespace catalyst;

#if TARGET_PLATFORM_LINUX || TARGET_PLATFORM_DARWIN
STATUS_CODE system_id_errno_status(int error) {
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
#endif

#if TARGET_PLATFORM_LINUX || TARGET_PLATFORM_DARWIN || TARGET_PLATFORM_WIN32
CATALYST_RESULT system_id_prepare_output(SYSTEM_ID_FIELD field, NUINT length, UTF8W output, NUINT capacity, NUINT* required) {
    *required = length;
    STATUS_CODE status = length == (NUINT) 1 ? STATUS_CODE_SUCCESS_EMPTY : STATUS_CODE_SUCCESS;
    if (output == 0) return RESULT(status, field, 0x01, 0);
    if (capacity < length) return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, field, 0x03, 0);
    return RESULT(status, field, 0x02, 0);
}

/* The source contains length readable UTF-8 units including its terminator. */
CATALYST_RESULT system_id_copy_output(SYSTEM_ID_FIELD field, UTF8 value, NUINT length, UTF8W output, NUINT capacity, NUINT* required) {
    RESULT result = system_id_prepare_output(field, length, output, capacity, required);
    if (output != 0 && status_code_is_success(result.status)) catmm_copy(output, value, length);
    return result;
}

#endif

#if TARGET_PLATFORM_LINUX || TARGET_PLATFORM_DARWIN
/* The source has an accessible terminator, including when its UTF-8 is malformed. */
CATALYST_RESULT system_id_copy(SYSTEM_ID_FIELD field, UTF8 value, UTF8W output, NUINT capacity, NUINT* required) {
    if (*value == 0 && field != SYSTEM_ID_FIELD_RELEASE && field != SYSTEM_ID_FIELD_EDITION) {
        return RESULT(STATUS_CODE_ERROR_NOT_FOUND, field, 0x06, 0);
    }
    NUINT length = 0;
    while (value[length] != 0) {
        CODEPOINT codepoint;
        NUINT consumed;
        RESULT decoded = catte_utf8_decode(value + length, &codepoint, &consumed);
        if (!status_code_is_success(decoded.status)) return RESULT(decoded.status, field, 0x0A, decoded.detail);
        length += consumed;
    }
    return system_id_copy_output(field, value, length + (NUINT) 1, output, capacity, required);
}
#endif

#if TARGET_PLATFORM_LINUX || TARGET_PLATFORM_WIN32
CATALYST_RESULT system_id_release(CATMMLIB_POINTERW memory, CATALYST_RESULT result, OPERATION_CODE operation, NUINT* required) {
    if (memory != 0) {
        RESULT released = catmm_free(memory);
        if (!status_code_is_success(released.status) &&
            (status_code_is_success(result.status) ||
                (result.status == STATUS_CODE_ERROR_BUFFER_OVERFLOW && result.operation == 0x03) ||
                (status_code_is_fatal(released.status) && !status_code_is_fatal(result.status)) ||
                (status_code_is_error(released.status) && status_code_is_warning(result.status)))) {
            *required = 0;
            return RESULT(released.status, result.context, operation, released.detail);
        }
    }
    return result;
}
#endif

CATSILIB_SYSTEM catsi_system_get_type(void) {
#if TARGET_PLATFORM_WIN32
    return CATSILIB_SYSTEM_WINDOWS;
#elif TARGET_PLATFORM_DARWIN
    return CATSILIB_SYSTEM_DARWIN;
#elif TARGET_PLATFORM_LINUX
    return CATSILIB_SYSTEM_LINUX;
#else
    return CATSILIB_SYSTEM_UNSUPPORTED;
#endif
}

CATSILIB_ARCHITECTURE catsi_system_get_architecture(void) {
#if defined(_M_ARM64) || defined(_M_ARM64EC) || defined(__aarch64__) || defined(__arm64__)
    return CATSILIB_ARCHITECTURE_ARM64;
#elif defined(_M_ARM) || defined(__arm__) || defined(__thumb__)
    return CATSILIB_ARCHITECTURE_ARM;
#elif defined(_M_X64) || defined(__x86_64__)
    return CATSILIB_ARCHITECTURE_X64;
#elif defined(_M_I86) || defined(__I86__) || defined(__IA16__)
    return CATSILIB_ARCHITECTURE_I86;
#elif defined(_M_IX86) || defined(__i386__) || defined(__386__)
    return CATSILIB_ARCHITECTURE_X86;
#else
    return CATSILIB_ARCHITECTURE_UNSUPPORTED;
#endif
}

CATALYST_RESULT catsi_system_get_name(CATALYST_UTF8W output, CATALYST_NUINT capacity, CATALYST_NUINT* required) {
    *required = 0;
#if TARGET_PLATFORM_DARWIN
    return system_id_copy_output(SYSTEM_ID_FIELD_NAME, (UTF8) "macOS", (NUINT) sizeof("macOS"), output, capacity, required);
#elif TARGET_PLATFORM_WIN32 || TARGET_PLATFORM_LINUX
    return system_id_platform_get(SYSTEM_ID_FIELD_NAME, output, capacity, required);
#else
    return RESULT(STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED, SYSTEM_ID_FIELD_NAME, 0x04, 0);
#endif
}

CATALYST_RESULT catsi_system_get_version(CATALYST_UTF8W output, CATALYST_NUINT capacity, CATALYST_NUINT* required) {
    *required = 0;
#if TARGET_PLATFORM_WIN32 || TARGET_PLATFORM_DARWIN || TARGET_PLATFORM_LINUX
    return system_id_platform_get(SYSTEM_ID_FIELD_VERSION, output, capacity, required);
#else
    return RESULT(STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED, SYSTEM_ID_FIELD_VERSION, 0x04, 0);
#endif
}

CATALYST_RESULT catsi_system_get_release(CATALYST_UTF8W output, CATALYST_NUINT capacity, CATALYST_NUINT* required) {
    *required = 0;
#if TARGET_PLATFORM_WIN32 || TARGET_PLATFORM_DARWIN || TARGET_PLATFORM_LINUX
    return system_id_platform_get(SYSTEM_ID_FIELD_RELEASE, output, capacity, required);
#else
    return RESULT(STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED, SYSTEM_ID_FIELD_RELEASE, 0x04, 0);
#endif
}

CATALYST_RESULT catsi_system_get_edition(CATALYST_UTF8W output, CATALYST_NUINT capacity, CATALYST_NUINT* required) {
    *required = 0;
#if TARGET_PLATFORM_WIN32 || TARGET_PLATFORM_LINUX
    return system_id_platform_get(SYSTEM_ID_FIELD_EDITION, output, capacity, required);
#else
    (void) output;
    (void) capacity;
    return RESULT(STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED, SYSTEM_ID_FIELD_EDITION, 0x04, 0);
#endif
}
