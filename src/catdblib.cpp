#include "catdblib.hpp"

using namespace catalyst;

void catdb_trace_init(CATDBLIB_TRACE* trace, CATALYST_RESULT* frames, CATALYST_NUINT capacity) {
    const CATALYST_RESULT empty = { 0, 0, 0, 0 };
    trace->frames = frames;
    trace->capacity = capacity;
    trace->count = 0;
    trace->dropped = 0;
    trace->first_mask = 0;
    trace->first_warning = empty;
    trace->first_error = empty;
    trace->first_fatal = empty;
}

CATALYST_RESULT catdb_trace_append(CATDBLIB_TRACE* trace, CATALYST_RESULT frame) {
    const TRACE_FIRST_MASK firstMask = trace->first_mask;
    if (status_code_is_warning(frame.status) && (firstMask & TRACE_FIRST_WARNING) == 0) {
        trace->first_warning = frame;
        trace->first_mask = (TRACE_FIRST_MASK) (firstMask | TRACE_FIRST_WARNING);
    } else if (status_code_is_error(frame.status) && (firstMask & TRACE_FIRST_ERROR) == 0) {
        trace->first_error = frame;
        trace->first_mask = (TRACE_FIRST_MASK) (firstMask | TRACE_FIRST_ERROR);
    } else if (status_code_is_fatal(frame.status) && (firstMask & TRACE_FIRST_FATAL) == 0) {
        trace->first_fatal = frame;
        trace->first_mask = (TRACE_FIRST_MASK) (firstMask | TRACE_FIRST_FATAL);
    }

    if (trace->count == trace->capacity) {
        if (trace->dropped < CATALYST_NUINT_MAX) {
            ++trace->dropped;
        }
        return RESULT(STATUS_CODE_WARNING_PARTIAL, 0x01, 0x01, 0);
    }

    trace->frames[trace->count] = frame;
    ++trace->count;
    return RESULT(STATUS_CODE_SUCCESS, 0x01, 0x02, 0);
}
