#include <cstdio>

#include "catsilib.hpp"
#include "catmmlib.h"

using namespace catalyst;

typedef CATALYST_RESULT (*TEXT_QUERY)(CATALYST_UTF8W, CATALYST_NUINT, CATALYST_NUINT*);
typedef RESULT (*TEXT_WRAPPER)(UTF8W, NUINT, NUINT*);

static BOOL result_matches(CATALYST_RESULT value, STATUS_CODE status, CONTEXT_CODE context, OPERATION_CODE operation) {
    return value.status == status && value.context == context && value.operation == operation && value.detail == 0 ? TRUE : FALSE;
}

static void print_failure(const char* name, const char* phase, CATALYST_RESULT value) {
    std::printf("FAIL: %s (%s, Result %02X%02X%02X%02X)\n", name, phase, (unsigned int) value.status, (unsigned int) value.context, (unsigned int) value.operation, (unsigned int) value.detail);
}

static BOOL check_text(const char* name, TEXT_QUERY query, TEXT_WRAPPER wrapper, CONTEXT_CODE context, UTF8 expected, OPERATION_CODE missing_operation = 0, OPERATION_CODE empty_operation = 0) {
    NUINT required = CATALYST_NUINT_MAX;
    RESULT sized = query(0, 0, &required);
    if (missing_operation != 0 && sized.status == STATUS_CODE_ERROR_NOT_FOUND) {
        BOOL knownMissing = result_matches(sized, STATUS_CODE_ERROR_NOT_FOUND, context, missing_operation);
        if (empty_operation != 0 && result_matches(sized, STATUS_CODE_ERROR_NOT_FOUND, context, empty_operation)) knownMissing = TRUE;
        if (required != 0 || !knownMissing) {
            print_failure(name, "missing value", sized);
            return FALSE;
        }
        std::printf("PASS: %s is unavailable (documented NOT_FOUND)\n", name);
        return TRUE;
    }
    BOOL empty = sized.status == STATUS_CODE_SUCCESS_EMPTY && (context == (CONTEXT_CODE) 0x03 || context == (CONTEXT_CODE) 0x04) ? TRUE : FALSE;
    STATUS_CODE success = empty ? STATUS_CODE_SUCCESS_EMPTY : STATUS_CODE_SUCCESS;
    if (!result_matches(sized, success, context, 0x01) || (empty ? required != (NUINT) 1 : required < (NUINT) 2) || required > CATALYST_NUINT_MAX - (NUINT) 2) {
        print_failure(name, "size query", sized);
        return FALSE;
    }

    const UTF8_CODE_UNIT guard = 0xA5;
    const NUINT extent = required + (NUINT) 2;
    CATMMLIB_POINTERW storage;
    RESULT allocated = catmm_alloc(&storage, extent);
    if (!status_code_is_success(allocated.status)) {
        print_failure(name, "test buffer allocation", allocated);
        return FALSE;
    }
    UTF8W buffer = (UTF8W) storage;
    UTF8W output = buffer + 1;
    catmm_fill(buffer, guard, extent);

    NUINT written = 0;
    RESULT shortBuffer = query(output, required - (NUINT) 1, &written);
    BOOL passed = result_matches(shortBuffer, STATUS_CODE_ERROR_BUFFER_OVERFLOW, context, 0x03) && written == required ? TRUE : FALSE;
    for (NUINT i = 0; i < extent; ++i) {
        if (buffer[i] != guard) passed = FALSE;
    }

    if (!passed) {
        print_failure(name, "undersized buffer", shortBuffer);
    } else {
        written = 0;
        RESULT copied = wrapper(output, required, &written);
        if (!result_matches(copied, success, context, 0x02) || written != required || buffer[0] != guard || buffer[extent - (NUINT) 1] != guard || output[required - (NUINT) 1] != 0) {
            passed = FALSE;
        } else {
            for (NUINT i = 0; i < required - (NUINT) 1; ++i) {
                if (output[i] == 0) passed = FALSE;
            }
            if (expected != 0) {
                NUINT expectedExtent = 1;
                while (expected[expectedExtent - (NUINT) 1] != 0) ++expectedExtent;
                if (required != expectedExtent || !catmm_equals(output, expected, required)) passed = FALSE;
            }
        }
        if (!passed) print_failure(name, "exact-size buffer", copied);
    }

    if (passed) std::printf("  %s = %s\n", name, empty ? "(empty)" : (const char*) output);
    RESULT released = catmm_free(storage);
    if (!status_code_is_success(released.status)) {
        print_failure(name, "test buffer release", released);
        return FALSE;
    }
    if (passed) std::printf("PASS: %s\n", name);
    return passed;
}

int main() {
    SYSTEM system = system_get_type();
    if (system != catsi_system_get_type()) {
        std::printf("FAIL: system type differs between C and C++\n");
        return 1;
    }

    UTF8 name = 0;
    OPERATION_CODE missingRelease;
    const char* systemType;
    switch (system) {
        case SYSTEM_WINDOWS:
            systemType = "Windows";
            missingRelease = 0x62;
            break;
        case SYSTEM_DARWIN:
            systemType = "Darwin";
            name = (UTF8) "macOS";
            missingRelease = 0x1A;
            break;
        case SYSTEM_LINUX:
            systemType = "Linux";
            missingRelease = 0x13;
            break;
        default:
            std::printf("FAIL: unexpected system type 0x%02X\n", (unsigned int) system);
            return 1;
    }

    std::printf("PASS: system type = %s (0x%02X)\n", systemType, (unsigned int) system);

    ARCHITECTURE architecture = system_get_architecture();
    if (architecture != catsi_system_get_architecture()) {
        std::printf("FAIL: architecture differs between C and C++\n");
        return 2;
    }
    const char* architectureName;
    switch (architecture) {
        case ARCHITECTURE_I86: architectureName = "i86"; break;
        case ARCHITECTURE_X86: architectureName = "x86"; break;
        case ARCHITECTURE_X64: architectureName = "x64"; break;
        case ARCHITECTURE_ARM: architectureName = "ARM"; break;
        case ARCHITECTURE_ARM64: architectureName = "ARM64"; break;
        case ARCHITECTURE_UNSUPPORTED: architectureName = "unsupported"; break;
        default:
            std::printf("FAIL: unexpected architecture 0x%02X\n", (unsigned int) architecture);
            return 2;
    }

    std::printf("PASS: architecture = %s (0x%02X)\n", architectureName, (unsigned int) architecture);

    if (!check_text("system name", catsi_system_get_name, system_get_name, 0x01, name)) return 3;
    if (!check_text("system version", catsi_system_get_version, system_get_version, 0x02, 0, system == SYSTEM_LINUX ? (OPERATION_CODE) 0x13 : (OPERATION_CODE) 0, system == SYSTEM_LINUX ? (OPERATION_CODE) 0x06 : (OPERATION_CODE) 0)) return 4;
    if (!check_text("system release", catsi_system_get_release, system_get_release, 0x03, 0, missingRelease)) return 5;
    if (system == SYSTEM_DARWIN) {
        UTF8_CODE_UNIT guard = 0xA5;
        NUINT required = 1;
        RESULT unsupported = catsi_system_get_edition(&guard, 1, &required);
        if (!result_matches(unsupported, STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED, 0x04, 0x04) || required != 0 || guard != 0xA5) {
            print_failure("system edition", "expected unsupported with unchanged buffer", unsupported);
            return 6;
        }
        required = 1;
        unsupported = system_get_edition(0, 0, &required);
        if (!result_matches(unsupported, STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED, 0x04, 0x04) || required != 0) {
            print_failure("system edition", "expected unsupported size query", unsupported);
            return 6;
        }
        std::printf("PASS: system edition is unsupported on macOS\n");
    } else if (!check_text("system edition", catsi_system_get_edition, system_get_edition, 0x04, 0, system == SYSTEM_LINUX ? (OPERATION_CODE) 0x13 : (OPERATION_CODE) 0x61)) {
        return 6;
    }
    return 0;
}
