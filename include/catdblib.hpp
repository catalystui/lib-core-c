#ifndef CATDBLIB_HPP
#define CATDBLIB_HPP
#include "catalyst.hpp"
#include "catdblib.h"

namespace catalyst {

/* -------------------------------------------------------------------------------------------------
 * C++ API :: RESULT TRACING
 * ------------------------------------------------------------------------------------------------- */

/** Stores the most recent Results in a bounded, caller-owned ring buffer. */
typedef ::CATDBLIB_TRACE TRACE;

/** Initialize a writable trace with a separate writable array of at least capacity frames (capacity >= 1). */
inline void trace_init(TRACE* trace, ::CATALYST_RESULT* frames, NUINT capacity) {
    ::catdb_trace_init(trace, frames, capacity);
}

/** Store a Result in an initialized trace, reporting a partial warning if the oldest frame was evicted. */
inline RESULT trace_append(TRACE* trace, ::CATALYST_RESULT frame) {
    return ::catdb_trace_append(trace, frame);
}

/** Read the recorded Result at a logical index less than count in an initialized trace, oldest first. */
inline RESULT trace_get(const TRACE* trace, NUINT index) {
    return ::catdb_trace_get(trace, index);
}

}
#endif
