#ifndef CATCVLIB_H
#define CATCVLIB_H
#include "catalyst.h"
#ifdef __cplusplus
extern "C" {
#endif

/* Export API */
#if defined(_WIN32) || defined(__CYGWIN__)
    #if defined(CATCVLIB_EXPORTS)
        #define CATCVLIB_API __declspec(dllexport)
    #elif defined(CATCVLIB_USE_DLL)
        #define CATCVLIB_API __declspec(dllimport)
    #else
        #define CATCVLIB_API
    #endif
#else
    #define CATCVLIB_API
#endif

#ifdef __cplusplus
} /* extern C */
#endif
#endif /* CATCVLIB_H */
