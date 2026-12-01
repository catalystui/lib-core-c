#ifndef CATCVLIB_HPP
#define CATCVLIB_HPP
#include "catalyst.hpp"
#include "catcvlib.h"

namespace catalyst {

/* -------------------------------------------------------------------------------------------------
 * C++ API :: FORMATTING
 * ------------------------------------------------------------------------------------------------- */

/** Defines the formatting of a numerical representation. */
typedef ::CATCVLIB_FORMAT FORMAT;

static const FORMAT FORMAT_DEFAULT = ::CATCVLIB_FORMAT_DEFAULT;
static const FORMAT FORMAT_DECIMAL = ::CATCVLIB_FORMAT_DECIMAL;
static const FORMAT FORMAT_BINARY = ::CATCVLIB_FORMAT_BINARY;
static const FORMAT FORMAT_OCTAL = ::CATCVLIB_FORMAT_OCTAL;
static const FORMAT FORMAT_HEXADECIMAL = ::CATCVLIB_FORMAT_HEXADECIMAL;
static const FORMAT FORMAT_GENERAL = ::CATCVLIB_FORMAT_GENERAL;
static const FORMAT FORMAT_FIXED = ::CATCVLIB_FORMAT_FIXED;
static const FORMAT FORMAT_SCIENTIFIC = ::CATCVLIB_FORMAT_SCIENTIFIC;
static const FORMAT FORMAT_UPPERCASE = ::CATCVLIB_FORMAT_UPPERCASE;
static const FORMAT FORMAT_POSITIVE_SIGN = ::CATCVLIB_FORMAT_POSITIVE_SIGN;
static const FORMAT FORMAT_RADIX_PREFIX = ::CATCVLIB_FORMAT_RADIX_PREFIX;
static const FORMAT FORMAT_TRAILING_ZEROS = ::CATCVLIB_FORMAT_TRAILING_ZEROS;

static const FORMAT FORMAT_RADIX_MASK = CATCVLIB_FORMAT_RADIX_MASK;
static const FORMAT FORMAT_NOTATION_MASK = CATCVLIB_FORMAT_NOTATION_MASK;
static const FORMAT FORMAT_OPTIONS_MASK = CATCVLIB_FORMAT_OPTIONS_MASK;

/* -------------------------------------------------------------------------------------------------
 * C++ API :: NUMERIC CONVERSIONS
 * ------------------------------------------------------------------------------------------------- */

/** Convert a terminated UTF-8 representation to a bit. */
inline RESULT utf8_to_bit(UTF8 utf8, BIT* value) {
    return ::catcv_utf8_to_bit(utf8, value);
}

/** Convert a bit to a terminated UTF-8 representation. */
inline RESULT bit_to_utf8(BIT value, UTF8W utf8w, NUINT capacity) {
    return ::catcv_bit_to_utf8(value, utf8w, capacity);
}

/** Convert a terminated UTF-8 representation to a nibble using the specified format. */
inline RESULT utf8_to_nibble(UTF8 utf8, FORMAT format, NIBBLE* value) {
    return ::catcv_utf8_to_nibble(utf8, format, value);
}

/** Convert a nibble to a terminated UTF-8 representation using the specified format and minimum digit count. */
inline RESULT nibble_to_utf8(NIBBLE value, FORMAT format, NUINT precision, UTF8W utf8w, NUINT capacity) {
    return ::catcv_nibble_to_utf8(value, format, precision, utf8w, capacity);
}

/** Convert a terminated UTF-8 representation to a byte using the specified format. */
inline RESULT utf8_to_byte(UTF8 utf8, FORMAT format, BYTE* value) {
    return ::catcv_utf8_to_byte(utf8, format, value);
}

/** Convert a byte to a terminated UTF-8 representation using the specified format and minimum digit count. */
inline RESULT byte_to_utf8(BYTE value, FORMAT format, NUINT precision, UTF8W utf8w, NUINT capacity) {
    return ::catcv_byte_to_utf8(value, format, precision, utf8w, capacity);
}

/** Convert a terminated UTF-8 representation to a signed byte using the specified format. */
inline RESULT utf8_to_sbyte(UTF8 utf8, FORMAT format, SBYTE* value) {
    return ::catcv_utf8_to_sbyte(utf8, format, value);
}

/** Convert a signed byte to a terminated UTF-8 representation using the specified format and minimum digit count. */
inline RESULT sbyte_to_utf8(SBYTE value, FORMAT format, NUINT precision, UTF8W utf8w, NUINT capacity) {
    return ::catcv_sbyte_to_utf8(value, format, precision, utf8w, capacity);
}

#if CATALYST_SUPPORTS_16BIT

/** Convert a terminated UTF-8 representation to a short using the specified format. */
inline RESULT utf8_to_short(UTF8 utf8, FORMAT format, SHORT* value) {
    return ::catcv_utf8_to_short(utf8, format, value);
}

/** Convert a short to a terminated UTF-8 representation using the specified format and minimum digit count. */
inline RESULT short_to_utf8(SHORT value, FORMAT format, NUINT precision, UTF8W utf8w, NUINT capacity) {
    return ::catcv_short_to_utf8(value, format, precision, utf8w, capacity);
}

/** Convert a terminated UTF-8 representation to an unsigned short using the specified format. */
inline RESULT utf8_to_ushort(UTF8 utf8, FORMAT format, USHORT* value) {
    return ::catcv_utf8_to_ushort(utf8, format, value);
}

/** Convert an unsigned short to a terminated UTF-8 representation using the specified format and minimum digit count. */
inline RESULT ushort_to_utf8(USHORT value, FORMAT format, NUINT precision, UTF8W utf8w, NUINT capacity) {
    return ::catcv_ushort_to_utf8(value, format, precision, utf8w, capacity);
}

#endif

#if CATALYST_SUPPORTS_32BIT

/** Convert a terminated UTF-8 representation to an integer using the specified format. */
inline RESULT utf8_to_int(UTF8 utf8, FORMAT format, INT* value) {
    return ::catcv_utf8_to_int(utf8, format, value);
}

/** Convert an integer to a terminated UTF-8 representation using the specified format and minimum digit count. */
inline RESULT int_to_utf8(INT value, FORMAT format, NUINT precision, UTF8W utf8w, NUINT capacity) {
    return ::catcv_int_to_utf8(value, format, precision, utf8w, capacity);
}

/** Convert a terminated UTF-8 representation to an unsigned integer using the specified format. */
inline RESULT utf8_to_uint(UTF8 utf8, FORMAT format, UINT* value) {
    return ::catcv_utf8_to_uint(utf8, format, value);
}

/** Convert an unsigned integer to a terminated UTF-8 representation using the specified format and minimum digit count. */
inline RESULT uint_to_utf8(UINT value, FORMAT format, NUINT precision, UTF8W utf8w, NUINT capacity) {
    return ::catcv_uint_to_utf8(value, format, precision, utf8w, capacity);
}

#endif

#if CATALYST_SUPPORTS_64BIT

/** Convert a terminated UTF-8 representation to a long using the specified format. */
inline RESULT utf8_to_long(UTF8 utf8, FORMAT format, LONG* value) {
    return ::catcv_utf8_to_long(utf8, format, value);
}

/** Convert a long to a terminated UTF-8 representation using the specified format and minimum digit count. */
inline RESULT long_to_utf8(LONG value, FORMAT format, NUINT precision, UTF8W utf8w, NUINT capacity) {
    return ::catcv_long_to_utf8(value, format, precision, utf8w, capacity);
}

/** Convert a terminated UTF-8 representation to an unsigned long using the specified format. */
inline RESULT utf8_to_ulong(UTF8 utf8, FORMAT format, ULONG* value) {
    return ::catcv_utf8_to_ulong(utf8, format, value);
}

/** Convert an unsigned long to a terminated UTF-8 representation using the specified format and minimum digit count. */
inline RESULT ulong_to_utf8(ULONG value, FORMAT format, NUINT precision, UTF8W utf8w, NUINT capacity) {
    return ::catcv_ulong_to_utf8(value, format, precision, utf8w, capacity);
}

#endif

#if CATALYST_SUPPORTS_SINGLE

/** Convert a terminated UTF-8 decimal representation to a single. */
inline RESULT utf8_to_single(UTF8 utf8, SINGLE* value) {
    return ::catcv_utf8_to_single(utf8, value);
}

/** Convert a single to a terminated UTF-8 representation using the specified format and precision. */
inline RESULT single_to_utf8(SINGLE value, FORMAT format, NUINT precision, UTF8W utf8w, NUINT capacity) {
    return ::catcv_single_to_utf8(value, format, precision, utf8w, capacity);
}

#endif

#if CATALYST_SUPPORTS_DOUBLE

/** Convert a terminated UTF-8 decimal representation to a double. */
inline RESULT utf8_to_double(UTF8 utf8, DOUBLE* value) {
    return ::catcv_utf8_to_double(utf8, value);
}

/** Convert a double to a terminated UTF-8 representation using the specified format and precision. */
inline RESULT double_to_utf8(DOUBLE value, FORMAT format, NUINT precision, UTF8W utf8w, NUINT capacity) {
    return ::catcv_double_to_utf8(value, format, precision, utf8w, capacity);
}

#endif

/** Convert a terminated UTF-8 representation to a boolean. */
inline RESULT utf8_to_bool(UTF8 utf8, BOOL* value) {
    return ::catcv_utf8_to_bool(utf8, value);
}

/** Convert a boolean to a terminated UTF-8 representation. */
inline RESULT bool_to_utf8(BOOL value, UTF8W utf8w, NUINT capacity) {
    return ::catcv_bool_to_utf8(value, utf8w, capacity);
}

/** Convert a terminated UTF-8 representation to a native-width signed integer using the specified format. */
inline RESULT utf8_to_nint(UTF8 utf8, FORMAT format, NINT* value) {
    return ::catcv_utf8_to_nint(utf8, format, value);
}

/** Convert a native-width signed integer to a terminated UTF-8 representation using the specified format and minimum digit count. */
inline RESULT nint_to_utf8(NINT value, FORMAT format, NUINT precision, UTF8W utf8w, NUINT capacity) {
    return ::catcv_nint_to_utf8(value, format, precision, utf8w, capacity);
}

/** Convert a terminated UTF-8 representation to a native-width unsigned integer using the specified format. */
inline RESULT utf8_to_nuint(UTF8 utf8, FORMAT format, NUINT* value) {
    return ::catcv_utf8_to_nuint(utf8, format, value);
}

/** Convert a native-width unsigned integer to a terminated UTF-8 representation using the specified format and minimum digit count. */
inline RESULT nuint_to_utf8(NUINT value, FORMAT format, NUINT precision, UTF8W utf8w, NUINT capacity) {
    return ::catcv_nuint_to_utf8(value, format, precision, utf8w, capacity);
}

/* -------------------------------------------------------------------------------------------------
 * C++ API :: HEXADECIMAL CONVERSIONS
 * ------------------------------------------------------------------------------------------------- */

/** Convert a byte sequence to a terminated UTF-8 hexadecimal representation. */
inline RESULT bytes_to_hex(const BYTE* bytes, NUINT length, UTF8W utf8w, NUINT capacity) {
    return ::catcv_bytes_to_hex(bytes, length, utf8w, capacity);
}

/** Convert a terminated UTF-8 hexadecimal representation to a byte sequence. */
inline RESULT hex_to_bytes(UTF8 utf8, BYTE* bytes, NUINT capacity, NUINT* produced) {
    return ::catcv_hex_to_bytes(utf8, bytes, capacity, produced);
}

/* -------------------------------------------------------------------------------------------------
 * C++ API :: BASE64 CONVERSIONS
 * ------------------------------------------------------------------------------------------------- */

/** Convert a byte sequence to a terminated UTF-8 Base64 representation. */
inline RESULT bytes_to_base64(const BYTE* bytes, NUINT length, UTF8W utf8w, NUINT capacity) {
    return ::catcv_bytes_to_base64(bytes, length, utf8w, capacity);
}

/** Convert a terminated UTF-8 Base64 representation to a byte sequence. */
inline RESULT base64_to_bytes(UTF8 utf8, BYTE* bytes, NUINT capacity, NUINT* produced) {
    return ::catcv_base64_to_bytes(utf8, bytes, capacity, produced);
}

} /* namespace catalyst */
#endif /* CATCVLIB_HPP */
