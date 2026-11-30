#ifndef CATSTLIB_H
#define CATSTLIB_H
#include "catalyst.h"
#ifdef __cplusplus
extern "C" {
#endif

/* Export API */
#if defined(_WIN32) || defined(__CYGWIN__)
    #if defined(CATSTLIB_EXPORTS)
        #define CATSTLIB_API __declspec(dllexport)
    #elif defined(CATSTLIB_USE_DLL)
        #define CATSTLIB_API __declspec(dllimport)
    #else
        #define CATSTLIB_API
    #endif
#else
    #define CATSTLIB_API
#endif

/* -------------------------------------------------------------------------------------------------
 * C API :: STRING STRUCTURES
 * ------------------------------------------------------------------------------------------------- */

/** A finite, mutable sequence of Unicode scalar values stored as null-terminated UTF-8. */
typedef struct CATSTLIB_STRING CATSTLIB_STRING;

/* -------------------------------------------------------------------------------------------------
 * C API :: STRING LIFETIME
 * ------------------------------------------------------------------------------------------------- */

/** Allocate an empty string. */
CATSTLIB_API CATALYST_RESULT catst_string_alloc(CATSTLIB_STRING** string);

/** Release an allocated string and its resources. */
CATSTLIB_API CATALYST_RESULT catst_string_free(CATSTLIB_STRING** string);

/* -------------------------------------------------------------------------------------------------
 * C API :: STRING STORAGE
 * ------------------------------------------------------------------------------------------------- */

/** Increase the string's capacity to accommodate the specified number of bytes excluding termination. */
CATSTLIB_API CATALYST_RESULT catst_string_expand(CATSTLIB_STRING* string, CATALYST_NUINT capacity);

/** Reduce the string's capacity to accommodate its existing contents and termination. */
CATSTLIB_API CATALYST_RESULT catst_string_shrink(CATSTLIB_STRING* string);

/** Borrow the null-terminated UTF-8 representation of the string. */
CATSTLIB_API CATALYST_UTF8 catst_string_data(const CATSTLIB_STRING* string);

/** Return the number of UTF-8 code units excluding termination. */
CATSTLIB_API CATALYST_NUINT catst_string_size(const CATSTLIB_STRING* string);

/** Return the number of Unicode scalar values in the string. */
CATSTLIB_API CATALYST_NUINT catst_string_length(const CATSTLIB_STRING* string);

/** Return the number of bytes available for text excluding termination. */
CATSTLIB_API CATALYST_NUINT catst_string_capacity(const CATSTLIB_STRING* string);

/** Determine whether the string contains no text. */
CATSTLIB_API CATALYST_BOOL catst_string_empty(const CATSTLIB_STRING* string);

/* -------------------------------------------------------------------------------------------------
 * C API :: STRING OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/** Replace the contents of the string with terminated UTF-8 text. */
CATSTLIB_API CATALYST_RESULT catst_string_assign(CATSTLIB_STRING* string, CATALYST_UTF8 text);

/** Append terminated UTF-8 text to the string. */
CATSTLIB_API CATALYST_RESULT catst_string_append(CATSTLIB_STRING* string, CATALYST_UTF8 text);

/** Append a Unicode scalar value to the string. */
CATSTLIB_API CATALYST_RESULT catst_string_append_codepoint(CATSTLIB_STRING* string, CATALYST_CODEPOINT codepoint);

/** Insert terminated UTF-8 text at the specified codepoint index. */
CATSTLIB_API CATALYST_RESULT catst_string_insert(CATSTLIB_STRING* string, CATALYST_NUINT index, CATALYST_UTF8 text);

/** Remove the specified number of codepoints beginning at the specified index. */
CATSTLIB_API void catst_string_remove(CATSTLIB_STRING* string, CATALYST_NUINT index, CATALYST_NUINT length);

/** Return the codepoint at the specified index. */
CATSTLIB_API CATALYST_CODEPOINT catst_string_get(const CATSTLIB_STRING* string, CATALYST_NUINT index);

/** Replace the codepoint at the specified index. */
CATSTLIB_API CATALYST_RESULT catst_string_set(CATSTLIB_STRING* string, CATALYST_NUINT index, CATALYST_CODEPOINT codepoint);

/** Remove all text from the string without releasing its storage. */
CATSTLIB_API void catst_string_clear(CATSTLIB_STRING* string);

/* -------------------------------------------------------------------------------------------------
 * C API :: STRING COMPARISON
 * ------------------------------------------------------------------------------------------------- */

/** Compare two strings lexicographically by their Unicode scalar values. */
CATSTLIB_API CATALYST_SBYTE catst_string_compare(const CATSTLIB_STRING* string1, const CATSTLIB_STRING* string2);

/** Determine whether two strings contain identical text. */
CATSTLIB_API CATALYST_BOOL catst_string_equals(const CATSTLIB_STRING* string1, const CATSTLIB_STRING* string2);

/** Determine whether the string contains the specified sequence of text. */
CATSTLIB_API CATALYST_BOOL catst_string_contains(const CATSTLIB_STRING* string, const CATSTLIB_STRING* text);

/** Find the first occurrence of text and return its codepoint index through the output argument. */
CATSTLIB_API CATALYST_BOOL catst_string_find(const CATSTLIB_STRING* string, const CATSTLIB_STRING* text, CATALYST_NUINT* index);

/** Determine whether the string begins with the specified text. */
CATSTLIB_API CATALYST_BOOL catst_string_starts_with(const CATSTLIB_STRING* string, const CATSTLIB_STRING* text);

/** Determine whether the string ends with the specified text. */
CATSTLIB_API CATALYST_BOOL catst_string_ends_with(const CATSTLIB_STRING* string, const CATSTLIB_STRING* text);

#ifdef __cplusplus
} /* extern C */
#endif
#endif /* CATSTLIB_H */
