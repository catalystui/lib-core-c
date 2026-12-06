#include "cmakecfg.h"
#if TARGET_PLATFORM_LINUX
#if !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L
#endif

#include "catsilib.internal.hpp"
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>

using namespace catalyst;

/* -------------------------------------------------------------------------------------------------
 * Linux distribution identification
 * ------------------------------------------------------------------------------------------------- */

/* Decode one os-release assignment in place. Never execute the file or expand
 * variables. Quoted and escaped shell characters are treated as data. */
static BOOL system_id_os_release_value(UTF8W value) {
    UTF8W source = value;
    UTF8W destination = value;
    UTF8_CODE_UNIT quote = 0;
    BOOL closed = FALSE;
    if (*source == '\'' || *source == '"') quote = *source++;
    while (*source != 0) {
        UTF8_CODE_UNIT character = *source++;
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

/* The file is open for reading and data initially points to local_capacity writable units. */
static RESULT system_id_read_os_release(SYSTEM_ID_FIELD field, int file, NUINT local_capacity, UTF8W* data, CATMMLIB_POINTERW* storage, NUINT* length) {
    NUINT extent = local_capacity;
    *length = 0;
    for (;;) {
        if (*length == extent - (NUINT) 1) {
            if (extent == CATALYST_NUINT_MAX) {
                return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, field, 0x1D, 0);
            }
            NUINT next = extent > CATALYST_NUINT_MAX / (NUINT) 2
                ? CATALYST_NUINT_MAX : extent * (NUINT) 2;
            BOOL first = *storage == 0 ? TRUE : FALSE;
            RESULT grown = catmm_realloc(storage, next);
            if (!status_code_is_success(grown.status)) {
                return RESULT(grown.status, field, 0x1E, grown.detail);
            }
            if (first) catmm_copy(*storage, *data, *length);
            *data = (UTF8W) *storage;
            extent = next;
        }
        NUINT available = extent - *length - (NUINT) 1;
        /* Keep the POSIX count representable in ssize_t. */
        if (available > local_capacity) available = local_capacity;
        ssize_t count = read(file, *data + *length, (size_t) available);
        if (count < 0) {
            return RESULT(system_id_errno_status(errno), field, 0x11, 0);
        }
        if (count == 0) return RESULT(STATUS_CODE_SUCCESS, field, 0x15, 0);
        *length += (NUINT) count;
    }
}

/* The writable file buffer contains length units and room for a terminator. */
static RESULT system_id_find_os_release(SYSTEM_ID_FIELD field, UTF8W data, NUINT length, UTF8W output, NUINT capacity, NUINT* required) {
    data[length] = 0;
    UTF8 key;
    NUINT keyLength;
    switch (field) {
        case SYSTEM_ID_FIELD_NAME:
            key = (UTF8) "NAME";
            keyLength = (NUINT) sizeof("NAME") - (NUINT) 1;
            break;
        case SYSTEM_ID_FIELD_VERSION:
            key = (UTF8) "VERSION_ID";
            keyLength = (NUINT) sizeof("VERSION_ID") - (NUINT) 1;
            break;
        case SYSTEM_ID_FIELD_RELEASE:
            key = (UTF8) "VERSION_CODENAME";
            keyLength = (NUINT) sizeof("VERSION_CODENAME") - (NUINT) 1;
            break;
        default:
            key = (UTF8) "VARIANT";
            keyLength = (NUINT) sizeof("VARIANT") - (NUINT) 1;
            break;
    }
    UTF8W found = 0;
    NUINT begin = 0;
    while (begin < length) {
        NUINT end = begin;
        while (end < length && data[end] != '\n') {
            if (data[end] == 0) {
                return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, field, 0x20, 0);
            }
            ++end;
        }
        NUINT next = end < length ? end + (NUINT) 1 : end;
        while (end > begin && data[end - (NUINT) 1] == '\r') --end;
        data[end] = 0;
        if (end - begin > keyLength && data[begin + keyLength] == '=' &&
            catmm_equals(data + begin, key, keyLength)) {
            UTF8W value = data + begin + keyLength + (NUINT) 1;
            if (!system_id_os_release_value(value)) {
                return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, field, 0x21, 0);
            }
            found = value; /* Last assignment wins. */
        }
        begin = next;
    }
    if (found == 0) return RESULT(STATUS_CODE_ERROR_NOT_FOUND, field, 0x13, 0);
    return system_id_copy(field, found, output, capacity, required);
}

CATALYST_RESULT system_id_platform_get(SYSTEM_ID_FIELD field, UTF8W output, NUINT capacity, NUINT* required) {
    CONTEXT_CODE context = (CONTEXT_CODE) field;
    int file = open("/etc/os-release", O_RDONLY);
    if (file < 0) {
        if (errno != ENOENT) return RESULT(system_id_errno_status(errno), context, 0x10, 0);
        file = open("/usr/lib/os-release", O_RDONLY);
        if (file < 0) return RESULT(system_id_errno_status(errno), context, 0x14, 0);
    }

    /* Most os-release files fit on the stack; larger files grow through Core. */
    UTF8_CODE_UNIT local[4096];
    CATMMLIB_POINTERW storage = 0;
    UTF8W data = local;
    NUINT length;
    RESULT result = system_id_read_os_release(field, file, (NUINT) sizeof(local), &data, &storage, &length);
    if (close(file) != 0 && status_code_is_success(result.status)) {
        result = RESULT(system_id_errno_status(errno), context, 0x12, 0);
    }
    if (status_code_is_success(result.status)) {
        result = system_id_find_os_release(field, data, length, output, capacity, required);
    }
    return system_id_release(storage, result, 0x22, required);
}
#endif /* TARGET_PLATFORM_LINUX */
