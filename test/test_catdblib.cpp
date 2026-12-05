#include "catdblib.hpp"

using namespace catalyst;

static BOOL result_matches(CATALYST_RESULT value, CATALYST_RESULT expected) {
    if (value.status != expected.status || value.context != expected.context || value.operation != expected.operation || value.detail != expected.detail) return FALSE;
    return TRUE;
}

static BOOL test_ring() {
    const RESULT guard(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0xA1, 0xB2, 0xC3);
    const RESULT stored(STATUS_CODE_SUCCESS, 0x01, 0x02, 0x00);
    const RESULT evicted(STATUS_CODE_WARNING_PARTIAL, 0x01, 0x01, 0x00);
    const CATALYST_RESULT inputs[] = {
        RESULT(STATUS_CODE_SUCCESS, 0x10, 0x21, 0x30),
        RESULT(STATUS_CODE_WARNING_PARTIAL, 0x11, 0x22, 0x31),
        RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x12, 0x23, 0x01),
        RESULT(STATUS_CODE_WARNING_PARTIAL, 0x13, 0x24, 0x33),
        RESULT(STATUS_CODE_SUCCESS, 0x14, 0x25, 0x34),
        RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x15, 0x26, 0x02),
        RESULT(STATUS_CODE_SUCCESS, 0x16, 0x27, 0x36),
        RESULT(STATUS_CODE_WARNING_PARTIAL, 0x17, 0x28, 0x37)
    };
    CATALYST_RESULT storage[] = { guard, guard, guard, guard, guard };
    CATDBLIB_TRACE trace;
    catdb_trace_init(&trace, storage + 1, 3);
    if (trace.frames != storage + 1 || trace.capacity != 3 || trace.count != 0 || trace.dropped != 0) return FALSE;
    for (NUINT i = 0; i < 5; ++i) {
        if (!result_matches(storage[i], guard)) return FALSE;
    }

    for (NUINT i = 0; i < 8; ++i) {
        if (!result_matches(catdb_trace_append(&trace, inputs[i]), i < 3 ? stored : evicted)) return FALSE;
        const NUINT dropped = (NUINT) (i < 3 ? 0 : i - 2);
        const NUINT count = (NUINT) (i < 3 ? i + 1 : 3);
        if (trace.count != count || trace.dropped != dropped) return FALSE;
        for (NUINT j = 0; j < trace.count; ++j) {
            if (!result_matches(catdb_trace_get(&trace, j), inputs[dropped + j])) return FALSE;
        }
        if (!result_matches(storage[0], guard) || !result_matches(storage[4], guard)) return FALSE;
    }
    return TRUE;
}

static BOOL test_reinitialize() {
    CATALYST_RESULT old_storage[1];
    const RESULT guard(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0xA1, 0xB2, 0xC3);
    const RESULT stored(STATUS_CODE_SUCCESS, 0x01, 0x02, 0x00);
    const RESULT evicted(STATUS_CODE_WARNING_PARTIAL, 0x01, 0x01, 0x00);
    const RESULT first(STATUS_CODE_WARNING_PARTIAL, 0x21, 0x32, 0x43);
    const RESULT second(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x54, 0x65, 0x02);
    CATALYST_RESULT new_storage[] = { guard, guard, guard };
    TRACE trace;

    trace_init(&trace, old_storage, 1);
    if (!result_matches(trace_append(&trace, first), stored)) return FALSE;
    if (!result_matches(trace_append(&trace, second), evicted)) return FALSE;
    if (trace.count != 1 || trace.dropped != 1 || !result_matches(trace_get(&trace, 0), second)) return FALSE;

    trace_init(&trace, new_storage + 1, 1);
    if (trace.frames != new_storage + 1 || trace.capacity != 1 || trace.count != 0 || trace.dropped != 0) return FALSE;
    if (!result_matches(new_storage[1], guard) || !result_matches(old_storage[0], second)) return FALSE;
    if (!result_matches(trace_append(&trace, first), stored)) return FALSE;
    if (trace.count != 1 || trace.dropped != 0 || !result_matches(trace_get(&trace, 0), first)) return FALSE;
    if (!result_matches(new_storage[0], guard) || !result_matches(new_storage[2], guard) || !result_matches(old_storage[0], second)) return FALSE;
    return TRUE;
}

#if TARGET_SIZEOF_VOID_P <= 2
static BOOL test_saturation() {
    const RESULT first(STATUS_CODE_SUCCESS, 0x21, 0x32, 0x43);
    const RESULT latest(STATUS_CODE_WARNING_PARTIAL, 0x54, 0x65, 0x76);
    const RESULT evicted(STATUS_CODE_WARNING_PARTIAL, 0x01, 0x01, 0x00);
    CATALYST_RESULT storage[1];
    TRACE trace;
    trace_init(&trace, storage, 1);
    trace_append(&trace, first);

    for (NUINT i = 0; i < CATALYST_NUINT_MAX; ++i) {
        if (!result_matches(trace_append(&trace, first), evicted)) return FALSE;
    }
    if (trace.dropped != CATALYST_NUINT_MAX) return FALSE;
    if (!result_matches(trace_append(&trace, latest), evicted)) return FALSE;
    if (trace.dropped != CATALYST_NUINT_MAX || trace.count != 1 || !result_matches(trace_get(&trace, 0), latest)) return FALSE;
    return TRUE;
}
#endif

int main() {
    if (!test_ring()) return 1;
    if (!test_reinitialize()) return 2;
#if TARGET_SIZEOF_VOID_P <= 2
    if (!test_saturation()) return 3;
#endif
    return 0;
}
