#if !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L
#endif

#include "catalyst.internal.hpp"
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>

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

/* -------------------------------------------------------------------------------------------------
 * Linux distribution identification
 * ------------------------------------------------------------------------------------------------- */

/* Decode one os-release assignment in place. Never execute the file or expand
 * variables. Quoted and escaped shell characters are treated as data. */
static BOOL system_id_os_release_value(char* value) {
    char* source = value;
    char* destination = value;
    char quote = 0;
    BOOL closed = FALSE;
    if (*source == '\'' || *source == '"') quote = *source++;
    while (*source != 0) {
        char character = *source++;
        if (quote != 0 && character == quote) {
            closed = TRUE;
            break;
        }
        if (quote == 0 && (character == ' ' || character == '\t')) {
            --source;
            break;
        }
        if (quote != '\'' && character == '\\') {
            if (*source == 0) return FALSE;
            if (quote == '"' && *source != '"' && *source != '\\' &&
                *source != '$' && *source != '\x60') {
                *destination++ = character;
                continue;
            }
            character = *source++;
        } else if (quote != '\'' && (character == '$' || character == '\x60')) {
            return FALSE;
        } else if (quote == 0 && (character == '\'' || character == '"')) {
            return FALSE;
        }
        *destination++ = character;
    }
    if (quote != 0 && !closed) return FALSE;
    if (*source != 0) {
        if (*source != ' ' && *source != '\t') return FALSE;
        while (*source == ' ' || *source == '\t') ++source;
        if (*source != 0 && *source != '#') return FALSE;
    }
    *destination = 0;
    return TRUE;
}

CATALYST_RESULT system_id_platform_get(SYSTEM_ID_FIELD field, UTF8W output, NUINT capacity, NUINT* required) {
    CONTEXT_CODE context = (CONTEXT_CODE) field;
    int file = open("/etc/os-release", O_RDONLY);
    if (file < 0 && errno == ENOENT) file = open("/usr/lib/os-release", O_RDONLY);
    if (file < 0) return RESULT(system_id_errno_status(errno), context, 0x10, 0);

    /* Most os-release files fit on the stack; larger files grow through Core. */
    char local[4096];
    CATMMLIB_POINTERW storage = 0;
    char* data = local;
    NUINT extent = (NUINT) sizeof(local);
    NUINT length = 0;
    RESULT result(STATUS_CODE_SUCCESS, context, 0x01, 0);
    for (;;) {
        if (length == extent - (NUINT) 1) {
            if (extent == CATALYST_NUINT_MAX) {
                result = RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, context, 0x1D, 0);
                break;
            }
            NUINT next = extent > CATALYST_NUINT_MAX / (NUINT) 2
                ? CATALYST_NUINT_MAX : extent * (NUINT) 2;
            BOOL first = storage == 0 ? TRUE : FALSE;
            RESULT grown = catmm_realloc(&storage, next);
            if (!status_code_is_success(grown.status)) {
                result = RESULT(grown.status, context, 0x1E, grown.detail);
                break;
            }
            if (first) catmm_copy(storage, local, length);
            data = (char*) storage;
            extent = next;
        }
        NUINT available = extent - length - (NUINT) 1;
        /* Bound a native read to a small representable count. */
        if (available > (NUINT) sizeof(local)) available = (NUINT) sizeof(local);
        ssize_t count = read(file, data + length, (size_t) available);
        if (count < 0) {
            result = RESULT(system_id_errno_status(errno), context, 0x11, 0);
            break;
        }
        if (count == 0) break;
        length += (NUINT) count;
    }
    if (close(file) != 0 && status_code_is_success(result.status)) {
        result = RESULT(system_id_errno_status(errno), context, 0x12, 0);
    }
    if (status_code_is_success(result.status)) {
        data[length] = 0;
        const char* key = field == SYSTEM_ID_FIELD_DISTRIBUTION ? "NAME" : "VERSION_ID";
        NUINT keyLength = field == SYSTEM_ID_FIELD_DISTRIBUTION ? (NUINT) 4 : (NUINT) 10;
        char* found = 0;
        NUINT begin = 0;
        while (begin < length) {
            NUINT end = begin;
            while (end < length && data[end] != '\n') {
                if (data[end] == 0) {
                    result = RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, context, 0x20, 0);
                    break;
                }
                ++end;
            }
            if (!status_code_is_success(result.status)) break;
            NUINT next = end < length ? end + (NUINT) 1 : end;
            while (end > begin && data[end - (NUINT) 1] == '\r') --end;
            data[end] = 0;
            if (end - begin > keyLength && data[begin + keyLength] == '=' &&
                catmm_equals(data + begin, key, keyLength)) {
                char* value = data + begin + keyLength + (NUINT) 1;
                if (!system_id_os_release_value(value)) {
                    result = RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, context, 0x21, 0);
                    break;
                }
                found = value; /* Last assignment wins. */
            }
            begin = next;
        }
        if (status_code_is_success(result.status)) {
            if (found == 0) result = RESULT(STATUS_CODE_ERROR_NOT_FOUND, context, 0x13, 0);
            else result = system_id_copy(field, (UTF8) found, output, capacity, required);
        }
    }
    return system_id_release(storage, result, 0x22, required);
}
