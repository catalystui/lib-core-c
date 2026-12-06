#include "cmakecfg.h"
#if TARGET_PLATFORM_WIN32
#include "catsilib.internal.hpp"
#include "cattelib.h"
#include "catcvlib.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

// MinGW expands predefined registry handles using the unqualified Win32 LONG.
static HKEY system_id_registry_root(void) {
    return HKEY_LOCAL_MACHINE;
}

using namespace catalyst;

static STATUS_CODE system_id_win32_status(DWORD error) {
    switch (error) {
        case ERROR_ACCESS_DENIED: return STATUS_CODE_ERROR_ACCESS_DENIED;
        case ERROR_FILE_NOT_FOUND:
        case ERROR_PATH_NOT_FOUND: return STATUS_CODE_ERROR_NOT_FOUND;
        case ERROR_NOT_SUPPORTED:
        case ERROR_CALL_NOT_IMPLEMENTED:
        case ERROR_PROC_NOT_FOUND: return STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED;
        case ERROR_NOT_ENOUGH_MEMORY:
        case ERROR_OUTOFMEMORY: return STATUS_CODE_ERROR_ALLOCATION_FAILED;
        case ERROR_NO_UNICODE_TRANSLATION: return STATUS_CODE_ERROR_MALFORMED_INPUT;
        case ERROR_MORE_DATA: return STATUS_CODE_ERROR_INTERRUPTED;
        default: return STATUS_CODE_ERROR_IO_ERROR;
    }
}

/* Map native WCHARs explicitly so decoder storage follows Catalyst's representation. */
static RESULT system_id_decode_wide(const WCHAR* value, CODEPOINT* codepoint, NUINT* consumed) {
    UTF16LE_CODE_UNIT units[2];
    units[0] = UTF16LE_CODE_UNIT((catalyst::BYTE) (*value >> 8), (catalyst::BYTE) *value);
    if (*value >= 0xD800 && *value <= 0xDBFF) {
        units[1] = UTF16LE_CODE_UNIT((catalyst::BYTE) (value[1] >> 8), (catalyst::BYTE) value[1]);
    }
    return catte_utf16le_decode(units, codepoint, consumed);
}

static CATALYST_RESULT system_id_copy_wide(SYSTEM_ID_FIELD field, const WCHAR* value, UTF8W output, NUINT capacity, NUINT* required) {
    if (*value == 0 && field == SYSTEM_ID_FIELD_NAME) return RESULT(STATUS_CODE_ERROR_NOT_FOUND, field, 0x46, 0);
    const WCHAR* current = value;
    NUINT length = 1;
    while (*current != 0) {
        CODEPOINT codepoint;
        NUINT consumed;
        RESULT decoded = system_id_decode_wide(current, &codepoint, &consumed);
        if (!status_code_is_success(decoded.status)) return RESULT(decoded.status, field, 0x48, decoded.detail);
        UTF8_CODE_UNIT encoded[4];
        NUINT produced;
        RESULT encoded_result = catte_utf8_encode(codepoint, encoded, &produced);
        if (!status_code_is_success(encoded_result.status)) return RESULT(STATUS_CODE_FATAL_INVARIANT_VIOLATION, field, 0x4A, 0);
        if (length > CATALYST_NUINT_MAX - produced) return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, field, 0x4B, 0);
        length += produced;
        current += consumed;
    }

    RESULT result = system_id_prepare_output(field, length, output, capacity, required);
    if (!status_code_is_success(result.status) || output == 0) return result;
    while (*value != 0) {
        CODEPOINT codepoint;
        NUINT consumed;
        NUINT produced;
        system_id_decode_wide(value, &codepoint, &consumed);
        /* Encode to local storage: the encoder's writable extent is always four units. */
        UTF8_CODE_UNIT encoded[4];
        catte_utf8_encode(codepoint, encoded, &produced);
        catmm_copy(output, encoded, produced);
        output += produced;
        value += consumed;
    }
    *output = 0;
    return result;
}

/* -------------------------------------------------------------------------------------------------
 * Native system identification
 * ------------------------------------------------------------------------------------------------- */

/* RtlGetVersion reports the running NT version independently of application manifests. */
static RESULT system_id_version(SYSTEM_ID_FIELD field, OSVERSIONINFOEXW* version) {
    typedef ::LONG (WINAPI *VersionFunction)(OSVERSIONINFOW*);
    HMODULE module = GetModuleHandleW(L"ntdll.dll");
    if (module == 0) return RESULT(STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED, field, 0x50, 0);
    VersionFunction function = (VersionFunction) GetProcAddress(module, "RtlGetVersion");
    if (function == 0) return RESULT(STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED, field, 0x59, 0);
    catmm_fill(version, 0, (NUINT) sizeof(*version));
    version->dwOSVersionInfoSize = sizeof(*version);
    if (function((OSVERSIONINFOW*) version) != 0) return RESULT(STATUS_CODE_ERROR_IO_ERROR, field, 0x5A, 0);
    return RESULT(STATUS_CODE_SUCCESS, field, 0x5B, 0);
}

static CATALYST_RESULT system_id_kernel_version(SYSTEM_ID_FIELD field, UTF8W output, NUINT capacity, NUINT* required) {
    OSVERSIONINFOEXW version;
    RESULT queried = system_id_version(field, &version);
    if (!status_code_is_success(queried.status)) return queried;

    const catalyst::UINT components[] = { (catalyst::UINT) version.dwMajorVersion, (catalyst::UINT) version.dwMinorVersion, (catalyst::UINT) version.dwBuildNumber };
    UTF8_CODE_UNIT value[33]; /* Three 32-bit unsigned values, two separators, terminator. */
    NUINT used = 0;
    for (NUINT i = 0; i < (NUINT) 3; ++i) {
        RESULT formatted = catcv_uint_to_utf8(components[i], CATCVLIB_FORMAT_DEFAULT, 0, value + used, (NUINT) sizeof(value) - used);
        /* Default formatting and the reserved capacity guarantee conversion. */
        if (!status_code_is_success(formatted.status)) return RESULT(STATUS_CODE_FATAL_INVARIANT_VIOLATION, (CONTEXT_CODE) field, 0x77, 0);
        while (value[used] != 0) ++used;
        if (i != (NUINT) 2) value[used++] = '.';
    }
    return system_id_copy_output(field, value, used + (NUINT) 1, output, capacity, required);
}

/* The open key remains owned by the caller; any allocated buffer is returned for cleanup. */
static RESULT system_id_read_registry_text(SYSTEM_ID_FIELD field, HKEY key, WCHAR* local, NUINT local_capacity, WCHAR** value, DWORD* bytes, CATMMLIB_POINTERW* storage) {
    const WCHAR* name = field == SYSTEM_ID_FIELD_RELEASE ? L"DisplayVersion" : L"ProductName";
    DWORD type = 0;
    ::LONG error = RegQueryValueExW(key, name, 0, &type, 0, bytes);
    if (error == ERROR_FILE_NOT_FOUND && field == SYSTEM_ID_FIELD_RELEASE) {
        name = L"ReleaseId";
        error = RegQueryValueExW(key, name, 0, &type, 0, bytes);
        if (error != ERROR_SUCCESS) return RESULT(system_id_win32_status((DWORD) error), field, 0x62, 0);
    } else if (error != ERROR_SUCCESS) {
        return RESULT(system_id_win32_status((DWORD) error), field, 0x52, 0);
    }
    if (type != REG_SZ || (*bytes == 0 && field != SYSTEM_ID_FIELD_RELEASE) || *bytes % sizeof(WCHAR) != 0) {
        return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, field, 0x53, 0);
    }
    if ((NUINT) *bytes > CATALYST_NUINT_MAX - (NUINT) sizeof(WCHAR)) {
        return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, field, 0x54, 0);
    }

    DWORD allocated = *bytes;
    NUINT extent = (NUINT) allocated + (NUINT) sizeof(WCHAR);
    *value = local;
    if (extent > local_capacity) {
        RESULT allocation = catmm_alloc(storage, extent);
        if (!status_code_is_success(allocation.status)) return RESULT(allocation.status, field, 0x55, allocation.detail);
        *value = (WCHAR*) *storage;
    }
    error = RegQueryValueExW(key, name, 0, &type, (::BYTE*) *value, bytes);
    if (error != ERROR_SUCCESS) return RESULT(system_id_win32_status((DWORD) error), field, 0x56, 0);
    if (type != REG_SZ || (*bytes == 0 && field != SYSTEM_ID_FIELD_RELEASE) || *bytes > allocated || *bytes % sizeof(WCHAR) != 0) {
        return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, field, 0x57, 0);
    }
    return RESULT(STATUS_CODE_SUCCESS, field, 0x5C, 0);
}

/* The product string is terminated; zero means its generation could not be identified. */
static NUINT system_id_windows_name_length(NUINT length, const WCHAR* value) {
    const NUINT prefix = (NUINT) 8;
    if (length <= prefix || !catmm_equals(value, L"Windows ", prefix * (NUINT) sizeof(WCHAR))) return 0;

    NUINT end = prefix;
    if (length >= prefix + (NUINT) 7 && catmm_equals(value + prefix, L"Server ", (NUINT) 7 * (NUINT) sizeof(WCHAR))) {
        end += (NUINT) 7;
    }
    NUINT generation = end;
    while (end < length && value[end] != L' ') ++end;
    if (generation == end) return 0;

    /* Client generations are numeric or one of the named legacy versions. */
    NUINT i = generation;
    while (i < end && value[i] >= L'0' && value[i] <= L'9') ++i;
    if (i > generation && i < end && value[i] == L'.') {
        NUINT minor = ++i;
        while (i < end && value[i] >= L'0' && value[i] <= L'9') ++i;
        if (i == minor) return 0;
    }
    NUINT generationLength = end - generation;
    if (i != end && (generation != prefix ||
        !((generationLength == (NUINT) 2 && catmm_equals(value + generation, L"XP", (NUINT) 2 * (NUINT) sizeof(WCHAR))) ||
          (generationLength == (NUINT) 5 && catmm_equals(value + generation, L"Vista", (NUINT) 5 * (NUINT) sizeof(WCHAR)))))) {
        return 0;
    }

    /* R2 is part of the Windows Server generation. */
    if (generation != prefix && length - end >= (NUINT) 3 && value[end + (NUINT) 1] == L'R' && value[end + (NUINT) 2] == L'2' &&
        (length - end == (NUINT) 3 || value[end + (NUINT) 3] == L' ')) {
        end += (NUINT) 3;
    }
    return end;
}

/* The registry extent is valid and writable with room for an extra terminator. */
static RESULT system_id_copy_registry_text(SYSTEM_ID_FIELD field, WCHAR* value, NUINT units, UTF8W output, NUINT capacity, NUINT* required) {
    value[units] = 0; /* REG_SZ values can lack a terminator. */
    NUINT length = 0;
    while (length < units && value[length] != 0) ++length;
    if (length < units && length + (NUINT) 1 != units) {
        return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, field, 0x5F, 0);
    }

    if (field == SYSTEM_ID_FIELD_RELEASE) return system_id_copy_wide(field, value, output, capacity, required);

    if (field == SYSTEM_ID_FIELD_EDITION) {
        NUINT edition = system_id_windows_name_length(length, value);
        if (edition == 0) return RESULT(STATUS_CODE_ERROR_NOT_FOUND, field, 0x61, 0);
        while (edition < length && value[edition] == L' ') ++edition;
        return system_id_copy_wide(field, value + edition, output, capacity, required);
    }

    /* Windows 11 can retain the Windows 10 ProductName. */
    if (length >= (NUINT) 10 && (length == (NUINT) 10 || value[10] == L' ') && catmm_equals(value, L"Windows 10", (NUINT) 10 * (NUINT) sizeof(WCHAR))) {
        OSVERSIONINFOEXW version;
        RESULT queried = system_id_version(field, &version);
        if (!status_code_is_success(queried.status)) return queried;
        if (version.wProductType == VER_NT_WORKSTATION && version.dwMajorVersion == 10 && version.dwBuildNumber >= 22000) {
            value[9] = L'1';
        }
    }
    NUINT nameLength = system_id_windows_name_length(length, value);
    if (nameLength != 0) value[nameLength] = 0;
    return system_id_copy_wide(field, value, output, capacity, required);
}

static CATALYST_RESULT system_id_registry(SYSTEM_ID_FIELD field, UTF8W output, NUINT capacity, NUINT* required) {
    HKEY key;
    ::LONG error = RegOpenKeyExW(system_id_registry_root(), L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion", 0, KEY_QUERY_VALUE | KEY_WOW64_64KEY, &key);
    if (error != ERROR_SUCCESS) return RESULT(system_id_win32_status((DWORD) error), field, 0x51, 0);

    WCHAR local[256];
    WCHAR* value;
    DWORD bytes = 0;
    CATMMLIB_POINTERW storage = 0;
    RESULT result = system_id_read_registry_text(field, key, local, (NUINT) sizeof(local), &value, &bytes, &storage);
    ::LONG closeError = RegCloseKey(key);
    if (status_code_is_success(result.status)) {
        if (closeError != ERROR_SUCCESS) {
            result = RESULT(system_id_win32_status((DWORD) closeError), field, 0x58, 0);
        } else {
            result = system_id_copy_registry_text(field, value, (NUINT) bytes / (NUINT) sizeof(WCHAR), output, capacity, required);
        }
    }
    return system_id_release(storage, result, 0x60, required);
}

CATALYST_RESULT system_id_platform_get(SYSTEM_ID_FIELD field, UTF8W output, NUINT capacity, NUINT* required) {
    if (field == SYSTEM_ID_FIELD_VERSION) return system_id_kernel_version(field, output, capacity, required);
    return system_id_registry(field, output, capacity, required);
}
#endif /* TARGET_PLATFORM_WIN32 */
