#ifndef CATDBLIB_HPP
#define CATDBLIB_HPP
#include "catalyst.hpp"
#include "catdblib.h"

namespace catalyst {

/* -------------------------------------------------------------------------------------------------
 * C++ API :: RESULT TRACING
 * ------------------------------------------------------------------------------------------------- */

/** Indicates which first-severity records are present. */
typedef ::CATDBLIB_TRACE_FIRST_MASK TRACE_FIRST_MASK;

static const TRACE_FIRST_MASK TRACE_FIRST_WARNING = ::CATDBLIB_TRACE_FIRST_WARNING;
static const TRACE_FIRST_MASK TRACE_FIRST_ERROR = ::CATDBLIB_TRACE_FIRST_ERROR;
static const TRACE_FIRST_MASK TRACE_FIRST_FATAL = ::CATDBLIB_TRACE_FIRST_FATAL;

/** Stores a bounded sequence of Results and the first Result of each diagnostic severity. */
typedef ::CATDBLIB_TRACE TRACE;

/** Initialize an empty trace using caller-owned frame storage. */
inline void trace_init(TRACE* trace, ::CATALYST_RESULT* frames, NUINT capacity) {
    ::catdb_trace_init(trace, frames, capacity);
}

/** Record a Result, preserving its diagnostic severity independently of frame capacity. */
inline RESULT trace_append(TRACE* trace, ::CATALYST_RESULT frame) {
    return ::catdb_trace_append(trace, frame);
}

}
#endif
