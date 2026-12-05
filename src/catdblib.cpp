#include "catdblib.hpp"

using namespace catalyst;

void catdb_trace_init(CATDBLIB_TRACE* trace, CATALYST_RESULT* frames, CATALYST_NUINT capacity) {
    trace->frames = frames;
    trace->capacity = capacity;
    trace->count = 0;
    trace->dropped = 0;
    trace->start = 0;
}

CATALYST_RESULT catdb_trace_append(CATDBLIB_TRACE* trace, CATALYST_RESULT frame) {
    if (trace->count == trace->capacity) {
        trace->frames[trace->start] = frame;
        ++trace->start;
        if (trace->start == trace->capacity) {
            trace->start = 0;
        }
        if (trace->dropped < CATALYST_NUINT_MAX) {
            ++trace->dropped;
        }
        return RESULT(STATUS_CODE_WARNING_PARTIAL, 0x01, 0x01, 0);
    }

    trace->frames[trace->count] = frame;
    ++trace->count;
    return RESULT(STATUS_CODE_SUCCESS, 0x01, 0x02, 0);
}

CATALYST_RESULT catdb_trace_get(const CATDBLIB_TRACE* trace, CATALYST_NUINT index) {
    const NUINT tail = (NUINT) (trace->capacity - trace->start);
    const NUINT slot = index < tail ? (NUINT) (trace->start + index) : (NUINT) (index - tail);
    return trace->frames[slot];
}
