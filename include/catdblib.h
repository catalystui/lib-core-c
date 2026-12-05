#ifndef CATDBLIB_H
#define CATDBLIB_H
#include "catalyst.h"
#ifdef __cplusplus
extern "C" {
#endif

/* Export API */
#if defined(_WIN32) || defined(__CYGWIN__)
    #if defined(CATDBLIB_EXPORTS)
        #define CATDBLIB_API __declspec(dllexport)
    #elif defined(CATDBLIB_USE_DLL)
        #define CATDBLIB_API __declspec(dllimport)
    #else
        #define CATDBLIB_API
    #endif
#else
    #define CATDBLIB_API
#endif

/* -------------------------------------------------------------------------------------------------
 * C API :: RESULT TRACING
 * ------------------------------------------------------------------------------------------------- */

/** Stores the most recent Results in a bounded, caller-owned ring buffer. */
typedef struct CATDBLIB_TRACE {
    CATALYST_RESULT* frames;
    CATALYST_NUINT capacity;
    CATALYST_NUINT count;
    CATALYST_NUINT dropped;
    CATALYST_NUINT start;
} CATDBLIB_TRACE;

/** Initialize a writable trace with a separate writable array of at least capacity frames (capacity >= 1). */
CATDBLIB_API void catdb_trace_init(CATDBLIB_TRACE* trace, CATALYST_RESULT* frames, CATALYST_NUINT capacity);

/** Store a Result in an initialized trace, reporting a partial warning if the oldest frame was evicted. */
CATDBLIB_API CATALYST_RESULT catdb_trace_append(CATDBLIB_TRACE* trace, CATALYST_RESULT frame);

/** Read the recorded Result at a logical index less than count in an initialized trace, oldest first. */
CATDBLIB_API CATALYST_RESULT catdb_trace_get(const CATDBLIB_TRACE* trace, CATALYST_NUINT index);

#ifdef __cplusplus
}
#endif
#endif
