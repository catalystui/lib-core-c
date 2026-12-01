#ifndef CATMTLIB_H
#define CATMTLIB_H
#include "catalyst.h"
#ifdef __cplusplus
extern "C" {
#endif

/* Export API */
#if defined(_WIN32) || defined(__CYGWIN__)
    #if defined(CATMTLIB_EXPORTS)
        #define CATMTLIB_API __declspec(dllexport)
    #elif defined(CATMTLIB_USE_DLL)
        #define CATMTLIB_API __declspec(dllimport)
    #else
        #define CATMTLIB_API
    #endif
#else
    #define CATMTLIB_API
#endif

#ifdef __cplusplus
} /* extern C */
#endif
#endif /* CATMTLIB_H */
