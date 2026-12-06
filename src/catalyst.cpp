#include "catalyst.internal.hpp"
#include "cattelib.h"

using namespace catalyst;

CATALYST_RESULT system_id_prepare_output(SYSTEM_ID_FIELD field, NUINT length, UTF8W output, NUINT capacity, NUINT* required) {
    *required = length;
    if (output == 0) return RESULT(STATUS_CODE_SUCCESS, field, 0x01, 0);
    if (capacity < length) return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, field, 0x03, 0);
    return RESULT(STATUS_CODE_SUCCESS, field, 0x02, 0);
}

CATALYST_RESULT system_id_copy(SYSTEM_ID_FIELD field, UTF8 value, UTF8W output, NUINT capacity, NUINT* required) {
    if (*value == 0) return RESULT(STATUS_CODE_ERROR_NOT_FOUND, field, 0x06, 0);
    UTF8 next = value;
    while (*next != 0) {
        CODEPOINT codepoint;
        NUINT consumed;
        RESULT decoded = catte_utf8_decode(next, &codepoint, &consumed);
        if (!status_code_is_success(decoded.status)) return RESULT(decoded.status, field, 0x0A, decoded.detail);
        next += consumed;
    }
    NUINT length = (NUINT) (next - value) + (NUINT) 1;
    RESULT result = system_id_prepare_output(field, length, output, capacity, required);
    if (output != 0 && status_code_is_success(result.status)) catmm_copy(output, value, length);
    return result;
}

CATALYST_RESULT system_id_release(CATMMLIB_POINTERW memory, CATALYST_RESULT result, OPERATION_CODE operation, NUINT* required) {
    if (memory != 0) {
        RESULT released = catmm_free(memory);
        if (!status_code_is_success(released.status) &&
            (status_code_is_success(result.status) ||
                (result.status == STATUS_CODE_ERROR_BUFFER_OVERFLOW && result.operation == 0x03) ||
                (released.status & STATUS_CODE_LEVEL_MASK) > (result.status & STATUS_CODE_LEVEL_MASK))) {
            *required = 0;
            return RESULT(released.status, result.context, operation, released.detail);
        }
    }
    return result;
}

CATALYST_SYSTEM cat_system_get_type(void) {
#if TARGET_PLATFORM_WIN32
    return CATALYST_SYSTEM_WINDOWS;
#elif TARGET_PLATFORM_DARWIN
    return CATALYST_SYSTEM_DARWIN;
#elif TARGET_PLATFORM_LINUX
    return CATALYST_SYSTEM_LINUX;
#else
    return CATALYST_SYSTEM_UNSUPPORTED;
#endif
}

CATALYST_ARCHITECTURE cat_system_get_architecture(void) {
#if defined(_M_ARM64) || defined(_M_ARM64EC) || defined(__aarch64__) || defined(__arm64__)
    return CATALYST_ARCHITECTURE_ARM64;
#elif defined(_M_ARM) || defined(__arm__)
    return CATALYST_ARCHITECTURE_ARM;
#elif defined(_M_X64) || defined(__x86_64__)
    return CATALYST_ARCHITECTURE_X64;
#elif defined(_M_IX86) || defined(__i386__)
    return CATALYST_ARCHITECTURE_X86;
#else
    return CATALYST_ARCHITECTURE_UNSUPPORTED;
#endif
}

CATALYST_RESULT cat_system_get_name(CATALYST_UTF8W output, CATALYST_NUINT capacity, CATALYST_NUINT* required) {
    *required = 0;
#if TARGET_PLATFORM_WIN32
    return system_id_copy(SYSTEM_ID_FIELD_NAME, (UTF8) "Windows NT", output, capacity, required);
#elif TARGET_PLATFORM_DARWIN
    return system_id_copy(SYSTEM_ID_FIELD_NAME, (UTF8) "Darwin", output, capacity, required);
#elif TARGET_PLATFORM_LINUX
    return system_id_copy(SYSTEM_ID_FIELD_NAME, (UTF8) "Linux", output, capacity, required);
#else
    return RESULT(STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED, SYSTEM_ID_FIELD_NAME, 0x04, 0);
#endif
}

CATALYST_RESULT cat_system_get_version(CATALYST_UTF8W output, CATALYST_NUINT capacity, CATALYST_NUINT* required) {
    *required = 0;
#if TARGET_PLATFORM_WIN32 || TARGET_PLATFORM_DARWIN || TARGET_PLATFORM_LINUX
    return system_id_platform_get(SYSTEM_ID_FIELD_VERSION, output, capacity, required);
#else
    return RESULT(STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED, SYSTEM_ID_FIELD_VERSION, 0x04, 0);
#endif
}

CATALYST_RESULT cat_system_get_distribution(CATALYST_UTF8W output, CATALYST_NUINT capacity, CATALYST_NUINT* required) {
    *required = 0;
#if TARGET_PLATFORM_DARWIN
    return system_id_copy(SYSTEM_ID_FIELD_DISTRIBUTION, (UTF8) "macOS", output, capacity, required);
#elif TARGET_PLATFORM_WIN32 || TARGET_PLATFORM_LINUX
    return system_id_platform_get(SYSTEM_ID_FIELD_DISTRIBUTION, output, capacity, required);
#else
    return RESULT(STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED, SYSTEM_ID_FIELD_DISTRIBUTION, 0x04, 0);
#endif
}
