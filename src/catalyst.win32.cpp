#include "catalyst.internal.hpp"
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
    if (*value == 0) return RESULT(STATUS_CODE_ERROR_NOT_FOUND, field, 0x46, 0);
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
static STATUS_CODE system_id_version(OSVERSIONINFOEXW* version) {
    typedef ::LONG (WINAPI *VersionFunction)(OSVERSIONINFOW*);
    HMODULE module = GetModuleHandleW(L"ntdll.dll");
    if (module == 0) return STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED;
    VersionFunction function = (VersionFunction) GetProcAddress(module, "RtlGetVersion");
    if (function == 0) return STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED;
    catmm_fill(version, 0, (NUINT) sizeof(*version));
    version->dwOSVersionInfoSize = sizeof(*version);
    return function((OSVERSIONINFOW*) version) == 0 ? STATUS_CODE_SUCCESS : STATUS_CODE_ERROR_IO_ERROR;
}

static CATALYST_RESULT system_id_kernel_version(SYSTEM_ID_FIELD field, UTF8W output, NUINT capacity, NUINT* required) {
    OSVERSIONINFOEXW version;
    STATUS_CODE status = system_id_version(&version);
    if (status != STATUS_CODE_SUCCESS) {
        return RESULT(status, (CONTEXT_CODE) field, 0x50, 0);
    }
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
    return system_id_copy(field, value, output, capacity, required);
}

static CATALYST_RESULT system_id_registry(SYSTEM_ID_FIELD field, UTF8W output, NUINT capacity, NUINT* required) {
    CONTEXT_CODE context = (CONTEXT_CODE) field;
    HKEY key = 0;
    ::LONG error = RegOpenKeyExW(system_id_registry_root(), L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion", 0, KEY_QUERY_VALUE | KEY_WOW64_64KEY, &key);
    if (error != ERROR_SUCCESS) return RESULT(system_id_win32_status((DWORD) error), context, 0x51, 0);

    const WCHAR* name = L"ProductName";
    DWORD type = 0;
    DWORD bytes = 0;
    error = RegQueryValueExW(key, name, 0, &type, 0, &bytes);
    if (error != ERROR_SUCCESS) {
        RegCloseKey(key);
        return RESULT(system_id_win32_status((DWORD) error), context, 0x52, 0);
    }
    if (type != REG_SZ || bytes == 0 || bytes % sizeof(WCHAR) != 0) {
        RegCloseKey(key);
        return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, context, 0x53, 0);
    }
    if ((SIZE_T) bytes > (SIZE_T) -1 - sizeof(WCHAR)) {
        RegCloseKey(key);
        return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, context, 0x54, 0);
    }
    DWORD allocated = bytes;
    WCHAR local[256];
    WCHAR* value = local;
    CATMMLIB_POINTERW storage = 0;
    if ((SIZE_T) bytes + sizeof(WCHAR) > sizeof(local)) {
        RESULT allocation = catmm_alloc(&storage, (NUINT) ((SIZE_T) bytes + sizeof(WCHAR)));
        if (!status_code_is_success(allocation.status)) {
            RegCloseKey(key);
            return RESULT(allocation.status, context, 0x55, allocation.detail);
        }
        value = (WCHAR*) storage;
    }
    error = RegQueryValueExW(key, name, 0, &type, (::BYTE*) value, &bytes);
    ::LONG closeError = RegCloseKey(key);
    RESULT result;
    if (error != ERROR_SUCCESS || closeError != ERROR_SUCCESS) {
        result = RESULT(system_id_win32_status((DWORD) (error != ERROR_SUCCESS ? error : closeError)), context, 0x56, 0);
    } else if (type != REG_SZ || bytes > allocated || bytes % sizeof(WCHAR) != 0) {
        result = RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, context, 0x57, 0);
    } else {
        SIZE_T units = bytes / sizeof(WCHAR);
        value[units] = 0; /* Registry strings are not guaranteed terminated. */
        SIZE_T i = 0;
        while (i < units && value[i] != 0) ++i;
        if (i < units && i + 1 != units) {
            result = RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, context, 0x5F, 0);
        } else {
            if (field == SYSTEM_ID_FIELD_DISTRIBUTION) {
                /* Windows 11 can retain the Windows 10 ProductName. */
                OSVERSIONINFOEXW version;
                if (i >= 10 && catmm_equals(value, L"Windows 10", (NUINT) (10 * sizeof(WCHAR))) &&
                    system_id_version(&version) == STATUS_CODE_SUCCESS && version.wProductType == VER_NT_WORKSTATION &&
                    version.dwMajorVersion == 10 && version.dwBuildNumber >= 22000) {
                    value[9] = L'1';
                }
            }
            result = system_id_copy_wide(field, value, output, capacity, required);
        }
    }
    return system_id_release(storage, result, 0x60, required);
}

CATALYST_RESULT system_id_platform_get(SYSTEM_ID_FIELD field, UTF8W output, NUINT capacity, NUINT* required) {
    if (field == SYSTEM_ID_FIELD_VERSION) return system_id_kernel_version(field, output, capacity, required);
    return system_id_registry(field, output, capacity, required);
}
