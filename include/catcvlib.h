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

/* -------------------------------------------------------------------------------------------------
 * C API :: FORMATTING
 * ------------------------------------------------------------------------------------------------- */

/** Defines the formatting of a numerical representation. */
typedef CATALYST_BYTE CATCVLIB_FORMAT;

enum {
    CATCVLIB_FORMAT_DEFAULT        = 0x00,

    /* Radix */
    CATCVLIB_FORMAT_DECIMAL        = 0x00,
    CATCVLIB_FORMAT_BINARY         = 0x01,
    CATCVLIB_FORMAT_OCTAL          = 0x02,
    CATCVLIB_FORMAT_HEXADECIMAL    = 0x03,

    /* Notation */
    CATCVLIB_FORMAT_GENERAL        = 0x00,
    CATCVLIB_FORMAT_FIXED          = 0x04,
    CATCVLIB_FORMAT_SCIENTIFIC     = 0x08,

    /* Options */
    CATCVLIB_FORMAT_UPPERCASE      = 0x10,
    CATCVLIB_FORMAT_POSITIVE_SIGN  = 0x20,
    CATCVLIB_FORMAT_RADIX_PREFIX   = 0x40,
    CATCVLIB_FORMAT_TRAILING_ZEROS = 0x80
};

#define CATCVLIB_FORMAT_RADIX_MASK     ((CATCVLIB_FORMAT) 0x03)
#define CATCVLIB_FORMAT_NOTATION_MASK  ((CATCVLIB_FORMAT) 0x0C)
#define CATCVLIB_FORMAT_OPTIONS_MASK   ((CATCVLIB_FORMAT) 0xF0)

/* -------------------------------------------------------------------------------------------------
 * C API :: NUMERIC CONVERSIONS
 * ------------------------------------------------------------------------------------------------- */

/** Convert a terminated UTF-8 representation to a bit. */
CATCVLIB_API CATALYST_RESULT catcv_utf8_to_bit(CATALYST_UTF8 utf8, CATALYST_BIT* value);

/** Convert a bit to a terminated UTF-8 representation. */
CATCVLIB_API CATALYST_RESULT catcv_bit_to_utf8(CATALYST_BIT value, CATALYST_UTF8W utf8w, CATALYST_NUINT capacity);

/** Convert a terminated UTF-8 representation to a nibble using the specified format. */
CATCVLIB_API CATALYST_RESULT catcv_utf8_to_nibble(CATALYST_UTF8 utf8, CATCVLIB_FORMAT format, CATALYST_NIBBLE* value);

/** Convert a nibble to a terminated UTF-8 representation using the specified format and minimum digit count. */
CATCVLIB_API CATALYST_RESULT catcv_nibble_to_utf8(CATALYST_NIBBLE value, CATCVLIB_FORMAT format, CATALYST_NUINT precision, CATALYST_UTF8W utf8w, CATALYST_NUINT capacity);

/** Convert a terminated UTF-8 representation to a byte using the specified format. */
CATCVLIB_API CATALYST_RESULT catcv_utf8_to_byte(CATALYST_UTF8 utf8, CATCVLIB_FORMAT format, CATALYST_BYTE* value);

/** Convert a byte to a terminated UTF-8 representation using the specified format and minimum digit count. */
CATCVLIB_API CATALYST_RESULT catcv_byte_to_utf8(CATALYST_BYTE value, CATCVLIB_FORMAT format, CATALYST_NUINT precision, CATALYST_UTF8W utf8w, CATALYST_NUINT capacity);

/** Convert a terminated UTF-8 representation to a signed byte using the specified format. */
CATCVLIB_API CATALYST_RESULT catcv_utf8_to_sbyte(CATALYST_UTF8 utf8, CATCVLIB_FORMAT format, CATALYST_SBYTE* value);

/** Convert a signed byte to a terminated UTF-8 representation using the specified format and minimum digit count. */
CATCVLIB_API CATALYST_RESULT catcv_sbyte_to_utf8(CATALYST_SBYTE value, CATCVLIB_FORMAT format, CATALYST_NUINT precision, CATALYST_UTF8W utf8w, CATALYST_NUINT capacity);

#if CATALYST_SUPPORTS_16BIT

/** Convert a terminated UTF-8 representation to a short using the specified format. */
CATCVLIB_API CATALYST_RESULT catcv_utf8_to_short(CATALYST_UTF8 utf8, CATCVLIB_FORMAT format, CATALYST_SHORT* value);

/** Convert a short to a terminated UTF-8 representation using the specified format and minimum digit count. */
CATCVLIB_API CATALYST_RESULT catcv_short_to_utf8(CATALYST_SHORT value, CATCVLIB_FORMAT format, CATALYST_NUINT precision, CATALYST_UTF8W utf8w, CATALYST_NUINT capacity);

/** Convert a terminated UTF-8 representation to an unsigned short using the specified format. */
CATCVLIB_API CATALYST_RESULT catcv_utf8_to_ushort(CATALYST_UTF8 utf8, CATCVLIB_FORMAT format, CATALYST_USHORT* value);

/** Convert an unsigned short to a terminated UTF-8 representation using the specified format and minimum digit count. */
CATCVLIB_API CATALYST_RESULT catcv_ushort_to_utf8(CATALYST_USHORT value, CATCVLIB_FORMAT format, CATALYST_NUINT precision, CATALYST_UTF8W utf8w, CATALYST_NUINT capacity);

#endif

#if CATALYST_SUPPORTS_32BIT

/** Convert a terminated UTF-8 representation to an integer using the specified format. */
CATCVLIB_API CATALYST_RESULT catcv_utf8_to_int(CATALYST_UTF8 utf8, CATCVLIB_FORMAT format, CATALYST_INT* value);

/** Convert an integer to a terminated UTF-8 representation using the specified format and minimum digit count. */
CATCVLIB_API CATALYST_RESULT catcv_int_to_utf8(CATALYST_INT value, CATCVLIB_FORMAT format, CATALYST_NUINT precision, CATALYST_UTF8W utf8w, CATALYST_NUINT capacity);

/** Convert a terminated UTF-8 representation to an unsigned integer using the specified format. */
CATCVLIB_API CATALYST_RESULT catcv_utf8_to_uint(CATALYST_UTF8 utf8, CATCVLIB_FORMAT format, CATALYST_UINT* value);

/** Convert an unsigned integer to a terminated UTF-8 representation using the specified format and minimum digit count. */
CATCVLIB_API CATALYST_RESULT catcv_uint_to_utf8(CATALYST_UINT value, CATCVLIB_FORMAT format, CATALYST_NUINT precision, CATALYST_UTF8W utf8w, CATALYST_NUINT capacity);

#endif

#if CATALYST_SUPPORTS_64BIT

/** Convert a terminated UTF-8 representation to a long using the specified format. */
CATCVLIB_API CATALYST_RESULT catcv_utf8_to_long(CATALYST_UTF8 utf8, CATCVLIB_FORMAT format, CATALYST_LONG* value);

/** Convert a long to a terminated UTF-8 representation using the specified format and minimum digit count. */
CATCVLIB_API CATALYST_RESULT catcv_long_to_utf8(CATALYST_LONG value, CATCVLIB_FORMAT format, CATALYST_NUINT precision, CATALYST_UTF8W utf8w, CATALYST_NUINT capacity);

/** Convert a terminated UTF-8 representation to an unsigned long using the specified format. */
CATCVLIB_API CATALYST_RESULT catcv_utf8_to_ulong(CATALYST_UTF8 utf8, CATCVLIB_FORMAT format, CATALYST_ULONG* value);

/** Convert an unsigned long to a terminated UTF-8 representation using the specified format and minimum digit count. */
CATCVLIB_API CATALYST_RESULT catcv_ulong_to_utf8(CATALYST_ULONG value, CATCVLIB_FORMAT format, CATALYST_NUINT precision, CATALYST_UTF8W utf8w, CATALYST_NUINT capacity);

#endif

#if CATALYST_SUPPORTS_SINGLE

/** Convert a terminated UTF-8 decimal representation to a single. */
CATCVLIB_API CATALYST_RESULT catcv_utf8_to_single(CATALYST_UTF8 utf8, CATALYST_SINGLE* value);

/** Convert a single to a terminated UTF-8 representation using the specified format and precision. */
CATCVLIB_API CATALYST_RESULT catcv_single_to_utf8(CATALYST_SINGLE value, CATCVLIB_FORMAT format, CATALYST_NUINT precision, CATALYST_UTF8W utf8w, CATALYST_NUINT capacity);

#endif

#if CATALYST_SUPPORTS_DOUBLE

/** Convert a terminated UTF-8 decimal representation to a double. */
CATCVLIB_API CATALYST_RESULT catcv_utf8_to_double(CATALYST_UTF8 utf8, CATALYST_DOUBLE* value);

/** Convert a double to a terminated UTF-8 representation using the specified format and precision. */
CATCVLIB_API CATALYST_RESULT catcv_double_to_utf8(CATALYST_DOUBLE value, CATCVLIB_FORMAT format, CATALYST_NUINT precision, CATALYST_UTF8W utf8w, CATALYST_NUINT capacity);

#endif

/** Convert a terminated UTF-8 representation to a boolean. */
CATCVLIB_API CATALYST_RESULT catcv_utf8_to_bool(CATALYST_UTF8 utf8, CATALYST_BOOL* value);

/** Convert a boolean to a terminated UTF-8 representation. */
CATCVLIB_API CATALYST_RESULT catcv_bool_to_utf8(CATALYST_BOOL value, CATALYST_UTF8W utf8w, CATALYST_NUINT capacity);

/** Convert a terminated UTF-8 representation to a native-width signed integer using the specified format. */
CATCVLIB_API CATALYST_RESULT catcv_utf8_to_nint(CATALYST_UTF8 utf8, CATCVLIB_FORMAT format, CATALYST_NINT* value);

/** Convert a native-width signed integer to a terminated UTF-8 representation using the specified format and minimum digit count. */
CATCVLIB_API CATALYST_RESULT catcv_nint_to_utf8(CATALYST_NINT value, CATCVLIB_FORMAT format, CATALYST_NUINT precision, CATALYST_UTF8W utf8w, CATALYST_NUINT capacity);

/** Convert a terminated UTF-8 representation to a native-width unsigned integer using the specified format. */
CATCVLIB_API CATALYST_RESULT catcv_utf8_to_nuint(CATALYST_UTF8 utf8, CATCVLIB_FORMAT format, CATALYST_NUINT* value);

/** Convert a native-width unsigned integer to a terminated UTF-8 representation using the specified format and minimum digit count. */
CATCVLIB_API CATALYST_RESULT catcv_nuint_to_utf8(CATALYST_NUINT value, CATCVLIB_FORMAT format, CATALYST_NUINT precision, CATALYST_UTF8W utf8w, CATALYST_NUINT capacity);

/* -------------------------------------------------------------------------------------------------
 * C API :: HEXADECIMAL CONVERSIONS
 * ------------------------------------------------------------------------------------------------- */

/** Convert a byte sequence to a terminated UTF-8 hexadecimal representation. */
CATCVLIB_API CATALYST_RESULT catcv_bytes_to_hex(const CATALYST_BYTE* bytes, CATALYST_NUINT length, CATALYST_UTF8W utf8w, CATALYST_NUINT capacity);

/** Convert a terminated UTF-8 hexadecimal representation to a byte sequence. */
CATCVLIB_API CATALYST_RESULT catcv_hex_to_bytes(CATALYST_UTF8 utf8, CATALYST_BYTE* bytes, CATALYST_NUINT capacity, CATALYST_NUINT* produced);

/* -------------------------------------------------------------------------------------------------
 * C API :: BASE64 CONVERSIONS
 * ------------------------------------------------------------------------------------------------- */

/** Convert a byte sequence to a terminated UTF-8 Base64 representation. */
CATCVLIB_API CATALYST_RESULT catcv_bytes_to_base64(const CATALYST_BYTE* bytes, CATALYST_NUINT length, CATALYST_UTF8W utf8w, CATALYST_NUINT capacity);

/** Convert a terminated UTF-8 Base64 representation to a byte sequence. */
CATCVLIB_API CATALYST_RESULT catcv_base64_to_bytes(CATALYST_UTF8 utf8, CATALYST_BYTE* bytes, CATALYST_NUINT capacity, CATALYST_NUINT* produced);

#ifdef __cplusplus
} /* extern C */
#endif
#endif /* CATCVLIB_H */
