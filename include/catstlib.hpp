#ifndef CATSTLIB_HPP
#define CATSTLIB_HPP
#include "catalyst.hpp"
#include "catstlib.h"

namespace catalyst {

/* -------------------------------------------------------------------------------------------------
 * C++ API :: STRING STRUCTURES
 * ------------------------------------------------------------------------------------------------- */

/** Alias of the opaque C string type; retains its ownership and lifetime contracts. */
typedef ::CATSTLIB_STRING STRING;

/* -------------------------------------------------------------------------------------------------
 * C++ API :: STRING LIFETIME
 * ------------------------------------------------------------------------------------------------- */

/** Allocate an empty string. */
inline RESULT string_alloc(STRING** string) {
    return ::catst_string_alloc(string);
}

/** Release an allocated string and its resources. */
inline RESULT string_free(STRING** string) {
    return ::catst_string_free(string);
}

/* -------------------------------------------------------------------------------------------------
 * C++ API :: STRING STORAGE
 * ------------------------------------------------------------------------------------------------- */

/** Increase the string's capacity to accommodate the specified number of bytes excluding termination. */
inline RESULT string_expand(STRING* string, NUINT capacity) {
    return ::catst_string_expand(string, capacity);
}

/** Reduce the string's capacity to accommodate its existing contents and termination. */
inline RESULT string_shrink(STRING* string) {
    return ::catst_string_shrink(string);
}

/** Borrow the null-terminated UTF-8 representation of the string. */
inline UTF8 string_data(const STRING* string) {
    return ::catst_string_data(string);
}

/** Return the number of UTF-8 code units excluding termination. */
inline NUINT string_size(const STRING* string) {
    return ::catst_string_size(string);
}

/** Return the number of Unicode scalar values in the string. */
inline NUINT string_length(const STRING* string) {
    return ::catst_string_length(string);
}

/** Return the number of bytes available for text excluding termination. */
inline NUINT string_capacity(const STRING* string) {
    return ::catst_string_capacity(string);
}

/** Determine whether the string contains no text. */
inline BOOL string_empty(const STRING* string) {
    return ::catst_string_empty(string);
}

/* -------------------------------------------------------------------------------------------------
 * C++ API :: STRING OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/** Replace the contents of the string with terminated UTF-8 text. */
inline RESULT string_assign(STRING* string, UTF8 text) {
    return ::catst_string_assign(string, text);
}

/** Append terminated UTF-8 text to the string. */
inline RESULT string_append(STRING* string, UTF8 text) {
    return ::catst_string_append(string, text);
}

/** Append a Unicode scalar value to the string. */
inline RESULT string_append_codepoint(STRING* string, CODEPOINT codepoint) {
    return ::catst_string_append_codepoint(string, codepoint);
}

/** Insert terminated UTF-8 text at the specified codepoint index. */
inline RESULT string_insert(STRING* string, NUINT index, UTF8 text) {
    return ::catst_string_insert(string, index, text);
}

/** Remove the specified number of codepoints beginning at the specified index. */
inline void string_remove(STRING* string, NUINT index, NUINT length) {
    ::catst_string_remove(string, index, length);
}

/** Return the codepoint at the specified index. */
inline CODEPOINT string_get(const STRING* string, NUINT index) {
    return ::catst_string_get(string, index);
}

/** Replace the codepoint at the specified index. */
inline RESULT string_set(STRING* string, NUINT index, CODEPOINT codepoint) {
    return ::catst_string_set(string, index, codepoint);
}

/** Remove all text from the string without releasing its storage. */
inline void string_clear(STRING* string) {
    ::catst_string_clear(string);
}

/* -------------------------------------------------------------------------------------------------
 * C++ API :: STRING COMPARISON
 * ------------------------------------------------------------------------------------------------- */

/** Compare two strings lexicographically by their Unicode scalar values. */
inline SBYTE string_compare(const STRING* string1, const STRING* string2) {
    return ::catst_string_compare(string1, string2);
}

/** Determine whether two strings contain identical text. */
inline BOOL string_equals(const STRING* string1, const STRING* string2) {
    return ::catst_string_equals(string1, string2);
}

/** Determine whether the string contains the specified sequence of text. */
inline BOOL string_contains(const STRING* string, const STRING* text) {
    return ::catst_string_contains(string, text);
}

/** Find the first occurrence of text and return its codepoint index through the output argument. */
inline BOOL string_find(const STRING* string, const STRING* text, NUINT* index) {
    return ::catst_string_find(string, text, index);
}

/** Determine whether the string begins with the specified text. */
inline BOOL string_starts_with(const STRING* string, const STRING* text) {
    return ::catst_string_starts_with(string, text);
}

/** Determine whether the string ends with the specified text. */
inline BOOL string_ends_with(const STRING* string, const STRING* text) {
    return ::catst_string_ends_with(string, text);
}

} /* namespace catalyst */
#endif /* CATSTLIB_HPP */
