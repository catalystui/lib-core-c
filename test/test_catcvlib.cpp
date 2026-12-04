#include <cstdio>
#include <limits>

#include "catcvlib.hpp"

using namespace catalyst;

static unsigned long checks = 0;
static unsigned long failed = 0;

static void check(BOOL condition, const char* name) {
    ++checks;
    if (!condition) {
        ++failed;
        std::printf("FAIL: %s\n", name);
    } else {
        std::printf("PASS: %s\n", name);
    }
}

static void check_result(RESULT result, STATUS_CODE status, CONTEXT_CODE context, OPERATION_CODE operation, DETAIL_CODE detail, const char* name) {
    ++checks;
    if (result.status != status || result.context != context || result.operation != operation || result.detail != detail) {
        ++failed;
        std::printf("FAIL: %s: expected %02X%02X%02X%02X, received %02X%02X%02X%02X\n", name, (unsigned int) status, (unsigned int) context, (unsigned int) operation, (unsigned int) detail, (unsigned int) result.status, (unsigned int) result.context, (unsigned int) result.operation, (unsigned int) result.detail);
    } else {
        std::printf("PASS: %s (Result %02X%02X%02X%02X)\n", name, (unsigned int) result.status, (unsigned int) result.context, (unsigned int) result.operation, (unsigned int) result.detail);
    }
}

static void fill(BYTE* output, NUINT capacity) {
    for (NUINT i = 0; i < capacity; ++i) output[i] = 0xA5;
}

static BOOL unchanged(const BYTE* output, NUINT capacity) {
    for (NUINT i = 0; i < capacity; ++i) if (output[i] != 0xA5) return FALSE;
    return TRUE;
}

static BOOL equal_units(UTF8 actual, UTF8 expected, NUINT capacity) {
    for (NUINT i = 0; i < capacity; ++i) {
        if (actual[i] != expected[i]) return FALSE;
        if (expected[i] == 0) return TRUE;
    }
    return FALSE;
}

static NUINT extent(UTF8 text) {
    NUINT length = 1;
    while (*text++ != 0) ++length;
    return length;
}

template<typename T>
static void integer_case(T expected, UTF8 text, FORMAT format, NUINT precision, RESULT (*parse)(UTF8, FORMAT, T*), RESULT (*write)(T, FORMAT, NUINT, UTF8W, NUINT), CONTEXT_CODE parse_context, const char* name) {
    UTF8_CODE_UNIT output[72];
    NUINT capacity = extent(text);
    T value = (T) 0;
    fill(output, (NUINT) sizeof(output));
    check_result(parse(text, format, &value), STATUS_CODE_SUCCESS, parse_context, 4, 0, name);
    check(value == expected ? TRUE : FALSE, name);
    check_result(write(expected, format, precision, output, capacity), STATUS_CODE_SUCCESS, (CONTEXT_CODE) (parse_context + 1), 3, 0, name);
    check(equal_units(output, text, capacity), name);
    check(unchanged(output + capacity, (NUINT) (sizeof(output) - capacity)), name);
    fill(output, (NUINT) sizeof(output));
    check_result(write(expected, format, precision, output, (NUINT) (capacity - 1)), STATUS_CODE_ERROR_BUFFER_OVERFLOW, (CONTEXT_CODE) (parse_context + 1), 2, 0, name);
    check(unchanged(output, (NUINT) sizeof(output)), name);
}

template<typename T>
static void integer_failure(UTF8 text, FORMAT format, STATUS_CODE status, OPERATION_CODE operation, DETAIL_CODE detail, RESULT (*parse)(UTF8, FORMAT, T*), CONTEXT_CODE context, const char* name) {
    T value = (T) 7;
    check_result(parse(text, format, &value), status, context, operation, detail, name);
    check(value == (T) 7 ? TRUE : FALSE, name);
}

template<typename T>
static void integer_invalid_format(RESULT (*write)(T, FORMAT, NUINT, UTF8W, NUINT), CONTEXT_CODE context, const char* name) {
    UTF8_CODE_UNIT output[8];
    fill(output, (NUINT) sizeof(output));
    check_result(write((T) 1, FORMAT_FIXED, 0, output, (NUINT) sizeof(output)), STATUS_CODE_ERROR_INVALID_ARGUMENT, context, 1, 1, name);
    check(unchanged(output, (NUINT) sizeof(output)), name);
    check_result(write((T) 1, FORMAT_DEFAULT, CATALYST_NUINT_MAX, output, (NUINT) sizeof(output)), STATUS_CODE_ERROR_BUFFER_OVERFLOW, context, 2, 0, name);
    check(unchanged(output, (NUINT) sizeof(output)), name);
}

static void test_logical() {
    const UTF8_CODE_UNIT zero[] = { 0x30, 0x00 };
    const UTF8_CODE_UNIT one[] = { 0x31, 0x00 };
    const UTF8_CODE_UNIT invalid[] = { 0x32, 0x00 };
    const UTF8_CODE_UNIT extra[] = { 0x31, 0x30, 0x00 };
    const UTF8_CODE_UNIT yes[] = { 0x74, 0x72, 0x75, 0x65, 0x00 };
    const UTF8_CODE_UNIT no[] = { 0x66, 0x61, 0x6C, 0x73, 0x65, 0x00 };
    const UTF8_CODE_UNIT upper[] = { 0x54, 0x52, 0x55, 0x45, 0x00 };
    const UTF8_CODE_UNIT empty[] = { 0x00 };
    UTF8_CODE_UNIT output[8];
    BIT bit = 1;
    BOOL boolean = TRUE;
    check_result(utf8_to_bit(zero, &bit), STATUS_CODE_SUCCESS, 0x01, 3, 0, "bit zero");
    check(bit == 0 ? TRUE : FALSE, "bit zero value");
    check_result(utf8_to_bit(one, &bit), STATUS_CODE_SUCCESS, 0x01, 3, 0, "bit one");
    check(bit == 1 ? TRUE : FALSE, "bit one value");
    check_result(utf8_to_bit(invalid, &bit), STATUS_CODE_ERROR_MALFORMED_INPUT, 0x01, 1, 0, "invalid bit");
    check_result(utf8_to_bit(empty, &bit), STATUS_CODE_ERROR_MALFORMED_INPUT, 0x01, 1, 0, "empty bit");
    check_result(utf8_to_bit(extra, &bit), STATUS_CODE_ERROR_MALFORMED_INPUT, 0x01, 2, 0, "extra bit units");
    check(bit == 1 ? TRUE : FALSE, "bit failure preserves value");
    fill(output, 8);
    check_result(bit_to_utf8(0, output, 2), STATUS_CODE_SUCCESS, 0x02, 3, 0, "format zero bit");
    check(equal_units(output, zero, 2), "zero bit text");
    check(unchanged(output + 2, 6), "bit guard");
    check_result(bit_to_utf8(1, output, 2), STATUS_CODE_SUCCESS, 0x02, 3, 0, "format one bit");
    check(equal_units(output, one, 2), "one bit text");
    fill(output, 8);
    check_result(bit_to_utf8(2, output, 8), STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x02, 1, 0, "invalid bit value");
    check_result(bit_to_utf8(1, output, 1), STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x02, 2, 0, "bit capacity");
    check(unchanged(output, 8), "bit failure preserves buffer");
    check_result(utf8_to_bool(yes, &boolean), STATUS_CODE_SUCCESS, 0x19, 1, 0, "parse true");
    check(boolean == TRUE ? TRUE : FALSE, "true value");
    check_result(utf8_to_bool(no, &boolean), STATUS_CODE_SUCCESS, 0x19, 2, 0, "parse false");
    check(boolean == FALSE ? TRUE : FALSE, "false value");
    check_result(utf8_to_bool(upper, &boolean), STATUS_CODE_ERROR_MALFORMED_INPUT, 0x19, 3, 0, "case-sensitive boolean");
    check_result(utf8_to_bool(empty, &boolean), STATUS_CODE_ERROR_MALFORMED_INPUT, 0x19, 3, 0, "empty boolean");
    check(boolean == FALSE ? TRUE : FALSE, "boolean failure preserves value");
    fill(output, 8);
    check_result(bool_to_utf8(TRUE, output, 5), STATUS_CODE_SUCCESS, 0x1A, 3, 0, "format true");
    check(equal_units(output, yes, 5), "true text");
    check(unchanged(output + 5, 3), "true guard");
    check_result(bool_to_utf8(FALSE, output, 6), STATUS_CODE_SUCCESS, 0x1A, 5, 0, "format false");
    check(equal_units(output, no, 6), "false text");
    fill(output, 8);
    check_result(bool_to_utf8((BOOL) 2, output, 8), STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x1A, 1, 0, "invalid boolean value");
    check_result(bool_to_utf8(TRUE, output, 4), STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x1A, 2, 0, "true capacity");
    check_result(bool_to_utf8(FALSE, output, 5), STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x1A, 4, 0, "false capacity");
    check(unchanged(output, 8), "boolean failure preserves buffer");
}

static void test_nibble() {
    {
        const UTF8_CODE_UNIT text0[] = { 0x30, 0x00 };
        integer_case<NIBBLE>((NIBBLE) 0, text0, (FORMAT) (FORMAT_DEFAULT), 0, utf8_to_nibble, nibble_to_utf8, 0x03, "nibble 0");
    }
    {
        const UTF8_CODE_UNIT text1[] = { 0x31, 0x35, 0x00 };
        integer_case<NIBBLE>(CATALYST_NIBBLE_MAX, text1, (FORMAT) (FORMAT_DEFAULT), 0, utf8_to_nibble, nibble_to_utf8, 0x03, "nibble 15");
    }
    {
        const UTF8_CODE_UNIT text2[] = { 0x31, 0x31, 0x31, 0x31, 0x00 };
        integer_case<NIBBLE>(CATALYST_NIBBLE_MAX, text2, (FORMAT) (FORMAT_BINARY), 0, utf8_to_nibble, nibble_to_utf8, 0x03, "nibble 1111");
    }
    {
        const UTF8_CODE_UNIT text3[] = { 0x31, 0x37, 0x00 };
        integer_case<NIBBLE>(CATALYST_NIBBLE_MAX, text3, (FORMAT) (FORMAT_OCTAL), 0, utf8_to_nibble, nibble_to_utf8, 0x03, "nibble 17");
    }
    {
        const UTF8_CODE_UNIT text4[] = { 0x66, 0x00 };
        integer_case<NIBBLE>(CATALYST_NIBBLE_MAX, text4, (FORMAT) (FORMAT_HEXADECIMAL), 0, utf8_to_nibble, nibble_to_utf8, 0x03, "nibble f");
    }
    {
        const UTF8_CODE_UNIT text5[] = { 0x2B, 0x30, 0x58, 0x30, 0x30, 0x30, 0x35, 0x00 };
        integer_case<NIBBLE>((NIBBLE) 5, text5, (FORMAT) (FORMAT_HEXADECIMAL | FORMAT_UPPERCASE | FORMAT_POSITIVE_SIGN | FORMAT_RADIX_PREFIX), 4, utf8_to_nibble, nibble_to_utf8, 0x03, "nibble +0X0005");
    }
    {
        const UTF8_CODE_UNIT bad6[] = { 0x31, 0x36, 0x00 };
        integer_failure<NIBBLE>(bad6, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR, 3, 0, utf8_to_nibble, 0x03, "nibble invalid input 7");
    }
    {
        const UTF8_CODE_UNIT bad7[] = { 0x2D, 0x31, 0x00 };
        integer_failure<NIBBLE>(bad7, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_nibble, 0x03, "nibble invalid input 8");
    }
    {
        const UTF8_CODE_UNIT bad8[] = { 0x00 };
        integer_failure<NIBBLE>(bad8, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_nibble, 0x03, "nibble invalid input 9");
    }
    {
        const UTF8_CODE_UNIT bad9[] = { 0x20, 0x31, 0x00 };
        integer_failure<NIBBLE>(bad9, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_nibble, 0x03, "nibble invalid input 10");
    }
    {
        const UTF8_CODE_UNIT bad10[] = { 0x31, 0x78, 0x00 };
        integer_failure<NIBBLE>(bad10, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_nibble, 0x03, "nibble invalid input 11");
    }
    {
        const UTF8_CODE_UNIT bad11[] = { 0x32, 0x00 };
        integer_failure<NIBBLE>(bad11, (FORMAT) (FORMAT_BINARY), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_nibble, 0x03, "nibble invalid input 12");
    }
    {
        const UTF8_CODE_UNIT bad12[] = { 0x30, 0x78, 0x00 };
        integer_failure<NIBBLE>(bad12, (FORMAT) (FORMAT_HEXADECIMAL | FORMAT_RADIX_PREFIX), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_nibble, 0x03, "nibble invalid input 13");
    }
    {
        const UTF8_CODE_UNIT bad13[] = { 0x66, 0x00 };
        integer_failure<NIBBLE>(bad13, (FORMAT) (FORMAT_HEXADECIMAL | FORMAT_RADIX_PREFIX), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_nibble, 0x03, "nibble invalid input 14");
    }
    {
        const UTF8_CODE_UNIT bad14[] = { 0x31, 0x00 };
        integer_failure<NIBBLE>(bad14, (FORMAT) (FORMAT_FIXED), STATUS_CODE_ERROR_INVALID_ARGUMENT, 1, 1, utf8_to_nibble, 0x03, "nibble invalid input 15");
    }
    integer_invalid_format<NIBBLE>(nibble_to_utf8, 0x04, "nibble invalid format or precision");
    UTF8_CODE_UNIT output[8];
    fill(output, 8);
    check_result(nibble_to_utf8((NIBBLE) 16, FORMAT_DEFAULT, 0, output, 8), STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x04, 4, 0, "invalid nibble value");
    check(unchanged(output, 8), "invalid nibble preserves output");
}

static void test_byte() {
    {
        const UTF8_CODE_UNIT text0[] = { 0x30, 0x00 };
        integer_case<BYTE>((BYTE) 0, text0, (FORMAT) (FORMAT_DEFAULT), 0, utf8_to_byte, byte_to_utf8, 0x05, "byte 0");
    }
    {
        const UTF8_CODE_UNIT text1[] = { 0x32, 0x35, 0x35, 0x00 };
        integer_case<BYTE>(CATALYST_BYTE_MAX, text1, (FORMAT) (FORMAT_DEFAULT), 0, utf8_to_byte, byte_to_utf8, 0x05, "byte 255");
    }
    {
        const UTF8_CODE_UNIT text2[] = { 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x00 };
        integer_case<BYTE>(CATALYST_BYTE_MAX, text2, (FORMAT) (FORMAT_BINARY), 0, utf8_to_byte, byte_to_utf8, 0x05, "byte 11111111");
    }
    {
        const UTF8_CODE_UNIT text3[] = { 0x33, 0x37, 0x37, 0x00 };
        integer_case<BYTE>(CATALYST_BYTE_MAX, text3, (FORMAT) (FORMAT_OCTAL), 0, utf8_to_byte, byte_to_utf8, 0x05, "byte 377");
    }
    {
        const UTF8_CODE_UNIT text4[] = { 0x66, 0x66, 0x00 };
        integer_case<BYTE>(CATALYST_BYTE_MAX, text4, (FORMAT) (FORMAT_HEXADECIMAL), 0, utf8_to_byte, byte_to_utf8, 0x05, "byte ff");
    }
    {
        const UTF8_CODE_UNIT text5[] = { 0x2B, 0x30, 0x58, 0x30, 0x30, 0x30, 0x35, 0x00 };
        integer_case<BYTE>((BYTE) 5, text5, (FORMAT) (FORMAT_HEXADECIMAL | FORMAT_UPPERCASE | FORMAT_POSITIVE_SIGN | FORMAT_RADIX_PREFIX), 4, utf8_to_byte, byte_to_utf8, 0x05, "byte +0X0005");
    }
    {
        const UTF8_CODE_UNIT bad6[] = { 0x32, 0x35, 0x36, 0x00 };
        integer_failure<BYTE>(bad6, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR, 3, 0, utf8_to_byte, 0x05, "byte invalid input 7");
    }
    {
        const UTF8_CODE_UNIT bad7[] = { 0x2D, 0x31, 0x00 };
        integer_failure<BYTE>(bad7, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_byte, 0x05, "byte invalid input 8");
    }
    {
        const UTF8_CODE_UNIT bad8[] = { 0x00 };
        integer_failure<BYTE>(bad8, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_byte, 0x05, "byte invalid input 9");
    }
    {
        const UTF8_CODE_UNIT bad9[] = { 0x20, 0x31, 0x00 };
        integer_failure<BYTE>(bad9, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_byte, 0x05, "byte invalid input 10");
    }
    {
        const UTF8_CODE_UNIT bad10[] = { 0x31, 0x78, 0x00 };
        integer_failure<BYTE>(bad10, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_byte, 0x05, "byte invalid input 11");
    }
    {
        const UTF8_CODE_UNIT bad11[] = { 0x32, 0x00 };
        integer_failure<BYTE>(bad11, (FORMAT) (FORMAT_BINARY), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_byte, 0x05, "byte invalid input 12");
    }
    {
        const UTF8_CODE_UNIT bad12[] = { 0x30, 0x78, 0x00 };
        integer_failure<BYTE>(bad12, (FORMAT) (FORMAT_HEXADECIMAL | FORMAT_RADIX_PREFIX), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_byte, 0x05, "byte invalid input 13");
    }
    {
        const UTF8_CODE_UNIT bad13[] = { 0x66, 0x00 };
        integer_failure<BYTE>(bad13, (FORMAT) (FORMAT_HEXADECIMAL | FORMAT_RADIX_PREFIX), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_byte, 0x05, "byte invalid input 14");
    }
    {
        const UTF8_CODE_UNIT bad14[] = { 0x31, 0x00 };
        integer_failure<BYTE>(bad14, (FORMAT) (FORMAT_FIXED), STATUS_CODE_ERROR_INVALID_ARGUMENT, 1, 1, utf8_to_byte, 0x05, "byte invalid input 15");
    }
    integer_invalid_format<BYTE>(byte_to_utf8, 0x06, "byte invalid format or precision");
}

static void test_sbyte() {
    {
        const UTF8_CODE_UNIT text0[] = { 0x30, 0x00 };
        integer_case<SBYTE>((SBYTE) 0, text0, (FORMAT) (FORMAT_DEFAULT), 0, utf8_to_sbyte, sbyte_to_utf8, 0x07, "sbyte 0");
    }
    {
        const UTF8_CODE_UNIT text1[] = { 0x31, 0x32, 0x37, 0x00 };
        integer_case<SBYTE>(CATALYST_SBYTE_MAX, text1, (FORMAT) (FORMAT_DEFAULT), 0, utf8_to_sbyte, sbyte_to_utf8, 0x07, "sbyte 127");
    }
    {
        const UTF8_CODE_UNIT text2[] = { 0x2D, 0x31, 0x32, 0x38, 0x00 };
        integer_case<SBYTE>(CATALYST_SBYTE_MIN, text2, (FORMAT) (FORMAT_DEFAULT), 0, utf8_to_sbyte, sbyte_to_utf8, 0x07, "sbyte -128");
    }
    {
        const UTF8_CODE_UNIT text3[] = { 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x00 };
        integer_case<SBYTE>(CATALYST_SBYTE_MAX, text3, (FORMAT) (FORMAT_BINARY), 0, utf8_to_sbyte, sbyte_to_utf8, 0x07, "sbyte 1111111");
    }
    {
        const UTF8_CODE_UNIT text4[] = { 0x2D, 0x31, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x00 };
        integer_case<SBYTE>(CATALYST_SBYTE_MIN, text4, (FORMAT) (FORMAT_BINARY), 0, utf8_to_sbyte, sbyte_to_utf8, 0x07, "sbyte -10000000");
    }
    {
        const UTF8_CODE_UNIT text5[] = { 0x31, 0x37, 0x37, 0x00 };
        integer_case<SBYTE>(CATALYST_SBYTE_MAX, text5, (FORMAT) (FORMAT_OCTAL), 0, utf8_to_sbyte, sbyte_to_utf8, 0x07, "sbyte 177");
    }
    {
        const UTF8_CODE_UNIT text6[] = { 0x2D, 0x32, 0x30, 0x30, 0x00 };
        integer_case<SBYTE>(CATALYST_SBYTE_MIN, text6, (FORMAT) (FORMAT_OCTAL), 0, utf8_to_sbyte, sbyte_to_utf8, 0x07, "sbyte -200");
    }
    {
        const UTF8_CODE_UNIT text7[] = { 0x37, 0x66, 0x00 };
        integer_case<SBYTE>(CATALYST_SBYTE_MAX, text7, (FORMAT) (FORMAT_HEXADECIMAL), 0, utf8_to_sbyte, sbyte_to_utf8, 0x07, "sbyte 7f");
    }
    {
        const UTF8_CODE_UNIT text8[] = { 0x2D, 0x38, 0x30, 0x00 };
        integer_case<SBYTE>(CATALYST_SBYTE_MIN, text8, (FORMAT) (FORMAT_HEXADECIMAL), 0, utf8_to_sbyte, sbyte_to_utf8, 0x07, "sbyte -80");
    }
    {
        const UTF8_CODE_UNIT text9[] = { 0x2B, 0x30, 0x58, 0x30, 0x30, 0x30, 0x35, 0x00 };
        integer_case<SBYTE>((SBYTE) 5, text9, (FORMAT) (FORMAT_HEXADECIMAL | FORMAT_UPPERCASE | FORMAT_POSITIVE_SIGN | FORMAT_RADIX_PREFIX), 4, utf8_to_sbyte, sbyte_to_utf8, 0x07, "sbyte +0X0005");
    }
    {
        const UTF8_CODE_UNIT bad10[] = { 0x31, 0x32, 0x38, 0x00 };
        integer_failure<SBYTE>(bad10, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR, 3, 0, utf8_to_sbyte, 0x07, "sbyte invalid input 11");
    }
    {
        const UTF8_CODE_UNIT bad11[] = { 0x2D, 0x31, 0x32, 0x39, 0x00 };
        integer_failure<SBYTE>(bad11, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR, 3, 0, utf8_to_sbyte, 0x07, "sbyte invalid input 12");
    }
    {
        const UTF8_CODE_UNIT bad12[] = { 0x00 };
        integer_failure<SBYTE>(bad12, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_sbyte, 0x07, "sbyte invalid input 13");
    }
    {
        const UTF8_CODE_UNIT bad13[] = { 0x20, 0x31, 0x00 };
        integer_failure<SBYTE>(bad13, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_sbyte, 0x07, "sbyte invalid input 14");
    }
    {
        const UTF8_CODE_UNIT bad14[] = { 0x31, 0x78, 0x00 };
        integer_failure<SBYTE>(bad14, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_sbyte, 0x07, "sbyte invalid input 15");
    }
    {
        const UTF8_CODE_UNIT bad15[] = { 0x32, 0x00 };
        integer_failure<SBYTE>(bad15, (FORMAT) (FORMAT_BINARY), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_sbyte, 0x07, "sbyte invalid input 16");
    }
    {
        const UTF8_CODE_UNIT bad16[] = { 0x30, 0x78, 0x00 };
        integer_failure<SBYTE>(bad16, (FORMAT) (FORMAT_HEXADECIMAL | FORMAT_RADIX_PREFIX), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_sbyte, 0x07, "sbyte invalid input 17");
    }
    {
        const UTF8_CODE_UNIT bad17[] = { 0x66, 0x00 };
        integer_failure<SBYTE>(bad17, (FORMAT) (FORMAT_HEXADECIMAL | FORMAT_RADIX_PREFIX), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_sbyte, 0x07, "sbyte invalid input 18");
    }
    {
        const UTF8_CODE_UNIT bad18[] = { 0x31, 0x00 };
        integer_failure<SBYTE>(bad18, (FORMAT) (FORMAT_FIXED), STATUS_CODE_ERROR_INVALID_ARGUMENT, 1, 1, utf8_to_sbyte, 0x07, "sbyte invalid input 19");
    }
    integer_invalid_format<SBYTE>(sbyte_to_utf8, 0x08, "sbyte invalid format or precision");
}

#if CATALYST_SUPPORTS_16BIT

static void test_short() {
    {
        const UTF8_CODE_UNIT text0[] = { 0x30, 0x00 };
        integer_case<SHORT>((SHORT) 0, text0, (FORMAT) (FORMAT_DEFAULT), 0, utf8_to_short, short_to_utf8, 0x09, "short 0");
    }
    {
        const UTF8_CODE_UNIT text1[] = { 0x33, 0x32, 0x37, 0x36, 0x37, 0x00 };
        integer_case<SHORT>(CATALYST_SHORT_MAX, text1, (FORMAT) (FORMAT_DEFAULT), 0, utf8_to_short, short_to_utf8, 0x09, "short 32767");
    }
    {
        const UTF8_CODE_UNIT text2[] = { 0x2D, 0x33, 0x32, 0x37, 0x36, 0x38, 0x00 };
        integer_case<SHORT>(CATALYST_SHORT_MIN, text2, (FORMAT) (FORMAT_DEFAULT), 0, utf8_to_short, short_to_utf8, 0x09, "short -32768");
    }
    {
        const UTF8_CODE_UNIT text3[] = { 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x00 };
        integer_case<SHORT>(CATALYST_SHORT_MAX, text3, (FORMAT) (FORMAT_BINARY), 0, utf8_to_short, short_to_utf8, 0x09, "short 111111111111111");
    }
    {
        const UTF8_CODE_UNIT text4[] = { 0x2D, 0x31, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x00 };
        integer_case<SHORT>(CATALYST_SHORT_MIN, text4, (FORMAT) (FORMAT_BINARY), 0, utf8_to_short, short_to_utf8, 0x09, "short -1000000000000000");
    }
    {
        const UTF8_CODE_UNIT text5[] = { 0x37, 0x37, 0x37, 0x37, 0x37, 0x00 };
        integer_case<SHORT>(CATALYST_SHORT_MAX, text5, (FORMAT) (FORMAT_OCTAL), 0, utf8_to_short, short_to_utf8, 0x09, "short 77777");
    }
    {
        const UTF8_CODE_UNIT text6[] = { 0x2D, 0x31, 0x30, 0x30, 0x30, 0x30, 0x30, 0x00 };
        integer_case<SHORT>(CATALYST_SHORT_MIN, text6, (FORMAT) (FORMAT_OCTAL), 0, utf8_to_short, short_to_utf8, 0x09, "short -100000");
    }
    {
        const UTF8_CODE_UNIT text7[] = { 0x37, 0x66, 0x66, 0x66, 0x00 };
        integer_case<SHORT>(CATALYST_SHORT_MAX, text7, (FORMAT) (FORMAT_HEXADECIMAL), 0, utf8_to_short, short_to_utf8, 0x09, "short 7fff");
    }
    {
        const UTF8_CODE_UNIT text8[] = { 0x2D, 0x38, 0x30, 0x30, 0x30, 0x00 };
        integer_case<SHORT>(CATALYST_SHORT_MIN, text8, (FORMAT) (FORMAT_HEXADECIMAL), 0, utf8_to_short, short_to_utf8, 0x09, "short -8000");
    }
    {
        const UTF8_CODE_UNIT text9[] = { 0x2B, 0x30, 0x58, 0x30, 0x30, 0x30, 0x35, 0x00 };
        integer_case<SHORT>((SHORT) 5, text9, (FORMAT) (FORMAT_HEXADECIMAL | FORMAT_UPPERCASE | FORMAT_POSITIVE_SIGN | FORMAT_RADIX_PREFIX), 4, utf8_to_short, short_to_utf8, 0x09, "short +0X0005");
    }
    {
        const UTF8_CODE_UNIT bad10[] = { 0x33, 0x32, 0x37, 0x36, 0x38, 0x00 };
        integer_failure<SHORT>(bad10, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR, 3, 0, utf8_to_short, 0x09, "short invalid input 11");
    }
    {
        const UTF8_CODE_UNIT bad11[] = { 0x2D, 0x33, 0x32, 0x37, 0x36, 0x39, 0x00 };
        integer_failure<SHORT>(bad11, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR, 3, 0, utf8_to_short, 0x09, "short invalid input 12");
    }
    {
        const UTF8_CODE_UNIT bad12[] = { 0x00 };
        integer_failure<SHORT>(bad12, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_short, 0x09, "short invalid input 13");
    }
    {
        const UTF8_CODE_UNIT bad13[] = { 0x20, 0x31, 0x00 };
        integer_failure<SHORT>(bad13, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_short, 0x09, "short invalid input 14");
    }
    {
        const UTF8_CODE_UNIT bad14[] = { 0x31, 0x78, 0x00 };
        integer_failure<SHORT>(bad14, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_short, 0x09, "short invalid input 15");
    }
    {
        const UTF8_CODE_UNIT bad15[] = { 0x32, 0x00 };
        integer_failure<SHORT>(bad15, (FORMAT) (FORMAT_BINARY), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_short, 0x09, "short invalid input 16");
    }
    {
        const UTF8_CODE_UNIT bad16[] = { 0x30, 0x78, 0x00 };
        integer_failure<SHORT>(bad16, (FORMAT) (FORMAT_HEXADECIMAL | FORMAT_RADIX_PREFIX), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_short, 0x09, "short invalid input 17");
    }
    {
        const UTF8_CODE_UNIT bad17[] = { 0x66, 0x00 };
        integer_failure<SHORT>(bad17, (FORMAT) (FORMAT_HEXADECIMAL | FORMAT_RADIX_PREFIX), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_short, 0x09, "short invalid input 18");
    }
    {
        const UTF8_CODE_UNIT bad18[] = { 0x31, 0x00 };
        integer_failure<SHORT>(bad18, (FORMAT) (FORMAT_FIXED), STATUS_CODE_ERROR_INVALID_ARGUMENT, 1, 1, utf8_to_short, 0x09, "short invalid input 19");
    }
    integer_invalid_format<SHORT>(short_to_utf8, 0x0a, "short invalid format or precision");
}
#endif

#if CATALYST_SUPPORTS_16BIT

static void test_ushort() {
    {
        const UTF8_CODE_UNIT text0[] = { 0x30, 0x00 };
        integer_case<USHORT>((USHORT) 0, text0, (FORMAT) (FORMAT_DEFAULT), 0, utf8_to_ushort, ushort_to_utf8, 0x0b, "ushort 0");
    }
    {
        const UTF8_CODE_UNIT text1[] = { 0x36, 0x35, 0x35, 0x33, 0x35, 0x00 };
        integer_case<USHORT>(CATALYST_USHORT_MAX, text1, (FORMAT) (FORMAT_DEFAULT), 0, utf8_to_ushort, ushort_to_utf8, 0x0b, "ushort 65535");
    }
    {
        const UTF8_CODE_UNIT text2[] = { 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x00 };
        integer_case<USHORT>(CATALYST_USHORT_MAX, text2, (FORMAT) (FORMAT_BINARY), 0, utf8_to_ushort, ushort_to_utf8, 0x0b, "ushort 1111111111111111");
    }
    {
        const UTF8_CODE_UNIT text3[] = { 0x31, 0x37, 0x37, 0x37, 0x37, 0x37, 0x00 };
        integer_case<USHORT>(CATALYST_USHORT_MAX, text3, (FORMAT) (FORMAT_OCTAL), 0, utf8_to_ushort, ushort_to_utf8, 0x0b, "ushort 177777");
    }
    {
        const UTF8_CODE_UNIT text4[] = { 0x66, 0x66, 0x66, 0x66, 0x00 };
        integer_case<USHORT>(CATALYST_USHORT_MAX, text4, (FORMAT) (FORMAT_HEXADECIMAL), 0, utf8_to_ushort, ushort_to_utf8, 0x0b, "ushort ffff");
    }
    {
        const UTF8_CODE_UNIT text5[] = { 0x2B, 0x30, 0x58, 0x30, 0x30, 0x30, 0x35, 0x00 };
        integer_case<USHORT>((USHORT) 5, text5, (FORMAT) (FORMAT_HEXADECIMAL | FORMAT_UPPERCASE | FORMAT_POSITIVE_SIGN | FORMAT_RADIX_PREFIX), 4, utf8_to_ushort, ushort_to_utf8, 0x0b, "ushort +0X0005");
    }
    {
        const UTF8_CODE_UNIT bad6[] = { 0x36, 0x35, 0x35, 0x33, 0x36, 0x00 };
        integer_failure<USHORT>(bad6, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR, 3, 0, utf8_to_ushort, 0x0b, "ushort invalid input 7");
    }
    {
        const UTF8_CODE_UNIT bad7[] = { 0x2D, 0x31, 0x00 };
        integer_failure<USHORT>(bad7, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_ushort, 0x0b, "ushort invalid input 8");
    }
    {
        const UTF8_CODE_UNIT bad8[] = { 0x00 };
        integer_failure<USHORT>(bad8, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_ushort, 0x0b, "ushort invalid input 9");
    }
    {
        const UTF8_CODE_UNIT bad9[] = { 0x20, 0x31, 0x00 };
        integer_failure<USHORT>(bad9, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_ushort, 0x0b, "ushort invalid input 10");
    }
    {
        const UTF8_CODE_UNIT bad10[] = { 0x31, 0x78, 0x00 };
        integer_failure<USHORT>(bad10, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_ushort, 0x0b, "ushort invalid input 11");
    }
    {
        const UTF8_CODE_UNIT bad11[] = { 0x32, 0x00 };
        integer_failure<USHORT>(bad11, (FORMAT) (FORMAT_BINARY), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_ushort, 0x0b, "ushort invalid input 12");
    }
    {
        const UTF8_CODE_UNIT bad12[] = { 0x30, 0x78, 0x00 };
        integer_failure<USHORT>(bad12, (FORMAT) (FORMAT_HEXADECIMAL | FORMAT_RADIX_PREFIX), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_ushort, 0x0b, "ushort invalid input 13");
    }
    {
        const UTF8_CODE_UNIT bad13[] = { 0x66, 0x00 };
        integer_failure<USHORT>(bad13, (FORMAT) (FORMAT_HEXADECIMAL | FORMAT_RADIX_PREFIX), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_ushort, 0x0b, "ushort invalid input 14");
    }
    {
        const UTF8_CODE_UNIT bad14[] = { 0x31, 0x00 };
        integer_failure<USHORT>(bad14, (FORMAT) (FORMAT_FIXED), STATUS_CODE_ERROR_INVALID_ARGUMENT, 1, 1, utf8_to_ushort, 0x0b, "ushort invalid input 15");
    }
    integer_invalid_format<USHORT>(ushort_to_utf8, 0x0c, "ushort invalid format or precision");
}
#endif

#if CATALYST_SUPPORTS_32BIT

static void test_int() {
    {
        const UTF8_CODE_UNIT text0[] = { 0x30, 0x00 };
        integer_case<INT>((INT) 0, text0, (FORMAT) (FORMAT_DEFAULT), 0, utf8_to_int, int_to_utf8, 0x0d, "int 0");
    }
    {
        const UTF8_CODE_UNIT text1[] = { 0x32, 0x31, 0x34, 0x37, 0x34, 0x38, 0x33, 0x36, 0x34, 0x37, 0x00 };
        integer_case<INT>(CATALYST_INT_MAX, text1, (FORMAT) (FORMAT_DEFAULT), 0, utf8_to_int, int_to_utf8, 0x0d, "int 2147483647");
    }
    {
        const UTF8_CODE_UNIT text2[] = { 0x2D, 0x32, 0x31, 0x34, 0x37, 0x34, 0x38, 0x33, 0x36, 0x34, 0x38, 0x00 };
        integer_case<INT>(CATALYST_INT_MIN, text2, (FORMAT) (FORMAT_DEFAULT), 0, utf8_to_int, int_to_utf8, 0x0d, "int -2147483648");
    }
    {
        const UTF8_CODE_UNIT text3[] = { 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x00 };
        integer_case<INT>(CATALYST_INT_MAX, text3, (FORMAT) (FORMAT_BINARY), 0, utf8_to_int, int_to_utf8, 0x0d, "int 1111111111111111111111111111111");
    }
    {
        const UTF8_CODE_UNIT text4[] = { 0x2D, 0x31, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x00 };
        integer_case<INT>(CATALYST_INT_MIN, text4, (FORMAT) (FORMAT_BINARY), 0, utf8_to_int, int_to_utf8, 0x0d, "int -10000000000000000000000000000000");
    }
    {
        const UTF8_CODE_UNIT text5[] = { 0x31, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x00 };
        integer_case<INT>(CATALYST_INT_MAX, text5, (FORMAT) (FORMAT_OCTAL), 0, utf8_to_int, int_to_utf8, 0x0d, "int 17777777777");
    }
    {
        const UTF8_CODE_UNIT text6[] = { 0x2D, 0x32, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x00 };
        integer_case<INT>(CATALYST_INT_MIN, text6, (FORMAT) (FORMAT_OCTAL), 0, utf8_to_int, int_to_utf8, 0x0d, "int -20000000000");
    }
    {
        const UTF8_CODE_UNIT text7[] = { 0x37, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x00 };
        integer_case<INT>(CATALYST_INT_MAX, text7, (FORMAT) (FORMAT_HEXADECIMAL), 0, utf8_to_int, int_to_utf8, 0x0d, "int 7fffffff");
    }
    {
        const UTF8_CODE_UNIT text8[] = { 0x2D, 0x38, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x00 };
        integer_case<INT>(CATALYST_INT_MIN, text8, (FORMAT) (FORMAT_HEXADECIMAL), 0, utf8_to_int, int_to_utf8, 0x0d, "int -80000000");
    }
    {
        const UTF8_CODE_UNIT text9[] = { 0x2B, 0x30, 0x58, 0x30, 0x30, 0x30, 0x35, 0x00 };
        integer_case<INT>((INT) 5, text9, (FORMAT) (FORMAT_HEXADECIMAL | FORMAT_UPPERCASE | FORMAT_POSITIVE_SIGN | FORMAT_RADIX_PREFIX), 4, utf8_to_int, int_to_utf8, 0x0d, "int +0X0005");
    }
    {
        const UTF8_CODE_UNIT bad10[] = { 0x32, 0x31, 0x34, 0x37, 0x34, 0x38, 0x33, 0x36, 0x34, 0x38, 0x00 };
        integer_failure<INT>(bad10, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR, 3, 0, utf8_to_int, 0x0d, "int invalid input 11");
    }
    {
        const UTF8_CODE_UNIT bad11[] = { 0x2D, 0x32, 0x31, 0x34, 0x37, 0x34, 0x38, 0x33, 0x36, 0x34, 0x39, 0x00 };
        integer_failure<INT>(bad11, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR, 3, 0, utf8_to_int, 0x0d, "int invalid input 12");
    }
    {
        const UTF8_CODE_UNIT bad12[] = { 0x00 };
        integer_failure<INT>(bad12, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_int, 0x0d, "int invalid input 13");
    }
    {
        const UTF8_CODE_UNIT bad13[] = { 0x20, 0x31, 0x00 };
        integer_failure<INT>(bad13, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_int, 0x0d, "int invalid input 14");
    }
    {
        const UTF8_CODE_UNIT bad14[] = { 0x31, 0x78, 0x00 };
        integer_failure<INT>(bad14, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_int, 0x0d, "int invalid input 15");
    }
    {
        const UTF8_CODE_UNIT bad15[] = { 0x32, 0x00 };
        integer_failure<INT>(bad15, (FORMAT) (FORMAT_BINARY), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_int, 0x0d, "int invalid input 16");
    }
    {
        const UTF8_CODE_UNIT bad16[] = { 0x30, 0x78, 0x00 };
        integer_failure<INT>(bad16, (FORMAT) (FORMAT_HEXADECIMAL | FORMAT_RADIX_PREFIX), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_int, 0x0d, "int invalid input 17");
    }
    {
        const UTF8_CODE_UNIT bad17[] = { 0x66, 0x00 };
        integer_failure<INT>(bad17, (FORMAT) (FORMAT_HEXADECIMAL | FORMAT_RADIX_PREFIX), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_int, 0x0d, "int invalid input 18");
    }
    {
        const UTF8_CODE_UNIT bad18[] = { 0x31, 0x00 };
        integer_failure<INT>(bad18, (FORMAT) (FORMAT_FIXED), STATUS_CODE_ERROR_INVALID_ARGUMENT, 1, 1, utf8_to_int, 0x0d, "int invalid input 19");
    }
    integer_invalid_format<INT>(int_to_utf8, 0x0e, "int invalid format or precision");
}
#endif

#if CATALYST_SUPPORTS_32BIT

static void test_uint() {
    {
        const UTF8_CODE_UNIT text0[] = { 0x30, 0x00 };
        integer_case<UINT>((UINT) 0, text0, (FORMAT) (FORMAT_DEFAULT), 0, utf8_to_uint, uint_to_utf8, 0x0f, "uint 0");
    }
    {
        const UTF8_CODE_UNIT text1[] = { 0x34, 0x32, 0x39, 0x34, 0x39, 0x36, 0x37, 0x32, 0x39, 0x35, 0x00 };
        integer_case<UINT>(CATALYST_UINT_MAX, text1, (FORMAT) (FORMAT_DEFAULT), 0, utf8_to_uint, uint_to_utf8, 0x0f, "uint 4294967295");
    }
    {
        const UTF8_CODE_UNIT text2[] = { 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x00 };
        integer_case<UINT>(CATALYST_UINT_MAX, text2, (FORMAT) (FORMAT_BINARY), 0, utf8_to_uint, uint_to_utf8, 0x0f, "uint 11111111111111111111111111111111");
    }
    {
        const UTF8_CODE_UNIT text3[] = { 0x33, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x00 };
        integer_case<UINT>(CATALYST_UINT_MAX, text3, (FORMAT) (FORMAT_OCTAL), 0, utf8_to_uint, uint_to_utf8, 0x0f, "uint 37777777777");
    }
    {
        const UTF8_CODE_UNIT text4[] = { 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x00 };
        integer_case<UINT>(CATALYST_UINT_MAX, text4, (FORMAT) (FORMAT_HEXADECIMAL), 0, utf8_to_uint, uint_to_utf8, 0x0f, "uint ffffffff");
    }
    {
        const UTF8_CODE_UNIT text5[] = { 0x2B, 0x30, 0x58, 0x30, 0x30, 0x30, 0x35, 0x00 };
        integer_case<UINT>((UINT) 5, text5, (FORMAT) (FORMAT_HEXADECIMAL | FORMAT_UPPERCASE | FORMAT_POSITIVE_SIGN | FORMAT_RADIX_PREFIX), 4, utf8_to_uint, uint_to_utf8, 0x0f, "uint +0X0005");
    }
    {
        const UTF8_CODE_UNIT bad6[] = { 0x34, 0x32, 0x39, 0x34, 0x39, 0x36, 0x37, 0x32, 0x39, 0x36, 0x00 };
        integer_failure<UINT>(bad6, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR, 3, 0, utf8_to_uint, 0x0f, "uint invalid input 7");
    }
    {
        const UTF8_CODE_UNIT bad7[] = { 0x2D, 0x31, 0x00 };
        integer_failure<UINT>(bad7, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_uint, 0x0f, "uint invalid input 8");
    }
    {
        const UTF8_CODE_UNIT bad8[] = { 0x00 };
        integer_failure<UINT>(bad8, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_uint, 0x0f, "uint invalid input 9");
    }
    {
        const UTF8_CODE_UNIT bad9[] = { 0x20, 0x31, 0x00 };
        integer_failure<UINT>(bad9, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_uint, 0x0f, "uint invalid input 10");
    }
    {
        const UTF8_CODE_UNIT bad10[] = { 0x31, 0x78, 0x00 };
        integer_failure<UINT>(bad10, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_uint, 0x0f, "uint invalid input 11");
    }
    {
        const UTF8_CODE_UNIT bad11[] = { 0x32, 0x00 };
        integer_failure<UINT>(bad11, (FORMAT) (FORMAT_BINARY), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_uint, 0x0f, "uint invalid input 12");
    }
    {
        const UTF8_CODE_UNIT bad12[] = { 0x30, 0x78, 0x00 };
        integer_failure<UINT>(bad12, (FORMAT) (FORMAT_HEXADECIMAL | FORMAT_RADIX_PREFIX), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_uint, 0x0f, "uint invalid input 13");
    }
    {
        const UTF8_CODE_UNIT bad13[] = { 0x66, 0x00 };
        integer_failure<UINT>(bad13, (FORMAT) (FORMAT_HEXADECIMAL | FORMAT_RADIX_PREFIX), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_uint, 0x0f, "uint invalid input 14");
    }
    {
        const UTF8_CODE_UNIT bad14[] = { 0x31, 0x00 };
        integer_failure<UINT>(bad14, (FORMAT) (FORMAT_FIXED), STATUS_CODE_ERROR_INVALID_ARGUMENT, 1, 1, utf8_to_uint, 0x0f, "uint invalid input 15");
    }
    integer_invalid_format<UINT>(uint_to_utf8, 0x10, "uint invalid format or precision");
}
#endif

#if CATALYST_SUPPORTS_64BIT

static void test_long() {
    {
        const UTF8_CODE_UNIT text0[] = { 0x30, 0x00 };
        integer_case<LONG>((LONG) 0, text0, (FORMAT) (FORMAT_DEFAULT), 0, utf8_to_long, long_to_utf8, 0x11, "long 0");
    }
    {
        const UTF8_CODE_UNIT text1[] = { 0x39, 0x32, 0x32, 0x33, 0x33, 0x37, 0x32, 0x30, 0x33, 0x36, 0x38, 0x35, 0x34, 0x37, 0x37, 0x35, 0x38, 0x30, 0x37, 0x00 };
        integer_case<LONG>(CATALYST_LONG_MAX, text1, (FORMAT) (FORMAT_DEFAULT), 0, utf8_to_long, long_to_utf8, 0x11, "long 9223372036854775807");
    }
    {
        const UTF8_CODE_UNIT text2[] = { 0x2D, 0x39, 0x32, 0x32, 0x33, 0x33, 0x37, 0x32, 0x30, 0x33, 0x36, 0x38, 0x35, 0x34, 0x37, 0x37, 0x35, 0x38, 0x30, 0x38, 0x00 };
        integer_case<LONG>(CATALYST_LONG_MIN, text2, (FORMAT) (FORMAT_DEFAULT), 0, utf8_to_long, long_to_utf8, 0x11, "long -9223372036854775808");
    }
    {
        const UTF8_CODE_UNIT text3[] = { 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x00 };
        integer_case<LONG>(CATALYST_LONG_MAX, text3, (FORMAT) (FORMAT_BINARY), 0, utf8_to_long, long_to_utf8, 0x11, "long 111111111111111111111111111111111111111111111111111111111111111");
    }
    {
        const UTF8_CODE_UNIT text4[] = { 0x2D, 0x31, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x00 };
        integer_case<LONG>(CATALYST_LONG_MIN, text4, (FORMAT) (FORMAT_BINARY), 0, utf8_to_long, long_to_utf8, 0x11, "long -1000000000000000000000000000000000000000000000000000000000000000");
    }
    {
        const UTF8_CODE_UNIT text5[] = { 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x00 };
        integer_case<LONG>(CATALYST_LONG_MAX, text5, (FORMAT) (FORMAT_OCTAL), 0, utf8_to_long, long_to_utf8, 0x11, "long 777777777777777777777");
    }
    {
        const UTF8_CODE_UNIT text6[] = { 0x2D, 0x31, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x00 };
        integer_case<LONG>(CATALYST_LONG_MIN, text6, (FORMAT) (FORMAT_OCTAL), 0, utf8_to_long, long_to_utf8, 0x11, "long -1000000000000000000000");
    }
    {
        const UTF8_CODE_UNIT text7[] = { 0x37, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x00 };
        integer_case<LONG>(CATALYST_LONG_MAX, text7, (FORMAT) (FORMAT_HEXADECIMAL), 0, utf8_to_long, long_to_utf8, 0x11, "long 7fffffffffffffff");
    }
    {
        const UTF8_CODE_UNIT text8[] = { 0x2D, 0x38, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x00 };
        integer_case<LONG>(CATALYST_LONG_MIN, text8, (FORMAT) (FORMAT_HEXADECIMAL), 0, utf8_to_long, long_to_utf8, 0x11, "long -8000000000000000");
    }
    {
        const UTF8_CODE_UNIT text9[] = { 0x2B, 0x30, 0x58, 0x30, 0x30, 0x30, 0x35, 0x00 };
        integer_case<LONG>((LONG) 5, text9, (FORMAT) (FORMAT_HEXADECIMAL | FORMAT_UPPERCASE | FORMAT_POSITIVE_SIGN | FORMAT_RADIX_PREFIX), 4, utf8_to_long, long_to_utf8, 0x11, "long +0X0005");
    }
    {
        const UTF8_CODE_UNIT bad10[] = { 0x39, 0x32, 0x32, 0x33, 0x33, 0x37, 0x32, 0x30, 0x33, 0x36, 0x38, 0x35, 0x34, 0x37, 0x37, 0x35, 0x38, 0x30, 0x38, 0x00 };
        integer_failure<LONG>(bad10, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR, 3, 0, utf8_to_long, 0x11, "long invalid input 11");
    }
    {
        const UTF8_CODE_UNIT bad11[] = { 0x2D, 0x39, 0x32, 0x32, 0x33, 0x33, 0x37, 0x32, 0x30, 0x33, 0x36, 0x38, 0x35, 0x34, 0x37, 0x37, 0x35, 0x38, 0x30, 0x39, 0x00 };
        integer_failure<LONG>(bad11, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR, 3, 0, utf8_to_long, 0x11, "long invalid input 12");
    }
    {
        const UTF8_CODE_UNIT bad12[] = { 0x00 };
        integer_failure<LONG>(bad12, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_long, 0x11, "long invalid input 13");
    }
    {
        const UTF8_CODE_UNIT bad13[] = { 0x20, 0x31, 0x00 };
        integer_failure<LONG>(bad13, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_long, 0x11, "long invalid input 14");
    }
    {
        const UTF8_CODE_UNIT bad14[] = { 0x31, 0x78, 0x00 };
        integer_failure<LONG>(bad14, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_long, 0x11, "long invalid input 15");
    }
    {
        const UTF8_CODE_UNIT bad15[] = { 0x32, 0x00 };
        integer_failure<LONG>(bad15, (FORMAT) (FORMAT_BINARY), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_long, 0x11, "long invalid input 16");
    }
    {
        const UTF8_CODE_UNIT bad16[] = { 0x30, 0x78, 0x00 };
        integer_failure<LONG>(bad16, (FORMAT) (FORMAT_HEXADECIMAL | FORMAT_RADIX_PREFIX), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_long, 0x11, "long invalid input 17");
    }
    {
        const UTF8_CODE_UNIT bad17[] = { 0x66, 0x00 };
        integer_failure<LONG>(bad17, (FORMAT) (FORMAT_HEXADECIMAL | FORMAT_RADIX_PREFIX), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_long, 0x11, "long invalid input 18");
    }
    {
        const UTF8_CODE_UNIT bad18[] = { 0x31, 0x00 };
        integer_failure<LONG>(bad18, (FORMAT) (FORMAT_FIXED), STATUS_CODE_ERROR_INVALID_ARGUMENT, 1, 1, utf8_to_long, 0x11, "long invalid input 19");
    }
    integer_invalid_format<LONG>(long_to_utf8, 0x12, "long invalid format or precision");
}
#endif

#if CATALYST_SUPPORTS_64BIT

static void test_ulong() {
    {
        const UTF8_CODE_UNIT text0[] = { 0x30, 0x00 };
        integer_case<ULONG>((ULONG) 0, text0, (FORMAT) (FORMAT_DEFAULT), 0, utf8_to_ulong, ulong_to_utf8, 0x13, "ulong 0");
    }
    {
        const UTF8_CODE_UNIT text1[] = { 0x31, 0x38, 0x34, 0x34, 0x36, 0x37, 0x34, 0x34, 0x30, 0x37, 0x33, 0x37, 0x30, 0x39, 0x35, 0x35, 0x31, 0x36, 0x31, 0x35, 0x00 };
        integer_case<ULONG>(CATALYST_ULONG_MAX, text1, (FORMAT) (FORMAT_DEFAULT), 0, utf8_to_ulong, ulong_to_utf8, 0x13, "ulong 18446744073709551615");
    }
    {
        const UTF8_CODE_UNIT text2[] = { 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x00 };
        integer_case<ULONG>(CATALYST_ULONG_MAX, text2, (FORMAT) (FORMAT_BINARY), 0, utf8_to_ulong, ulong_to_utf8, 0x13, "ulong 1111111111111111111111111111111111111111111111111111111111111111");
    }
    {
        const UTF8_CODE_UNIT text3[] = { 0x31, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x00 };
        integer_case<ULONG>(CATALYST_ULONG_MAX, text3, (FORMAT) (FORMAT_OCTAL), 0, utf8_to_ulong, ulong_to_utf8, 0x13, "ulong 1777777777777777777777");
    }
    {
        const UTF8_CODE_UNIT text4[] = { 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x00 };
        integer_case<ULONG>(CATALYST_ULONG_MAX, text4, (FORMAT) (FORMAT_HEXADECIMAL), 0, utf8_to_ulong, ulong_to_utf8, 0x13, "ulong ffffffffffffffff");
    }
    {
        const UTF8_CODE_UNIT text5[] = { 0x2B, 0x30, 0x58, 0x30, 0x30, 0x30, 0x35, 0x00 };
        integer_case<ULONG>((ULONG) 5, text5, (FORMAT) (FORMAT_HEXADECIMAL | FORMAT_UPPERCASE | FORMAT_POSITIVE_SIGN | FORMAT_RADIX_PREFIX), 4, utf8_to_ulong, ulong_to_utf8, 0x13, "ulong +0X0005");
    }
    {
        const UTF8_CODE_UNIT bad6[] = { 0x31, 0x38, 0x34, 0x34, 0x36, 0x37, 0x34, 0x34, 0x30, 0x37, 0x33, 0x37, 0x30, 0x39, 0x35, 0x35, 0x31, 0x36, 0x31, 0x36, 0x00 };
        integer_failure<ULONG>(bad6, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR, 3, 0, utf8_to_ulong, 0x13, "ulong invalid input 7");
    }
    {
        const UTF8_CODE_UNIT bad7[] = { 0x2D, 0x31, 0x00 };
        integer_failure<ULONG>(bad7, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_ulong, 0x13, "ulong invalid input 8");
    }
    {
        const UTF8_CODE_UNIT bad8[] = { 0x00 };
        integer_failure<ULONG>(bad8, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_ulong, 0x13, "ulong invalid input 9");
    }
    {
        const UTF8_CODE_UNIT bad9[] = { 0x20, 0x31, 0x00 };
        integer_failure<ULONG>(bad9, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_ulong, 0x13, "ulong invalid input 10");
    }
    {
        const UTF8_CODE_UNIT bad10[] = { 0x31, 0x78, 0x00 };
        integer_failure<ULONG>(bad10, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_ulong, 0x13, "ulong invalid input 11");
    }
    {
        const UTF8_CODE_UNIT bad11[] = { 0x32, 0x00 };
        integer_failure<ULONG>(bad11, (FORMAT) (FORMAT_BINARY), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_ulong, 0x13, "ulong invalid input 12");
    }
    {
        const UTF8_CODE_UNIT bad12[] = { 0x30, 0x78, 0x00 };
        integer_failure<ULONG>(bad12, (FORMAT) (FORMAT_HEXADECIMAL | FORMAT_RADIX_PREFIX), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_ulong, 0x13, "ulong invalid input 13");
    }
    {
        const UTF8_CODE_UNIT bad13[] = { 0x66, 0x00 };
        integer_failure<ULONG>(bad13, (FORMAT) (FORMAT_HEXADECIMAL | FORMAT_RADIX_PREFIX), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_ulong, 0x13, "ulong invalid input 14");
    }
    {
        const UTF8_CODE_UNIT bad14[] = { 0x31, 0x00 };
        integer_failure<ULONG>(bad14, (FORMAT) (FORMAT_FIXED), STATUS_CODE_ERROR_INVALID_ARGUMENT, 1, 1, utf8_to_ulong, 0x13, "ulong invalid input 15");
    }
    integer_invalid_format<ULONG>(ulong_to_utf8, 0x14, "ulong invalid format or precision");
}
#endif

static void test_nint() {
#if TARGET_SIZEOF_VOID_P == 1
    {
        const UTF8_CODE_UNIT text0[] = { 0x30, 0x00 };
        integer_case<NINT>((NINT) 0, text0, (FORMAT) (FORMAT_DEFAULT), 0, utf8_to_nint, nint_to_utf8, 0x1b, "nint 0");
    }
    {
        const UTF8_CODE_UNIT text1[] = { 0x31, 0x32, 0x37, 0x00 };
        integer_case<NINT>(CATALYST_NINT_MAX, text1, (FORMAT) (FORMAT_DEFAULT), 0, utf8_to_nint, nint_to_utf8, 0x1b, "nint 127");
    }
    {
        const UTF8_CODE_UNIT text2[] = { 0x2D, 0x31, 0x32, 0x38, 0x00 };
        integer_case<NINT>(CATALYST_NINT_MIN, text2, (FORMAT) (FORMAT_DEFAULT), 0, utf8_to_nint, nint_to_utf8, 0x1b, "nint -128");
    }
    {
        const UTF8_CODE_UNIT text3[] = { 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x00 };
        integer_case<NINT>(CATALYST_NINT_MAX, text3, (FORMAT) (FORMAT_BINARY), 0, utf8_to_nint, nint_to_utf8, 0x1b, "nint 1111111");
    }
    {
        const UTF8_CODE_UNIT text4[] = { 0x2D, 0x31, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x00 };
        integer_case<NINT>(CATALYST_NINT_MIN, text4, (FORMAT) (FORMAT_BINARY), 0, utf8_to_nint, nint_to_utf8, 0x1b, "nint -10000000");
    }
    {
        const UTF8_CODE_UNIT text5[] = { 0x31, 0x37, 0x37, 0x00 };
        integer_case<NINT>(CATALYST_NINT_MAX, text5, (FORMAT) (FORMAT_OCTAL), 0, utf8_to_nint, nint_to_utf8, 0x1b, "nint 177");
    }
    {
        const UTF8_CODE_UNIT text6[] = { 0x2D, 0x32, 0x30, 0x30, 0x00 };
        integer_case<NINT>(CATALYST_NINT_MIN, text6, (FORMAT) (FORMAT_OCTAL), 0, utf8_to_nint, nint_to_utf8, 0x1b, "nint -200");
    }
    {
        const UTF8_CODE_UNIT text7[] = { 0x37, 0x66, 0x00 };
        integer_case<NINT>(CATALYST_NINT_MAX, text7, (FORMAT) (FORMAT_HEXADECIMAL), 0, utf8_to_nint, nint_to_utf8, 0x1b, "nint 7f");
    }
    {
        const UTF8_CODE_UNIT text8[] = { 0x2D, 0x38, 0x30, 0x00 };
        integer_case<NINT>(CATALYST_NINT_MIN, text8, (FORMAT) (FORMAT_HEXADECIMAL), 0, utf8_to_nint, nint_to_utf8, 0x1b, "nint -80");
    }
    {
        const UTF8_CODE_UNIT text9[] = { 0x2B, 0x30, 0x58, 0x30, 0x30, 0x30, 0x35, 0x00 };
        integer_case<NINT>((NINT) 5, text9, (FORMAT) (FORMAT_HEXADECIMAL | FORMAT_UPPERCASE | FORMAT_POSITIVE_SIGN | FORMAT_RADIX_PREFIX), 4, utf8_to_nint, nint_to_utf8, 0x1b, "nint +0X0005");
    }
    {
        const UTF8_CODE_UNIT bad10[] = { 0x31, 0x32, 0x38, 0x00 };
        integer_failure<NINT>(bad10, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR, 3, 0, utf8_to_nint, 0x1b, "nint invalid input 11");
    }
    {
        const UTF8_CODE_UNIT bad11[] = { 0x2D, 0x31, 0x32, 0x39, 0x00 };
        integer_failure<NINT>(bad11, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR, 3, 0, utf8_to_nint, 0x1b, "nint invalid input 12");
    }
    {
        const UTF8_CODE_UNIT bad12[] = { 0x00 };
        integer_failure<NINT>(bad12, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_nint, 0x1b, "nint invalid input 13");
    }
    {
        const UTF8_CODE_UNIT bad13[] = { 0x20, 0x31, 0x00 };
        integer_failure<NINT>(bad13, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_nint, 0x1b, "nint invalid input 14");
    }
    {
        const UTF8_CODE_UNIT bad14[] = { 0x31, 0x78, 0x00 };
        integer_failure<NINT>(bad14, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_nint, 0x1b, "nint invalid input 15");
    }
    {
        const UTF8_CODE_UNIT bad15[] = { 0x32, 0x00 };
        integer_failure<NINT>(bad15, (FORMAT) (FORMAT_BINARY), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_nint, 0x1b, "nint invalid input 16");
    }
    {
        const UTF8_CODE_UNIT bad16[] = { 0x30, 0x78, 0x00 };
        integer_failure<NINT>(bad16, (FORMAT) (FORMAT_HEXADECIMAL | FORMAT_RADIX_PREFIX), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_nint, 0x1b, "nint invalid input 17");
    }
    {
        const UTF8_CODE_UNIT bad17[] = { 0x66, 0x00 };
        integer_failure<NINT>(bad17, (FORMAT) (FORMAT_HEXADECIMAL | FORMAT_RADIX_PREFIX), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_nint, 0x1b, "nint invalid input 18");
    }
    {
        const UTF8_CODE_UNIT bad18[] = { 0x31, 0x00 };
        integer_failure<NINT>(bad18, (FORMAT) (FORMAT_FIXED), STATUS_CODE_ERROR_INVALID_ARGUMENT, 1, 1, utf8_to_nint, 0x1b, "nint invalid input 19");
    }
    integer_invalid_format<NINT>(nint_to_utf8, 0x1c, "nint invalid format or precision");
#elif TARGET_SIZEOF_VOID_P == 2
    {
        const UTF8_CODE_UNIT text0[] = { 0x30, 0x00 };
        integer_case<NINT>((NINT) 0, text0, (FORMAT) (FORMAT_DEFAULT), 0, utf8_to_nint, nint_to_utf8, 0x1b, "nint 0");
    }
    {
        const UTF8_CODE_UNIT text1[] = { 0x33, 0x32, 0x37, 0x36, 0x37, 0x00 };
        integer_case<NINT>(CATALYST_NINT_MAX, text1, (FORMAT) (FORMAT_DEFAULT), 0, utf8_to_nint, nint_to_utf8, 0x1b, "nint 32767");
    }
    {
        const UTF8_CODE_UNIT text2[] = { 0x2D, 0x33, 0x32, 0x37, 0x36, 0x38, 0x00 };
        integer_case<NINT>(CATALYST_NINT_MIN, text2, (FORMAT) (FORMAT_DEFAULT), 0, utf8_to_nint, nint_to_utf8, 0x1b, "nint -32768");
    }
    {
        const UTF8_CODE_UNIT text3[] = { 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x00 };
        integer_case<NINT>(CATALYST_NINT_MAX, text3, (FORMAT) (FORMAT_BINARY), 0, utf8_to_nint, nint_to_utf8, 0x1b, "nint 111111111111111");
    }
    {
        const UTF8_CODE_UNIT text4[] = { 0x2D, 0x31, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x00 };
        integer_case<NINT>(CATALYST_NINT_MIN, text4, (FORMAT) (FORMAT_BINARY), 0, utf8_to_nint, nint_to_utf8, 0x1b, "nint -1000000000000000");
    }
    {
        const UTF8_CODE_UNIT text5[] = { 0x37, 0x37, 0x37, 0x37, 0x37, 0x00 };
        integer_case<NINT>(CATALYST_NINT_MAX, text5, (FORMAT) (FORMAT_OCTAL), 0, utf8_to_nint, nint_to_utf8, 0x1b, "nint 77777");
    }
    {
        const UTF8_CODE_UNIT text6[] = { 0x2D, 0x31, 0x30, 0x30, 0x30, 0x30, 0x30, 0x00 };
        integer_case<NINT>(CATALYST_NINT_MIN, text6, (FORMAT) (FORMAT_OCTAL), 0, utf8_to_nint, nint_to_utf8, 0x1b, "nint -100000");
    }
    {
        const UTF8_CODE_UNIT text7[] = { 0x37, 0x66, 0x66, 0x66, 0x00 };
        integer_case<NINT>(CATALYST_NINT_MAX, text7, (FORMAT) (FORMAT_HEXADECIMAL), 0, utf8_to_nint, nint_to_utf8, 0x1b, "nint 7fff");
    }
    {
        const UTF8_CODE_UNIT text8[] = { 0x2D, 0x38, 0x30, 0x30, 0x30, 0x00 };
        integer_case<NINT>(CATALYST_NINT_MIN, text8, (FORMAT) (FORMAT_HEXADECIMAL), 0, utf8_to_nint, nint_to_utf8, 0x1b, "nint -8000");
    }
    {
        const UTF8_CODE_UNIT text9[] = { 0x2B, 0x30, 0x58, 0x30, 0x30, 0x30, 0x35, 0x00 };
        integer_case<NINT>((NINT) 5, text9, (FORMAT) (FORMAT_HEXADECIMAL | FORMAT_UPPERCASE | FORMAT_POSITIVE_SIGN | FORMAT_RADIX_PREFIX), 4, utf8_to_nint, nint_to_utf8, 0x1b, "nint +0X0005");
    }
    {
        const UTF8_CODE_UNIT bad10[] = { 0x33, 0x32, 0x37, 0x36, 0x38, 0x00 };
        integer_failure<NINT>(bad10, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR, 3, 0, utf8_to_nint, 0x1b, "nint invalid input 11");
    }
    {
        const UTF8_CODE_UNIT bad11[] = { 0x2D, 0x33, 0x32, 0x37, 0x36, 0x39, 0x00 };
        integer_failure<NINT>(bad11, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR, 3, 0, utf8_to_nint, 0x1b, "nint invalid input 12");
    }
    {
        const UTF8_CODE_UNIT bad12[] = { 0x00 };
        integer_failure<NINT>(bad12, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_nint, 0x1b, "nint invalid input 13");
    }
    {
        const UTF8_CODE_UNIT bad13[] = { 0x20, 0x31, 0x00 };
        integer_failure<NINT>(bad13, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_nint, 0x1b, "nint invalid input 14");
    }
    {
        const UTF8_CODE_UNIT bad14[] = { 0x31, 0x78, 0x00 };
        integer_failure<NINT>(bad14, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_nint, 0x1b, "nint invalid input 15");
    }
    {
        const UTF8_CODE_UNIT bad15[] = { 0x32, 0x00 };
        integer_failure<NINT>(bad15, (FORMAT) (FORMAT_BINARY), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_nint, 0x1b, "nint invalid input 16");
    }
    {
        const UTF8_CODE_UNIT bad16[] = { 0x30, 0x78, 0x00 };
        integer_failure<NINT>(bad16, (FORMAT) (FORMAT_HEXADECIMAL | FORMAT_RADIX_PREFIX), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_nint, 0x1b, "nint invalid input 17");
    }
    {
        const UTF8_CODE_UNIT bad17[] = { 0x66, 0x00 };
        integer_failure<NINT>(bad17, (FORMAT) (FORMAT_HEXADECIMAL | FORMAT_RADIX_PREFIX), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_nint, 0x1b, "nint invalid input 18");
    }
    {
        const UTF8_CODE_UNIT bad18[] = { 0x31, 0x00 };
        integer_failure<NINT>(bad18, (FORMAT) (FORMAT_FIXED), STATUS_CODE_ERROR_INVALID_ARGUMENT, 1, 1, utf8_to_nint, 0x1b, "nint invalid input 19");
    }
    integer_invalid_format<NINT>(nint_to_utf8, 0x1c, "nint invalid format or precision");
#elif TARGET_SIZEOF_VOID_P == 4
    {
        const UTF8_CODE_UNIT text0[] = { 0x30, 0x00 };
        integer_case<NINT>((NINT) 0, text0, (FORMAT) (FORMAT_DEFAULT), 0, utf8_to_nint, nint_to_utf8, 0x1b, "nint 0");
    }
    {
        const UTF8_CODE_UNIT text1[] = { 0x32, 0x31, 0x34, 0x37, 0x34, 0x38, 0x33, 0x36, 0x34, 0x37, 0x00 };
        integer_case<NINT>(CATALYST_NINT_MAX, text1, (FORMAT) (FORMAT_DEFAULT), 0, utf8_to_nint, nint_to_utf8, 0x1b, "nint 2147483647");
    }
    {
        const UTF8_CODE_UNIT text2[] = { 0x2D, 0x32, 0x31, 0x34, 0x37, 0x34, 0x38, 0x33, 0x36, 0x34, 0x38, 0x00 };
        integer_case<NINT>(CATALYST_NINT_MIN, text2, (FORMAT) (FORMAT_DEFAULT), 0, utf8_to_nint, nint_to_utf8, 0x1b, "nint -2147483648");
    }
    {
        const UTF8_CODE_UNIT text3[] = { 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x00 };
        integer_case<NINT>(CATALYST_NINT_MAX, text3, (FORMAT) (FORMAT_BINARY), 0, utf8_to_nint, nint_to_utf8, 0x1b, "nint 1111111111111111111111111111111");
    }
    {
        const UTF8_CODE_UNIT text4[] = { 0x2D, 0x31, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x00 };
        integer_case<NINT>(CATALYST_NINT_MIN, text4, (FORMAT) (FORMAT_BINARY), 0, utf8_to_nint, nint_to_utf8, 0x1b, "nint -10000000000000000000000000000000");
    }
    {
        const UTF8_CODE_UNIT text5[] = { 0x31, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x00 };
        integer_case<NINT>(CATALYST_NINT_MAX, text5, (FORMAT) (FORMAT_OCTAL), 0, utf8_to_nint, nint_to_utf8, 0x1b, "nint 17777777777");
    }
    {
        const UTF8_CODE_UNIT text6[] = { 0x2D, 0x32, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x00 };
        integer_case<NINT>(CATALYST_NINT_MIN, text6, (FORMAT) (FORMAT_OCTAL), 0, utf8_to_nint, nint_to_utf8, 0x1b, "nint -20000000000");
    }
    {
        const UTF8_CODE_UNIT text7[] = { 0x37, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x00 };
        integer_case<NINT>(CATALYST_NINT_MAX, text7, (FORMAT) (FORMAT_HEXADECIMAL), 0, utf8_to_nint, nint_to_utf8, 0x1b, "nint 7fffffff");
    }
    {
        const UTF8_CODE_UNIT text8[] = { 0x2D, 0x38, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x00 };
        integer_case<NINT>(CATALYST_NINT_MIN, text8, (FORMAT) (FORMAT_HEXADECIMAL), 0, utf8_to_nint, nint_to_utf8, 0x1b, "nint -80000000");
    }
    {
        const UTF8_CODE_UNIT text9[] = { 0x2B, 0x30, 0x58, 0x30, 0x30, 0x30, 0x35, 0x00 };
        integer_case<NINT>((NINT) 5, text9, (FORMAT) (FORMAT_HEXADECIMAL | FORMAT_UPPERCASE | FORMAT_POSITIVE_SIGN | FORMAT_RADIX_PREFIX), 4, utf8_to_nint, nint_to_utf8, 0x1b, "nint +0X0005");
    }
    {
        const UTF8_CODE_UNIT bad10[] = { 0x32, 0x31, 0x34, 0x37, 0x34, 0x38, 0x33, 0x36, 0x34, 0x38, 0x00 };
        integer_failure<NINT>(bad10, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR, 3, 0, utf8_to_nint, 0x1b, "nint invalid input 11");
    }
    {
        const UTF8_CODE_UNIT bad11[] = { 0x2D, 0x32, 0x31, 0x34, 0x37, 0x34, 0x38, 0x33, 0x36, 0x34, 0x39, 0x00 };
        integer_failure<NINT>(bad11, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR, 3, 0, utf8_to_nint, 0x1b, "nint invalid input 12");
    }
    {
        const UTF8_CODE_UNIT bad12[] = { 0x00 };
        integer_failure<NINT>(bad12, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_nint, 0x1b, "nint invalid input 13");
    }
    {
        const UTF8_CODE_UNIT bad13[] = { 0x20, 0x31, 0x00 };
        integer_failure<NINT>(bad13, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_nint, 0x1b, "nint invalid input 14");
    }
    {
        const UTF8_CODE_UNIT bad14[] = { 0x31, 0x78, 0x00 };
        integer_failure<NINT>(bad14, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_nint, 0x1b, "nint invalid input 15");
    }
    {
        const UTF8_CODE_UNIT bad15[] = { 0x32, 0x00 };
        integer_failure<NINT>(bad15, (FORMAT) (FORMAT_BINARY), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_nint, 0x1b, "nint invalid input 16");
    }
    {
        const UTF8_CODE_UNIT bad16[] = { 0x30, 0x78, 0x00 };
        integer_failure<NINT>(bad16, (FORMAT) (FORMAT_HEXADECIMAL | FORMAT_RADIX_PREFIX), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_nint, 0x1b, "nint invalid input 17");
    }
    {
        const UTF8_CODE_UNIT bad17[] = { 0x66, 0x00 };
        integer_failure<NINT>(bad17, (FORMAT) (FORMAT_HEXADECIMAL | FORMAT_RADIX_PREFIX), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_nint, 0x1b, "nint invalid input 18");
    }
    {
        const UTF8_CODE_UNIT bad18[] = { 0x31, 0x00 };
        integer_failure<NINT>(bad18, (FORMAT) (FORMAT_FIXED), STATUS_CODE_ERROR_INVALID_ARGUMENT, 1, 1, utf8_to_nint, 0x1b, "nint invalid input 19");
    }
    integer_invalid_format<NINT>(nint_to_utf8, 0x1c, "nint invalid format or precision");
#elif TARGET_SIZEOF_VOID_P == 8
    {
        const UTF8_CODE_UNIT text0[] = { 0x30, 0x00 };
        integer_case<NINT>((NINT) 0, text0, (FORMAT) (FORMAT_DEFAULT), 0, utf8_to_nint, nint_to_utf8, 0x1b, "nint 0");
    }
    {
        const UTF8_CODE_UNIT text1[] = { 0x39, 0x32, 0x32, 0x33, 0x33, 0x37, 0x32, 0x30, 0x33, 0x36, 0x38, 0x35, 0x34, 0x37, 0x37, 0x35, 0x38, 0x30, 0x37, 0x00 };
        integer_case<NINT>(CATALYST_NINT_MAX, text1, (FORMAT) (FORMAT_DEFAULT), 0, utf8_to_nint, nint_to_utf8, 0x1b, "nint 9223372036854775807");
    }
    {
        const UTF8_CODE_UNIT text2[] = { 0x2D, 0x39, 0x32, 0x32, 0x33, 0x33, 0x37, 0x32, 0x30, 0x33, 0x36, 0x38, 0x35, 0x34, 0x37, 0x37, 0x35, 0x38, 0x30, 0x38, 0x00 };
        integer_case<NINT>(CATALYST_NINT_MIN, text2, (FORMAT) (FORMAT_DEFAULT), 0, utf8_to_nint, nint_to_utf8, 0x1b, "nint -9223372036854775808");
    }
    {
        const UTF8_CODE_UNIT text3[] = { 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x00 };
        integer_case<NINT>(CATALYST_NINT_MAX, text3, (FORMAT) (FORMAT_BINARY), 0, utf8_to_nint, nint_to_utf8, 0x1b, "nint 111111111111111111111111111111111111111111111111111111111111111");
    }
    {
        const UTF8_CODE_UNIT text4[] = { 0x2D, 0x31, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x00 };
        integer_case<NINT>(CATALYST_NINT_MIN, text4, (FORMAT) (FORMAT_BINARY), 0, utf8_to_nint, nint_to_utf8, 0x1b, "nint -1000000000000000000000000000000000000000000000000000000000000000");
    }
    {
        const UTF8_CODE_UNIT text5[] = { 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x00 };
        integer_case<NINT>(CATALYST_NINT_MAX, text5, (FORMAT) (FORMAT_OCTAL), 0, utf8_to_nint, nint_to_utf8, 0x1b, "nint 777777777777777777777");
    }
    {
        const UTF8_CODE_UNIT text6[] = { 0x2D, 0x31, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x00 };
        integer_case<NINT>(CATALYST_NINT_MIN, text6, (FORMAT) (FORMAT_OCTAL), 0, utf8_to_nint, nint_to_utf8, 0x1b, "nint -1000000000000000000000");
    }
    {
        const UTF8_CODE_UNIT text7[] = { 0x37, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x00 };
        integer_case<NINT>(CATALYST_NINT_MAX, text7, (FORMAT) (FORMAT_HEXADECIMAL), 0, utf8_to_nint, nint_to_utf8, 0x1b, "nint 7fffffffffffffff");
    }
    {
        const UTF8_CODE_UNIT text8[] = { 0x2D, 0x38, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x00 };
        integer_case<NINT>(CATALYST_NINT_MIN, text8, (FORMAT) (FORMAT_HEXADECIMAL), 0, utf8_to_nint, nint_to_utf8, 0x1b, "nint -8000000000000000");
    }
    {
        const UTF8_CODE_UNIT text9[] = { 0x2B, 0x30, 0x58, 0x30, 0x30, 0x30, 0x35, 0x00 };
        integer_case<NINT>((NINT) 5, text9, (FORMAT) (FORMAT_HEXADECIMAL | FORMAT_UPPERCASE | FORMAT_POSITIVE_SIGN | FORMAT_RADIX_PREFIX), 4, utf8_to_nint, nint_to_utf8, 0x1b, "nint +0X0005");
    }
    {
        const UTF8_CODE_UNIT bad10[] = { 0x39, 0x32, 0x32, 0x33, 0x33, 0x37, 0x32, 0x30, 0x33, 0x36, 0x38, 0x35, 0x34, 0x37, 0x37, 0x35, 0x38, 0x30, 0x38, 0x00 };
        integer_failure<NINT>(bad10, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR, 3, 0, utf8_to_nint, 0x1b, "nint invalid input 11");
    }
    {
        const UTF8_CODE_UNIT bad11[] = { 0x2D, 0x39, 0x32, 0x32, 0x33, 0x33, 0x37, 0x32, 0x30, 0x33, 0x36, 0x38, 0x35, 0x34, 0x37, 0x37, 0x35, 0x38, 0x30, 0x39, 0x00 };
        integer_failure<NINT>(bad11, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR, 3, 0, utf8_to_nint, 0x1b, "nint invalid input 12");
    }
    {
        const UTF8_CODE_UNIT bad12[] = { 0x00 };
        integer_failure<NINT>(bad12, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_nint, 0x1b, "nint invalid input 13");
    }
    {
        const UTF8_CODE_UNIT bad13[] = { 0x20, 0x31, 0x00 };
        integer_failure<NINT>(bad13, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_nint, 0x1b, "nint invalid input 14");
    }
    {
        const UTF8_CODE_UNIT bad14[] = { 0x31, 0x78, 0x00 };
        integer_failure<NINT>(bad14, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_nint, 0x1b, "nint invalid input 15");
    }
    {
        const UTF8_CODE_UNIT bad15[] = { 0x32, 0x00 };
        integer_failure<NINT>(bad15, (FORMAT) (FORMAT_BINARY), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_nint, 0x1b, "nint invalid input 16");
    }
    {
        const UTF8_CODE_UNIT bad16[] = { 0x30, 0x78, 0x00 };
        integer_failure<NINT>(bad16, (FORMAT) (FORMAT_HEXADECIMAL | FORMAT_RADIX_PREFIX), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_nint, 0x1b, "nint invalid input 17");
    }
    {
        const UTF8_CODE_UNIT bad17[] = { 0x66, 0x00 };
        integer_failure<NINT>(bad17, (FORMAT) (FORMAT_HEXADECIMAL | FORMAT_RADIX_PREFIX), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_nint, 0x1b, "nint invalid input 18");
    }
    {
        const UTF8_CODE_UNIT bad18[] = { 0x31, 0x00 };
        integer_failure<NINT>(bad18, (FORMAT) (FORMAT_FIXED), STATUS_CODE_ERROR_INVALID_ARGUMENT, 1, 1, utf8_to_nint, 0x1b, "nint invalid input 19");
    }
    integer_invalid_format<NINT>(nint_to_utf8, 0x1c, "nint invalid format or precision");
#endif
}

static void test_nuint() {
#if TARGET_SIZEOF_VOID_P == 1
    {
        const UTF8_CODE_UNIT text0[] = { 0x30, 0x00 };
        integer_case<NUINT>((NUINT) 0, text0, (FORMAT) (FORMAT_DEFAULT), 0, utf8_to_nuint, nuint_to_utf8, 0x1d, "nuint 0");
    }
    {
        const UTF8_CODE_UNIT text1[] = { 0x32, 0x35, 0x35, 0x00 };
        integer_case<NUINT>(CATALYST_NUINT_MAX, text1, (FORMAT) (FORMAT_DEFAULT), 0, utf8_to_nuint, nuint_to_utf8, 0x1d, "nuint 255");
    }
    {
        const UTF8_CODE_UNIT text2[] = { 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x00 };
        integer_case<NUINT>(CATALYST_NUINT_MAX, text2, (FORMAT) (FORMAT_BINARY), 0, utf8_to_nuint, nuint_to_utf8, 0x1d, "nuint 11111111");
    }
    {
        const UTF8_CODE_UNIT text3[] = { 0x33, 0x37, 0x37, 0x00 };
        integer_case<NUINT>(CATALYST_NUINT_MAX, text3, (FORMAT) (FORMAT_OCTAL), 0, utf8_to_nuint, nuint_to_utf8, 0x1d, "nuint 377");
    }
    {
        const UTF8_CODE_UNIT text4[] = { 0x66, 0x66, 0x00 };
        integer_case<NUINT>(CATALYST_NUINT_MAX, text4, (FORMAT) (FORMAT_HEXADECIMAL), 0, utf8_to_nuint, nuint_to_utf8, 0x1d, "nuint ff");
    }
    {
        const UTF8_CODE_UNIT text5[] = { 0x2B, 0x30, 0x58, 0x30, 0x30, 0x30, 0x35, 0x00 };
        integer_case<NUINT>((NUINT) 5, text5, (FORMAT) (FORMAT_HEXADECIMAL | FORMAT_UPPERCASE | FORMAT_POSITIVE_SIGN | FORMAT_RADIX_PREFIX), 4, utf8_to_nuint, nuint_to_utf8, 0x1d, "nuint +0X0005");
    }
    {
        const UTF8_CODE_UNIT bad6[] = { 0x32, 0x35, 0x36, 0x00 };
        integer_failure<NUINT>(bad6, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR, 3, 0, utf8_to_nuint, 0x1d, "nuint invalid input 7");
    }
    {
        const UTF8_CODE_UNIT bad7[] = { 0x2D, 0x31, 0x00 };
        integer_failure<NUINT>(bad7, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_nuint, 0x1d, "nuint invalid input 8");
    }
    {
        const UTF8_CODE_UNIT bad8[] = { 0x00 };
        integer_failure<NUINT>(bad8, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_nuint, 0x1d, "nuint invalid input 9");
    }
    {
        const UTF8_CODE_UNIT bad9[] = { 0x20, 0x31, 0x00 };
        integer_failure<NUINT>(bad9, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_nuint, 0x1d, "nuint invalid input 10");
    }
    {
        const UTF8_CODE_UNIT bad10[] = { 0x31, 0x78, 0x00 };
        integer_failure<NUINT>(bad10, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_nuint, 0x1d, "nuint invalid input 11");
    }
    {
        const UTF8_CODE_UNIT bad11[] = { 0x32, 0x00 };
        integer_failure<NUINT>(bad11, (FORMAT) (FORMAT_BINARY), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_nuint, 0x1d, "nuint invalid input 12");
    }
    {
        const UTF8_CODE_UNIT bad12[] = { 0x30, 0x78, 0x00 };
        integer_failure<NUINT>(bad12, (FORMAT) (FORMAT_HEXADECIMAL | FORMAT_RADIX_PREFIX), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_nuint, 0x1d, "nuint invalid input 13");
    }
    {
        const UTF8_CODE_UNIT bad13[] = { 0x66, 0x00 };
        integer_failure<NUINT>(bad13, (FORMAT) (FORMAT_HEXADECIMAL | FORMAT_RADIX_PREFIX), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_nuint, 0x1d, "nuint invalid input 14");
    }
    {
        const UTF8_CODE_UNIT bad14[] = { 0x31, 0x00 };
        integer_failure<NUINT>(bad14, (FORMAT) (FORMAT_FIXED), STATUS_CODE_ERROR_INVALID_ARGUMENT, 1, 1, utf8_to_nuint, 0x1d, "nuint invalid input 15");
    }
    integer_invalid_format<NUINT>(nuint_to_utf8, 0x1e, "nuint invalid format or precision");
#elif TARGET_SIZEOF_VOID_P == 2
    {
        const UTF8_CODE_UNIT text0[] = { 0x30, 0x00 };
        integer_case<NUINT>((NUINT) 0, text0, (FORMAT) (FORMAT_DEFAULT), 0, utf8_to_nuint, nuint_to_utf8, 0x1d, "nuint 0");
    }
    {
        const UTF8_CODE_UNIT text1[] = { 0x36, 0x35, 0x35, 0x33, 0x35, 0x00 };
        integer_case<NUINT>(CATALYST_NUINT_MAX, text1, (FORMAT) (FORMAT_DEFAULT), 0, utf8_to_nuint, nuint_to_utf8, 0x1d, "nuint 65535");
    }
    {
        const UTF8_CODE_UNIT text2[] = { 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x00 };
        integer_case<NUINT>(CATALYST_NUINT_MAX, text2, (FORMAT) (FORMAT_BINARY), 0, utf8_to_nuint, nuint_to_utf8, 0x1d, "nuint 1111111111111111");
    }
    {
        const UTF8_CODE_UNIT text3[] = { 0x31, 0x37, 0x37, 0x37, 0x37, 0x37, 0x00 };
        integer_case<NUINT>(CATALYST_NUINT_MAX, text3, (FORMAT) (FORMAT_OCTAL), 0, utf8_to_nuint, nuint_to_utf8, 0x1d, "nuint 177777");
    }
    {
        const UTF8_CODE_UNIT text4[] = { 0x66, 0x66, 0x66, 0x66, 0x00 };
        integer_case<NUINT>(CATALYST_NUINT_MAX, text4, (FORMAT) (FORMAT_HEXADECIMAL), 0, utf8_to_nuint, nuint_to_utf8, 0x1d, "nuint ffff");
    }
    {
        const UTF8_CODE_UNIT text5[] = { 0x2B, 0x30, 0x58, 0x30, 0x30, 0x30, 0x35, 0x00 };
        integer_case<NUINT>((NUINT) 5, text5, (FORMAT) (FORMAT_HEXADECIMAL | FORMAT_UPPERCASE | FORMAT_POSITIVE_SIGN | FORMAT_RADIX_PREFIX), 4, utf8_to_nuint, nuint_to_utf8, 0x1d, "nuint +0X0005");
    }
    {
        const UTF8_CODE_UNIT bad6[] = { 0x36, 0x35, 0x35, 0x33, 0x36, 0x00 };
        integer_failure<NUINT>(bad6, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR, 3, 0, utf8_to_nuint, 0x1d, "nuint invalid input 7");
    }
    {
        const UTF8_CODE_UNIT bad7[] = { 0x2D, 0x31, 0x00 };
        integer_failure<NUINT>(bad7, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_nuint, 0x1d, "nuint invalid input 8");
    }
    {
        const UTF8_CODE_UNIT bad8[] = { 0x00 };
        integer_failure<NUINT>(bad8, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_nuint, 0x1d, "nuint invalid input 9");
    }
    {
        const UTF8_CODE_UNIT bad9[] = { 0x20, 0x31, 0x00 };
        integer_failure<NUINT>(bad9, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_nuint, 0x1d, "nuint invalid input 10");
    }
    {
        const UTF8_CODE_UNIT bad10[] = { 0x31, 0x78, 0x00 };
        integer_failure<NUINT>(bad10, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_nuint, 0x1d, "nuint invalid input 11");
    }
    {
        const UTF8_CODE_UNIT bad11[] = { 0x32, 0x00 };
        integer_failure<NUINT>(bad11, (FORMAT) (FORMAT_BINARY), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_nuint, 0x1d, "nuint invalid input 12");
    }
    {
        const UTF8_CODE_UNIT bad12[] = { 0x30, 0x78, 0x00 };
        integer_failure<NUINT>(bad12, (FORMAT) (FORMAT_HEXADECIMAL | FORMAT_RADIX_PREFIX), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_nuint, 0x1d, "nuint invalid input 13");
    }
    {
        const UTF8_CODE_UNIT bad13[] = { 0x66, 0x00 };
        integer_failure<NUINT>(bad13, (FORMAT) (FORMAT_HEXADECIMAL | FORMAT_RADIX_PREFIX), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_nuint, 0x1d, "nuint invalid input 14");
    }
    {
        const UTF8_CODE_UNIT bad14[] = { 0x31, 0x00 };
        integer_failure<NUINT>(bad14, (FORMAT) (FORMAT_FIXED), STATUS_CODE_ERROR_INVALID_ARGUMENT, 1, 1, utf8_to_nuint, 0x1d, "nuint invalid input 15");
    }
    integer_invalid_format<NUINT>(nuint_to_utf8, 0x1e, "nuint invalid format or precision");
#elif TARGET_SIZEOF_VOID_P == 4
    {
        const UTF8_CODE_UNIT text0[] = { 0x30, 0x00 };
        integer_case<NUINT>((NUINT) 0, text0, (FORMAT) (FORMAT_DEFAULT), 0, utf8_to_nuint, nuint_to_utf8, 0x1d, "nuint 0");
    }
    {
        const UTF8_CODE_UNIT text1[] = { 0x34, 0x32, 0x39, 0x34, 0x39, 0x36, 0x37, 0x32, 0x39, 0x35, 0x00 };
        integer_case<NUINT>(CATALYST_NUINT_MAX, text1, (FORMAT) (FORMAT_DEFAULT), 0, utf8_to_nuint, nuint_to_utf8, 0x1d, "nuint 4294967295");
    }
    {
        const UTF8_CODE_UNIT text2[] = { 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x00 };
        integer_case<NUINT>(CATALYST_NUINT_MAX, text2, (FORMAT) (FORMAT_BINARY), 0, utf8_to_nuint, nuint_to_utf8, 0x1d, "nuint 11111111111111111111111111111111");
    }
    {
        const UTF8_CODE_UNIT text3[] = { 0x33, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x00 };
        integer_case<NUINT>(CATALYST_NUINT_MAX, text3, (FORMAT) (FORMAT_OCTAL), 0, utf8_to_nuint, nuint_to_utf8, 0x1d, "nuint 37777777777");
    }
    {
        const UTF8_CODE_UNIT text4[] = { 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x00 };
        integer_case<NUINT>(CATALYST_NUINT_MAX, text4, (FORMAT) (FORMAT_HEXADECIMAL), 0, utf8_to_nuint, nuint_to_utf8, 0x1d, "nuint ffffffff");
    }
    {
        const UTF8_CODE_UNIT text5[] = { 0x2B, 0x30, 0x58, 0x30, 0x30, 0x30, 0x35, 0x00 };
        integer_case<NUINT>((NUINT) 5, text5, (FORMAT) (FORMAT_HEXADECIMAL | FORMAT_UPPERCASE | FORMAT_POSITIVE_SIGN | FORMAT_RADIX_PREFIX), 4, utf8_to_nuint, nuint_to_utf8, 0x1d, "nuint +0X0005");
    }
    {
        const UTF8_CODE_UNIT bad6[] = { 0x34, 0x32, 0x39, 0x34, 0x39, 0x36, 0x37, 0x32, 0x39, 0x36, 0x00 };
        integer_failure<NUINT>(bad6, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR, 3, 0, utf8_to_nuint, 0x1d, "nuint invalid input 7");
    }
    {
        const UTF8_CODE_UNIT bad7[] = { 0x2D, 0x31, 0x00 };
        integer_failure<NUINT>(bad7, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_nuint, 0x1d, "nuint invalid input 8");
    }
    {
        const UTF8_CODE_UNIT bad8[] = { 0x00 };
        integer_failure<NUINT>(bad8, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_nuint, 0x1d, "nuint invalid input 9");
    }
    {
        const UTF8_CODE_UNIT bad9[] = { 0x20, 0x31, 0x00 };
        integer_failure<NUINT>(bad9, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_nuint, 0x1d, "nuint invalid input 10");
    }
    {
        const UTF8_CODE_UNIT bad10[] = { 0x31, 0x78, 0x00 };
        integer_failure<NUINT>(bad10, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_nuint, 0x1d, "nuint invalid input 11");
    }
    {
        const UTF8_CODE_UNIT bad11[] = { 0x32, 0x00 };
        integer_failure<NUINT>(bad11, (FORMAT) (FORMAT_BINARY), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_nuint, 0x1d, "nuint invalid input 12");
    }
    {
        const UTF8_CODE_UNIT bad12[] = { 0x30, 0x78, 0x00 };
        integer_failure<NUINT>(bad12, (FORMAT) (FORMAT_HEXADECIMAL | FORMAT_RADIX_PREFIX), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_nuint, 0x1d, "nuint invalid input 13");
    }
    {
        const UTF8_CODE_UNIT bad13[] = { 0x66, 0x00 };
        integer_failure<NUINT>(bad13, (FORMAT) (FORMAT_HEXADECIMAL | FORMAT_RADIX_PREFIX), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_nuint, 0x1d, "nuint invalid input 14");
    }
    {
        const UTF8_CODE_UNIT bad14[] = { 0x31, 0x00 };
        integer_failure<NUINT>(bad14, (FORMAT) (FORMAT_FIXED), STATUS_CODE_ERROR_INVALID_ARGUMENT, 1, 1, utf8_to_nuint, 0x1d, "nuint invalid input 15");
    }
    integer_invalid_format<NUINT>(nuint_to_utf8, 0x1e, "nuint invalid format or precision");
#elif TARGET_SIZEOF_VOID_P == 8
    {
        const UTF8_CODE_UNIT text0[] = { 0x30, 0x00 };
        integer_case<NUINT>((NUINT) 0, text0, (FORMAT) (FORMAT_DEFAULT), 0, utf8_to_nuint, nuint_to_utf8, 0x1d, "nuint 0");
    }
    {
        const UTF8_CODE_UNIT text1[] = { 0x31, 0x38, 0x34, 0x34, 0x36, 0x37, 0x34, 0x34, 0x30, 0x37, 0x33, 0x37, 0x30, 0x39, 0x35, 0x35, 0x31, 0x36, 0x31, 0x35, 0x00 };
        integer_case<NUINT>(CATALYST_NUINT_MAX, text1, (FORMAT) (FORMAT_DEFAULT), 0, utf8_to_nuint, nuint_to_utf8, 0x1d, "nuint 18446744073709551615");
    }
    {
        const UTF8_CODE_UNIT text2[] = { 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x00 };
        integer_case<NUINT>(CATALYST_NUINT_MAX, text2, (FORMAT) (FORMAT_BINARY), 0, utf8_to_nuint, nuint_to_utf8, 0x1d, "nuint 1111111111111111111111111111111111111111111111111111111111111111");
    }
    {
        const UTF8_CODE_UNIT text3[] = { 0x31, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x37, 0x00 };
        integer_case<NUINT>(CATALYST_NUINT_MAX, text3, (FORMAT) (FORMAT_OCTAL), 0, utf8_to_nuint, nuint_to_utf8, 0x1d, "nuint 1777777777777777777777");
    }
    {
        const UTF8_CODE_UNIT text4[] = { 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x00 };
        integer_case<NUINT>(CATALYST_NUINT_MAX, text4, (FORMAT) (FORMAT_HEXADECIMAL), 0, utf8_to_nuint, nuint_to_utf8, 0x1d, "nuint ffffffffffffffff");
    }
    {
        const UTF8_CODE_UNIT text5[] = { 0x2B, 0x30, 0x58, 0x30, 0x30, 0x30, 0x35, 0x00 };
        integer_case<NUINT>((NUINT) 5, text5, (FORMAT) (FORMAT_HEXADECIMAL | FORMAT_UPPERCASE | FORMAT_POSITIVE_SIGN | FORMAT_RADIX_PREFIX), 4, utf8_to_nuint, nuint_to_utf8, 0x1d, "nuint +0X0005");
    }
    {
        const UTF8_CODE_UNIT bad6[] = { 0x31, 0x38, 0x34, 0x34, 0x36, 0x37, 0x34, 0x34, 0x30, 0x37, 0x33, 0x37, 0x30, 0x39, 0x35, 0x35, 0x31, 0x36, 0x31, 0x36, 0x00 };
        integer_failure<NUINT>(bad6, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR, 3, 0, utf8_to_nuint, 0x1d, "nuint invalid input 7");
    }
    {
        const UTF8_CODE_UNIT bad7[] = { 0x2D, 0x31, 0x00 };
        integer_failure<NUINT>(bad7, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_nuint, 0x1d, "nuint invalid input 8");
    }
    {
        const UTF8_CODE_UNIT bad8[] = { 0x00 };
        integer_failure<NUINT>(bad8, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_nuint, 0x1d, "nuint invalid input 9");
    }
    {
        const UTF8_CODE_UNIT bad9[] = { 0x20, 0x31, 0x00 };
        integer_failure<NUINT>(bad9, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_nuint, 0x1d, "nuint invalid input 10");
    }
    {
        const UTF8_CODE_UNIT bad10[] = { 0x31, 0x78, 0x00 };
        integer_failure<NUINT>(bad10, (FORMAT) (FORMAT_DEFAULT), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_nuint, 0x1d, "nuint invalid input 11");
    }
    {
        const UTF8_CODE_UNIT bad11[] = { 0x32, 0x00 };
        integer_failure<NUINT>(bad11, (FORMAT) (FORMAT_BINARY), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_nuint, 0x1d, "nuint invalid input 12");
    }
    {
        const UTF8_CODE_UNIT bad12[] = { 0x30, 0x78, 0x00 };
        integer_failure<NUINT>(bad12, (FORMAT) (FORMAT_HEXADECIMAL | FORMAT_RADIX_PREFIX), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_nuint, 0x1d, "nuint invalid input 13");
    }
    {
        const UTF8_CODE_UNIT bad13[] = { 0x66, 0x00 };
        integer_failure<NUINT>(bad13, (FORMAT) (FORMAT_HEXADECIMAL | FORMAT_RADIX_PREFIX), STATUS_CODE_ERROR_MALFORMED_INPUT, 2, 0, utf8_to_nuint, 0x1d, "nuint invalid input 14");
    }
    {
        const UTF8_CODE_UNIT bad14[] = { 0x31, 0x00 };
        integer_failure<NUINT>(bad14, (FORMAT) (FORMAT_FIXED), STATUS_CODE_ERROR_INVALID_ARGUMENT, 1, 1, utf8_to_nuint, 0x1d, "nuint invalid input 15");
    }
    integer_invalid_format<NUINT>(nuint_to_utf8, 0x1e, "nuint invalid format or precision");
#endif
}

static void test_binary() {
    const BYTE data[] = { 0x00, 0xAF, 0xFF };
    const UTF8_CODE_UNIT hex[] = { 0x30, 0x30, 0x41, 0x46, 0x46, 0x46, 0x00 };
    const UTF8_CODE_UNIT lower[] = { 0x30, 0x30, 0x61, 0x66, 0x66, 0x66, 0x00 };
    const UTF8_CODE_UNIT bad_high[] = { 0x47, 0x30, 0x00 };
    const UTF8_CODE_UNIT bad_low[] = { 0x30, 0x47, 0x00 };
    const UTF8_CODE_UNIT odd[] = { 0x30, 0x00 };
    const UTF8_CODE_UNIT empty[] = { 0x00 };
    UTF8_CODE_UNIT output[16];
    BYTE decoded[8];
    NUINT produced = 7;
    fill(output, 16);
    check_result(bytes_to_hex(data, 3, output, 7), STATUS_CODE_SUCCESS, 0x1F, 2, 0, "hex encode");
    check(equal_units(output, hex, 7), "hex expected");
    check(unchanged(output + 7, 9), "hex guard");
    fill(output, 16);
    check_result(bytes_to_hex(data, 3, output, 6), STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x1F, 1, 0, "hex encode capacity");
    check(unchanged(output, 16), "hex encode failure preserves output");
    check_result(bytes_to_hex(data, 0, output, 1), STATUS_CODE_SUCCESS, 0x1F, 2, 0, "empty hex encode");
    check(output[0] == 0 ? TRUE : FALSE, "empty hex text");
    for (BYTE i = 0; i < 2; ++i) {
        fill(decoded, 8);
        check_result(hex_to_bytes(i == 0 ? hex : lower, decoded, 3, &produced), STATUS_CODE_SUCCESS, 0x20, 4, 0, "hex decode");
        check(produced == 3 && decoded[0] == 0 && decoded[1] == 0xAF && decoded[2] == 0xFF ? TRUE : FALSE, "hex bytes");
        check(unchanged(decoded + 3, 5), "hex decode guard");
    }
    fill(decoded, 8);
    produced = 7;
    check_result(hex_to_bytes(bad_high, decoded, 8, &produced), STATUS_CODE_ERROR_MALFORMED_INPUT, 0x20, 1, 0, "hex invalid high");
    check_result(hex_to_bytes(bad_low, decoded, 8, &produced), STATUS_CODE_ERROR_MALFORMED_INPUT, 0x20, 2, 0, "hex invalid low");
    check_result(hex_to_bytes(odd, decoded, 8, &produced), STATUS_CODE_ERROR_MALFORMED_INPUT, 0x20, 2, 0, "odd hex");
    check_result(hex_to_bytes(hex, decoded, 2, &produced), STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x20, 3, 0, "hex decode capacity");
    check(produced == 7 && unchanged(decoded, 8) ? TRUE : FALSE, "hex decode failure preserves output and count");
    check_result(hex_to_bytes(empty, decoded, 0, &produced), STATUS_CODE_SUCCESS, 0x20, 4, 0, "empty hex decode");
    check(produced == 0 && unchanged(decoded, 8) ? TRUE : FALSE, "empty hex decode count");

    const BYTE plain[] = { 0x66, 0x6F, 0x6F, 0x62, 0x61, 0x72 };
    const UTF8_CODE_UNIT b64_0[] = { 0x00 };
    const UTF8_CODE_UNIT b64_1[] = { 0x5A, 0x67, 0x3D, 0x3D, 0x00 };
    const UTF8_CODE_UNIT b64_2[] = { 0x5A, 0x6D, 0x38, 0x3D, 0x00 };
    const UTF8_CODE_UNIT b64_3[] = { 0x5A, 0x6D, 0x39, 0x76, 0x00 };
    const UTF8_CODE_UNIT b64_4[] = { 0x5A, 0x6D, 0x39, 0x76, 0x59, 0x67, 0x3D, 0x3D, 0x00 };
    const UTF8_CODE_UNIT b64_5[] = { 0x5A, 0x6D, 0x39, 0x76, 0x59, 0x6D, 0x45, 0x3D, 0x00 };
    const UTF8_CODE_UNIT b64_6[] = { 0x5A, 0x6D, 0x39, 0x76, 0x59, 0x6D, 0x46, 0x79, 0x00 };
    const UTF8 vectors[] = { b64_0, b64_1, b64_2, b64_3, b64_4, b64_5, b64_6 };
    for (BYTE n = 0; n <= 6; ++n) {
        NUINT capacity = extent(vectors[n]);
        fill(output, 16);
        check_result(bytes_to_base64(plain, n, output, capacity), STATUS_CODE_SUCCESS, 0x21, 2, 0, "Base64 RFC vector encode");
        check(equal_units(output, vectors[n], capacity), "Base64 expected text");
        check(unchanged(output + capacity, (NUINT) (16 - capacity)), "Base64 encode guard");
        fill(decoded, 8);
        produced = 7;
        check_result(base64_to_bytes(vectors[n], decoded, n, &produced), STATUS_CODE_SUCCESS, 0x22, 3, 0, "Base64 RFC vector decode");
        check(produced == n ? TRUE : FALSE, "Base64 produced count");
        for (BYTE i = 0; i < n; ++i) check(decoded[i] == plain[i] ? TRUE : FALSE, "Base64 decoded byte");
        check(unchanged(decoded + n, (NUINT) (8 - n)), "Base64 decode guard");
        fill(output, 16);
        check_result(bytes_to_base64(plain, n, output, (NUINT) (capacity - 1)), STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x21, 1, 0, "Base64 encode capacity");
        check(unchanged(output, 16), "Base64 failure preserves output");
    }
    {
        const UTF8_CODE_UNIT malformed[] = { 0x5A, 0x00 };
        fill(decoded, 8);
        produced = 7;
        check_result(base64_to_bytes(malformed, decoded, 8, &produced), STATUS_CODE_ERROR_MALFORMED_INPUT, 0x22, 1, 0, "malformed Base64 0");
        check(produced == 7 && unchanged(decoded, 8) ? TRUE : FALSE, "Base64 malformed preserves output and count");
    }
    {
        const UTF8_CODE_UNIT malformed[] = { 0x5A, 0x67, 0x3D, 0x00 };
        fill(decoded, 8);
        produced = 7;
        check_result(base64_to_bytes(malformed, decoded, 8, &produced), STATUS_CODE_ERROR_MALFORMED_INPUT, 0x22, 1, 0, "malformed Base64 1");
        check(produced == 7 && unchanged(decoded, 8) ? TRUE : FALSE, "Base64 malformed preserves output and count");
    }
    {
        const UTF8_CODE_UNIT malformed[] = { 0x5A, 0x68, 0x3D, 0x3D, 0x00 };
        fill(decoded, 8);
        produced = 7;
        check_result(base64_to_bytes(malformed, decoded, 8, &produced), STATUS_CODE_ERROR_MALFORMED_INPUT, 0x22, 1, 0, "malformed Base64 2");
        check(produced == 7 && unchanged(decoded, 8) ? TRUE : FALSE, "Base64 malformed preserves output and count");
    }
    {
        const UTF8_CODE_UNIT malformed[] = { 0x5A, 0x6D, 0x39, 0x3D, 0x00 };
        fill(decoded, 8);
        produced = 7;
        check_result(base64_to_bytes(malformed, decoded, 8, &produced), STATUS_CODE_ERROR_MALFORMED_INPUT, 0x22, 1, 0, "malformed Base64 3");
        check(produced == 7 && unchanged(decoded, 8) ? TRUE : FALSE, "Base64 malformed preserves output and count");
    }
    {
        const UTF8_CODE_UNIT malformed[] = { 0x5A, 0x67, 0x3D, 0x3D, 0x3D, 0x00 };
        fill(decoded, 8);
        produced = 7;
        check_result(base64_to_bytes(malformed, decoded, 8, &produced), STATUS_CODE_ERROR_MALFORMED_INPUT, 0x22, 1, 0, "malformed Base64 4");
        check(produced == 7 && unchanged(decoded, 8) ? TRUE : FALSE, "Base64 malformed preserves output and count");
    }
    {
        const UTF8_CODE_UNIT malformed[] = { 0x5A, 0x67, 0x3D, 0x3D, 0x41, 0x41, 0x41, 0x41, 0x00 };
        fill(decoded, 8);
        produced = 7;
        check_result(base64_to_bytes(malformed, decoded, 8, &produced), STATUS_CODE_ERROR_MALFORMED_INPUT, 0x22, 1, 0, "malformed Base64 5");
        check(produced == 7 && unchanged(decoded, 8) ? TRUE : FALSE, "Base64 malformed preserves output and count");
    }
    {
        const UTF8_CODE_UNIT malformed[] = { 0x20, 0x5A, 0x67, 0x3D, 0x00 };
        fill(decoded, 8);
        produced = 7;
        check_result(base64_to_bytes(malformed, decoded, 8, &produced), STATUS_CODE_ERROR_MALFORMED_INPUT, 0x22, 1, 0, "malformed Base64 6");
        check(produced == 7 && unchanged(decoded, 8) ? TRUE : FALSE, "Base64 malformed preserves output and count");
    }
    {
        const UTF8_CODE_UNIT malformed[] = { 0x3D, 0x3D, 0x3D, 0x3D, 0x00 };
        fill(decoded, 8);
        produced = 7;
        check_result(base64_to_bytes(malformed, decoded, 8, &produced), STATUS_CODE_ERROR_MALFORMED_INPUT, 0x22, 1, 0, "malformed Base64 7");
        check(produced == 7 && unchanged(decoded, 8) ? TRUE : FALSE, "Base64 malformed preserves output and count");
    }
    {
        const UTF8_CODE_UNIT malformed[] = { 0x5A, 0x67, 0x2D, 0x5F, 0x00 };
        fill(decoded, 8);
        produced = 7;
        check_result(base64_to_bytes(malformed, decoded, 8, &produced), STATUS_CODE_ERROR_MALFORMED_INPUT, 0x22, 1, 0, "malformed Base64 8");
        check(produced == 7 && unchanged(decoded, 8) ? TRUE : FALSE, "Base64 malformed preserves output and count");
    }
    fill(decoded, 8);
    produced = 7;
    check_result(base64_to_bytes(b64_6, decoded, 5, &produced), STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x22, 2, 0, "Base64 decode capacity");
    check(produced == 7 && unchanged(decoded, 8) ? TRUE : FALSE, "Base64 capacity preserves output and count");
}

#if CATALYST_SUPPORTS_SINGLE || CATALYST_SUPPORTS_DOUBLE
template<typename T>
static void real_format_case(T value, FORMAT format, NUINT precision, UTF8 expected, RESULT (*write)(T, FORMAT, NUINT, UTF8W, NUINT), CONTEXT_CODE context, const char* name) {
    UTF8_CODE_UNIT output[72];
    NUINT capacity = extent(expected);
    fill(output, (NUINT) sizeof(output));
    check_result(write(value, format, precision, output, capacity), STATUS_CODE_SUCCESS, context, 4, 0, name);
    check(equal_units(output, expected, capacity), name);
    check(unchanged(output + capacity, (NUINT) (sizeof(output) - capacity)), name);
    fill(output, (NUINT) sizeof(output));
    check_result(write(value, format, precision, output, (NUINT) (capacity - 1)), STATUS_CODE_ERROR_BUFFER_OVERFLOW, context, 3, 0, name);
    check(unchanged(output, (NUINT) sizeof(output)), name);
}

template<typename T>
static void real_parse_case(UTF8 text, T expected, RESULT (*parse)(UTF8, T*), CONTEXT_CODE context, const char* name) {
    T value = (T) 7;
    check_result(parse(text, &value), STATUS_CODE_SUCCESS, context, 4, 0, name);
    check(value == expected ? TRUE : FALSE, name);
}

template<typename T>
static void real_roundtrip(T value, RESULT (*parse)(UTF8, T*), RESULT (*write)(T, FORMAT, NUINT, UTF8W, NUINT), CONTEXT_CODE context) {
    UTF8_CODE_UNIT output[72];
    fill(output, (NUINT) sizeof(output));
    T decoded = (T) 0;
    RESULT result = write(value, FORMAT_DEFAULT, 0, output, (NUINT) sizeof(output));
    check_result(result, STATUS_CODE_SUCCESS, (CONTEXT_CODE) (context + 1), 4, 0, "real round-trip formatting");
    if (!status_code_is_success(result.status)) return;
    check_result(parse(output, &decoded), STATUS_CODE_SUCCESS, context, 4, 0, "real round-trip parsing");
    check(decoded == value ? TRUE : FALSE, "real round-trip value");
}

template<typename T>
static void real_cases(RESULT (*parse)(UTF8, T*), RESULT (*write)(T, FORMAT, NUINT, UTF8W, NUINT), CONTEXT_CODE context, T reference, const BYTE* reference_bits, const BYTE* infinity_bits) {
    // Construct IEEE 754 test inputs independently of the conversion routines and standard-library special values.
    T infinity = (T) 0;
    T denorm = (T) 0;
    const unsigned char* native = (const unsigned char*) &reference;
    unsigned char* inf_storage = (unsigned char*) &infinity;
    unsigned char* denorm_storage = (unsigned char*) &denorm;
    const NUINT count = (NUINT) sizeof(T);
    for (NUINT i = 0; i < count; ++i) {
        NUINT position = 0;
        while (position < count && reference_bits[position] != native[i]) ++position;
        if (position == count) {
            check(FALSE, "IEEE 754 test input layout");
            return;
        }
        inf_storage[i] = infinity_bits[position];
        denorm_storage[i] = position == 0 ? 1 : 0;
    }
    const UTF8_CODE_UNIT half[] = { 0x2D, 0x31, 0x32, 0x2E, 0x35, 0x65, 0x31, 0x00 };
    const UTF8_CODE_UNIT zero[] = { 0x2D, 0x30, 0x00 };
    const UTF8_CODE_UNIT inf[] = { 0x49, 0x6E, 0x66, 0x69, 0x6E, 0x69, 0x74, 0x79, 0x00 };
    const UTF8_CODE_UNIT nan[] = { 0x4E, 0x61, 0x4E, 0x00 };
    const UTF8_CODE_UNIT fixed1[] = { 0x31, 0x2E, 0x31, 0x32, 0x00 };
    const UTF8_CODE_UNIT fixed2[] = { 0x31, 0x2E, 0x33, 0x38, 0x00 };
    const UTF8_CODE_UNIT padded[] = { 0x2B, 0x33, 0x2E, 0x35, 0x30, 0x30, 0x00 };
    const UTF8_CODE_UNIT sci[] = { 0x31, 0x2E, 0x32, 0x35, 0x45, 0x33, 0x00 };
    const UTF8_CODE_UNIT simple[] = { 0x30, 0x2E, 0x31, 0x00 };
    const UTF8_CODE_UNIT special[] = { 0x2D, 0x49, 0x4E, 0x46, 0x49, 0x4E, 0x49, 0x54, 0x59, 0x00 };
    CONTEXT_CODE out = (CONTEXT_CODE) (context + 1);
    real_parse_case<T>(half, (T) -125, parse, context, "real signed exponent");
    real_parse_case<T>(inf, infinity, parse, context, "real infinity");
    T value = (T) 7;
    check_result(parse(nan, &value), STATUS_CODE_SUCCESS, context, 4, 0, "parse NaN");
    check(value != value ? TRUE : FALSE, "NaN value");
    check_result(parse(zero, &value), STATUS_CODE_SUCCESS, context, 4, 0, "parse negative zero");
    real_format_case<T>(value, FORMAT_DEFAULT, 0, zero, write, out, "preserve signed zero");
    real_format_case<T>((T) 1.125, FORMAT_FIXED, 2, fixed1, write, out, "fixed even midpoint");
    real_format_case<T>((T) 1.375, FORMAT_FIXED, 2, fixed2, write, out, "fixed odd midpoint");
    real_format_case<T>((T) 3.5, (FORMAT) (FORMAT_FIXED | FORMAT_TRAILING_ZEROS | FORMAT_POSITIVE_SIGN), 3, padded, write, out, "fixed trailing zeros and sign");
    real_format_case<T>((T) 1250, (FORMAT) (FORMAT_SCIENTIFIC | FORMAT_UPPERCASE), 2, sci, write, out, "scientific notation");
    real_format_case<T>((T) 0.1, FORMAT_DEFAULT, 0, simple, write, out, "shortest round-trip");
    real_format_case<T>(-infinity, FORMAT_UPPERCASE, 0, special, write, out, "negative infinity");
    real_roundtrip<T>(std::numeric_limits<T>::max(), parse, write, context);
    real_roundtrip<T>(std::numeric_limits<T>::min(), parse, write, context);
    real_roundtrip<T>(denorm, parse, write, context);
    real_roundtrip<T>((T) -0.1, parse, write, context);
    {
        const UTF8_CODE_UNIT malformed[] = { 0x00 };
        value = (T) 7;
        check_result(parse(malformed, &value), STATUS_CODE_ERROR_MALFORMED_INPUT, context, 2, 0, "real malformed 0");
        check(value == (T) 7 ? TRUE : FALSE, "malformed real preserves value");
    }
    {
        const UTF8_CODE_UNIT malformed[] = { 0x2E, 0x00 };
        value = (T) 7;
        check_result(parse(malformed, &value), STATUS_CODE_ERROR_MALFORMED_INPUT, context, 2, 0, "real malformed 1");
        check(value == (T) 7 ? TRUE : FALSE, "malformed real preserves value");
    }
    {
        const UTF8_CODE_UNIT malformed[] = { 0x31, 0x65, 0x00 };
        value = (T) 7;
        check_result(parse(malformed, &value), STATUS_CODE_ERROR_MALFORMED_INPUT, context, 2, 0, "real malformed 2");
        check(value == (T) 7 ? TRUE : FALSE, "malformed real preserves value");
    }
    {
        const UTF8_CODE_UNIT malformed[] = { 0x31, 0x65, 0x2B, 0x00 };
        value = (T) 7;
        check_result(parse(malformed, &value), STATUS_CODE_ERROR_MALFORMED_INPUT, context, 2, 0, "real malformed 3");
        check(value == (T) 7 ? TRUE : FALSE, "malformed real preserves value");
    }
    {
        const UTF8_CODE_UNIT malformed[] = { 0x31, 0x2E, 0x32, 0x2E, 0x33, 0x00 };
        value = (T) 7;
        check_result(parse(malformed, &value), STATUS_CODE_ERROR_MALFORMED_INPUT, context, 2, 0, "real malformed 4");
        check(value == (T) 7 ? TRUE : FALSE, "malformed real preserves value");
    }
    {
        const UTF8_CODE_UNIT malformed[] = { 0x20, 0x31, 0x00 };
        value = (T) 7;
        check_result(parse(malformed, &value), STATUS_CODE_ERROR_MALFORMED_INPUT, context, 2, 0, "real malformed 5");
        check(value == (T) 7 ? TRUE : FALSE, "malformed real preserves value");
    }
    {
        const UTF8_CODE_UNIT malformed[] = { 0x31, 0x20, 0x00 };
        value = (T) 7;
        check_result(parse(malformed, &value), STATUS_CODE_ERROR_MALFORMED_INPUT, context, 2, 0, "real malformed 6");
        check(value == (T) 7 ? TRUE : FALSE, "malformed real preserves value");
    }
    {
        const UTF8_CODE_UNIT malformed[] = { 0x30, 0x78, 0x31, 0x00 };
        value = (T) 7;
        check_result(parse(malformed, &value), STATUS_CODE_ERROR_MALFORMED_INPUT, context, 2, 0, "real malformed 7");
        check(value == (T) 7 ? TRUE : FALSE, "malformed real preserves value");
    }
    {
        const UTF8_CODE_UNIT malformed[] = { 0x49, 0x6E, 0x66, 0x69, 0x6E, 0x69, 0x74, 0x79, 0x78, 0x00 };
        value = (T) 7;
        check_result(parse(malformed, &value), STATUS_CODE_ERROR_MALFORMED_INPUT, context, 2, 0, "real malformed 8");
        check(value == (T) 7 ? TRUE : FALSE, "malformed real preserves value");
    }
    {
        const UTF8_CODE_UNIT range[] = { 0x31, 0x65, 0x39, 0x39, 0x39, 0x39, 0x00 };
        value = (T) 7;
        check_result(parse(range, &value), STATUS_CODE_ERROR, context, 3, 0, "real range failure");
        check(value == (T) 7 ? TRUE : FALSE, "real range preserves value");
    }
    {
        const UTF8_CODE_UNIT range[] = { 0x31, 0x65, 0x2D, 0x39, 0x39, 0x39, 0x39, 0x00 };
        value = (T) 7;
        check_result(parse(range, &value), STATUS_CODE_ERROR, context, 3, 0, "real range failure");
        check(value == (T) 7 ? TRUE : FALSE, "real range preserves value");
    }
    UTF8_CODE_UNIT output[8];
    fill(output, 8);
    check_result(write((T) 1, FORMAT_HEXADECIMAL, 0, output, 8), STATUS_CODE_ERROR_INVALID_ARGUMENT, out, 2, 1, "real invalid radix");
    check_result(write((T) 1, FORMAT_NOTATION_MASK, 0, output, 8), STATUS_CODE_ERROR_INVALID_ARGUMENT, out, 2, 1, "real reserved notation");
    check(unchanged(output, 8), "real invalid format preserves output");
}
#endif

#if CATALYST_SUPPORTS_SINGLE
static void test_single() {
    const UTF8_CODE_UNIT midpoint[] = { 0x31, 0x2E, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x35, 0x39, 0x36, 0x30, 0x34, 0x36, 0x34, 0x34, 0x37, 0x37, 0x35, 0x33, 0x39, 0x30, 0x36, 0x32, 0x35, 0x00 };
    const UTF8_CODE_UNIT above[] = { 0x31, 0x2E, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x35, 0x39, 0x36, 0x30, 0x34, 0x36, 0x34, 0x34, 0x37, 0x37, 0x35, 0x33, 0x39, 0x30, 0x36, 0x32, 0x36, 0x00 };
    const BYTE reference_bits[] = { 0x45, 0x23, 0x81, 0x3F };
    const BYTE infinity_bits[] = { 0x00, 0x00, 0x80, 0x7F };
    real_cases<SINGLE>(utf8_to_single, single_to_utf8, 0x15, (SINGLE) 1.00888884067535400390625, reference_bits, infinity_bits);
    real_parse_case<SINGLE>(midpoint, (SINGLE) 1, utf8_to_single, 0x15, "single exact midpoint");
    real_parse_case<SINGLE>(above, (SINGLE) 1.00000011920928955078125, utf8_to_single, 0x15, "single above midpoint");
}
#endif

#if CATALYST_SUPPORTS_DOUBLE
static void test_double() {
#if TARGET_SIZEOF_VOID_P > 1
    const UTF8_CODE_UNIT midpoint[] = { 0x31, 0x2E, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x31, 0x31, 0x31, 0x30, 0x32, 0x32, 0x33, 0x30, 0x32, 0x34, 0x36, 0x32, 0x35, 0x31, 0x35, 0x36, 0x35, 0x34, 0x30, 0x34, 0x32, 0x33, 0x36, 0x33, 0x31, 0x36, 0x36, 0x38, 0x30, 0x39, 0x30, 0x38, 0x32, 0x30, 0x33, 0x31, 0x32, 0x35, 0x00 };
    const UTF8_CODE_UNIT above[] = { 0x31, 0x2E, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x31, 0x31, 0x31, 0x30, 0x32, 0x32, 0x33, 0x30, 0x32, 0x34, 0x36, 0x32, 0x35, 0x31, 0x35, 0x36, 0x35, 0x34, 0x30, 0x34, 0x32, 0x33, 0x36, 0x33, 0x31, 0x36, 0x36, 0x38, 0x30, 0x39, 0x30, 0x38, 0x32, 0x30, 0x33, 0x31, 0x32, 0x36, 0x00 };
    const BYTE reference_bits[] = { 0xCD, 0xAB, 0x89, 0x67, 0x45, 0x23, 0xF1, 0x3F };
    const BYTE infinity_bits[] = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xF0, 0x7F };
    real_cases<DOUBLE>(utf8_to_double, double_to_utf8, 0x17, (DOUBLE) 1.0711111111111109028826149369706399738788604736328125, reference_bits, infinity_bits);
    real_parse_case<DOUBLE>(midpoint, (DOUBLE) 1, utf8_to_double, 0x17, "double exact midpoint");
    real_parse_case<DOUBLE>(above, (DOUBLE) 1.0000000000000002220446049250313080847263336181640625, utf8_to_double, 0x17, "double above midpoint");
#else
    const UTF8_CODE_UNIT one[] = { 0x31, 0x00 };
    DOUBLE value = (DOUBLE) 7;
    UTF8_CODE_UNIT output[8];
    fill(output, 8);
    check_result(utf8_to_double(one, &value), STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED, 0x17, 5, 0, "double workspace unavailable");
    check_result(double_to_utf8((DOUBLE) 1, FORMAT_DEFAULT, 0, output, 8), STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED, 0x18, 5, 0, "double workspace unavailable");
    check(value == (DOUBLE) 7 && unchanged(output, 8) ? TRUE : FALSE, "double unavailable preserves output");
#endif
}
#endif

int main() {
    std::printf("CATCVLIB Tests\n\n--- Format ABI ---\n");
    check(sizeof(FORMAT) == 1 && FORMAT_DEFAULT == 0 && FORMAT_RADIX_MASK == 0x03 && FORMAT_NOTATION_MASK == 0x0C && FORMAT_OPTIONS_MASK == 0xF0 ? TRUE : FALSE, "format ABI");
    std::printf("\n--- BIT and BOOL conversions ---\n");
    test_logical();
    std::printf("\n--- NIBBLE conversions ---\n");
    test_nibble();
    std::printf("\n--- BYTE conversions ---\n");
    test_byte();
    std::printf("\n--- SBYTE conversions ---\n");
    test_sbyte();
#if CATALYST_SUPPORTS_16BIT
    std::printf("\n--- SHORT conversions ---\n");
    test_short();
#endif
#if CATALYST_SUPPORTS_16BIT
    std::printf("\n--- USHORT conversions ---\n");
    test_ushort();
#endif
#if CATALYST_SUPPORTS_32BIT
    std::printf("\n--- INT conversions ---\n");
    test_int();
#endif
#if CATALYST_SUPPORTS_32BIT
    std::printf("\n--- UINT conversions ---\n");
    test_uint();
#endif
#if CATALYST_SUPPORTS_64BIT
    std::printf("\n--- LONG conversions ---\n");
    test_long();
#endif
#if CATALYST_SUPPORTS_64BIT
    std::printf("\n--- ULONG conversions ---\n");
    test_ulong();
#endif
    std::printf("\n--- NINT conversions ---\n");
    test_nint();
    std::printf("\n--- NUINT conversions ---\n");
    test_nuint();
    std::printf("\n--- Hexadecimal and Base64 conversions ---\n");
    test_binary();
#if CATALYST_SUPPORTS_SINGLE
    std::printf("\n--- SINGLE conversions ---\n");
    test_single();
#endif
#if CATALYST_SUPPORTS_DOUBLE
    std::printf("\n--- DOUBLE conversions ---\n");
    test_double();
#endif
    std::printf("\n--- Direct C ABI ---\n");
    // Exercise the C ABI directly in addition to every C++ wrapper.
    const UTF8_CODE_UNIT one[] = { 0x31, 0x00 };
    CATALYST_BYTE value = 0;
    check_result(catcv_utf8_to_byte(one, CATCVLIB_FORMAT_DEFAULT, &value), STATUS_CODE_SUCCESS, 0x05, 4, 0, "C ABI");
    check(value == 1 ? TRUE : FALSE, "C ABI value");
    if (failed != 0) {
        std::printf("\n%lu of %lu CATCVLIB checks failed.\n", failed, checks);
        return 1;
    }
    std::printf("\nAll %lu CATCVLIB checks passed.\n", checks);
    return 0;
}
