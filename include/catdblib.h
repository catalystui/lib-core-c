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

/** Indicates which first-severity records are present. */
typedef CATALYST_BYTE CATDBLIB_TRACE_FIRST_MASK;

enum {
    CATDBLIB_TRACE_FIRST_WARNING = 0x01,
    CATDBLIB_TRACE_FIRST_ERROR   = 0x02,
    CATDBLIB_TRACE_FIRST_FATAL   = 0x04
};

/** Stores a bounded sequence of Results and the first Result of each diagnostic severity. */
typedef struct CATDBLIB_TRACE {
    CATALYST_RESULT* frames;
    CATALYST_NUINT capacity;
    CATALYST_NUINT count;
    CATALYST_NUINT dropped;
    CATDBLIB_TRACE_FIRST_MASK first_mask;
    CATALYST_RESULT first_warning;
    CATALYST_RESULT first_error;
    CATALYST_RESULT first_fatal;
} CATDBLIB_TRACE;

/** Initialize an empty trace using caller-owned frame storage. */
CATDBLIB_API void catdb_trace_init(CATDBLIB_TRACE* trace, CATALYST_RESULT* frames, CATALYST_NUINT capacity);

/** Record a Result, preserving its diagnostic severity independently of frame capacity. */
CATDBLIB_API CATALYST_RESULT catdb_trace_append(CATDBLIB_TRACE* trace, CATALYST_RESULT frame);

#ifdef __cplusplus
}
#endif
#endif
