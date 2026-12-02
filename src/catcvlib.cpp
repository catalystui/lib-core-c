#include "catalyst.hpp"
#include "catcvlib.h"
#if CATALYST_SUPPORTS_SINGLE || CATALYST_SUPPORTS_DOUBLE
#include "catmmlib.h"
#endif

using namespace catalyst;

/* Context IDs follow the public declarations; operation IDs identify reporting sites. */
static const UTF8_CODE_UNIT cv_nul = 0x00;
static const UTF8_CODE_UNIT cv_plus = 0x2B;
static const UTF8_CODE_UNIT cv_minus = 0x2D;
static const UTF8_CODE_UNIT cv_dot = 0x2E;
static const UTF8_CODE_UNIT cv_slash = 0x2F;
static const UTF8_CODE_UNIT cv_zero = 0x30;
static const UTF8_CODE_UNIT cv_nine = 0x39;
static const UTF8_CODE_UNIT cv_equals = 0x3D;
static const UTF8_CODE_UNIT cv_upper_a = 0x41;
static const UTF8_CODE_UNIT cv_upper_e = 0x45;
static const UTF8_CODE_UNIT cv_upper_f = 0x46;
static const UTF8_CODE_UNIT cv_upper_z = 0x5A;
static const UTF8_CODE_UNIT cv_lower_a = 0x61;
static const UTF8_CODE_UNIT cv_lower_e = 0x65;
static const UTF8_CODE_UNIT cv_lower_f = 0x66;
static const UTF8_CODE_UNIT cv_lower_z = 0x7A;

#if (CATALYST_SUPPORTS_64BIT || CATALYST_SUPPORTS_32BIT) && TARGET_SIZEOF_VOID_P > 1
static const BYTE cv_hex_digits[256] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
};
#endif

static BYTE cv_decimal_digit(UTF8_CODE_UNIT unit) {
    return (BYTE) (unit - cv_zero);
}

static BYTE cv_digit(UTF8_CODE_UNIT unit) {
#if (CATALYST_SUPPORTS_64BIT || CATALYST_SUPPORTS_32BIT) && TARGET_SIZEOF_VOID_P > 1
    return cv_hex_digits[unit];
#else
    if (unit >= cv_zero && unit <= cv_nine) return (BYTE) (unit - cv_zero);
    if (unit >= cv_upper_a && unit <= cv_upper_f) return (BYTE) (unit - cv_upper_a + 10);
    if (unit >= cv_lower_a && unit <= cv_lower_f) return (BYTE) (unit - cv_lower_a + 10);
    return (BYTE) 0xFF;
#endif
}

static UTF8_CODE_UNIT cv_digit_unit(BYTE digit, BOOL upper) {
    if (digit < 10) return (UTF8_CODE_UNIT) (cv_zero + digit);
    return (UTF8_CODE_UNIT) ((upper ? cv_upper_a : cv_lower_a) + (BYTE) (digit - 10));
}

static BYTE cv_radix(CATCVLIB_FORMAT format) {
    switch (format & CATCVLIB_FORMAT_RADIX_MASK) {
        case CATCVLIB_FORMAT_BINARY: return 2;
        case CATCVLIB_FORMAT_OCTAL: return 8;
        case CATCVLIB_FORMAT_HEXADECIMAL: return 16;
        default: return 10;
    }
}

static UTF8_CODE_UNIT cv_prefix(BYTE radix, BOOL upper) {
    switch (radix) {
        case 2: return (UTF8_CODE_UNIT) (upper ? 0x42 : 0x62);
        case 8: return (UTF8_CODE_UNIT) (upper ? 0x4F : 0x6F);
        case 16: return (UTF8_CODE_UNIT) (upper ? 0x58 : 0x78);
        default: return cv_nul;
    }
}

static BOOL cv_integer_format(CATCVLIB_FORMAT format) {
    if ((format & CATCVLIB_FORMAT_NOTATION_MASK) != CATCVLIB_FORMAT_GENERAL || (format & CATCVLIB_FORMAT_TRAILING_ZEROS) != 0) return FALSE;
    if ((format & CATCVLIB_FORMAT_RADIX_PREFIX) != 0 && (format & CATCVLIB_FORMAT_RADIX_MASK) == CATCVLIB_FORMAT_DECIMAL) return FALSE;
    return TRUE;
}

/* Keep radix arithmetic constant within the loop and validate remaining input after overflow. */
template<typename U, BYTE Radix>
static STATUS_CODE cv_integer_digits(UTF8 utf8, U bound, U* magnitude) {
    BYTE digit = Radix == 10 ? cv_decimal_digit(*utf8) : cv_digit(*utf8);
    if (digit >= Radix) return STATUS_CODE_ERROR_MALFORMED_INPUT;
    U value = (U) digit;
    ++utf8;
    if (*utf8 != cv_nul) {
        digit = Radix == 10 ? cv_decimal_digit(*utf8) : cv_digit(*utf8);
        if (digit >= Radix) return STATUS_CODE_ERROR_MALFORMED_INPUT;
        /* Two digits in any supported radix fit in a byte, even for a nibble destination. */
        value = (U) ((U) (value * (U) Radix) + (U) digit);
        ++utf8;
        U quotient = (U) (bound / (U) Radix);
        U remainder = (U) (bound % (U) Radix);
        while (*utf8 != cv_nul) {
            digit = Radix == 10 ? cv_decimal_digit(*utf8) : cv_digit(*utf8);
            if (digit >= Radix) return STATUS_CODE_ERROR_MALFORMED_INPUT;
            if (value > quotient || (value == quotient && (U) digit > remainder)) {
                while (*++utf8 != cv_nul) {
                    digit = Radix == 10 ? cv_decimal_digit(*utf8) : cv_digit(*utf8);
                    if (digit >= Radix) return STATUS_CODE_ERROR_MALFORMED_INPUT;
                }
                return STATUS_CODE_ERROR;
            }
            value = (U) ((U) (value * (U) Radix) + (U) digit);
            ++utf8;
        }
    }
    if (value > bound) return STATUS_CODE_ERROR;
    *magnitude = value;
    return STATUS_CODE_SUCCESS;
}

/* The limit is the largest permitted magnitude, not necessarily the type maximum. */
template<typename U>
static STATUS_CODE cv_integer_parse_formatted(UTF8 utf8, CATCVLIB_FORMAT format, U limit, U negative_limit, BOOL signed_value, U* magnitude, BOOL* negative) {
    if (!cv_integer_format(format)) return STATUS_CODE_ERROR_INVALID_ARGUMENT;
    BOOL neg = *utf8 == cv_minus ? TRUE : FALSE;
    if (neg || *utf8 == cv_plus) {
        if (neg && !signed_value) return STATUS_CODE_ERROR_MALFORMED_INPUT;
        ++utf8;
    }
    BYTE radix = cv_radix(format);
    if ((format & CATCVLIB_FORMAT_RADIX_PREFIX) != 0) {
        if (*utf8 != cv_zero) return STATUS_CODE_ERROR_MALFORMED_INPUT;
        ++utf8;
        if ((UTF8_CODE_UNIT) (*utf8 | (BYTE) 0x20) != cv_prefix(radix, FALSE)) return STATUS_CODE_ERROR_MALFORMED_INPUT;
        ++utf8;
    }
    U bound = neg ? negative_limit : limit;
    *negative = neg;
    switch (radix) {
        case 2: return cv_integer_digits<U, 2>(utf8, bound, magnitude);
        case 8: return cv_integer_digits<U, 8>(utf8, bound, magnitude);
        case 16: return cv_integer_digits<U, 16>(utf8, bound, magnitude);
        default: return cv_integer_digits<U, 10>(utf8, bound, magnitude);
    }
}

template<typename U>
static STATUS_CODE cv_integer_parse(UTF8 utf8, CATCVLIB_FORMAT format, U limit, U negative_limit, BOOL signed_value, U* magnitude, BOOL* negative) {
    if (format == CATCVLIB_FORMAT_DEFAULT && cv_decimal_digit(*utf8) < 10) {
        *negative = FALSE;
        return cv_integer_digits<U, 10>(utf8, limit, magnitude);
    }
    return cv_integer_parse_formatted(utf8, format, limit, negative_limit, signed_value, magnitude, negative);
}

/* Form the magnitude without negating the minimum signed value. */
template<typename S, typename U>
static U cv_magnitude(S value) {
    if (value >= (S) 0) return (U) value;
    return (U) ((U) (-(value + (S) 1)) + (U) 1);
}

template<typename S, typename U>
static S cv_signed(U value, BOOL negative) {
    if (!negative || value == (U) 0) return (S) value;
    return (S) (-(S) (value - (U) 1) - (S) 1);
}

template<typename U>
static U cv_quotient(U value, BYTE radix, BYTE* digit) {
    switch (radix) {
        case 2: *digit = (BYTE) (value & (U) 1); return (U) (value >> 1);
        case 8: *digit = (BYTE) (value & (U) 7); return (U) (value >> 3);
        case 16: *digit = (BYTE) (value & (U) 15); return (U) (value >> 4);
        default: *digit = (BYTE) (value % (U) 10); return (U) (value / (U) 10);
    }
}

template<typename U, BYTE Radix>
static STATUS_CODE cv_integer_write_digits(U value, BOOL negative, CATCVLIB_FORMAT format, NUINT precision, UTF8W utf8w, NUINT capacity) {
    BOOL upper = (format & CATCVLIB_FORMAT_UPPERCASE) != 0 ? TRUE : FALSE;
    BOOL prefix = Radix != 10 && (format & CATCVLIB_FORMAT_RADIX_PREFIX) != 0 ? TRUE : FALSE;
    BOOL sign = negative || (format & CATCVLIB_FORMAT_POSITIVE_SIGN) != 0 ? TRUE : FALSE;
    BYTE overhead = (BYTE) (1 + (sign ? 1 : 0) + (prefix ? 2 : 0));
    if (capacity <= (NUINT) overhead || precision > (NUINT) (capacity - (NUINT) overhead)) return STATUS_CODE_ERROR_BUFFER_OVERFLOW;
    UTF8_CODE_UNIT units[sizeof(U) * 8];
    BYTE digits;
    U hundreds = 0;
    if (Radix == 10 && sizeof(U) <= 2) {
        hundreds = (U) (value / (U) 100);
        if (hundreds == (U) 0) digits = value < (U) 10 ? 1 : 2;
        else if (hundreds < (U) 10) digits = 3;
        else digits = hundreds < (U) 100 ? 4 : 5;
    } else if (Radix == 16 && sizeof(U) == 1) {
        digits = value < (U) 16 ? 1 : 2;
    } else {
        digits = 0;
        do {
            BYTE digit;
            value = cv_quotient(value, Radix, &digit);
            units[digits++] = cv_digit_unit(digit, upper);
        } while (value != (U) 0);
    }
    if ((NUINT) digits > (NUINT) (capacity - (NUINT) overhead)) return STATUS_CODE_ERROR_BUFFER_OVERFLOW;
    if (sign) *utf8w++ = negative ? cv_minus : cv_plus;
    if (prefix) {
        *utf8w++ = cv_zero;
        *utf8w++ = cv_prefix(Radix, upper);
    }
    while (precision > (NUINT) digits) {
        *utf8w++ = cv_zero;
        --precision;
    }
    if (Radix == 10 && sizeof(U) <= 2) {
        if (digits >= 5) *utf8w++ = (UTF8_CODE_UNIT) (cv_zero + (BYTE) (hundreds / (U) 100));
        if (digits >= 4) *utf8w++ = (UTF8_CODE_UNIT) (cv_zero + (BYTE) ((hundreds / (U) 10) % (U) 10));
        if (digits >= 3) *utf8w++ = (UTF8_CODE_UNIT) (cv_zero + (BYTE) (hundreds % (U) 10));
        if (digits >= 2) *utf8w++ = (UTF8_CODE_UNIT) (cv_zero + (BYTE) ((value / (U) 10) % (U) 10));
        *utf8w++ = (UTF8_CODE_UNIT) (cv_zero + (BYTE) (value % (U) 10));
    } else if (Radix == 16 && sizeof(U) == 1) {
        if (digits == 2) *utf8w++ = cv_digit_unit((BYTE) (value >> 4), upper);
        *utf8w++ = cv_digit_unit((BYTE) (value & (U) 15), upper);
    } else {
        while (digits != 0) *utf8w++ = units[--digits];
    }
    *utf8w = cv_nul;
    return STATUS_CODE_SUCCESS;
}

template<typename U>
static STATUS_CODE cv_integer_format_value(U value, BOOL negative, CATCVLIB_FORMAT format, NUINT precision, UTF8W utf8w, NUINT capacity) {
    if (!cv_integer_format(format)) return STATUS_CODE_ERROR_INVALID_ARGUMENT;
    switch (format & CATCVLIB_FORMAT_RADIX_MASK) {
        case CATCVLIB_FORMAT_BINARY: return cv_integer_write_digits<U, 2>(value, negative, format, precision, utf8w, capacity);
        case CATCVLIB_FORMAT_OCTAL: return cv_integer_write_digits<U, 8>(value, negative, format, precision, utf8w, capacity);
        case CATCVLIB_FORMAT_HEXADECIMAL: return cv_integer_write_digits<U, 16>(value, negative, format, precision, utf8w, capacity);
        default: return cv_integer_write_digits<U, 10>(value, negative, format, precision, utf8w, capacity);
    }
}

/* Compare only accessible code units; a terminating zero always ends the comparison. */
static BOOL cv_token(UTF8 input, const UTF8_CODE_UNIT* token, BYTE length) {
    for (BYTE i = 0; i < length; ++i) {
        if (*input != token[i]) return FALSE;
        ++input;
    }
    return *input == cv_nul ? TRUE : FALSE;
}

static void cv_write_token(UTF8W output, const UTF8_CODE_UNIT* token, BYTE length) {
    for (BYTE i = 0; i < length; ++i) output[i] = token[i];
    output[length] = cv_nul;
}

static UTF8_CODE_UNIT cv_base64_unit(BYTE digit) {
    if (digit < 26) return (UTF8_CODE_UNIT) (cv_upper_a + digit);
    if (digit < 52) return (UTF8_CODE_UNIT) (cv_lower_a + (BYTE) (digit - 26));
    if (digit < 62) return (UTF8_CODE_UNIT) (cv_zero + (BYTE) (digit - 52));
    return digit == 62 ? cv_plus : cv_slash;
}

#if (CATALYST_SUPPORTS_64BIT || CATALYST_SUPPORTS_32BIT) && TARGET_SIZEOF_VOID_P > 1
static const BYTE cv_base64_digits[256] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x3E, 0xFF, 0xFF, 0xFF, 0x3F,
    0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3A, 0x3B, 0x3C, 0x3D, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E,
    0x0F, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28,
    0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F, 0x30, 0x31, 0x32, 0x33, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
};
#endif

static BYTE cv_base64_digit(UTF8_CODE_UNIT unit) {
#if (CATALYST_SUPPORTS_64BIT || CATALYST_SUPPORTS_32BIT) && TARGET_SIZEOF_VOID_P > 1
    return cv_base64_digits[unit];
#else
    if (unit >= cv_upper_a && unit <= cv_upper_z) return (BYTE) (unit - cv_upper_a);
    if (unit >= cv_lower_a && unit <= cv_lower_z) return (BYTE) (unit - cv_lower_a + 26);
    if (unit >= cv_zero && unit <= cv_nine) return (BYTE) (unit - cv_zero + 52);
    if (unit == cv_plus) return 62;
    if (unit == cv_slash) return 63;
    return 0xFF;
#endif
}

CATALYST_RESULT catcv_utf8_to_bit(CATALYST_UTF8 utf8, CATALYST_BIT* value) {
    if (*utf8 != cv_zero && *utf8 != (UTF8_CODE_UNIT) 0x31) return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x01, 0x01, 0);
    if (utf8[1] != cv_nul) return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x01, 0x02, 0);
    *value = (BIT) (*utf8 - cv_zero);
    return RESULT(STATUS_CODE_SUCCESS, 0x01, 0x03, 0);
}

CATALYST_RESULT catcv_bit_to_utf8(CATALYST_BIT value, CATALYST_UTF8W utf8w, CATALYST_NUINT capacity) {
    if (value > CATALYST_BIT_MAX || capacity < (NUINT) 2) {
        if (value > CATALYST_BIT_MAX) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x02, 0x01, 0);
        return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x02, 0x02, 0);
    }
    utf8w[0] = (UTF8_CODE_UNIT) (cv_zero + value);
    utf8w[1] = cv_nul;
    return RESULT(STATUS_CODE_SUCCESS, 0x02, 0x03, 0);
}

CATALYST_RESULT catcv_utf8_to_nibble(CATALYST_UTF8 utf8, CATCVLIB_FORMAT format, CATALYST_NIBBLE* value) {
    NIBBLE magnitude;
    BOOL negative;
    STATUS_CODE status = cv_integer_parse<NIBBLE>(utf8, format, (NIBBLE) CATALYST_NIBBLE_MAX, (NIBBLE) CATALYST_NIBBLE_MAX, FALSE, &magnitude, &negative);
    if (status == STATUS_CODE_ERROR_INVALID_ARGUMENT) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x03, 0x01, 1);
    if (status == STATUS_CODE_ERROR_MALFORMED_INPUT) return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x03, 0x02, 0);
    if (status == STATUS_CODE_ERROR) return RESULT(STATUS_CODE_ERROR, 0x03, 0x03, 0);
    *value = (NIBBLE) magnitude;
    return RESULT(STATUS_CODE_SUCCESS, 0x03, 0x04, 0);
}

CATALYST_RESULT catcv_nibble_to_utf8(CATALYST_NIBBLE value, CATCVLIB_FORMAT format, CATALYST_NUINT precision, CATALYST_UTF8W utf8w, CATALYST_NUINT capacity) {
    if (value > CATALYST_NIBBLE_MAX) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x04, 0x04, 0);
    STATUS_CODE status = cv_integer_format_value<NIBBLE>((NIBBLE) value, FALSE, format, precision, utf8w, capacity);
    if (status == STATUS_CODE_ERROR_INVALID_ARGUMENT) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x04, 0x01, 1);
    if (status == STATUS_CODE_ERROR_BUFFER_OVERFLOW) return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x04, 0x02, 0);
    return RESULT(STATUS_CODE_SUCCESS, 0x04, 0x03, 0);
}

CATALYST_RESULT catcv_utf8_to_byte(CATALYST_UTF8 utf8, CATCVLIB_FORMAT format, CATALYST_BYTE* value) {
    BYTE magnitude;
    BOOL negative;
    STATUS_CODE status = cv_integer_parse<BYTE>(utf8, format, (BYTE) CATALYST_BYTE_MAX, (BYTE) CATALYST_BYTE_MAX, FALSE, &magnitude, &negative);
    if (status == STATUS_CODE_ERROR_INVALID_ARGUMENT) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x05, 0x01, 1);
    if (status == STATUS_CODE_ERROR_MALFORMED_INPUT) return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x05, 0x02, 0);
    if (status == STATUS_CODE_ERROR) return RESULT(STATUS_CODE_ERROR, 0x05, 0x03, 0);
    *value = (BYTE) magnitude;
    return RESULT(STATUS_CODE_SUCCESS, 0x05, 0x04, 0);
}

CATALYST_RESULT catcv_byte_to_utf8(CATALYST_BYTE value, CATCVLIB_FORMAT format, CATALYST_NUINT precision, CATALYST_UTF8W utf8w, CATALYST_NUINT capacity) {
    STATUS_CODE status = cv_integer_format_value<BYTE>((BYTE) value, FALSE, format, precision, utf8w, capacity);
    if (status == STATUS_CODE_ERROR_INVALID_ARGUMENT) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x06, 0x01, 1);
    if (status == STATUS_CODE_ERROR_BUFFER_OVERFLOW) return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x06, 0x02, 0);
    return RESULT(STATUS_CODE_SUCCESS, 0x06, 0x03, 0);
}

CATALYST_RESULT catcv_utf8_to_sbyte(CATALYST_UTF8 utf8, CATCVLIB_FORMAT format, CATALYST_SBYTE* value) {
    BYTE magnitude;
    BOOL negative;
    STATUS_CODE status = cv_integer_parse<BYTE>(utf8, format, (BYTE) CATALYST_SBYTE_MAX, cv_magnitude<SBYTE, BYTE>(CATALYST_SBYTE_MIN), TRUE, &magnitude, &negative);
    if (status == STATUS_CODE_ERROR_INVALID_ARGUMENT) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x07, 0x01, 1);
    if (status == STATUS_CODE_ERROR_MALFORMED_INPUT) return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x07, 0x02, 0);
    if (status == STATUS_CODE_ERROR) return RESULT(STATUS_CODE_ERROR, 0x07, 0x03, 0);
    *value = cv_signed<SBYTE, BYTE>(magnitude, negative);
    return RESULT(STATUS_CODE_SUCCESS, 0x07, 0x04, 0);
}

CATALYST_RESULT catcv_sbyte_to_utf8(CATALYST_SBYTE value, CATCVLIB_FORMAT format, CATALYST_NUINT precision, CATALYST_UTF8W utf8w, CATALYST_NUINT capacity) {
    STATUS_CODE status = cv_integer_format_value<BYTE>(cv_magnitude<SBYTE, BYTE>(value), (value < 0 ? TRUE : FALSE), format, precision, utf8w, capacity);
    if (status == STATUS_CODE_ERROR_INVALID_ARGUMENT) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x08, 0x01, 1);
    if (status == STATUS_CODE_ERROR_BUFFER_OVERFLOW) return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x08, 0x02, 0);
    return RESULT(STATUS_CODE_SUCCESS, 0x08, 0x03, 0);
}

#if CATALYST_SUPPORTS_16BIT

CATALYST_RESULT catcv_utf8_to_short(CATALYST_UTF8 utf8, CATCVLIB_FORMAT format, CATALYST_SHORT* value) {
    USHORT magnitude;
    BOOL negative;
    STATUS_CODE status = cv_integer_parse<USHORT>(utf8, format, (USHORT) CATALYST_SHORT_MAX, cv_magnitude<SHORT, USHORT>(CATALYST_SHORT_MIN), TRUE, &magnitude, &negative);
    if (status == STATUS_CODE_ERROR_INVALID_ARGUMENT) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x09, 0x01, 1);
    if (status == STATUS_CODE_ERROR_MALFORMED_INPUT) return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x09, 0x02, 0);
    if (status == STATUS_CODE_ERROR) return RESULT(STATUS_CODE_ERROR, 0x09, 0x03, 0);
    *value = cv_signed<SHORT, USHORT>(magnitude, negative);
    return RESULT(STATUS_CODE_SUCCESS, 0x09, 0x04, 0);
}

CATALYST_RESULT catcv_short_to_utf8(CATALYST_SHORT value, CATCVLIB_FORMAT format, CATALYST_NUINT precision, CATALYST_UTF8W utf8w, CATALYST_NUINT capacity) {
    STATUS_CODE status = cv_integer_format_value<USHORT>(cv_magnitude<SHORT, USHORT>(value), (value < 0 ? TRUE : FALSE), format, precision, utf8w, capacity);
    if (status == STATUS_CODE_ERROR_INVALID_ARGUMENT) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x0A, 0x01, 1);
    if (status == STATUS_CODE_ERROR_BUFFER_OVERFLOW) return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x0A, 0x02, 0);
    return RESULT(STATUS_CODE_SUCCESS, 0x0A, 0x03, 0);
}

CATALYST_RESULT catcv_utf8_to_ushort(CATALYST_UTF8 utf8, CATCVLIB_FORMAT format, CATALYST_USHORT* value) {
    USHORT magnitude;
    BOOL negative;
    STATUS_CODE status = cv_integer_parse<USHORT>(utf8, format, (USHORT) CATALYST_USHORT_MAX, (USHORT) CATALYST_USHORT_MAX, FALSE, &magnitude, &negative);
    if (status == STATUS_CODE_ERROR_INVALID_ARGUMENT) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x0B, 0x01, 1);
    if (status == STATUS_CODE_ERROR_MALFORMED_INPUT) return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x0B, 0x02, 0);
    if (status == STATUS_CODE_ERROR) return RESULT(STATUS_CODE_ERROR, 0x0B, 0x03, 0);
    *value = (USHORT) magnitude;
    return RESULT(STATUS_CODE_SUCCESS, 0x0B, 0x04, 0);
}

CATALYST_RESULT catcv_ushort_to_utf8(CATALYST_USHORT value, CATCVLIB_FORMAT format, CATALYST_NUINT precision, CATALYST_UTF8W utf8w, CATALYST_NUINT capacity) {
    STATUS_CODE status = cv_integer_format_value<USHORT>((USHORT) value, FALSE, format, precision, utf8w, capacity);
    if (status == STATUS_CODE_ERROR_INVALID_ARGUMENT) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x0C, 0x01, 1);
    if (status == STATUS_CODE_ERROR_BUFFER_OVERFLOW) return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x0C, 0x02, 0);
    return RESULT(STATUS_CODE_SUCCESS, 0x0C, 0x03, 0);
}

#endif

#if CATALYST_SUPPORTS_32BIT

CATALYST_RESULT catcv_utf8_to_int(CATALYST_UTF8 utf8, CATCVLIB_FORMAT format, CATALYST_INT* value) {
    UINT magnitude;
    BOOL negative;
    STATUS_CODE status = cv_integer_parse<UINT>(utf8, format, (UINT) CATALYST_INT_MAX, cv_magnitude<INT, UINT>(CATALYST_INT_MIN), TRUE, &magnitude, &negative);
    if (status == STATUS_CODE_ERROR_INVALID_ARGUMENT) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x0D, 0x01, 1);
    if (status == STATUS_CODE_ERROR_MALFORMED_INPUT) return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x0D, 0x02, 0);
    if (status == STATUS_CODE_ERROR) return RESULT(STATUS_CODE_ERROR, 0x0D, 0x03, 0);
    *value = cv_signed<INT, UINT>(magnitude, negative);
    return RESULT(STATUS_CODE_SUCCESS, 0x0D, 0x04, 0);
}

CATALYST_RESULT catcv_int_to_utf8(CATALYST_INT value, CATCVLIB_FORMAT format, CATALYST_NUINT precision, CATALYST_UTF8W utf8w, CATALYST_NUINT capacity) {
    STATUS_CODE status = cv_integer_format_value<UINT>(cv_magnitude<INT, UINT>(value), (value < 0 ? TRUE : FALSE), format, precision, utf8w, capacity);
    if (status == STATUS_CODE_ERROR_INVALID_ARGUMENT) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x0E, 0x01, 1);
    if (status == STATUS_CODE_ERROR_BUFFER_OVERFLOW) return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x0E, 0x02, 0);
    return RESULT(STATUS_CODE_SUCCESS, 0x0E, 0x03, 0);
}

CATALYST_RESULT catcv_utf8_to_uint(CATALYST_UTF8 utf8, CATCVLIB_FORMAT format, CATALYST_UINT* value) {
    UINT magnitude;
    BOOL negative;
    STATUS_CODE status = cv_integer_parse<UINT>(utf8, format, (UINT) CATALYST_UINT_MAX, (UINT) CATALYST_UINT_MAX, FALSE, &magnitude, &negative);
    if (status == STATUS_CODE_ERROR_INVALID_ARGUMENT) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x0F, 0x01, 1);
    if (status == STATUS_CODE_ERROR_MALFORMED_INPUT) return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x0F, 0x02, 0);
    if (status == STATUS_CODE_ERROR) return RESULT(STATUS_CODE_ERROR, 0x0F, 0x03, 0);
    *value = (UINT) magnitude;
    return RESULT(STATUS_CODE_SUCCESS, 0x0F, 0x04, 0);
}

CATALYST_RESULT catcv_uint_to_utf8(CATALYST_UINT value, CATCVLIB_FORMAT format, CATALYST_NUINT precision, CATALYST_UTF8W utf8w, CATALYST_NUINT capacity) {
    STATUS_CODE status = cv_integer_format_value<UINT>((UINT) value, FALSE, format, precision, utf8w, capacity);
    if (status == STATUS_CODE_ERROR_INVALID_ARGUMENT) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x10, 0x01, 1);
    if (status == STATUS_CODE_ERROR_BUFFER_OVERFLOW) return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x10, 0x02, 0);
    return RESULT(STATUS_CODE_SUCCESS, 0x10, 0x03, 0);
}

#endif

#if CATALYST_SUPPORTS_64BIT

CATALYST_RESULT catcv_utf8_to_long(CATALYST_UTF8 utf8, CATCVLIB_FORMAT format, CATALYST_LONG* value) {
    ULONG magnitude;
    BOOL negative;
    STATUS_CODE status = cv_integer_parse<ULONG>(utf8, format, (ULONG) CATALYST_LONG_MAX, cv_magnitude<LONG, ULONG>(CATALYST_LONG_MIN), TRUE, &magnitude, &negative);
    if (status == STATUS_CODE_ERROR_INVALID_ARGUMENT) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x11, 0x01, 1);
    if (status == STATUS_CODE_ERROR_MALFORMED_INPUT) return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x11, 0x02, 0);
    if (status == STATUS_CODE_ERROR) return RESULT(STATUS_CODE_ERROR, 0x11, 0x03, 0);
    *value = cv_signed<LONG, ULONG>(magnitude, negative);
    return RESULT(STATUS_CODE_SUCCESS, 0x11, 0x04, 0);
}

CATALYST_RESULT catcv_long_to_utf8(CATALYST_LONG value, CATCVLIB_FORMAT format, CATALYST_NUINT precision, CATALYST_UTF8W utf8w, CATALYST_NUINT capacity) {
    STATUS_CODE status = cv_integer_format_value<ULONG>(cv_magnitude<LONG, ULONG>(value), (value < 0 ? TRUE : FALSE), format, precision, utf8w, capacity);
    if (status == STATUS_CODE_ERROR_INVALID_ARGUMENT) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x12, 0x01, 1);
    if (status == STATUS_CODE_ERROR_BUFFER_OVERFLOW) return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x12, 0x02, 0);
    return RESULT(STATUS_CODE_SUCCESS, 0x12, 0x03, 0);
}

CATALYST_RESULT catcv_utf8_to_ulong(CATALYST_UTF8 utf8, CATCVLIB_FORMAT format, CATALYST_ULONG* value) {
    ULONG magnitude;
    BOOL negative;
    STATUS_CODE status = cv_integer_parse<ULONG>(utf8, format, (ULONG) CATALYST_ULONG_MAX, (ULONG) CATALYST_ULONG_MAX, FALSE, &magnitude, &negative);
    if (status == STATUS_CODE_ERROR_INVALID_ARGUMENT) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x13, 0x01, 1);
    if (status == STATUS_CODE_ERROR_MALFORMED_INPUT) return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x13, 0x02, 0);
    if (status == STATUS_CODE_ERROR) return RESULT(STATUS_CODE_ERROR, 0x13, 0x03, 0);
    *value = (ULONG) magnitude;
    return RESULT(STATUS_CODE_SUCCESS, 0x13, 0x04, 0);
}

CATALYST_RESULT catcv_ulong_to_utf8(CATALYST_ULONG value, CATCVLIB_FORMAT format, CATALYST_NUINT precision, CATALYST_UTF8W utf8w, CATALYST_NUINT capacity) {
    STATUS_CODE status = cv_integer_format_value<ULONG>((ULONG) value, FALSE, format, precision, utf8w, capacity);
    if (status == STATUS_CODE_ERROR_INVALID_ARGUMENT) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x14, 0x01, 1);
    if (status == STATUS_CODE_ERROR_BUFFER_OVERFLOW) return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x14, 0x02, 0);
    return RESULT(STATUS_CODE_SUCCESS, 0x14, 0x03, 0);
}

#endif

CATALYST_RESULT catcv_utf8_to_bool(CATALYST_UTF8 utf8, CATALYST_BOOL* value) {
    const UTF8_CODE_UNIT true_units[] = { 0x74, 0x72, 0x75, 0x65 };
    const UTF8_CODE_UNIT false_units[] = { 0x66, 0x61, 0x6C, 0x73, 0x65 };
    if (cv_token(utf8, true_units, 4)) {
        *value = TRUE;
        return RESULT(STATUS_CODE_SUCCESS, 0x19, 0x01, 0);
    }
    if (cv_token(utf8, false_units, 5)) {
        *value = FALSE;
        return RESULT(STATUS_CODE_SUCCESS, 0x19, 0x02, 0);
    }
    return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x19, 0x03, 0);
}

CATALYST_RESULT catcv_bool_to_utf8(CATALYST_BOOL value, CATALYST_UTF8W utf8w, CATALYST_NUINT capacity) {
    if (value != TRUE && value != FALSE) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x1A, 0x01, 0);
    if (value == TRUE) {
        if (capacity < (NUINT) 5) return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x1A, 0x02, 0);
        const UTF8_CODE_UNIT units[] = { 0x74, 0x72, 0x75, 0x65 };
        cv_write_token(utf8w, units, 4);
        return RESULT(STATUS_CODE_SUCCESS, 0x1A, 0x03, 0);
    }
    if (capacity < (NUINT) 6) return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x1A, 0x04, 0);
    const UTF8_CODE_UNIT units[] = { 0x66, 0x61, 0x6C, 0x73, 0x65 };
    cv_write_token(utf8w, units, 5);
    return RESULT(STATUS_CODE_SUCCESS, 0x1A, 0x05, 0);
}

CATALYST_RESULT catcv_utf8_to_nint(CATALYST_UTF8 utf8, CATCVLIB_FORMAT format, CATALYST_NINT* value) {
    NUINT magnitude;
    BOOL negative;
    STATUS_CODE status = cv_integer_parse<NUINT>(utf8, format, (NUINT) CATALYST_NINT_MAX, cv_magnitude<NINT, NUINT>(CATALYST_NINT_MIN), TRUE, &magnitude, &negative);
    if (status == STATUS_CODE_ERROR_INVALID_ARGUMENT) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x1B, 0x01, 1);
    if (status == STATUS_CODE_ERROR_MALFORMED_INPUT) return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x1B, 0x02, 0);
    if (status == STATUS_CODE_ERROR) return RESULT(STATUS_CODE_ERROR, 0x1B, 0x03, 0);
    *value = cv_signed<NINT, NUINT>(magnitude, negative);
    return RESULT(STATUS_CODE_SUCCESS, 0x1B, 0x04, 0);
}

CATALYST_RESULT catcv_nint_to_utf8(CATALYST_NINT value, CATCVLIB_FORMAT format, CATALYST_NUINT precision, CATALYST_UTF8W utf8w, CATALYST_NUINT capacity) {
    STATUS_CODE status = cv_integer_format_value<NUINT>(cv_magnitude<NINT, NUINT>(value), (value < 0 ? TRUE : FALSE), format, precision, utf8w, capacity);
    if (status == STATUS_CODE_ERROR_INVALID_ARGUMENT) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x1C, 0x01, 1);
    if (status == STATUS_CODE_ERROR_BUFFER_OVERFLOW) return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x1C, 0x02, 0);
    return RESULT(STATUS_CODE_SUCCESS, 0x1C, 0x03, 0);
}

CATALYST_RESULT catcv_utf8_to_nuint(CATALYST_UTF8 utf8, CATCVLIB_FORMAT format, CATALYST_NUINT* value) {
    NUINT magnitude;
    BOOL negative;
    STATUS_CODE status = cv_integer_parse<NUINT>(utf8, format, (NUINT) CATALYST_NUINT_MAX, (NUINT) CATALYST_NUINT_MAX, FALSE, &magnitude, &negative);
    if (status == STATUS_CODE_ERROR_INVALID_ARGUMENT) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x1D, 0x01, 1);
    if (status == STATUS_CODE_ERROR_MALFORMED_INPUT) return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x1D, 0x02, 0);
    if (status == STATUS_CODE_ERROR) return RESULT(STATUS_CODE_ERROR, 0x1D, 0x03, 0);
    *value = (NUINT) magnitude;
    return RESULT(STATUS_CODE_SUCCESS, 0x1D, 0x04, 0);
}

CATALYST_RESULT catcv_nuint_to_utf8(CATALYST_NUINT value, CATCVLIB_FORMAT format, CATALYST_NUINT precision, CATALYST_UTF8W utf8w, CATALYST_NUINT capacity) {
    STATUS_CODE status = cv_integer_format_value<NUINT>((NUINT) value, FALSE, format, precision, utf8w, capacity);
    if (status == STATUS_CODE_ERROR_INVALID_ARGUMENT) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x1E, 0x01, 1);
    if (status == STATUS_CODE_ERROR_BUFFER_OVERFLOW) return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x1E, 0x02, 0);
    return RESULT(STATUS_CODE_SUCCESS, 0x1E, 0x03, 0);
}

CATALYST_RESULT catcv_bytes_to_hex(const CATALYST_BYTE* bytes, CATALYST_NUINT length, CATALYST_UTF8W utf8w, CATALYST_NUINT capacity) {
    if (capacity == 0 || length > (NUINT) ((capacity - (NUINT) 1) / (NUINT) 2)) return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x1F, 0x01, 0);
    while (length != 0) {
        BYTE value = *bytes++;
        *utf8w++ = cv_digit_unit((BYTE) (value >> 4), TRUE);
        *utf8w++ = cv_digit_unit((BYTE) (value & (BYTE) 0x0F), TRUE);
        --length;
    }
    *utf8w = cv_nul;
    return RESULT(STATUS_CODE_SUCCESS, 0x1F, 0x02, 0);
}

CATALYST_RESULT catcv_hex_to_bytes(CATALYST_UTF8 utf8, CATALYST_BYTE* bytes, CATALYST_NUINT capacity, CATALYST_NUINT* produced) {
    if (*utf8 == cv_nul) {
        *produced = 0;
    } else {
        NUINT count = 0;
        UTF8 cursor = utf8;
        do {
            if (cv_digit(*cursor++) >= 16) return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x20, 0x01, 0);
            if (cv_digit(*cursor) >= 16) return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x20, 0x02, 0);
            ++cursor;
            ++count;
        } while (*cursor != cv_nul);
        if (count > capacity) return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x20, 0x03, 0);
        do {
            BYTE high = cv_digit(*utf8++);
            BYTE low = cv_digit(*utf8++);
            *bytes++ = (BYTE) ((BYTE) (high << 4) | low);
        } while (utf8 != cursor);
        *produced = count;
    }
    return RESULT(STATUS_CODE_SUCCESS, 0x20, 0x04, 0);
}

CATALYST_RESULT catcv_bytes_to_base64(const CATALYST_BYTE* bytes, CATALYST_NUINT length, CATALYST_UTF8W utf8w, CATALYST_NUINT capacity) {
    NUINT groups = (NUINT) (length / (NUINT) 3);
    BYTE tail = (BYTE) (length % (NUINT) 3);
    if (tail != 0) ++groups;
    if (capacity == 0 || groups > (NUINT) ((capacity - (NUINT) 1) / (NUINT) 4)) return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x21, 0x01, 0);
    while (length >= (NUINT) 3) {
        BYTE a = *bytes++;
        BYTE b = *bytes++;
        BYTE c = *bytes++;
        *utf8w++ = cv_base64_unit((BYTE) (a >> 2));
        *utf8w++ = cv_base64_unit((BYTE) ((BYTE) ((a & (BYTE) 3) << 4) | (BYTE) (b >> 4)));
        *utf8w++ = cv_base64_unit((BYTE) ((BYTE) ((b & (BYTE) 15) << 2) | (BYTE) (c >> 6)));
        *utf8w++ = cv_base64_unit((BYTE) (c & (BYTE) 63));
        length = (NUINT) (length - (NUINT) 3);
    }
    if (tail != 0) {
        BYTE a = *bytes++;
        BYTE b = tail == 2 ? *bytes : (BYTE) 0;
        *utf8w++ = cv_base64_unit((BYTE) (a >> 2));
        *utf8w++ = cv_base64_unit((BYTE) ((BYTE) ((a & (BYTE) 3) << 4) | (BYTE) (b >> 4)));
        *utf8w++ = tail == 2 ? cv_base64_unit((BYTE) ((b & (BYTE) 15) << 2)) : cv_equals;
        *utf8w++ = cv_equals;
    }
    *utf8w = cv_nul;
    return RESULT(STATUS_CODE_SUCCESS, 0x21, 0x02, 0);
}

/* Validate all four code units and canonical unused bits before decoding any group. */
static BYTE cv_base64_group(UTF8* input, BYTE* a, BYTE* b, BYTE* c, BYTE* d) {
    UTF8 cursor = *input;
    *a = cv_base64_digit(*cursor);
    if (*a >= 64) return 0;
    ++cursor;
    *b = cv_base64_digit(*cursor);
    if (*b >= 64) return 0;
    ++cursor;
    if (*cursor == cv_equals) {
        ++cursor;
        if (*cursor != cv_equals || (*b & (BYTE) 15) != 0) return 0;
        ++cursor;
        if (*cursor != cv_nul) return 0;
        *input = cursor;
        return 1;
    }
    *c = cv_base64_digit(*cursor);
    if (*c >= 64) return 0;
    ++cursor;
    if (*cursor == cv_equals) {
        ++cursor;
        if (*cursor != cv_nul || (*c & (BYTE) 3) != 0) return 0;
        *input = cursor;
        return 2;
    }
    *d = cv_base64_digit(*cursor);
    if (*d >= 64) return 0;
    *input = cursor + 1;
    return 3;
}

CATALYST_RESULT catcv_base64_to_bytes(CATALYST_UTF8 utf8, CATALYST_BYTE* bytes, CATALYST_NUINT capacity, CATALYST_NUINT* produced) {
    if (*utf8 == cv_nul) {
        *produced = 0;
    } else {
        NUINT count = 0;
        UTF8 cursor = utf8;
        BYTE a, b, c, d;
        do {
            BYTE amount = cv_base64_group(&cursor, &a, &b, &c, &d);
            if (amount == 0) return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x22, 0x01, 0);
            count = (NUINT) (count + (NUINT) amount);
        } while (*cursor != cv_nul);
        if (count > capacity) return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x22, 0x02, 0);
        cursor = utf8;
        NUINT remaining = count;
        while (remaining >= (NUINT) 3) {
            a = cv_base64_digit(*cursor++);
            b = cv_base64_digit(*cursor++);
            c = cv_base64_digit(*cursor++);
            d = cv_base64_digit(*cursor++);
            *bytes++ = (BYTE) ((BYTE) (a << 2) | (BYTE) (b >> 4));
            *bytes++ = (BYTE) ((BYTE) ((b & (BYTE) 15) << 4) | (BYTE) (c >> 2));
            *bytes++ = (BYTE) ((BYTE) ((c & (BYTE) 3) << 6) | d);
            remaining = (NUINT) (remaining - (NUINT) 3);
        }
        if (remaining != 0) {
            a = cv_base64_digit(*cursor++);
            b = cv_base64_digit(*cursor++);
            *bytes++ = (BYTE) ((BYTE) (a << 2) | (BYTE) (b >> 4));
            if (remaining == (NUINT) 2) {
                c = cv_base64_digit(*cursor);
                *bytes++ = (BYTE) ((BYTE) ((b & (BYTE) 15) << 4) | (BYTE) (c >> 2));
            }
        }
        *produced = count;
    }
    return RESULT(STATUS_CODE_SUCCESS, 0x22, 0x03, 0);
}

#if CATALYST_SUPPORTS_SINGLE || (CATALYST_SUPPORTS_DOUBLE && TARGET_SIZEOF_VOID_P > 1)

/* Exact decimal digits are little-endian; point counts significant positions before the radix point. */
template<NUINT Capacity>
struct CV_DECIMAL {
    BYTE digits[Capacity];
    NUINT length;
    NINT point;
};

struct CV_REAL_SPEC {
    BYTE bytes;
    BYTE fraction;
    BYTE exponent;
    NUINT bias;
    NINT point_limit;
    BYTE roundtrip_digits;
};

#if CATALYST_SUPPORTS_64BIT
typedef ULONG CV_WIDE;
static const CV_WIDE cv_wide_max = CATALYST_ULONG_MAX;
#elif CATALYST_SUPPORTS_32BIT
typedef UINT CV_WIDE;
static const CV_WIDE cv_wide_max = CATALYST_UINT_MAX;
#elif CATALYST_SUPPORTS_16BIT
typedef USHORT CV_WIDE;
static const CV_WIDE cv_wide_max = CATALYST_USHORT_MAX;
#else
typedef BYTE CV_WIDE;
static const CV_WIDE cv_wide_max = CATALYST_BYTE_MAX;
#endif

struct CV_REAL_INPUT {
    CV_WIDE coefficient;
    BYTE digits;
    UTF8 first;
    UTF8 end;
    NINT point;
    BOOL negative;
    BYTE special;
};

static const BYTE cv_real_finite = 0;
static const BYTE cv_real_infinity = 1;
static const BYTE cv_real_nan = 2;

static UTF8_CODE_UNIT cv_fold(UTF8_CODE_UNIT unit) {
    if (unit >= cv_upper_a && unit <= cv_upper_z) return (UTF8_CODE_UNIT) (unit + 0x20);
    return unit;
}

static BOOL cv_folded_token(UTF8 input, const UTF8_CODE_UNIT* token, BYTE length) {
    for (BYTE i = 0; i < length; ++i) {
        if (cv_fold(*input) != token[i]) return FALSE;
        ++input;
    }
    return *input == cv_nul ? TRUE : FALSE;
}

/* Counts carry into a second limb only to retain cancellation near the addressable input limit. */
static void cv_add_count(NUINT* low, BYTE* high, NUINT addend) {
    NUINT room = (NUINT) (CATALYST_NUINT_MAX - addend);
    if (*low > room) {
        *low = (NUINT) ((*low - room) - (NUINT) 1);
        if (*high < 2) ++*high;
    } else {
        *low = (NUINT) (*low + addend);
    }
}

static void cv_exponent_digit(NUINT* low, BYTE* high, BYTE digit) {
    if (*high != 0) {
        *high = 2;
        return;
    }
    if (*low <= (NUINT) ((CATALYST_NUINT_MAX - (NUINT) digit) / (NUINT) 10)) {
        *low = (NUINT) ((NUINT) (*low * (NUINT) 10) + (NUINT) digit);
        return;
    }
    NUINT previous = *low;
    *low = (NUINT) digit;
    for (BYTE i = 0; i < 10 && *high < 2; ++i) cv_add_count(low, high, previous);
}

static NINT cv_point(NUINT before, NUINT leading, BOOL exponent_negative, NUINT exponent, BYTE high, NINT limit) {
    BOOL offset_negative = before < leading ? TRUE : FALSE;
    NUINT offset = offset_negative ? (NUINT) (leading - before) : (NUINT) (before - leading);
    NUINT magnitude;
    BOOL negative;
    if (high >= 2) return exponent_negative ? (NINT) -limit : limit;
    if (offset_negative == exponent_negative) {
        negative = exponent_negative;
        if (high != 0 || offset > (NUINT) limit || exponent > (NUINT) ((NUINT) limit - offset)) return negative ? (NINT) -limit : limit;
        magnitude = (NUINT) (offset + exponent);
    } else if (high != 0) {
        negative = exponent_negative;
        if (exponent >= offset) return negative ? (NINT) -limit : limit;
        magnitude = (NUINT) ((NUINT) (CATALYST_NUINT_MAX - offset) + exponent + (NUINT) 1);
    } else if (exponent >= offset) {
        magnitude = (NUINT) (exponent - offset);
        negative = exponent_negative;
    } else {
        magnitude = (NUINT) (offset - exponent);
        negative = offset_negative;
    }
    if (magnitude > (NUINT) limit) magnitude = (NUINT) limit;
    return negative ? (NINT) -(NINT) magnitude : (NINT) magnitude;
}

static STATUS_CODE cv_read_real(UTF8 input, NINT limit, CV_REAL_INPUT* value) {
    value->negative = *input == cv_minus ? TRUE : FALSE;
    if (*input == cv_plus || *input == cv_minus) ++input;
    const UTF8_CODE_UNIT infinity[] = { 0x69, 0x6E, 0x66, 0x69, 0x6E, 0x69, 0x74, 0x79 };
    const UTF8_CODE_UNIT nan[] = { 0x6E, 0x61, 0x6E };
    value->special = cv_real_finite;
    if (cv_fold(*input) == infinity[0] && cv_folded_token(input, infinity, 8)) {
        value->special = cv_real_infinity;
        return STATUS_CODE_SUCCESS;
    }
    if (cv_fold(*input) == nan[0] && cv_folded_token(input, nan, 3)) {
        value->special = cv_real_nan;
        return STATUS_CODE_SUCCESS;
    }
    BOOL dot = FALSE;
    BOOL any = FALSE;
    NUINT before = 0;
    NUINT leading = 0;
    value->first = 0;
    CV_WIDE coefficient = 0;
    BYTE digits = 0;
    const CV_WIDE limit10 = (CV_WIDE) (cv_wide_max / (CV_WIDE) 10);
    for (;;) {
        BYTE digit = cv_decimal_digit(*input);
        if (digit < 10) {
            any = TRUE;
            if (!dot) ++before;
            if (value->first == 0) {
                if (digit == 0) ++leading;
                else value->first = input;
            }
            if (value->first != 0) {
                if (coefficient < limit10 || (coefficient == limit10 && digit <= (BYTE) (cv_wide_max % (CV_WIDE) 10))) {
                    coefficient = (CV_WIDE) (coefficient * (CV_WIDE) 10 + (CV_WIDE) digit);
                    ++digits;
                } else if (digit != 0) {
                    coefficient = cv_wide_max;
                    digits = (BYTE) 0xFF;
                }
            }
        } else if (*input == cv_dot && !dot) {
            dot = TRUE;
        } else {
            break;
        }
        ++input;
    }
    if (!any || (*input != cv_nul && *input != cv_lower_e && *input != cv_upper_e)) return STATUS_CODE_ERROR_MALFORMED_INPUT;
    value->end = input;
    value->coefficient = coefficient;
    value->digits = digits;
    if (*input == cv_nul && leading == 0 && before <= (NUINT) limit) {
        value->point = (NINT) before;
        return STATUS_CODE_SUCCESS;
    }
    NUINT exponent = 0;
    BYTE high = 0;
    BOOL negative = FALSE;
    if (*input != cv_nul) {
        ++input;
        negative = *input == cv_minus ? TRUE : FALSE;
        if (*input == cv_minus || *input == cv_plus) ++input;
        if (*input == cv_nul) return STATUS_CODE_ERROR_MALFORMED_INPUT;
        while (*input != cv_nul) {
            BYTE digit = cv_decimal_digit(*input++);
            if (digit >= 10) return STATUS_CODE_ERROR_MALFORMED_INPUT;
            cv_exponent_digit(&exponent, &high, digit);
        }
    }
    value->point = cv_point(before, leading, negative, exponent, high, limit);
    return STATUS_CODE_SUCCESS;
}

/* Logical IEEE 754 bits are held in little-endian order independently of native storage. */
static BYTE cv_bit(const BYTE* bits, BYTE index) {
    return (BYTE) ((bits[index / (BYTE) 8] >> (BYTE) (index % (BYTE) 8)) & (BYTE) 1);
}

static void cv_set_bit(BYTE* bits, BYTE index, BYTE value) {
    BYTE offset = (BYTE) (index % (BYTE) 8);
    BYTE mask = (BYTE) ((BYTE) 1 << offset);
    BYTE position = (BYTE) (index / (BYTE) 8);
    if (value != 0) bits[position] = (BYTE) (bits[position] | mask);
    else bits[position] = (BYTE) (bits[position] & (BYTE) (mask ^ (BYTE) 0xFF));
}

static NUINT cv_exponent(const BYTE* bits, const CV_REAL_SPEC* spec) {
#if TARGET_SIZEOF_VOID_P > 1
    BYTE offset = (BYTE) (spec->fraction % (BYTE) 8);
    return (NUINT) (((NUINT) (bits[spec->bytes - 1] & (BYTE) 0x7F) << (BYTE) (8 - offset)) | (NUINT) (bits[spec->bytes - 2] >> offset));
#else
    NUINT value = 0;
    BYTE index = spec->exponent;
    while (index != 0) {
        --index;
        value = (NUINT) ((NUINT) (value << 1) | (NUINT) cv_bit(bits, (BYTE) (spec->fraction + index)));
    }
    return value;
#endif
}

static NUINT cv_max_exponent(const CV_REAL_SPEC* spec) {
#if TARGET_SIZEOF_VOID_P > 1
    return (NUINT) (((NUINT) 1 << spec->exponent) - (NUINT) 1);
#else
    (void) spec;
    return (NUINT) 0xFF;
#endif
}

static BOOL cv_fraction_nonzero(const BYTE* bits, const CV_REAL_SPEC* spec) {
    BYTE whole = (BYTE) (spec->fraction / (BYTE) 8);
    for (BYTE i = 0; i < whole; ++i) if (bits[i] != 0) return TRUE;
    BYTE mask = (BYTE) (((BYTE) 1 << (BYTE) (spec->fraction % (BYTE) 8)) - (BYTE) 1);
    return (bits[whole] & mask) != 0 ? TRUE : FALSE;
}

static void cv_increment_bits(BYTE* bits, BYTE count) {
    for (BYTE i = 0; i < count; ++i) {
        if (bits[i] != 0xFF) {
            ++bits[i];
            return;
        }
        bits[i] = 0;
    }
}

static void cv_decrement_bits(BYTE* bits, BYTE count) {
    for (BYTE i = 0; i < count; ++i) {
        if (bits[i] != 0) {
            --bits[i];
            return;
        }
        bits[i] = 0xFF;
    }
}

/* Distinct reference bytes identify a byte permutation without assuming integer or float endianness. */
template<typename T>
static BOOL cv_layout(T reference, const BYTE* logical, BYTE count, BYTE* positions) {
    BYTE native[8];
    catmm_copy(native, &reference, (NUINT) count);
    for (BYTE i = 0; i < count; ++i) {
        if (native[i] == logical[i]) {
            positions[i] = i;
            continue;
        }
        BYTE position = 0;
        while (position < count && native[position] != logical[i]) ++position;
        if (position == count) return FALSE;
        positions[i] = position;
    }
    return TRUE;
}

template<typename T>
static void cv_load_bits(T value, const BYTE* positions, BYTE count, BYTE* bits) {
    BYTE native[8];
    catmm_copy(native, &value, (NUINT) count);
    for (BYTE i = 0; i < count; ++i) bits[i] = native[positions[i]];
}

template<typename T>
static void cv_store_bits(const BYTE* bits, const BYTE* positions, BYTE count, T* value) {
    BYTE native[8];
    for (BYTE i = 0; i < count; ++i) native[positions[i]] = bits[i];
    catmm_copy(value, native, (NUINT) count);
}

/* The largest multiplier is 25, so every product and carry fits one BYTE. */
template<NUINT Capacity>
static void cv_decimal_multiply(CV_DECIMAL<Capacity>* decimal, BYTE multiplier, BYTE carry) {
    for (NUINT i = 0; i < decimal->length; ++i) {
        BYTE product = (BYTE) ((BYTE) (decimal->digits[i] * multiplier) + carry);
        decimal->digits[i] = (BYTE) (product % (BYTE) 10);
        carry = (BYTE) (product / (BYTE) 10);
    }
    while (carry != 0) {
        decimal->digits[decimal->length++] = (BYTE) (carry % (BYTE) 10);
        carry = (BYTE) (carry / (BYTE) 10);
    }
}

template<NUINT Capacity>
static void cv_decimal_trim(CV_DECIMAL<Capacity>* decimal) {
    NUINT skip = 0;
    while (skip < (NUINT) (decimal->length - (NUINT) 1) && decimal->digits[skip] == 0) ++skip;
    if (skip != 0) {
        decimal->length = (NUINT) (decimal->length - skip);
        for (NUINT i = 0; i < decimal->length; ++i) decimal->digits[i] = decimal->digits[(NUINT) (i + skip)];
    }
}

#if (CATALYST_SUPPORTS_64BIT || CATALYST_SUPPORTS_32BIT) && TARGET_SIZEOF_VOID_P > 1
#if CATALYST_SUPPORTS_64BIT
static const BYTE cv_binary_limb_bits = 32;
static const BYTE cv_decimal_chunk_digits = 9;
static const CV_WIDE cv_decimal_base = (CV_WIDE) 1000000000;
static const BYTE cv_power2_step = 32;
static const BYTE cv_power5_step = 13;
static const CV_WIDE cv_power5_factor = (CV_WIDE) 1220703125;
#else
static const BYTE cv_binary_limb_bits = 16;
static const BYTE cv_decimal_chunk_digits = 4;
static const CV_WIDE cv_decimal_base = (CV_WIDE) 10000;
static const BYTE cv_power2_step = 18;
static const BYTE cv_power5_step = 8;
static const CV_WIDE cv_power5_factor = (CV_WIDE) 390625;
#endif
static const CV_WIDE cv_binary_base = (CV_WIDE) ((CV_WIDE) 1 << cv_binary_limb_bits);
static const CV_WIDE cv_binary_mask = (CV_WIDE) (cv_binary_base - (CV_WIDE) 1);

static CV_WIDE cv_significand(const BYTE* bits, const CV_REAL_SPEC* spec, NUINT exponent) {
    CV_WIDE significand = 0;
    BYTE i = spec->bytes;
    while (i != 0) {
        --i;
        significand = (CV_WIDE) ((significand << 8) | (CV_WIDE) bits[i]);
    }
    CV_WIDE implicit = (CV_WIDE) ((CV_WIDE) 1 << spec->fraction);
    return (CV_WIDE) ((significand & (CV_WIDE) (implicit - (CV_WIDE) 1)) | (exponent != 0 ? implicit : (CV_WIDE) 0));
}

/* The decimal radix and each multiplier bound the intermediate product to CV_WIDE. */
static void cv_chunk_multiply(CV_WIDE* chunks, NUINT* length, CV_WIDE multiplier, CV_WIDE carry) {
    for (NUINT i = 0; i < *length; ++i) {
        CV_WIDE product = (CV_WIDE) (chunks[i] * multiplier + carry);
        chunks[i] = (CV_WIDE) (product % cv_decimal_base);
        carry = (CV_WIDE) (product / cv_decimal_base);
    }
    while (carry != 0) {
        chunks[(*length)++] = (CV_WIDE) (carry % cv_decimal_base);
        carry = (CV_WIDE) (carry / cv_decimal_base);
    }
}

#endif

/* A midpoint above x is (2m + 1) times 2 to the power e-1, including the overflow boundary. */
template<NUINT Capacity>
static void cv_exact_decimal(const BYTE* bits, const CV_REAL_SPEC* spec, BOOL midpoint, CV_DECIMAL<Capacity>* decimal) {
    NUINT exponent = cv_exponent(bits, spec);
#if (CATALYST_SUPPORTS_64BIT || CATALYST_SUPPORTS_32BIT) && TARGET_SIZEOF_VOID_P > 1
    CV_WIDE chunks[(Capacity + cv_decimal_chunk_digits - 1) / cv_decimal_chunk_digits];
    NUINT length = 0;
    NUINT bias = (NUINT) (spec->bias + (NUINT) spec->fraction + (midpoint ? (NUINT) 1 : (NUINT) 0));
    if (spec->bytes <= sizeof(CV_WIDE)) {
        CV_WIDE significand = cv_significand(bits, spec, exponent);
        if (midpoint) significand = (CV_WIDE) ((significand << 1) | (CV_WIDE) 1);
        if (exponent == 0) exponent = 1;
        if (significand != 0) {
            while (exponent < bias && (NUINT) (bias - exponent) >= (NUINT) 8 && (significand & (CV_WIDE) 0xFF) == 0) {
                significand = (CV_WIDE) (significand >> 8);
                exponent = (NUINT) (exponent + (NUINT) 8);
            }
            while (exponent < bias && (significand & (CV_WIDE) 1) == 0) {
                significand = (CV_WIDE) (significand >> 1);
                ++exponent;
            }
        }
        do {
            chunks[length++] = (CV_WIDE) (significand % cv_decimal_base);
            significand = (CV_WIDE) (significand / cv_decimal_base);
        } while (significand != 0);
    } else {
        length = 1;
        chunks[0] = exponent != 0 ? (CV_WIDE) 1 : (CV_WIDE) 0;
        BYTE bit = spec->fraction;
        while (bit != 0) {
            --bit;
            cv_chunk_multiply(chunks, &length, (CV_WIDE) 2, (CV_WIDE) cv_bit(bits, bit));
        }
        if (midpoint) cv_chunk_multiply(chunks, &length, (CV_WIDE) 2, (CV_WIDE) 1);
        if (exponent == 0) exponent = 1;
    }
    if (length == 1 && chunks[0] == 0) {
        decimal->length = 1;
        decimal->digits[0] = 0;
        decimal->point = 1;
        return;
    }
    NUINT scale = 0;
    if (exponent >= bias) {
        NUINT shift = (NUINT) (exponent - bias);
        while (shift >= (NUINT) cv_power2_step) {
            cv_chunk_multiply(chunks, &length, (CV_WIDE) ((CV_WIDE) 1 << cv_power2_step), 0);
            shift = (NUINT) (shift - (NUINT) cv_power2_step);
        }
        if (shift != 0) cv_chunk_multiply(chunks, &length, (CV_WIDE) ((CV_WIDE) 1 << shift), 0);
    } else {
        scale = (NUINT) (bias - exponent);
        NUINT shift = scale;
        while (shift >= (NUINT) cv_power5_step) {
            cv_chunk_multiply(chunks, &length, cv_power5_factor, 0);
            shift = (NUINT) (shift - (NUINT) cv_power5_step);
        }
        CV_WIDE factor = 1;
        while (shift != 0) {
            factor = (CV_WIDE) (factor * (CV_WIDE) 5);
            --shift;
        }
        if (factor != 1) cv_chunk_multiply(chunks, &length, factor, 0);
    }
    decimal->length = 0;
    for (NUINT i = 0; i < length; ++i) {
        CV_WIDE value = chunks[i];
        BYTE digits = cv_decimal_chunk_digits;
        do {
            decimal->digits[decimal->length++] = (BYTE) (value % (CV_WIDE) 10);
            value = (CV_WIDE) (value / (CV_WIDE) 10);
            --digits;
        } while ((NUINT) (i + (NUINT) 1) < length ? digits != 0 : value != 0);
    }
#else
    decimal->length = 1;
    decimal->digits[0] = exponent != 0 ? (BYTE) 1 : (BYTE) 0;
    BYTE bit = spec->fraction;
    while (bit != 0) {
        --bit;
        cv_decimal_multiply(decimal, 2, cv_bit(bits, bit));
    }
    if (midpoint) cv_decimal_multiply(decimal, 2, 1);
    if (decimal->length == 1 && decimal->digits[0] == 0) {
        decimal->point = 1;
        return;
    }
    NUINT bias = (NUINT) (spec->bias + (NUINT) spec->fraction);
    if (midpoint) ++bias;
    if (exponent == 0) exponent = 1;
    NUINT scale = 0;
    if (exponent >= bias) {
        NUINT shift = (NUINT) (exponent - bias);
        while (shift >= (NUINT) 4) {
            cv_decimal_multiply(decimal, 16, 0);
            shift = (NUINT) (shift - (NUINT) 4);
        }
        while (shift != 0) {
            cv_decimal_multiply(decimal, 2, 0);
            --shift;
        }
    } else {
        scale = (NUINT) (bias - exponent);
        NUINT shift = scale;
        while (shift >= (NUINT) 2) {
            cv_decimal_multiply(decimal, 25, 0);
            shift = (NUINT) (shift - (NUINT) 2);
        }
        if (shift != 0) cv_decimal_multiply(decimal, 5, 0);
    }
#endif
    decimal->point = decimal->length >= scale ? (NINT) (decimal->length - scale) : (NINT) -(NINT) (scale - decimal->length);
    cv_decimal_trim(decimal);
}

template<NUINT Capacity>
static SBYTE cv_compare_input(const CV_REAL_INPUT* input, const CV_DECIMAL<Capacity>* decimal) {
    if (decimal->length == 1 && decimal->digits[0] == 0) return input->first == 0 ? (SBYTE) 0 : (SBYTE) 1;
    if (input->first == 0) return -1;
    if (input->point != decimal->point) return input->point < decimal->point ? (SBYTE) -1 : (SBYTE) 1;
    UTF8 cursor = input->first;
    NUINT i = decimal->length;
    while (i != 0) {
        while (cursor != input->end && *cursor == cv_dot) ++cursor;
        BYTE a = cursor == input->end ? (BYTE) 0 : cv_decimal_digit(*cursor++);
        BYTE b = decimal->digits[--i];
        if (a != b) return a < b ? (SBYTE) -1 : (SBYTE) 1;
    }
    while (cursor != input->end) {
        if (*cursor != cv_zero && *cursor != cv_dot) return 1;
        ++cursor;
    }
    return 0;
}

/* Convert a bounded exact rational by binary long division, without intermediate floating-point rounding. */
template<typename U>
static void cv_rational_bits(U numerator, U denominator, const CV_REAL_SPEC* spec, U maximum, BYTE* bits) {
    NINT exponent = 0;
    U remainder;
    if (numerator >= denominator) {
        while ((U) (numerator / (U) 2) >= denominator) {
            denominator = (U) (denominator + denominator);
            ++exponent;
        }
        remainder = (U) (numerator - denominator);
    } else {
        while (numerator < (U) (denominator - numerator)) {
            numerator = (U) (numerator + numerator);
            --exponent;
        }
        --exponent;
        remainder = (U) (numerator - (U) (denominator - numerator));
    }
    NUINT biased = exponent < 0 ? (NUINT) (spec->bias - (NUINT) -exponent) : (NUINT) (spec->bias + (NUINT) exponent);
    if (spec->bytes <= sizeof(U)) {
        U packed = (U) ((U) biased << spec->fraction);
        BYTE bit = spec->fraction;
        while (bit != 0 && remainder != (U) 0) {
            BYTE chunk = bit;
            if (remainder > (U) (maximum >> chunk)) chunk = bit > (BYTE) 8 ? (BYTE) 8 : bit;
            if (chunk > 1 && remainder <= (U) (maximum >> chunk)) {
                U scaled = (U) (remainder << chunk);
                bit = (BYTE) (bit - chunk);
                packed = (U) (packed | (U) ((U) (scaled / denominator) << bit));
                remainder = (U) (scaled % denominator);
            } else {
                --bit;
                U complement = (U) (denominator - remainder);
                if (remainder >= complement) {
                    packed = (U) (packed | (U) ((U) 1 << bit));
                    remainder = (U) (remainder - complement);
                } else {
                    remainder = (U) (remainder + remainder);
                }
            }
        }
        U complement = (U) (denominator - remainder);
        if (remainder > complement || (remainder == complement && (packed & (U) 1) != 0)) ++packed;
        for (BYTE i = 0; i < spec->bytes; ++i) {
            bits[i] = (BYTE) (packed & (U) 0xFF);
            packed = (U) (packed >> 8);
        }
        return;
    }
    for (BYTE i = 0; i < spec->exponent; ++i) {
        cv_set_bit(bits, (BYTE) (spec->fraction + i), (BYTE) (biased & (NUINT) 1));
        biased = (NUINT) (biased >> 1);
    }
    BYTE bit = spec->fraction;
    while (bit != 0 && remainder != (U) 0) {
        --bit;
        U complement = (U) (denominator - remainder);
        if (remainder >= complement) {
            cv_set_bit(bits, bit, 1);
            remainder = (U) (remainder - complement);
        } else {
            remainder = (U) (remainder + remainder);
        }
    }
    U complement = (U) (denominator - remainder);
    if (remainder > complement || (remainder == complement && (bits[0] & (BYTE) 1) != 0)) cv_increment_bits(bits, spec->bytes);
}

template<typename U>
static BOOL cv_scaled_real(U numerator, NUINT significant, NINT point, const CV_REAL_SPEC* spec, U maximum, BYTE* bits) {
    U denominator = 1;
    U limit = (U) (maximum / (U) 10);
    NUINT power;
    U* scaled;
    if (point >= 0 && (NUINT) point >= significant) {
        power = (NUINT) ((NUINT) point - significant);
        scaled = &numerator;
    } else {
        power = point < 0 ? (NUINT) (significant + (NUINT) -point) : (NUINT) (significant - (NUINT) point);
        scaled = &denominator;
    }
    while (power != 0) {
        if (*scaled > limit) return FALSE;
        *scaled = (U) (*scaled * (U) 10);
        --power;
    }
    cv_rational_bits(numerator, denominator, spec, maximum, bits);
    return TRUE;
}


#if CATALYST_SUPPORTS_64BIT && TARGET_SIZEOF_VOID_P > 1
/* Bound the value in subnormal units using the two fixed-point neighbors of the decimal scale. */
static BOOL cv_small_subnormal(const CV_REAL_INPUT* input, const CV_REAL_SPEC* spec, BYTE* bits) {
    static const ULONG powers[] = { 1, 10, 100, 1000, 10000, 100000, 1000000, 10000000, 100000000, 1000000000 };
    NINT shift = (NINT) (input->point - (NINT) input->digits + (spec->bytes == 4 ? (NINT) 45 : (NINT) 324));
    if (shift < -9 || shift > 9 || input->coefficient > (ULONG) 0xFFFFFFFFUL) return FALSE;
    ULONG coefficient = input->coefficient;
    ULONG divisor = 1;
    if (shift > 0) {
        coefficient = (ULONG) (coefficient * powers[shift]);
        if (coefficient > (ULONG) 0xFFFFFFFFUL) return FALSE;
    } else if (shift < 0) {
        divisor = powers[-shift];
    }
    /* floor(2^(149+32) / 10^45) and floor(2^(1074+32) / 10^324). */
    ULONG factor = spec->bytes == 4 ? (ULONG) 3064991081UL : (ULONG) 869311058UL;
    ULONG lower = (ULONG) (coefficient * factor + (divisor << 31));
    ULONG upper = (ULONG) (lower + coefficient);
    ULONG rounded = (ULONG) (lower >> 32);
    ULONG ceiling = (ULONG) (upper >> 32);
    if (divisor != 1) {
        rounded = (ULONG) (rounded / divisor);
        ceiling = (ULONG) (ceiling / divisor);
    }
    if (rounded != ceiling || rounded == 0 || (spec->bytes == 4 && rounded >= ((ULONG) 1 << 23))) return FALSE;
    for (BYTE i = 0; i < 4; ++i) {
        bits[i] = (BYTE) (rounded & (ULONG) 0xFF);
        rounded = (ULONG) (rounded >> 8);
    }
    return TRUE;
}
#endif

static BOOL cv_bounded_real(const CV_REAL_INPUT* input, const CV_REAL_SPEC* spec, BYTE* bits) {
    if (input->digits == (BYTE) 0xFF) return FALSE;
#if CATALYST_SUPPORTS_64BIT && TARGET_SIZEOF_VOID_P > 1
    if (input->point < (spec->bytes == 4 ? (NINT) -37 : (NINT) -307)) return cv_small_subnormal(input, spec, bits);
#endif
    return cv_scaled_real(input->coefficient, input->digits, input->point, spec, cv_wide_max, bits);
}

#if (CATALYST_SUPPORTS_64BIT || CATALYST_SUPPORTS_32BIT) && TARGET_SIZEOF_VOID_P > 1

/* Half-width binary limbs leave room for multiplication and carry in the same Catalyst type. */
template<NUINT Capacity>
struct CV_BINARY {
    CV_WIDE limbs[Capacity];
    NUINT length;
};

template<NUINT Capacity>
static void cv_binary_multiply(CV_BINARY<Capacity>* value, CV_WIDE multiplier, CV_WIDE carry) {
    for (NUINT i = 0; i < value->length; ++i) {
        CV_WIDE product = (CV_WIDE) (value->limbs[i] * multiplier + carry);
        value->limbs[i] = (CV_WIDE) (product & cv_binary_mask);
        carry = (CV_WIDE) (product >> cv_binary_limb_bits);
    }
    if (carry != 0) value->limbs[value->length++] = carry;
}

template<NUINT Capacity>
static SBYTE cv_binary_compare(const CV_BINARY<Capacity>* a, const CV_BINARY<Capacity>* b) {
    if (a->length != b->length) return a->length < b->length ? (SBYTE) -1 : (SBYTE) 1;
    NUINT i = a->length;
    while (i != 0) {
        --i;
        if (a->limbs[i] != b->limbs[i]) return a->limbs[i] < b->limbs[i] ? (SBYTE) -1 : (SBYTE) 1;
    }
    return 0;
}

template<NUINT Capacity>
static void cv_binary_trim(CV_BINARY<Capacity>* value) {
    while (value->length > (NUINT) 1 && value->limbs[(NUINT) (value->length - (NUINT) 1)] == 0) --value->length;
}

template<NUINT Capacity>
static void cv_binary_subtract(CV_BINARY<Capacity>* a, const CV_BINARY<Capacity>* b) {
    CV_WIDE borrow = 0;
    for (NUINT i = 0; i < a->length; ++i) {
        CV_WIDE subtrahend = (CV_WIDE) ((i < b->length ? b->limbs[i] : (CV_WIDE) 0) + borrow);
        CV_WIDE limb = a->limbs[i];
        borrow = limb < subtrahend ? (CV_WIDE) 1 : (CV_WIDE) 0;
        a->limbs[i] = (CV_WIDE) ((limb + (borrow != 0 ? cv_binary_base : (CV_WIDE) 0)) - subtrahend);
    }
    cv_binary_trim(a);
}

template<NUINT Capacity>
static void cv_binary_half(CV_BINARY<Capacity>* value) {
    CV_WIDE carry = 0;
    NUINT i = value->length;
    while (i != 0) {
        --i;
        CV_WIDE limb = value->limbs[i];
        value->limbs[i] = (CV_WIDE) ((limb >> 1) | (carry << (cv_binary_limb_bits - 1)));
        carry = (CV_WIDE) (limb & (CV_WIDE) 1);
    }
    cv_binary_trim(value);
}

template<NUINT Capacity>
static NUINT cv_binary_width(const CV_BINARY<Capacity>* value) {
    NUINT width = (NUINT) ((value->length - (NUINT) 1) * (NUINT) cv_binary_limb_bits);
    CV_WIDE top = value->limbs[(NUINT) (value->length - (NUINT) 1)];
    while (top != 0) {
        top = (CV_WIDE) (top >> 1);
        ++width;
    }
    return width;
}

template<NUINT Capacity>
static void cv_binary_shift(CV_BINARY<Capacity>* value, NUINT shift) {
    NUINT whole = (NUINT) (shift / (NUINT) cv_binary_limb_bits);
    BYTE partial = (BYTE) (shift % (NUINT) cv_binary_limb_bits);
    if (whole != 0) {
        NUINT i = value->length;
        while (i != 0) {
            --i;
            value->limbs[(NUINT) (i + whole)] = value->limbs[i];
        }
        for (NUINT j = 0; j < whole; ++j) value->limbs[j] = 0;
        value->length = (NUINT) (value->length + whole);
    }
    if (partial != 0) cv_binary_multiply(value, (CV_WIDE) ((CV_WIDE) 1 << partial), 0);
}

template<NUINT Capacity>
static void cv_binary_scale(CV_BINARY<Capacity>* value, NUINT power) {
#if CATALYST_SUPPORTS_64BIT
    const BYTE step = 13;
    const CV_WIDE multiplier = (CV_WIDE) 1220703125;
#else
    const BYTE step = 6;
    const CV_WIDE multiplier = (CV_WIDE) 15625;
#endif
    while (power >= (NUINT) step) {
        cv_binary_multiply(value, multiplier, 0);
        power = (NUINT) (power - (NUINT) step);
    }
    CV_WIDE factor = 1;
    while (power != 0) {
        factor = (CV_WIDE) (factor * (CV_WIDE) 5);
        --power;
    }
    if (factor != 1) cv_binary_multiply(value, factor, 0);
}

/* Every finite rounding midpoint fits DecimalCapacity significant decimal digits.
 * A discarded nonzero tail therefore changes a midpoint tie, but cannot cross a distinct midpoint.
 * Four binary bits per decimal digit bound either rational operand; normalization needs one extra bit.
 */
template<NUINT DecimalCapacity>
static void cv_direct_real(const CV_REAL_INPUT* input, const CV_REAL_SPEC* spec, BYTE* bits) {
    const NUINT limb_capacity = (NUINT) ((DecimalCapacity == (NUINT) 114 ? 856 : 4680) / cv_binary_limb_bits + 2);
    CV_BINARY<limb_capacity> numerator;
    CV_BINARY<limb_capacity> denominator;
    numerator.length = 1;
    numerator.limbs[0] = 0;
    denominator.length = 1;
    denominator.limbs[0] = 1;
    NUINT count = 0;
    NUINT significant = 0;
    BOOL sticky = FALSE;
    UTF8 last = input->first;
    for (UTF8 cursor = input->first; cursor != input->end; ++cursor) {
        if (*cursor == cv_dot) continue;
        if (count < DecimalCapacity) {
            ++count;
            if (*cursor != cv_zero) {
                significant = count;
                last = cursor;
            }
        } else if (*cursor != cv_zero) {
            sticky = TRUE;
        }
    }
    UTF8 cursor = input->first;
    for (;;) {
        if (*cursor != cv_dot) cv_binary_multiply(&numerator, (CV_WIDE) 10, (CV_WIDE) cv_decimal_digit(*cursor));
        if (cursor == last) break;
        ++cursor;
    }
    NINT power = (NINT) (input->point - (NINT) significant);
    if (power >= 0) cv_binary_scale(&numerator, (NUINT) power);
    else cv_binary_scale(&denominator, (NUINT) -power);
    NUINT numerator_width = cv_binary_width(&numerator);
    NUINT denominator_width = cv_binary_width(&denominator);
    NINT exponent;
    if (cv_binary_compare(&numerator, &denominator) >= 0) {
        NUINT shift = (NUINT) (numerator_width - denominator_width);
        cv_binary_shift(&denominator, shift);
        exponent = (NINT) shift;
        if (cv_binary_compare(&numerator, &denominator) < 0) {
            cv_binary_half(&denominator);
            --exponent;
        }
    } else {
        NUINT shift = (NUINT) (denominator_width - numerator_width);
        cv_binary_shift(&numerator, shift);
        exponent = (NINT) -(NINT) shift;
        if (cv_binary_compare(&numerator, &denominator) < 0) {
            cv_binary_multiply(&numerator, (CV_WIDE) 2, 0);
            --exponent;
        }
    }
    cv_binary_subtract(&numerator, &denominator);
    exponent = (NINT) (exponent + power);
    if (exponent > (NINT) spec->bias) {
        for (BYTE i = 0; i < spec->exponent; ++i) cv_set_bit(bits, (BYTE) (spec->fraction + i), 1);
        return;
    }
    NINT minimum = (NINT) ((NINT) 1 - (NINT) spec->bias);
    BYTE bit = spec->fraction;
    if (exponent >= minimum) {
        NUINT biased = (NUINT) (exponent + (NINT) spec->bias);
        for (BYTE i = 0; i < spec->exponent; ++i) {
            cv_set_bit(bits, (BYTE) (spec->fraction + i), (BYTE) (biased & (NUINT) 1));
            biased = (NUINT) (biased >> 1);
        }
    } else {
        NINT shift = (NINT) (minimum - exponent);
        if (shift > (NINT) ((NINT) spec->fraction + (NINT) 1)) return;
        if (shift == (NINT) ((NINT) spec->fraction + (NINT) 1)) {
            if (numerator.length != (NUINT) 1 || numerator.limbs[0] != 0 || sticky) cv_set_bit(bits, 0, 1);
            return;
        }
        bit = (BYTE) (spec->fraction - (BYTE) shift);
        cv_set_bit(bits, bit, 1);
    }
    while (bit != 0) {
        --bit;
        cv_binary_multiply(&numerator, (CV_WIDE) 2, 0);
        if (cv_binary_compare(&numerator, &denominator) >= 0) {
            cv_binary_subtract(&numerator, &denominator);
            cv_set_bit(bits, bit, 1);
        }
    }
    cv_binary_multiply(&numerator, (CV_WIDE) 2, 0);
    SBYTE midpoint = cv_binary_compare(&numerator, &denominator);
    if (midpoint > 0 || (midpoint == 0 && (sticky || (bits[0] & (BYTE) 1) != 0))) cv_increment_bits(bits, spec->bytes);
}

#endif

/* Select the exact nearest finite encoding, with midpoint ties rounded to even. */
template<NUINT Capacity>
static STATUS_CODE cv_parse_real_bits(UTF8 utf8, const CV_REAL_SPEC* spec, BYTE* bits) {
    CV_REAL_INPUT input;
    STATUS_CODE status = cv_read_real(utf8, spec->point_limit, &input);
    if (status != STATUS_CODE_SUCCESS) return status;
    for (BYTE i = 0; i < spec->bytes; ++i) bits[i] = 0;
    BYTE sign = (BYTE) (spec->fraction + spec->exponent);
    if (input.special != cv_real_finite) {
        for (BYTE i = spec->fraction; i < sign; ++i) cv_set_bit(bits, i, 1);
        if (input.special == cv_real_nan) cv_set_bit(bits, (BYTE) (spec->fraction - 1), 1);
    } else if (input.first != 0 && !cv_bounded_real(&input, spec, bits)) {
        NUINT maximum = cv_max_exponent(spec);
#if (CATALYST_SUPPORTS_64BIT || CATALYST_SUPPORTS_32BIT) && TARGET_SIZEOF_VOID_P > 1
        cv_direct_real<Capacity>(&input, spec, bits);
#else
        CV_DECIMAL<Capacity> decimal;
        BYTE bit = sign;
        while (bit != 0) {
            --bit;
            cv_set_bit(bits, bit, 1);
            if (cv_exponent(bits, spec) == maximum) {
                cv_set_bit(bits, bit, 0);
                continue;
            }
            cv_exact_decimal(bits, spec, FALSE, &decimal);
            if (cv_compare_input(&input, &decimal) < 0) cv_set_bit(bits, bit, 0);
        }
        cv_exact_decimal(bits, spec, TRUE, &decimal);
        SBYTE midpoint = cv_compare_input(&input, &decimal);
        if (midpoint > 0 || (midpoint == 0 && (bits[0] & (BYTE) 1) != 0)) cv_increment_bits(bits, spec->bytes);
#endif
        NUINT exponent = cv_exponent(bits, spec);
        if (exponent == maximum || (exponent == 0 && !cv_fraction_nonzero(bits, spec))) return STATUS_CODE_ERROR;
    }
    if (input.negative) cv_set_bit(bits, sign, 1);
    return STATUS_CODE_SUCCESS;
}

/* Round decimal digits to nearest, with even retained digits winning midpoint ties. */
template<NUINT Capacity>
static BOOL cv_round_up(const CV_DECIMAL<Capacity>* decimal, NUINT keep) {
    if (keep >= decimal->length) return FALSE;
    NUINT discarded = (NUINT) (decimal->length - keep);
    BYTE first = decimal->digits[(NUINT) (discarded - (NUINT) 1)];
    if (first != 5) return first > 5 ? TRUE : FALSE;
    for (NUINT i = 0; i < (NUINT) (discarded - (NUINT) 1); ++i) if (decimal->digits[i] != 0) return TRUE;
    return keep != 0 && (decimal->digits[discarded] & (BYTE) 1) != 0 ? TRUE : FALSE;
}

template<NUINT Capacity>
static void cv_decimal_increment(CV_DECIMAL<Capacity>* decimal) {
    NUINT i = 0;
    while (i < decimal->length && decimal->digits[i] == 9) decimal->digits[i++] = 0;
    if (i == decimal->length) {
        decimal->digits[decimal->length++] = 1;
        ++decimal->point;
    } else {
        ++decimal->digits[i];
    }
}

template<NUINT Capacity>
static void cv_round_decimal(CV_DECIMAL<Capacity>* decimal, NUINT keep) {
    if (keep >= decimal->length) return;
    BOOL up = cv_round_up(decimal, keep);
    if (keep == 0) {
        decimal->length = 1;
        decimal->digits[0] = up ? (BYTE) 1 : (BYTE) 0;
        decimal->point = up ? (NINT) (decimal->point + (NINT) 1) : (NINT) 1;
        return;
    }
    NUINT offset = (NUINT) (decimal->length - keep);
    for (NUINT i = 0; i < keep; ++i) decimal->digits[i] = decimal->digits[(NUINT) (offset + i)];
    decimal->length = keep;
    if (up) cv_decimal_increment(decimal);
    cv_decimal_trim(decimal);
}

struct CV_DECIMAL_BOUND {
    BYTE digits[17];
    BYTE length;
    NINT point;
    BOOL sticky;
};

template<NUINT Capacity>
static void cv_bound(const CV_DECIMAL<Capacity>* decimal, CV_DECIMAL_BOUND* bound) {
    bound->point = decimal->point;
    bound->length = decimal->length > (NUINT) 17 ? (BYTE) 17 : (BYTE) decimal->length;
    bound->sticky = FALSE;
    NUINT i = decimal->length;
    for (BYTE j = 0; j < bound->length; ++j) bound->digits[j] = decimal->digits[--i];
    while (i != 0) if (decimal->digits[--i] != 0) bound->sticky = TRUE;
}

static SBYTE cv_compare_bound(const CV_DECIMAL<18>* candidate, const CV_DECIMAL_BOUND* bound) {
    if (candidate->point != bound->point) return candidate->point < bound->point ? (SBYTE) -1 : (SBYTE) 1;
    BYTE count = candidate->length > (NUINT) bound->length ? (BYTE) candidate->length : bound->length;
    for (BYTE i = 0; i < count; ++i) {
        BYTE a = (NUINT) i < candidate->length ? candidate->digits[(NUINT) (candidate->length - (NUINT) i - (NUINT) 1)] : (BYTE) 0;
        BYTE b = i < bound->length ? bound->digits[i] : (BYTE) 0;
        if (a != b) return a < b ? (SBYTE) -1 : (SBYTE) 1;
    }
    return bound->sticky ? (SBYTE) -1 : (SBYTE) 0;
}

static BOOL cv_inside(const CV_DECIMAL<18>* candidate, const CV_DECIMAL_BOUND* lower, const CV_DECIMAL_BOUND* upper, BOOL inclusive) {
    SBYTE low = cv_compare_bound(candidate, lower);
    SBYTE high = cv_compare_bound(candidate, upper);
    return (low > 0 || (low == 0 && inclusive)) && (high < 0 || (high == 0 && inclusive)) ? TRUE : FALSE;
}

template<NUINT Capacity>
static void cv_prefix_decimal(const CV_DECIMAL<Capacity>* decimal, BYTE keep, BOOL up, CV_DECIMAL<18>* candidate) {
    candidate->point = decimal->point;
    candidate->length = (NUINT) keep;
    NUINT offset = (NUINT) (decimal->length - (NUINT) keep);
    for (BYTE i = 0; i < keep; ++i) candidate->digits[i] = decimal->digits[(NUINT) (offset + (NUINT) i)];
    if (up) cv_decimal_increment(candidate);
    cv_decimal_trim(candidate);
}

#if (CATALYST_SUPPORTS_64BIT || CATALYST_SUPPORTS_32BIT) && TARGET_SIZEOF_VOID_P > 1
/* At k decimal places x * 10^k = significand * 5^k / 2^(shift-k). Try the coarsest grid first. */
template<NUINT Capacity>
static BOOL cv_short_decimal(const BYTE* bits, const CV_REAL_SPEC* spec, CV_DECIMAL<Capacity>* decimal) {
    NUINT exponent = cv_exponent(bits, spec);
    NUINT bias = (NUINT) (spec->bias + (NUINT) spec->fraction);
    if (spec->bytes > sizeof(CV_WIDE) || exponent == 0 || exponent > bias || (NUINT) (bias - exponent) >= (NUINT) (cv_binary_limb_bits * (BYTE) 2)) return FALSE;
    BYTE shift = (BYTE) (bias - exponent);
    CV_WIDE numerator = cv_significand(bits, spec, exponent);
    BYTE lower_shift = exponent > 1 && numerator == ((CV_WIDE) 1 << spec->fraction) ? (BYTE) 2 : (BYTE) 1;
    CV_WIDE scale = 1;
    NINT places = 0;
    for (;;) {
        CV_WIDE unit = (CV_WIDE) ((CV_WIDE) 1 << shift);
        CV_WIDE below = (CV_WIDE) (numerator & (CV_WIDE) (unit - (CV_WIDE) 1));
        CV_WIDE above = (CV_WIDE) (unit - below);
        /* The half-ULP bounds have odd numerators, so an integer distance cannot tie either bound. */
        BOOL down = below <= (scale >> lower_shift) ? TRUE : FALSE;
        BOOL up = above <= (scale >> 1) ? TRUE : FALSE;
        if (down || up) {
            CV_WIDE coefficient = (CV_WIDE) (numerator >> shift);
            if (up && (!down || above < below || (above == below && (coefficient & (CV_WIDE) 1) != 0))) ++coefficient;
            decimal->length = 0;
            do {
                decimal->digits[decimal->length++] = (BYTE) (coefficient % (CV_WIDE) 10);
                coefficient = (CV_WIDE) (coefficient / (CV_WIDE) 10);
            } while (coefficient != 0);
            decimal->point = (NINT) ((NINT) decimal->length - places);
            cv_decimal_trim(decimal);
            return TRUE;
        }
        if (numerator > (CV_WIDE) (cv_wide_max / (CV_WIDE) 5)) return FALSE;
        numerator = (CV_WIDE) (numerator * (CV_WIDE) 5);
        scale = (CV_WIDE) (scale * (CV_WIDE) 5);
        --shift;
        ++places;
    }
}
#endif

/* A shortest representation lies inside the two exact rounding midpoints, not merely near x. */
template<NUINT Capacity>
static void cv_shortest(BYTE* bits, const CV_REAL_SPEC* spec, CV_DECIMAL<Capacity>* decimal) {
    CV_DECIMAL_BOUND lower, upper;
    BOOL inclusive = (bits[0] & (BYTE) 1) == 0 ? TRUE : FALSE;
#if (CATALYST_SUPPORTS_64BIT || CATALYST_SUPPORTS_32BIT) && TARGET_SIZEOF_VOID_P > 1
    if (cv_short_decimal(bits, spec, decimal)) return;
    cv_exact_decimal(bits, spec, FALSE, decimal);
    if (decimal->length == (NUINT) 1) return;
    if (spec->bytes <= sizeof(CV_WIDE)) {
        CV_DECIMAL<18> candidate;
        cv_prefix_decimal(decimal, 1, cv_round_up(decimal, (NUINT) 1), &candidate);
        BYTE converted[8] = { 0 };
        if (cv_scaled_real((CV_WIDE) candidate.digits[0], (NUINT) 1, candidate.point, spec, cv_wide_max, converted)) {
            BYTE i = 0;
            while (i < spec->bytes && converted[i] == bits[i]) ++i;
            if (i == spec->bytes) {
                decimal->point = candidate.point;
                decimal->length = 1;
                decimal->digits[0] = candidate.digits[0];
                return;
            }
        }
    }
    CV_DECIMAL<Capacity> midpoint;
    cv_exact_decimal(bits, spec, TRUE, &midpoint);
    cv_bound(&midpoint, &upper);
    cv_decrement_bits(bits, spec->bytes);
    cv_exact_decimal(bits, spec, TRUE, &midpoint);
    cv_bound(&midpoint, &lower);
    cv_increment_bits(bits, spec->bytes);
#else
    cv_exact_decimal(bits, spec, TRUE, decimal);
    cv_bound(decimal, &upper);
    cv_decrement_bits(bits, spec->bytes);
    cv_exact_decimal(bits, spec, TRUE, decimal);
    cv_bound(decimal, &lower);
    cv_increment_bits(bits, spec->bytes);
    cv_exact_decimal(bits, spec, FALSE, decimal);
#endif
    for (BYTE keep = 1; keep <= spec->roundtrip_digits && (NUINT) keep < decimal->length; ++keep) {
        CV_DECIMAL<18> candidate;
        BOOL up = cv_round_up(decimal, (NUINT) keep);
        cv_prefix_decimal(decimal, keep, up, &candidate);
        if (!cv_inside(&candidate, &lower, &upper, inclusive)) {
            cv_prefix_decimal(decimal, keep, up ? FALSE : TRUE, &candidate);
            if (!cv_inside(&candidate, &lower, &upper, inclusive)) continue;
        }
        decimal->point = candidate.point;
        decimal->length = candidate.length;
        for (NUINT i = 0; i < candidate.length; ++i) decimal->digits[i] = candidate.digits[i];
        return;
    }
}

struct CV_WRITER {
    UTF8W output;
    NUINT remaining;
    BOOL valid;
};

static void cv_emit(CV_WRITER* writer, UTF8_CODE_UNIT unit) {
    if (!writer->valid) return;
    if (writer->remaining == 0) {
        writer->valid = FALSE;
        return;
    }
    if (writer->output != 0) *writer->output++ = unit;
    --writer->remaining;
}

static void cv_repeat(CV_WRITER* writer, UTF8_CODE_UNIT unit, NUINT count) {
    if (!writer->valid) return;
    if (count > writer->remaining) {
        writer->valid = FALSE;
        return;
    }
    writer->remaining = (NUINT) (writer->remaining - count);
    if (writer->output != 0) while (count != 0) {
        *writer->output++ = unit;
        --count;
    }
}

template<NUINT Capacity>
static void cv_emit_digits(CV_WRITER* writer, const CV_DECIMAL<Capacity>* decimal, NUINT start, NUINT count) {
    if (writer->output == 0) {
        cv_repeat(writer, cv_zero, count);
        return;
    }
    while (writer->valid && count != 0 && start < decimal->length) {
        cv_emit(writer, (UTF8_CODE_UNIT) (cv_zero + decimal->digits[(NUINT) (decimal->length - start - (NUINT) 1)]));
        ++start;
        --count;
    }
    cv_repeat(writer, cv_zero, count);
}

static void cv_emit_exponent(CV_WRITER* writer, NINT exponent, BOOL upper) {
    cv_emit(writer, upper ? cv_upper_e : cv_lower_e);
    NUINT magnitude = exponent < 0 ? (NUINT) -exponent : (NUINT) exponent;
    if (exponent < 0) cv_emit(writer, cv_minus);
    UTF8_CODE_UNIT digits[4];
    BYTE count = 0;
    do {
        digits[count++] = cv_digit_unit((BYTE) (magnitude % (NUINT) 10), FALSE);
        magnitude = (NUINT) (magnitude / (NUINT) 10);
    } while (magnitude != 0);
    while (count != 0) cv_emit(writer, digits[--count]);
}

template<NUINT Capacity>
static void cv_emit_real(CV_WRITER* writer, const CV_DECIMAL<Capacity>* decimal, BOOL scientific, CATCVLIB_FORMAT format, NUINT precision, BOOL negative) {
    if (negative) cv_emit(writer, cv_minus);
    else if ((format & CATCVLIB_FORMAT_POSITIVE_SIGN) != 0) cv_emit(writer, cv_plus);
    BYTE notation = (BYTE) (format & CATCVLIB_FORMAT_NOTATION_MASK);
    BOOL trailing = (format & CATCVLIB_FORMAT_TRAILING_ZEROS) != 0 ? TRUE : FALSE;
    BOOL upper = (format & CATCVLIB_FORMAT_UPPERCASE) != 0 ? TRUE : FALSE;
    NUINT significant = decimal->length;
    if (notation == CATCVLIB_FORMAT_GENERAL && trailing && precision > significant) significant = precision;
    if (scientific) {
        cv_emit_digits(writer, decimal, 0, 1);
        NUINT fractional = (NUINT) (significant - (NUINT) 1);
        if (notation == CATCVLIB_FORMAT_SCIENTIFIC && trailing && precision > fractional) fractional = precision;
        if (fractional != 0) {
            cv_emit(writer, cv_dot);
            cv_emit_digits(writer, decimal, 1, fractional);
        }
        cv_emit_exponent(writer, (NINT) (decimal->point - (NINT) 1), upper);
    } else {
        NUINT before = decimal->point > 0 ? (NUINT) decimal->point : (NUINT) 0;
        NUINT leading = decimal->point < 0 ? (NUINT) -decimal->point : (NUINT) 0;
        NUINT fractional = significant > before ? (NUINT) (significant - before) : (NUINT) 0;
        if (leading > (NUINT) (CATALYST_NUINT_MAX - fractional)) {
            writer->valid = FALSE;
            return;
        }
        fractional = (NUINT) (fractional + leading);
        if (notation == CATCVLIB_FORMAT_FIXED && trailing && precision > fractional) fractional = precision;
        if (before == 0) cv_emit(writer, cv_zero);
        else cv_emit_digits(writer, decimal, 0, before);
        if (fractional != 0) {
            cv_emit(writer, cv_dot);
            cv_repeat(writer, cv_zero, leading);
            cv_emit_digits(writer, decimal, before, (NUINT) (fractional - leading));
        }
    }
    cv_emit(writer, cv_nul);
}

static STATUS_CODE cv_format_special(BOOL nan, BOOL negative, CATCVLIB_FORMAT format, UTF8W utf8w, NUINT capacity) {
    const UTF8_CODE_UNIT infinity[] = { 0x49, 0x6E, 0x66, 0x69, 0x6E, 0x69, 0x74, 0x79 };
    const UTF8_CODE_UNIT nan_units[] = { 0x4E, 0x61, 0x4E };
    const UTF8_CODE_UNIT* token = nan ? nan_units : infinity;
    BYTE length = nan ? (BYTE) 3 : (BYTE) 8;
    BOOL sign = negative || (format & CATCVLIB_FORMAT_POSITIVE_SIGN) != 0 ? TRUE : FALSE;
    if (capacity < (NUINT) (length + (sign ? 2 : 1))) return STATUS_CODE_ERROR_BUFFER_OVERFLOW;
    if (sign) *utf8w++ = negative ? cv_minus : cv_plus;
    for (BYTE i = 0; i < length; ++i) {
        UTF8_CODE_UNIT unit = token[i];
        if ((format & CATCVLIB_FORMAT_UPPERCASE) != 0 && unit >= cv_lower_a && unit <= cv_lower_z) unit = (UTF8_CODE_UNIT) (unit - 0x20);
        *utf8w++ = unit;
    }
    *utf8w = cv_nul;
    return STATUS_CODE_SUCCESS;
}

static BOOL cv_real_format_valid(CATCVLIB_FORMAT format) {
    if ((format & CATCVLIB_FORMAT_RADIX_MASK) != CATCVLIB_FORMAT_DECIMAL || (format & CATCVLIB_FORMAT_RADIX_PREFIX) != 0) return FALSE;
    return (format & CATCVLIB_FORMAT_NOTATION_MASK) != CATCVLIB_FORMAT_NOTATION_MASK ? TRUE : FALSE;
}

template<NUINT Capacity>
static STATUS_CODE cv_format_real_bits(BYTE* bits, const CV_REAL_SPEC* spec, CATCVLIB_FORMAT format, NUINT precision, UTF8W utf8w, NUINT capacity) {
    if (!cv_real_format_valid(format)) return STATUS_CODE_ERROR_INVALID_ARGUMENT;
    BYTE last = (BYTE) (spec->bytes - 1);
    BOOL negative = (bits[last] & (BYTE) 0x80) != 0 ? TRUE : FALSE;
    bits[last] = (BYTE) (bits[last] & (BYTE) 0x7F);
    NUINT exponent = cv_exponent(bits, spec);
    if (exponent == cv_max_exponent(spec)) return cv_format_special(cv_fraction_nonzero(bits, spec), negative, format, utf8w, capacity);
    CV_DECIMAL<Capacity> decimal;
    BYTE notation = (BYTE) (format & CATCVLIB_FORMAT_NOTATION_MASK);
    BOOL zero = exponent == 0 && !cv_fraction_nonzero(bits, spec) ? TRUE : FALSE;
    if (notation == CATCVLIB_FORMAT_GENERAL && precision == 0 && !zero) {
        cv_shortest(bits, spec, &decimal);
    } else {
        cv_exact_decimal(bits, spec, FALSE, &decimal);
        if (notation == CATCVLIB_FORMAT_GENERAL) {
            if (precision != 0) cv_round_decimal(&decimal, precision);
        } else if (notation == CATCVLIB_FORMAT_SCIENTIFIC) {
            if (precision < (NUINT) (decimal.length - (NUINT) 1)) cv_round_decimal(&decimal, (NUINT) (precision + (NUINT) 1));
        } else if (decimal.point < 0) {
            NUINT leading = (NUINT) -decimal.point;
            if (precision < leading) {
                decimal.length = 1;
                decimal.digits[0] = 0;
                decimal.point = 1;
            } else {
                cv_round_decimal(&decimal, (NUINT) (precision - leading));
            }
        } else {
            NUINT before = (NUINT) decimal.point;
            if (before < decimal.length && precision < (NUINT) (decimal.length - before)) cv_round_decimal(&decimal, (NUINT) (before + precision));
        }
    }
    BOOL scientific = notation == CATCVLIB_FORMAT_SCIENTIFIC ? TRUE : FALSE;
    CV_WRITER fixed = { 0, capacity, TRUE };
    CV_WRITER sci = { 0, capacity, TRUE };
    if (notation == CATCVLIB_FORMAT_GENERAL) {
        cv_emit_real(&fixed, &decimal, FALSE, format, precision, negative);
        cv_emit_real(&sci, &decimal, TRUE, format, precision, negative);
        if (!fixed.valid && !sci.valid) return STATUS_CODE_ERROR_BUFFER_OVERFLOW;
        scientific = sci.valid && (!fixed.valid || sci.remaining > fixed.remaining) ? TRUE : FALSE;
    } else {
        cv_emit_real(&fixed, &decimal, scientific, format, precision, negative);
        if (!fixed.valid) return STATUS_CODE_ERROR_BUFFER_OVERFLOW;
    }
    CV_WRITER output = { utf8w, capacity, TRUE };
    cv_emit_real(&output, &decimal, scientific, format, precision, negative);
    return STATUS_CODE_SUCCESS;
}

#endif

#if CATALYST_SUPPORTS_SINGLE

CATALYST_RESULT catcv_utf8_to_single(CATALYST_UTF8 utf8, CATALYST_SINGLE* value) {
    const CV_REAL_SPEC spec = { 4, 23, 8, 127, 100, 9 };
    const BYTE reference[] = { 0x45, 0x23, 0x81, 0x3F };
    BYTE positions[4];
    if (!cv_layout((SINGLE) 1.00888884067535400390625, reference, 4, positions)) return RESULT(STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED, 0x15, 0x01, 0);
    BYTE bits[4];
    STATUS_CODE status = cv_parse_real_bits<114>(utf8, &spec, bits);
    if (status == STATUS_CODE_ERROR_MALFORMED_INPUT) return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x15, 0x02, 0);
    if (status == STATUS_CODE_ERROR) return RESULT(STATUS_CODE_ERROR, 0x15, 0x03, 0);
    cv_store_bits(bits, positions, 4, value);
    return RESULT(STATUS_CODE_SUCCESS, 0x15, 0x04, 0);
}

CATALYST_RESULT catcv_single_to_utf8(CATALYST_SINGLE value, CATCVLIB_FORMAT format, CATALYST_NUINT precision, CATALYST_UTF8W utf8w, CATALYST_NUINT capacity) {
    const CV_REAL_SPEC spec = { 4, 23, 8, 127, 100, 9 };
    const BYTE reference[] = { 0x45, 0x23, 0x81, 0x3F };
    BYTE positions[4];
    if (!cv_layout((SINGLE) 1.00888884067535400390625, reference, 4, positions)) return RESULT(STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED, 0x16, 0x01, 0);
    BYTE bits[4];
    cv_load_bits(value, positions, 4, bits);
    STATUS_CODE status = cv_format_real_bits<114>(bits, &spec, format, precision, utf8w, capacity);
    if (status == STATUS_CODE_ERROR_INVALID_ARGUMENT) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x16, 0x02, 1);
    if (status == STATUS_CODE_ERROR_BUFFER_OVERFLOW) return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x16, 0x03, 0);
    return RESULT(STATUS_CODE_SUCCESS, 0x16, 0x04, 0);
}

#endif

#if CATALYST_SUPPORTS_DOUBLE

CATALYST_RESULT catcv_utf8_to_double(CATALYST_UTF8 utf8, CATALYST_DOUBLE* value) {
#if TARGET_SIZEOF_VOID_P > 1
    const CV_REAL_SPEC spec = { 8, 52, 11, 1023, 400, 17 };
    const BYTE reference[] = { 0xCD, 0xAB, 0x89, 0x67, 0x45, 0x23, 0xF1, 0x3F };
    BYTE positions[8];
    if (!cv_layout((DOUBLE) 1.0711111111111109028826149369706399738788604736328125, reference, 8, positions)) return RESULT(STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED, 0x17, 0x01, 0);
    BYTE bits[8];
    STATUS_CODE status = cv_parse_real_bits<770>(utf8, &spec, bits);
    if (status == STATUS_CODE_ERROR_MALFORMED_INPUT) return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x17, 0x02, 0);
    if (status == STATUS_CODE_ERROR) return RESULT(STATUS_CODE_ERROR, 0x17, 0x03, 0);
    cv_store_bits(bits, positions, 8, value);
    return RESULT(STATUS_CODE_SUCCESS, 0x17, 0x04, 0);
#else
    (void) utf8;
    (void) value;
    return RESULT(STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED, 0x17, 0x05, 0);
#endif
}

CATALYST_RESULT catcv_double_to_utf8(CATALYST_DOUBLE value, CATCVLIB_FORMAT format, CATALYST_NUINT precision, CATALYST_UTF8W utf8w, CATALYST_NUINT capacity) {
#if TARGET_SIZEOF_VOID_P > 1
    const CV_REAL_SPEC spec = { 8, 52, 11, 1023, 400, 17 };
    const BYTE reference[] = { 0xCD, 0xAB, 0x89, 0x67, 0x45, 0x23, 0xF1, 0x3F };
    BYTE positions[8];
    if (!cv_layout((DOUBLE) 1.0711111111111109028826149369706399738788604736328125, reference, 8, positions)) return RESULT(STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED, 0x18, 0x01, 0);
    BYTE bits[8];
    cv_load_bits(value, positions, 8, bits);
    STATUS_CODE status = cv_format_real_bits<770>(bits, &spec, format, precision, utf8w, capacity);
    if (status == STATUS_CODE_ERROR_INVALID_ARGUMENT) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x18, 0x02, 1);
    if (status == STATUS_CODE_ERROR_BUFFER_OVERFLOW) return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x18, 0x03, 0);
    return RESULT(STATUS_CODE_SUCCESS, 0x18, 0x04, 0);
#else
    (void) value;
    (void) format;
    (void) precision;
    (void) utf8w;
    (void) capacity;
    return RESULT(STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED, 0x18, 0x05, 0);
#endif
}

#endif
