#include <cstdio>
#include <limits>

#include "catalyst.hpp"
#include "cattelib.hpp"

using namespace catalyst;

static BYTE utf16le_byte(const UTF16LE_CODE_UNIT& unit, BYTE index) {
#if CATALYST_SUPPORTS_16BIT
    return index == 0 ? (BYTE) unit.value : (BYTE) (unit.value >> 8);
#else
    return index == 0 ? unit.lsb : unit.msb;
#endif
}

struct Cp1252EncodeTest {
    const char* name;
    BYTE byte0;
    BYTE byte1;
    BYTE byte2;
    BYTE byte3;
    BYTE expectedCodeunit;
    STATUS_CODE expectedStatus;
    OPERATION_CODE expectedOperation;
};

struct Cp1252DecodeTest {
    const char* name;
    BYTE codeunit;
    BYTE expectedByte0;
    BYTE expectedByte1;
    BYTE expectedByte2;
    BYTE expectedByte3;
    STATUS_CODE expectedStatus;
    OPERATION_CODE expectedOperation;
};

struct Utf8EncodeTest {
    const char* name;
    BYTE byte0;
    BYTE byte1;
    BYTE byte2;
    BYTE byte3;
    BYTE expected0;
    BYTE expected1;
    BYTE expected2;
    BYTE expected3;
    NUINT expectedProduced;
    STATUS_CODE expectedStatus;
    OPERATION_CODE expectedOperation;
};

struct Utf8DecodeTest {
    const char* name;
    BYTE input0;
    BYTE input1;
    BYTE input2;
    BYTE input3;
    BYTE expectedByte0;
    BYTE expectedByte1;
    BYTE expectedByte2;
    BYTE expectedByte3;
    NUINT expectedConsumed;
    STATUS_CODE expectedStatus;
    OPERATION_CODE expectedOperation;
    DETAIL_CODE expectedDetail;
};

struct Utf16leEncodeTest {
    const char* name;
    BYTE byte0;
    BYTE byte1;
    BYTE byte2;
    BYTE byte3;
    BYTE expected0msb;
    BYTE expected0lsb;
    BYTE expected1msb;
    BYTE expected1lsb;
    NUINT expectedProduced;
    STATUS_CODE expectedStatus;
    OPERATION_CODE expectedOperation;
};

struct Utf16leDecodeTest {
    const char* name;
    BYTE input0msb;
    BYTE input0lsb;
    BYTE input1msb;
    BYTE input1lsb;
    BYTE expectedByte0;
    BYTE expectedByte1;
    BYTE expectedByte2;
    BYTE expectedByte3;
    NUINT expectedConsumed;
    STATUS_CODE expectedStatus;
    OPERATION_CODE expectedOperation;
};

// Read logical bytes, not the target-dependent object layout.
static BYTE codepoint_byte(const CATALYST_CODEPOINT& codepoint, BYTE index) {
#if CATALYST_SUPPORTS_32BIT
    return (BYTE) (codepoint.value >> ((BYTE) ((3 - index) * 8)));
#else
    switch (index) {
        case 0: return codepoint.byte0;
        case 1: return codepoint.byte1;
        case 2: return codepoint.byte2;
        default: return codepoint.byte3;
    }
#endif
}

int main() {
    int failed = 0;
    RESULT result;

    // ------------------------------------------------------------
    // ASCII Encode
    // ------------------------------------------------------------
    {
        CODEPOINT codepoint(0, 0, 0, (BYTE) 'A');
        BYTE output[1] = { 0 };

        result = ascii_encode(codepoint, output);

        if (
            output[0] != (BYTE) 'A' ||
            result.status != STATUS_CODE_SUCCESS || result.context != 0x01 || result.operation != 0x04 || result.detail != 0
        ) {
            std::printf("FAIL: catte_ascii_encode U+0041\n");
            failed++;
        } else {
            std::printf("PASS: catte_ascii_encode U+0041 -> 'A'\n");
        }
    }

    {
        CODEPOINT codepoint(0, 0, 0, (BYTE) 0x80);
        BYTE output[1] = { 0 };

        result = ascii_encode(codepoint, output);

        if (
            output[0] != (BYTE) 0x3F ||
            result.status != STATUS_CODE_WARNING_PARTIAL || result.context != 0x01 || result.operation != 0x02 || result.detail != 0
        ) {
            std::printf("FAIL: catte_ascii_encode U+0080\n");
            failed++;
        } else {
            std::printf("PASS: catte_ascii_encode U+0080 -> '?'\n");
        }
    }

    // ------------------------------------------------------------
    // ASCII Decode
    // ------------------------------------------------------------
    {
        BYTE input[1] = { (BYTE) 'Z' };
        CODEPOINT codepoint(0xFF, 0xFF, 0xFF, 0xFF);

        codepoint = ascii_decode(input);

        if (
            codepoint_byte(codepoint, 0) != 0 ||
            codepoint_byte(codepoint, 1) != 0 ||
            codepoint_byte(codepoint, 2) != 0 ||
            codepoint_byte(codepoint, 3) != (BYTE) 'Z'
        ) {
            std::printf("FAIL: catte_ascii_decode 'Z'\n");
            failed++;
        } else {
            std::printf("PASS: catte_ascii_decode 'Z' -> U+005A\n");
        }
    }

    // ------------------------------------------------------------
    // ASCII Length
    // ------------------------------------------------------------
    {
        BYTE input[] = { 'H', 'e', 'l', 'l', 'o', '\0' };
        NUINT length = 0;

        length = ascii_length(input);

        if (
            length != 5
        ) {
            std::printf("FAIL: catte_ascii_length \"Hello\"\n");
            failed++;
        } else {
            std::printf("PASS: catte_ascii_length \"Hello\" -> 5\n");
        }
    }

    // ------------------------------------------------------------
    // CP1252 Encode
    // ------------------------------------------------------------
    {
        Cp1252EncodeTest tests[] = {
            { "U+0000", 0x00, 0x00, 0x00, 0x00, 0x00, STATUS_CODE_SUCCESS, 0x02 },
            { "U+0041", 0x00, 0x00, 0x00, 0x41, 0x41, STATUS_CODE_SUCCESS, 0x02 },
            { "U+007F", 0x00, 0x00, 0x00, 0x7F, 0x7F, STATUS_CODE_SUCCESS, 0x02 },
            { "U+00A0", 0x00, 0x00, 0x00, 0xA0, 0xA0, STATUS_CODE_SUCCESS, 0x02 },
            { "U+00FF", 0x00, 0x00, 0x00, 0xFF, 0xFF, STATUS_CODE_SUCCESS, 0x02 },

            { "U+20AC", 0x00, 0x00, 0x20, 0xAC, 0x80, STATUS_CODE_SUCCESS, 0x1C },
            { "U+201A", 0x00, 0x00, 0x20, 0x1A, 0x82, STATUS_CODE_SUCCESS, 0x11 },
            { "U+0192", 0x00, 0x00, 0x01, 0x92, 0x83, STATUS_CODE_SUCCESS, 0x0A },
            { "U+201E", 0x00, 0x00, 0x20, 0x1E, 0x84, STATUS_CODE_SUCCESS, 0x14 },
            { "U+2026", 0x00, 0x00, 0x20, 0x26, 0x85, STATUS_CODE_SUCCESS, 0x18 },
            { "U+2020", 0x00, 0x00, 0x20, 0x20, 0x86, STATUS_CODE_SUCCESS, 0x15 },
            { "U+2021", 0x00, 0x00, 0x20, 0x21, 0x87, STATUS_CODE_SUCCESS, 0x16 },
            { "U+02C6", 0x00, 0x00, 0x02, 0xC6, 0x88, STATUS_CODE_SUCCESS, 0x0B },
            { "U+2030", 0x00, 0x00, 0x20, 0x30, 0x89, STATUS_CODE_SUCCESS, 0x19 },
            { "U+0160", 0x00, 0x00, 0x01, 0x60, 0x8A, STATUS_CODE_SUCCESS, 0x05 },
            { "U+2039", 0x00, 0x00, 0x20, 0x39, 0x8B, STATUS_CODE_SUCCESS, 0x1A },
            { "U+0152", 0x00, 0x00, 0x01, 0x52, 0x8C, STATUS_CODE_SUCCESS, 0x03 },
            { "U+017D", 0x00, 0x00, 0x01, 0x7D, 0x8E, STATUS_CODE_SUCCESS, 0x08 },

            { "U+2018", 0x00, 0x00, 0x20, 0x18, 0x91, STATUS_CODE_SUCCESS, 0x0F },
            { "U+2019", 0x00, 0x00, 0x20, 0x19, 0x92, STATUS_CODE_SUCCESS, 0x10 },
            { "U+201C", 0x00, 0x00, 0x20, 0x1C, 0x93, STATUS_CODE_SUCCESS, 0x12 },
            { "U+201D", 0x00, 0x00, 0x20, 0x1D, 0x94, STATUS_CODE_SUCCESS, 0x13 },
            { "U+2022", 0x00, 0x00, 0x20, 0x22, 0x95, STATUS_CODE_SUCCESS, 0x17 },
            { "U+2013", 0x00, 0x00, 0x20, 0x13, 0x96, STATUS_CODE_SUCCESS, 0x0D },
            { "U+2014", 0x00, 0x00, 0x20, 0x14, 0x97, STATUS_CODE_SUCCESS, 0x0E },
            { "U+02DC", 0x00, 0x00, 0x02, 0xDC, 0x98, STATUS_CODE_SUCCESS, 0x0C },
            { "U+2122", 0x00, 0x00, 0x21, 0x22, 0x99, STATUS_CODE_SUCCESS, 0x1D },
            { "U+0161", 0x00, 0x00, 0x01, 0x61, 0x9A, STATUS_CODE_SUCCESS, 0x06 },
            { "U+203A", 0x00, 0x00, 0x20, 0x3A, 0x9B, STATUS_CODE_SUCCESS, 0x1B },
            { "U+0153", 0x00, 0x00, 0x01, 0x53, 0x9C, STATUS_CODE_SUCCESS, 0x04 },
            { "U+017E", 0x00, 0x00, 0x01, 0x7E, 0x9E, STATUS_CODE_SUCCESS, 0x09 },
            { "U+0178", 0x00, 0x00, 0x01, 0x78, 0x9F, STATUS_CODE_SUCCESS, 0x07 },

            { "U+0080 invalid", 0x00, 0x00, 0x00, 0x80, '?', STATUS_CODE_WARNING_PARTIAL, 0x1E },
            { "U+0100 invalid", 0x00, 0x00, 0x01, 0x00, '?', STATUS_CODE_WARNING_PARTIAL, 0x1E },
            { "U+1F600 invalid", 0x00, 0x01, 0xF6, 0x00, '?', STATUS_CODE_WARNING_PARTIAL, 0x1E }
        };

        unsigned int testCount = (unsigned int) (sizeof(tests) / sizeof(tests[0]));
        unsigned int i;

        for (i = 0; i < testCount; ++i) {
            CODEPOINT codepoint;
            BYTE output[1];

            codepoint = CODEPOINT(tests[i].byte0, tests[i].byte1, tests[i].byte2, tests[i].byte3);
            output[0] = 0;

            result = cp1252_encode(codepoint, output);

            if (
                output[0] != tests[i].expectedCodeunit ||
                result.status != tests[i].expectedStatus || result.context != 0x04 || result.operation != tests[i].expectedOperation || result.detail != 0
            ) {
                std::printf("FAIL: catte_cp1252_encode %s\n", tests[i].name);
                std::printf("  expected output=0x%02X status=0x%02X\n", tests[i].expectedCodeunit, tests[i].expectedStatus);
                std::printf("  actual   output=0x%02X status=0x%02X context=0x%02X operation=0x%02X detail=0x%02X\n",
                    output[0], result.status, result.context, result.operation, result.detail);
                failed++;
            } else {
                std::printf("PASS: catte_cp1252_encode %s -> 0x%02X\n", tests[i].name, output[0]);
            }
        }
    }

    // ------------------------------------------------------------
    // CP1252 Decode
    // ------------------------------------------------------------
    {
        Cp1252DecodeTest tests[] = {
            { "0x00", 0x00, 0x00, 0x00, 0x00, 0x00, STATUS_CODE_SUCCESS, 0x03 },
            { "0x41", 0x41, 0x00, 0x00, 0x00, 0x41, STATUS_CODE_SUCCESS, 0x03 },
            { "0x7F", 0x7F, 0x00, 0x00, 0x00, 0x7F, STATUS_CODE_SUCCESS, 0x03 },
            { "0xA0", 0xA0, 0x00, 0x00, 0x00, 0xA0, STATUS_CODE_SUCCESS, 0x03 },
            { "0xFF", 0xFF, 0x00, 0x00, 0x00, 0xFF, STATUS_CODE_SUCCESS, 0x03 },

            { "0x80", 0x80, 0x00, 0x00, 0x20, 0xAC, STATUS_CODE_SUCCESS, 0x04 },
            { "0x82", 0x82, 0x00, 0x00, 0x20, 0x1A, STATUS_CODE_SUCCESS, 0x05 },
            { "0x83", 0x83, 0x00, 0x00, 0x01, 0x92, STATUS_CODE_SUCCESS, 0x06 },
            { "0x84", 0x84, 0x00, 0x00, 0x20, 0x1E, STATUS_CODE_SUCCESS, 0x07 },
            { "0x85", 0x85, 0x00, 0x00, 0x20, 0x26, STATUS_CODE_SUCCESS, 0x08 },
            { "0x86", 0x86, 0x00, 0x00, 0x20, 0x20, STATUS_CODE_SUCCESS, 0x09 },
            { "0x87", 0x87, 0x00, 0x00, 0x20, 0x21, STATUS_CODE_SUCCESS, 0x0A },
            { "0x88", 0x88, 0x00, 0x00, 0x02, 0xC6, STATUS_CODE_SUCCESS, 0x0B },
            { "0x89", 0x89, 0x00, 0x00, 0x20, 0x30, STATUS_CODE_SUCCESS, 0x0C },
            { "0x8A", 0x8A, 0x00, 0x00, 0x01, 0x60, STATUS_CODE_SUCCESS, 0x0D },
            { "0x8B", 0x8B, 0x00, 0x00, 0x20, 0x39, STATUS_CODE_SUCCESS, 0x0E },
            { "0x8C", 0x8C, 0x00, 0x00, 0x01, 0x52, STATUS_CODE_SUCCESS, 0x0F },
            { "0x8E", 0x8E, 0x00, 0x00, 0x01, 0x7D, STATUS_CODE_SUCCESS, 0x10 },

            { "0x91", 0x91, 0x00, 0x00, 0x20, 0x18, STATUS_CODE_SUCCESS, 0x11 },
            { "0x92", 0x92, 0x00, 0x00, 0x20, 0x19, STATUS_CODE_SUCCESS, 0x12 },
            { "0x93", 0x93, 0x00, 0x00, 0x20, 0x1C, STATUS_CODE_SUCCESS, 0x13 },
            { "0x94", 0x94, 0x00, 0x00, 0x20, 0x1D, STATUS_CODE_SUCCESS, 0x14 },
            { "0x95", 0x95, 0x00, 0x00, 0x20, 0x22, STATUS_CODE_SUCCESS, 0x15 },
            { "0x96", 0x96, 0x00, 0x00, 0x20, 0x13, STATUS_CODE_SUCCESS, 0x16 },
            { "0x97", 0x97, 0x00, 0x00, 0x20, 0x14, STATUS_CODE_SUCCESS, 0x17 },
            { "0x98", 0x98, 0x00, 0x00, 0x02, 0xDC, STATUS_CODE_SUCCESS, 0x18 },
            { "0x99", 0x99, 0x00, 0x00, 0x21, 0x22, STATUS_CODE_SUCCESS, 0x19 },
            { "0x9A", 0x9A, 0x00, 0x00, 0x01, 0x61, STATUS_CODE_SUCCESS, 0x1A },
            { "0x9B", 0x9B, 0x00, 0x00, 0x20, 0x3A, STATUS_CODE_SUCCESS, 0x1B },
            { "0x9C", 0x9C, 0x00, 0x00, 0x01, 0x53, STATUS_CODE_SUCCESS, 0x1C },
            { "0x9E", 0x9E, 0x00, 0x00, 0x01, 0x7E, STATUS_CODE_SUCCESS, 0x1D },
            { "0x9F", 0x9F, 0x00, 0x00, 0x01, 0x78, STATUS_CODE_SUCCESS, 0x1E },

            { "0x81 undefined", 0x81, 0x00, 0x00, 0x00, '?', STATUS_CODE_WARNING_PARTIAL, 0x1F },
            { "0x8D undefined", 0x8D, 0x00, 0x00, 0x00, '?', STATUS_CODE_WARNING_PARTIAL, 0x1F },
            { "0x8F undefined", 0x8F, 0x00, 0x00, 0x00, '?', STATUS_CODE_WARNING_PARTIAL, 0x1F },
            { "0x90 undefined", 0x90, 0x00, 0x00, 0x00, '?', STATUS_CODE_WARNING_PARTIAL, 0x1F },
            { "0x9D undefined", 0x9D, 0x00, 0x00, 0x00, '?', STATUS_CODE_WARNING_PARTIAL, 0x1F }
        };

        unsigned int testCount = (unsigned int) (sizeof(tests) / sizeof(tests[0]));
        unsigned int i;

        for (i = 0; i < testCount; ++i) {
            BYTE input[1];
            CODEPOINT codepoint;

            input[0] = tests[i].codeunit;
            codepoint = CODEPOINT(0xFF, 0xFF, 0xFF, 0xFF);

            result = cp1252_decode(input, &codepoint);

            if (
                codepoint_byte(codepoint, 0) != tests[i].expectedByte0 ||
                codepoint_byte(codepoint, 1) != tests[i].expectedByte1 ||
                codepoint_byte(codepoint, 2) != tests[i].expectedByte2 ||
                codepoint_byte(codepoint, 3) != tests[i].expectedByte3 ||
                result.status != tests[i].expectedStatus || result.context != 0x05 || result.operation != tests[i].expectedOperation || result.detail != 0
            ) {
                std::printf("FAIL: catte_cp1252_decode %s\n", tests[i].name);
                std::printf("  expected codepoint=%02X %02X %02X %02X status=0x%02X\n",
                    tests[i].expectedByte0,
                    tests[i].expectedByte1,
                    tests[i].expectedByte2,
                    tests[i].expectedByte3,
                    tests[i].expectedStatus);
                std::printf("  actual   codepoint=%02X %02X %02X %02X status=0x%02X context=0x%02X operation=0x%02X detail=0x%02X\n",
                    codepoint_byte(codepoint, 0),
                    codepoint_byte(codepoint, 1),
                    codepoint_byte(codepoint, 2),
                    codepoint_byte(codepoint, 3),
                    result.status,
                    result.context,
                    result.operation,
                    result.detail);
                failed++;
            } else {
                std::printf("PASS: catte_cp1252_decode %s -> U+%02X%02X%02X%02X\n",
                    tests[i].name,
                    codepoint_byte(codepoint, 0),
                    codepoint_byte(codepoint, 1),
                    codepoint_byte(codepoint, 2),
                    codepoint_byte(codepoint, 3));
            }
        }
    }


    // ------------------------------------------------------------
    // CP1252 Length
    // ------------------------------------------------------------
    {
        BYTE input[] = { 'H', 'e', (BYTE) 0x80, (BYTE) 0xA0, '!', '\0' };
        NUINT length = 0;

        length = cp1252_length(input);

        if (
            length != 5
        ) {
            std::printf("FAIL: catte_cp1252_length mixed string\n");
            std::printf("  actual length=%lu\n", (unsigned long) length);
            failed++;
        } else {
            std::printf("PASS: catte_cp1252_length mixed string -> 5\n");
        }
    }

    {
        BYTE input[] = { '\0' };
        NUINT length = 123;

        length = cp1252_length(input);

        if (
            length != 0
        ) {
            std::printf("FAIL: catte_cp1252_length empty string\n");
            std::printf("  actual length=%lu\n", (unsigned long) length);
            failed++;
        } else {
            std::printf("PASS: catte_cp1252_length empty string -> 0\n");
        }
    }

    {
        BYTE input[] = { 'A', '\0', 'B', '\0' };
        NUINT length = 0;

        length = cp1252_length(input);

        if (
            length != 1
        ) {
            std::printf("FAIL: catte_cp1252_length stops at NUL\n");
            std::printf("  actual length=%lu\n", (unsigned long) length);
            failed++;
        } else {
            std::printf("PASS: catte_cp1252_length stops at NUL -> 1\n");
        }
    }

    // ------------------------------------------------------------
    // UTF-8 Encode
    // ------------------------------------------------------------
    {
        Utf8EncodeTest tests[] = {
            { "U+0000", 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 1, STATUS_CODE_SUCCESS, 0x03 },
            { "U+0041", 0x00, 0x00, 0x00, 0x41, 0x41, 0x00, 0x00, 0x00, 1, STATUS_CODE_SUCCESS, 0x03 },
            { "U+007F", 0x00, 0x00, 0x00, 0x7F, 0x7F, 0x00, 0x00, 0x00, 1, STATUS_CODE_SUCCESS, 0x03 },

            { "U+0080", 0x00, 0x00, 0x00, 0x80, 0xC2, 0x80, 0x00, 0x00, 2, STATUS_CODE_SUCCESS, 0x05 },
            { "U+00A2", 0x00, 0x00, 0x00, 0xA2, 0xC2, 0xA2, 0x00, 0x00, 2, STATUS_CODE_SUCCESS, 0x05 },
            { "U+07FF", 0x00, 0x00, 0x07, 0xFF, 0xDF, 0xBF, 0x00, 0x00, 2, STATUS_CODE_SUCCESS, 0x05 },

            { "U+0800", 0x00, 0x00, 0x08, 0x00, 0xE0, 0xA0, 0x80, 0x00, 3, STATUS_CODE_SUCCESS, 0x08 },
            { "U+20AC", 0x00, 0x00, 0x20, 0xAC, 0xE2, 0x82, 0xAC, 0x00, 3, STATUS_CODE_SUCCESS, 0x08 },
            { "U+D7FF", 0x00, 0x00, 0xD7, 0xFF, 0xED, 0x9F, 0xBF, 0x00, 3, STATUS_CODE_SUCCESS, 0x08 },
            { "U+E000", 0x00, 0x00, 0xE0, 0x00, 0xEE, 0x80, 0x80, 0x00, 3, STATUS_CODE_SUCCESS, 0x08 },

            { "U+1F600 emoji", 0x00, 0x01, 0xF6, 0x00, 0xF0, 0x9F, 0x98, 0x80, 4, STATUS_CODE_SUCCESS, 0x09 },
            { "U+2070E CJK", 0x00, 0x02, 0x07, 0x0E, 0xF0, 0xA0, 0x9C, 0x8E, 4, STATUS_CODE_SUCCESS, 0x09 },
            { "U+10FFFF max", 0x00, 0x10, 0xFF, 0xFF, 0xF4, 0x8F, 0xBF, 0xBF, 4, STATUS_CODE_SUCCESS, 0x09 },

            { "U+D800 surrogate", 0x00, 0x00, 0xD8, 0x00, 0x00, 0x00, 0x00, 0x00, 0, STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x07 },
            { "U+110000 invalid", 0x00, 0x11, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0, STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x0A },
            { "0x01000000 invalid", 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0, STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x0A }
        };

        unsigned int testCount = (unsigned int) (sizeof(tests) / sizeof(tests[0]));
        unsigned int i;

        for (i = 0; i < testCount; ++i) {
            CODEPOINT codepoint;
            BYTE output[4];
            NUINT produced;

            codepoint = CODEPOINT(tests[i].byte0, tests[i].byte1, tests[i].byte2, tests[i].byte3);

            output[0] = 0;
            output[1] = 0;
            output[2] = 0;
            output[3] = 0;
            produced = 123;

            result = utf8_encode(codepoint, output, &produced);

            if (
                output[0] != tests[i].expected0 ||
                output[1] != tests[i].expected1 ||
                output[2] != tests[i].expected2 ||
                output[3] != tests[i].expected3 ||
                produced != tests[i].expectedProduced ||
                result.status != tests[i].expectedStatus || result.context != 0x07 || result.operation != tests[i].expectedOperation || result.detail != 0
            ) {
                std::printf("FAIL: catte_utf8_encode %s\n", tests[i].name);
                std::printf("  expected output=%02X %02X %02X %02X produced=%lu status=0x%02X operation=0x%02X\n",
                    tests[i].expected0,
                    tests[i].expected1,
                    tests[i].expected2,
                    tests[i].expected3,
                    (unsigned long) tests[i].expectedProduced,
                    tests[i].expectedStatus,
                    tests[i].expectedOperation);
                std::printf("  actual   output=%02X %02X %02X %02X produced=%lu status=0x%02X context=0x%02X operation=0x%02X detail=0x%02X\n",
                    output[0],
                    output[1],
                    output[2],
                    output[3],
                    (unsigned long) produced,
                    result.status,
                    result.context,
                    result.operation,
                    result.detail);
                failed++;
            } else {
                std::printf("PASS: catte_utf8_encode %s -> %02X %02X %02X %02X\n",
                    tests[i].name,
                    output[0],
                    output[1],
                    output[2],
                    output[3]);
            }
        }
    }


    // ------------------------------------------------------------
    // UTF-8 Decode
    // ------------------------------------------------------------
    {
        Utf8DecodeTest tests[] = {
            { "NUL", 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 1, STATUS_CODE_SUCCESS, 0x04, 0x00 },
            { "U+0041", 0x41, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x41, 1, STATUS_CODE_SUCCESS, 0x05, 0x00 },
            { "U+007F", 0x7F, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x7F, 1, STATUS_CODE_SUCCESS, 0x05, 0x00 },

            { "U+0080", 0xC2, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 2, STATUS_CODE_SUCCESS, 0x08, 0x00 },
            { "U+00A2", 0xC2, 0xA2, 0x00, 0x00, 0x00, 0x00, 0x00, 0xA2, 2, STATUS_CODE_SUCCESS, 0x08, 0x00 },
            { "U+07FF", 0xDF, 0xBF, 0x00, 0x00, 0x00, 0x00, 0x07, 0xFF, 2, STATUS_CODE_SUCCESS, 0x08, 0x00 },

            { "U+0800", 0xE0, 0xA0, 0x80, 0x00, 0x00, 0x00, 0x08, 0x00, 3, STATUS_CODE_SUCCESS, 0x0E, 0x00 },
            { "U+20AC", 0xE2, 0x82, 0xAC, 0x00, 0x00, 0x00, 0x20, 0xAC, 3, STATUS_CODE_SUCCESS, 0x0E, 0x00 },
            { "U+D7FF", 0xED, 0x9F, 0xBF, 0x00, 0x00, 0x00, 0xD7, 0xFF, 3, STATUS_CODE_SUCCESS, 0x0E, 0x00 },
            { "U+E000", 0xEE, 0x80, 0x80, 0x00, 0x00, 0x00, 0xE0, 0x00, 3, STATUS_CODE_SUCCESS, 0x0E, 0x00 },

            { "U+1F600 emoji", 0xF0, 0x9F, 0x98, 0x80, 0x00, 0x01, 0xF6, 0x00, 4, STATUS_CODE_SUCCESS, 0x15, 0x00 },
            { "U+2070E CJK", 0xF0, 0xA0, 0x9C, 0x8E, 0x00, 0x02, 0x07, 0x0E, 4, STATUS_CODE_SUCCESS, 0x15, 0x00 },
            { "U+10FFFF max", 0xF4, 0x8F, 0xBF, 0xBF, 0x00, 0x10, 0xFF, 0xFF, 4, STATUS_CODE_SUCCESS, 0x15, 0x00 },

            { "2-byte unexpected end", 0xC2, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x06, 0x00 },
            { "2-byte invalid continuation", 0xC2, 0x20, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x07, 0x00 },
            { "3-byte unexpected end", 0xE2, 0x82, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x09, 0x02 },
            { "3-byte invalid continuation", 0xE2, 0x28, 0xAC, 0x00, 0x00, 0x00, 0x00, 0x00, 0, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x0A, 0x00 },
            { "3-byte second continuation invalid", 0xE2, 0x82, 0x20, 0x00, 0x00, 0x00, 0x00, 0x00, 0, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x0B, 0x00 },
            { "3-byte first continuation missing", 0xE2, 0x00, 0xAC, 0x00, 0x00, 0x00, 0x00, 0x00, 0, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x09, 0x01 },
            { "3-byte overlong", 0xE0, 0x80, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x0C, 0x00 },
            { "surrogate U+D800", 0xED, 0xA0, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x0D, 0x00 },
            { "4-byte unexpected end", 0xF0, 0x9F, 0x98, 0x00, 0x00, 0x00, 0x00, 0x00, 0, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x0F, 0x03 },
            { "4-byte invalid continuation", 0xF0, 0x28, 0x98, 0x80, 0x00, 0x00, 0x00, 0x00, 0, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x10, 0x00 },
            { "4-byte second continuation invalid", 0xF0, 0x9F, 0x20, 0x80, 0x00, 0x00, 0x00, 0x00, 0, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x11, 0x00 },
            { "4-byte third continuation invalid", 0xF0, 0x9F, 0x98, 0x20, 0x00, 0x00, 0x00, 0x00, 0, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x12, 0x00 },
            { "4-byte first continuation missing", 0xF0, 0x00, 0x98, 0x80, 0x00, 0x00, 0x00, 0x00, 0, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x0F, 0x01 },
            { "4-byte second continuation missing", 0xF0, 0x9F, 0x00, 0x80, 0x00, 0x00, 0x00, 0x00, 0, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x0F, 0x02 },
            { "4-byte overlong", 0xF0, 0x80, 0x80, 0x80, 0x00, 0x00, 0x00, 0x00, 0, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x13, 0x00 },
            { "above U+10FFFF", 0xF4, 0x90, 0x80, 0x80, 0x00, 0x00, 0x00, 0x00, 0, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x14, 0x00 },
            { "invalid leading continuation", 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x16, 0x00 },
            { "invalid leading 0xFF", 0xFF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x16, 0x00 }
        };

        unsigned int testCount = (unsigned int) (sizeof(tests) / sizeof(tests[0]));
        unsigned int i;

        for (i = 0; i < testCount; ++i) {
            BYTE input[4];
            CODEPOINT codepoint;
            NUINT consumed;

            input[0] = tests[i].input0;
            input[1] = tests[i].input1;
            input[2] = tests[i].input2;
            input[3] = tests[i].input3;

            codepoint = CODEPOINT(0xFF, 0xFF, 0xFF, 0xFF);
            consumed = 123;

            result = utf8_decode(input, &codepoint, &consumed);

            if (
                codepoint_byte(codepoint, 0) != tests[i].expectedByte0 ||
                codepoint_byte(codepoint, 1) != tests[i].expectedByte1 ||
                codepoint_byte(codepoint, 2) != tests[i].expectedByte2 ||
                codepoint_byte(codepoint, 3) != tests[i].expectedByte3 ||
                consumed != tests[i].expectedConsumed ||
                result.status != tests[i].expectedStatus || result.context != 0x08 || result.operation != tests[i].expectedOperation || result.detail != tests[i].expectedDetail
            ) {
                std::printf("FAIL: catte_utf8_decode %s\n", tests[i].name);
                std::printf("  expected codepoint=%02X %02X %02X %02X consumed=%lu status=0x%02X operation=0x%02X\n",
                    tests[i].expectedByte0,
                    tests[i].expectedByte1,
                    tests[i].expectedByte2,
                    tests[i].expectedByte3,
                    (unsigned long) tests[i].expectedConsumed,
                    tests[i].expectedStatus,
                    tests[i].expectedOperation);
                std::printf("  actual   codepoint=%02X %02X %02X %02X consumed=%lu status=0x%02X context=0x%02X operation=0x%02X detail=0x%02X\n",
                    codepoint_byte(codepoint, 0),
                    codepoint_byte(codepoint, 1),
                    codepoint_byte(codepoint, 2),
                    codepoint_byte(codepoint, 3),
                    (unsigned long) consumed,
                    result.status,
                    result.context,
                    result.operation,
                    result.detail);
                failed++;
            } else {
                std::printf("PASS: catte_utf8_decode %s -> U+%02X%02X%02X%02X\n",
                    tests[i].name,
                    codepoint_byte(codepoint, 0),
                    codepoint_byte(codepoint, 1),
                    codepoint_byte(codepoint, 2),
                    codepoint_byte(codepoint, 3));
            }
        }
    }



    // ------------------------------------------------------------
    // UTF-8 Length
    // ------------------------------------------------------------
    {
        BYTE input[] = {
            'A',
            (BYTE) 0xC2u, (BYTE) 0xA2u,
            (BYTE) 0xE2u, (BYTE) 0x82u, (BYTE) 0xACu,
            (BYTE) 0xF0u, (BYTE) 0x9Fu, (BYTE) 0x98u, (BYTE) 0x80u,
            (BYTE) 0xF0u, (BYTE) 0xA0u, (BYTE) 0x9Cu, (BYTE) 0x8Eu,
            '\0'
        };
        NUINT length = 0;

        result = utf8_length(input, &length);

        if (
            length != 5 ||
            result.status != STATUS_CODE_SUCCESS || result.context != 0x09 || result.operation != 0x05 || result.detail != 0
        ) {
            std::printf("FAIL: catte_utf8_length mixed string\n");
            std::printf("  actual length=%lu status=0x%02X operation=0x%02X\n",
                (unsigned long) length,
                result.status,
                result.operation);
            failed++;
        } else {
            std::printf("PASS: catte_utf8_length mixed string -> 5\n");
        }
    }

    {
        BYTE input[] = {
            (BYTE) 0xEFu, (BYTE) 0xBBu, (BYTE) 0xBFu,
            'A',
            (BYTE) 0xF0u, (BYTE) 0x9Fu, (BYTE) 0x98u, (BYTE) 0x80u,
            '\0'
        };
        NUINT length = 0;

        result = utf8_length(input, &length);

        if (
            length != 2 ||
            result.status != STATUS_CODE_SUCCESS || result.context != 0x09 || result.operation != 0x05 || result.detail != 0
        ) {
            std::printf("FAIL: catte_utf8_length BOM + emoji\n");
            std::printf("  actual length=%lu status=0x%02X operation=0x%02X\n",
                (unsigned long) length,
                result.status,
                result.operation);
            failed++;
        } else {
            std::printf("PASS: catte_utf8_length BOM + emoji -> 2\n");
        }
    }

    {
        BYTE input[] = {
            'A',
            (BYTE) 0xE0u, (BYTE) 0x80u, (BYTE) 0x80u,
            '\0'
        };
        NUINT length = 123;

        result = utf8_length(input, &length);

        if (
            result.status != STATUS_CODE_ERROR_MALFORMED_INPUT || result.context != 0x09 || result.operation != 0x03 || result.detail != 0x0C
        ) {
            std::printf("FAIL: catte_utf8_length invalid UTF-8 sequence\n");
            std::printf("  actual length=%lu status=0x%02X operation=0x%02X detail=0x%02X\n",
                (unsigned long) length,
                result.status,
                result.operation,
                result.detail);
            failed++;
        } else {
            std::printf("PASS: catte_utf8_length invalid UTF-8 sequence -> error operation 3\n");
        }
    }


    // ------------------------------------------------------------
    // UTF-16LE Encode
    // ------------------------------------------------------------
    {
        Utf16leEncodeTest tests[] = {
            { "U+0000", 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 1, STATUS_CODE_SUCCESS, 0x05 },
            { "U+0041", 0x00, 0x00, 0x00, 0x41, 0x00, 0x41, 0x00, 0x00, 1, STATUS_CODE_SUCCESS, 0x05 },
            { "U+00A2", 0x00, 0x00, 0x00, 0xA2, 0x00, 0xA2, 0x00, 0x00, 1, STATUS_CODE_SUCCESS, 0x05 },
            { "U+20AC", 0x00, 0x00, 0x20, 0xAC, 0x20, 0xAC, 0x00, 0x00, 1, STATUS_CODE_SUCCESS, 0x05 },
            { "U+D7FF", 0x00, 0x00, 0xD7, 0xFF, 0xD7, 0xFF, 0x00, 0x00, 1, STATUS_CODE_SUCCESS, 0x05 },
            { "U+E000", 0x00, 0x00, 0xE0, 0x00, 0xE0, 0x00, 0x00, 0x00, 1, STATUS_CODE_SUCCESS, 0x05 },

            { "U+1F600 emoji", 0x00, 0x01, 0xF6, 0x00, 0xD8, 0x3D, 0xDE, 0x00, 2, STATUS_CODE_SUCCESS, 0x06 },
            { "U+2070E CJK", 0x00, 0x02, 0x07, 0x0E, 0xD8, 0x41, 0xDF, 0x0E, 2, STATUS_CODE_SUCCESS, 0x06 },
            { "U+10FFFF max", 0x00, 0x10, 0xFF, 0xFF, 0xDB, 0xFF, 0xDF, 0xFF, 2, STATUS_CODE_SUCCESS, 0x06 },

            { "U+D800 surrogate", 0x00, 0x00, 0xD8, 0x00, 0x00, 0x00, 0x00, 0x00, 0, STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x04 },
            { "U+DFFF surrogate", 0x00, 0x00, 0xDF, 0xFF, 0x00, 0x00, 0x00, 0x00, 0, STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x04 },
            { "U+110000 invalid", 0x00, 0x11, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0, STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x03 },
            { "0x01000000 invalid", 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0, STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x03 }
        };

        unsigned int testCount = (unsigned int) (sizeof(tests) / sizeof(tests[0]));
        unsigned int i;

        for (i = 0; i < testCount; ++i) {
            CODEPOINT codepoint;
            UTF16LE_CODE_UNIT output[2];
            NUINT produced;

            codepoint = CODEPOINT(tests[i].byte0, tests[i].byte1, tests[i].byte2, tests[i].byte3);

            output[0] = UTF16LE_CODE_UNIT(0, 0);
            output[1] = UTF16LE_CODE_UNIT(0, 0);
            produced = 123;

            result = utf16le_encode(codepoint, output, &produced);

            if (
                utf16le_byte(output[0], 1) != tests[i].expected0msb ||
                utf16le_byte(output[0], 0) != tests[i].expected0lsb ||
                utf16le_byte(output[1], 1) != tests[i].expected1msb ||
                utf16le_byte(output[1], 0) != tests[i].expected1lsb ||
                produced != tests[i].expectedProduced ||
                result.status != tests[i].expectedStatus || result.context != 0x0A || result.operation != tests[i].expectedOperation || result.detail != 0
            ) {
                std::printf("FAIL: catte_utf16le_encode %s\n", tests[i].name);
                std::printf("  expected output=%02X%02X %02X%02X produced=%lu status=0x%02X operation=0x%02X\n",
                    tests[i].expected0msb,
                    tests[i].expected0lsb,
                    tests[i].expected1msb,
                    tests[i].expected1lsb,
                    (unsigned long) tests[i].expectedProduced,
                    tests[i].expectedStatus,
                    tests[i].expectedOperation);
                std::printf("  actual   output=%02X%02X %02X%02X produced=%lu status=0x%02X context=0x%02X operation=0x%02X detail=0x%02X\n",
                    utf16le_byte(output[0], 1),
                    utf16le_byte(output[0], 0),
                    utf16le_byte(output[1], 1),
                    utf16le_byte(output[1], 0),
                    (unsigned long) produced,
                    result.status,
                    result.context,
                    result.operation,
                    result.detail);
                failed++;
            } else {
                std::printf("PASS: catte_utf16le_encode %s -> %02X%02X %02X%02X\n",
                    tests[i].name,
                    utf16le_byte(output[0], 1),
                    utf16le_byte(output[0], 0),
                    utf16le_byte(output[1], 1),
                    utf16le_byte(output[1], 0));
            }
        }
    }


    // ------------------------------------------------------------
    // UTF-16LE Decode
    // ------------------------------------------------------------
    {
        Utf16leDecodeTest tests[] = {
            { "NUL", 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 1, STATUS_CODE_SUCCESS, 0x04 },
            { "U+0041", 0x00, 0x41, 0x00, 0x00, 0x00, 0x00, 0x00, 0x41, 1, STATUS_CODE_SUCCESS, 0x06 },
            { "U+00A2", 0x00, 0xA2, 0x00, 0x00, 0x00, 0x00, 0x00, 0xA2, 1, STATUS_CODE_SUCCESS, 0x06 },
            { "U+20AC", 0x20, 0xAC, 0x00, 0x00, 0x00, 0x00, 0x20, 0xAC, 1, STATUS_CODE_SUCCESS, 0x06 },
            { "U+D7FF", 0xD7, 0xFF, 0x00, 0x00, 0x00, 0x00, 0xD7, 0xFF, 1, STATUS_CODE_SUCCESS, 0x06 },
            { "U+E000", 0xE0, 0x00, 0x00, 0x00, 0x00, 0x00, 0xE0, 0x00, 1, STATUS_CODE_SUCCESS, 0x06 },

            { "U+1F600 emoji", 0xD8, 0x3D, 0xDE, 0x00, 0x00, 0x01, 0xF6, 0x00, 2, STATUS_CODE_SUCCESS, 0x08 },
            { "U+2070E CJK", 0xD8, 0x41, 0xDF, 0x0E, 0x00, 0x02, 0x07, 0x0E, 2, STATUS_CODE_SUCCESS, 0x08 },
            { "U+10FFFF max", 0xDB, 0xFF, 0xDF, 0xFF, 0x00, 0x10, 0xFF, 0xFF, 2, STATUS_CODE_SUCCESS, 0x08 },

            { "low surrogate alone", 0xDC, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x05 },
            { "high then BMP invalid", 0xD8, 0x3D, 0x00, 0x41, 0x00, 0x00, 0x00, 0x00, 0, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x07 },
            { "high then high invalid", 0xD8, 0x3D, 0xD8, 0x00, 0x00, 0x00, 0x00, 0x00, 0, STATUS_CODE_ERROR_MALFORMED_INPUT, 0x07 }
        };

        unsigned int testCount = (unsigned int) (sizeof(tests) / sizeof(tests[0]));
        unsigned int i;

        for (i = 0; i < testCount; ++i) {
            UTF16LE_CODE_UNIT input[2];
            CODEPOINT codepoint;
            NUINT consumed;

            input[0] = UTF16LE_CODE_UNIT(tests[i].input0msb, tests[i].input0lsb);
            input[1] = UTF16LE_CODE_UNIT(tests[i].input1msb, tests[i].input1lsb);

            codepoint = CODEPOINT(0xFF, 0xFF, 0xFF, 0xFF);
            consumed = 123;

            result = utf16le_decode(input, &codepoint, &consumed);

            if (
                codepoint_byte(codepoint, 0) != tests[i].expectedByte0 ||
                codepoint_byte(codepoint, 1) != tests[i].expectedByte1 ||
                codepoint_byte(codepoint, 2) != tests[i].expectedByte2 ||
                codepoint_byte(codepoint, 3) != tests[i].expectedByte3 ||
                consumed != tests[i].expectedConsumed ||
                result.status != tests[i].expectedStatus || result.context != 0x0B || result.operation != tests[i].expectedOperation || result.detail != 0
            ) {
                std::printf("FAIL: catte_utf16le_decode %s\n", tests[i].name);
                std::printf("  expected codepoint=%02X %02X %02X %02X consumed=%lu status=0x%02X operation=0x%02X\n",
                    tests[i].expectedByte0,
                    tests[i].expectedByte1,
                    tests[i].expectedByte2,
                    tests[i].expectedByte3,
                    (unsigned long) tests[i].expectedConsumed,
                    tests[i].expectedStatus,
                    tests[i].expectedOperation);
                std::printf("  actual   codepoint=%02X %02X %02X %02X consumed=%lu status=0x%02X context=0x%02X operation=0x%02X detail=0x%02X\n",
                    codepoint_byte(codepoint, 0),
                    codepoint_byte(codepoint, 1),
                    codepoint_byte(codepoint, 2),
                    codepoint_byte(codepoint, 3),
                    (unsigned long) consumed,
                    result.status,
                    result.context,
                    result.operation,
                    result.detail);
                failed++;
            } else {
                std::printf("PASS: catte_utf16le_decode %s -> U+%02X%02X%02X%02X\n",
                    tests[i].name,
                    codepoint_byte(codepoint, 0),
                    codepoint_byte(codepoint, 1),
                    codepoint_byte(codepoint, 2),
                    codepoint_byte(codepoint, 3));
            }
        }
    }



    // ------------------------------------------------------------
    // UTF-16LE Length
    // ------------------------------------------------------------
    {
        UTF16LE_CODE_UNIT input[8];
        NUINT length = 0;

        input[0] = UTF16LE_CODE_UNIT(0x00, 0x41); // U+0041
        input[1] = UTF16LE_CODE_UNIT(0xD8, 0x3D); // U+1F600 high
        input[2] = UTF16LE_CODE_UNIT(0xDE, 0x00); // U+1F600 low
        input[3] = UTF16LE_CODE_UNIT(0xD8, 0x41); // U+2070E high
        input[4] = UTF16LE_CODE_UNIT(0xDF, 0x0E); // U+2070E low
        input[5] = UTF16LE_CODE_UNIT(0x20, 0xAC); // U+20AC
        input[6] = UTF16LE_CODE_UNIT(0x00, 0x00); // NUL
        input[7] = UTF16LE_CODE_UNIT(0x00, 0x00);

        result = utf16le_length(input, &length);

        if (
            length != 4 ||
            result.status != STATUS_CODE_SUCCESS || result.context != 0x0C || result.operation != 0x05 || result.detail != 0
        ) {
            std::printf("FAIL: catte_utf16le_length mixed string\n");
            std::printf("  actual length=%lu status=0x%02X operation=0x%02X\n",
                (unsigned long) length,
                result.status,
                result.operation);
            failed++;
        } else {
            std::printf("PASS: catte_utf16le_length mixed string -> 4\n");
        }
    }

    {
        UTF16LE_CODE_UNIT input[5];
        NUINT length = 0;

        input[0] = UTF16LE_CODE_UNIT(0xFE, 0xFF); // BOM U+FEFF
        input[1] = UTF16LE_CODE_UNIT(0x00, 0x41); // U+0041
        input[2] = UTF16LE_CODE_UNIT(0xD8, 0x3D); // U+1F600 high
        input[3] = UTF16LE_CODE_UNIT(0xDE, 0x00); // U+1F600 low
        input[4] = UTF16LE_CODE_UNIT(0x00, 0x00); // NUL

        result = utf16le_length(input, &length);

        if (
            length != 2 ||
            result.status != STATUS_CODE_SUCCESS || result.context != 0x0C || result.operation != 0x05 || result.detail != 0
        ) {
            std::printf("FAIL: catte_utf16le_length BOM + emoji\n");
            std::printf("  actual length=%lu status=0x%02X operation=0x%02X\n",
                (unsigned long) length,
                result.status,
                result.operation);
            failed++;
        } else {
            std::printf("PASS: catte_utf16le_length BOM + emoji -> 2\n");
        }
    }

    {
        UTF16LE_CODE_UNIT input[3];
        NUINT length = 123;

        input[0] = UTF16LE_CODE_UNIT(0x00, 0x41);
        input[1] = UTF16LE_CODE_UNIT(0xD8, 0x3D); // high surrogate without valid low surrogate
        input[2] = UTF16LE_CODE_UNIT(0x00, 0x00);

        result = utf16le_length(input, &length);

        if (
            result.status != STATUS_CODE_ERROR_MALFORMED_INPUT || result.context != 0x0C || result.operation != 0x03 || result.detail != 0x07
        ) {
            std::printf("FAIL: catte_utf16le_length invalid UTF-16LE sequence\n");
            std::printf("  actual length=%lu status=0x%02X operation=0x%02X detail=0x%02X\n",
                (unsigned long) length,
                result.status,
                result.operation,
                result.detail);
            failed++;
        } else {
            std::printf("PASS: catte_utf16le_length invalid UTF-16LE sequence -> error operation 3\n");
        }
    }


    // ------------------------------------------------------------
    // ASCII -> CP1252
    // ------------------------------------------------------------
    {
        BYTE input[] = { 'A', 'B', 'C', '\0' };
        BYTE output[4];

        output[0] = 0;
        output[1] = 0;
        output[2] = 0;
        output[3] = 0;

        result = ascii_to_cp1252(input, output);

        if (
            output[0] != 'A' ||
            output[1] != 'B' ||
            output[2] != 'C' ||
            output[3] != '\0' ||
            result.status != STATUS_CODE_SUCCESS || result.context != 0x0D || result.operation != 0x04 || result.detail != 0
        ) {
            std::printf("FAIL: catte_ascii_to_cp1252 ASCII direct\n");
            failed++;
        } else {
            std::printf("PASS: catte_ascii_to_cp1252 ASCII direct\n");
        }
    }

    {
        BYTE input[] = { 'A', (BYTE) 0x80u, 'B', '\0' };
        BYTE output[4];

        output[0] = 0;
        output[1] = 0;
        output[2] = 0;
        output[3] = 0;

        result = ascii_to_cp1252(input, output);

        if (
            output[0] != 'A' ||
            output[1] != '?' ||
            output[2] != 'B' ||
            output[3] != '\0' ||
            result.status != STATUS_CODE_WARNING_PARTIAL || result.context != 0x0D || result.operation != 0x04 || result.detail != 0
        ) {
            std::printf("FAIL: catte_ascii_to_cp1252 invalid ASCII fallback\n");
            failed++;
        } else {
            std::printf("PASS: catte_ascii_to_cp1252 invalid ASCII fallback -> '?'\n");
        }
    }


    // ------------------------------------------------------------
    // ASCII -> UTF-8
    // ------------------------------------------------------------
    {
        BYTE input[] = { 'A', 'B', 'C', '\0' };
        BYTE output[4];

        output[0] = 0;
        output[1] = 0;
        output[2] = 0;
        output[3] = 0;

        result = ascii_to_utf8(input, output, 4);

        if (
            output[0] != 'A' ||
            output[1] != 'B' ||
            output[2] != 'C' ||
            output[3] != '\0' ||
            result.status != STATUS_CODE_SUCCESS || result.context != 0x0E || result.operation != 0x05 || result.detail != 0
        ) {
            std::printf("FAIL: catte_ascii_to_utf8 ASCII direct\n");
            failed++;
        } else {
            std::printf("PASS: catte_ascii_to_utf8 ASCII direct\n");
        }
    }

    {
        BYTE input[] = { 'A', (BYTE) 0x80u, 'B', '\0' };
        BYTE output[4];

        result = ascii_to_utf8(input, output, 4);

        if (
            output[0] != 'A' ||
            output[1] != '?' ||
            output[2] != 'B' ||
            output[3] != '\0' ||
            result.status != STATUS_CODE_WARNING_PARTIAL || result.context != 0x0E || result.operation != 0x05 || result.detail != 0
        ) {
            std::printf("FAIL: catte_ascii_to_utf8 invalid ASCII fallback\n");
            failed++;
        } else {
            std::printf("PASS: catte_ascii_to_utf8 invalid ASCII fallback -> '?'\n");
        }
    }

    {
        BYTE input[] = { 'A', 'B', '\0' };
        BYTE output[2];

        result = ascii_to_utf8(input, output, 2);

        if (result.status != STATUS_CODE_ERROR_BUFFER_OVERFLOW || result.context != 0x0E || result.operation != 0x04 || result.detail != 0) {
            std::printf("FAIL: catte_ascii_to_utf8 buffer overflow\n");
            failed++;
        } else {
            std::printf("PASS: catte_ascii_to_utf8 buffer overflow\n");
        }
    }

    {
        BYTE input[] = { 'A', '\0' };
        BYTE output[2];


        result = ascii_to_utf8(input, output, 0);

        if (result.status != STATUS_CODE_ERROR_BUFFER_OVERFLOW || result.context != 0x0E || result.operation != 0x03 || result.detail != 0) {
            std::printf("FAIL: catte_ascii_to_utf8 zero capacity\n");
            failed++;
        } else {
            std::printf("PASS: catte_ascii_to_utf8 zero capacity -> buffer overflow\n");
        }
    }

    // ------------------------------------------------------------
    // ASCII -> UTF-16LE
    // ------------------------------------------------------------
    {
        BYTE input[] = { 'A', 'B', '\0' };
        UTF16LE_CODE_UNIT output[3];

        result = ascii_to_utf16le(input, output, 3);

        if (
            utf16le_byte(output[0], 1) != 0x00 || utf16le_byte(output[0], 0) != 'A' ||
            utf16le_byte(output[1], 1) != 0x00 || utf16le_byte(output[1], 0) != 'B' ||
            utf16le_byte(output[2], 1) != 0x00 || utf16le_byte(output[2], 0) != 0x00 ||
            result.status != STATUS_CODE_SUCCESS || result.context != 0x0F || result.operation != 0x05 || result.detail != 0
        ) {
            std::printf("FAIL: catte_ascii_to_utf16le ASCII direct\n");
            failed++;
        } else {
            std::printf("PASS: catte_ascii_to_utf16le ASCII direct\n");
        }
    }

    {
        BYTE input[] = { 'A', (BYTE) 0x80u, '\0' };
        UTF16LE_CODE_UNIT output[3];

        result = ascii_to_utf16le(input, output, 3);

        if (
            utf16le_byte(output[0], 1) != 0x00 || utf16le_byte(output[0], 0) != 'A' ||
            utf16le_byte(output[1], 1) != 0x00 || utf16le_byte(output[1], 0) != '?' ||
            utf16le_byte(output[2], 1) != 0x00 || utf16le_byte(output[2], 0) != 0x00 ||
            result.status != STATUS_CODE_WARNING_PARTIAL || result.context != 0x0F || result.operation != 0x05 || result.detail != 0
        ) {
            std::printf("FAIL: catte_ascii_to_utf16le invalid ASCII fallback\n");
            failed++;
        } else {
            std::printf("PASS: catte_ascii_to_utf16le invalid ASCII fallback -> '?'\n");
        }
    }

    {
        BYTE input[] = { 'A', 'B', '\0' };
        UTF16LE_CODE_UNIT output[2];

        result = ascii_to_utf16le(input, output, 2);

        if (result.status != STATUS_CODE_ERROR_BUFFER_OVERFLOW || result.context != 0x0F || result.operation != 0x04 || result.detail != 0) {
            std::printf("FAIL: catte_ascii_to_utf16le buffer overflow\n");
            failed++;
        } else {
            std::printf("PASS: catte_ascii_to_utf16le buffer overflow\n");
        }
    }

    // ------------------------------------------------------------
    // CP1252 -> ASCII
    // ------------------------------------------------------------
    {
        BYTE input[] = { 'A', (BYTE) 0x80u, (BYTE) 0x81u, '\0' };
        BYTE output[4];

        result = cp1252_to_ascii(input, output);

        if (
            output[0] != 'A' ||
            output[1] != '?' ||
            output[2] != '?' ||
            output[3] != '\0' ||
            result.status != STATUS_CODE_WARNING_PARTIAL || result.context != 0x10 || result.operation != 0x06 || result.detail != 0
        ) {
            std::printf("FAIL: catte_cp1252_to_ascii fallback behavior\n");
            failed++;
        } else {
            std::printf("PASS: catte_cp1252_to_ascii fallback behavior\n");
        }
    }


    // ------------------------------------------------------------
    // CP1252 -> UTF-8
    // ------------------------------------------------------------
    {
        BYTE input[] = { 'A', (BYTE) 0x80u, (BYTE) 0x81u, '\0' };
        BYTE output[8];

        result = cp1252_to_utf8(input, output, 8);

        if (
            output[0] != 'A' ||
            output[1] != (BYTE) 0xE2u ||
            output[2] != (BYTE) 0x82u ||
            output[3] != (BYTE) 0xACu ||
            output[4] != '?' ||
            output[5] != '\0' ||
            result.status != STATUS_CODE_WARNING_PARTIAL || result.context != 0x11 || result.operation != 0x07 || result.detail != 0
        ) {
            std::printf("FAIL: catte_cp1252_to_utf8 euro + undefined fallback\n");
            failed++;
        } else {
            std::printf("PASS: catte_cp1252_to_utf8 euro + undefined fallback\n");
        }
    }

    {
        BYTE input[] = { (BYTE) 0x80u, '\0' };
        BYTE output[3];

        result = cp1252_to_utf8(input, output, 3);

        if (result.status != STATUS_CODE_ERROR_BUFFER_OVERFLOW || result.context != 0x11 || result.operation != 0x06 || result.detail != 0) {
            std::printf("FAIL: catte_cp1252_to_utf8 buffer overflow\n");
            failed++;
        } else {
            std::printf("PASS: catte_cp1252_to_utf8 buffer overflow\n");
        }
    }

    // ------------------------------------------------------------
    // CP1252 -> UTF-16LE
    // ------------------------------------------------------------
    {
        BYTE input[] = { 'A', (BYTE) 0x80u, (BYTE) 0x81u, '\0' };
        UTF16LE_CODE_UNIT output[4];

        result = cp1252_to_utf16le(input, output, 4);

        if (
            utf16le_byte(output[0], 1) != 0x00 || utf16le_byte(output[0], 0) != 'A' ||
            utf16le_byte(output[1], 1) != 0x20 || utf16le_byte(output[1], 0) != 0xAC ||
            utf16le_byte(output[2], 1) != 0x00 || utf16le_byte(output[2], 0) != '?' ||
            utf16le_byte(output[3], 1) != 0x00 || utf16le_byte(output[3], 0) != 0x00 ||
            result.status != STATUS_CODE_WARNING_PARTIAL || result.context != 0x12 || result.operation != 0x07 || result.detail != 0
        ) {
            std::printf("FAIL: catte_cp1252_to_utf16le euro + undefined fallback\n");
            failed++;
        } else {
            std::printf("PASS: catte_cp1252_to_utf16le euro + undefined fallback\n");
        }
    }

    {
        BYTE input[] = { 'A', 'B', '\0' };
        UTF16LE_CODE_UNIT output[2];

        result = cp1252_to_utf16le(input, output, 2);

        if (result.status != STATUS_CODE_ERROR_BUFFER_OVERFLOW || result.context != 0x12 || result.operation != 0x06 || result.detail != 0) {
            std::printf("FAIL: catte_cp1252_to_utf16le buffer overflow\n");
            failed++;
        } else {
            std::printf("PASS: catte_cp1252_to_utf16le buffer overflow\n");
        }
    }

    // Every CP1252 byte, including NUL, must preserve the scalar mapping and buffer contract.
    {
        BYTE unit = 0;
        do {
            BYTE input[2] = { unit, 0 };
            CODEPOINT codepoint;
            RESULT decoded = cp1252_decode(input, &codepoint);
            BYTE high = codepoint_byte(codepoint, 2);
            BYTE low = codepoint_byte(codepoint, 3);
            STATUS_CODE expected = status_code_is_warning(decoded.status) ?
                STATUS_CODE_WARNING_PARTIAL : STATUS_CODE_SUCCESS;
            NUINT required = unit == 0 ? 1 : 2;

            for (NUINT capacity = 0; capacity <= 3; ++capacity) {
                UTF16LE_CODE_UNIT output[3];
                for (NUINT i = 0; i < 3; ++i) {
                    output[i] = UTF16LE_CODE_UNIT(0xAA, 0x55);
                }

                result = cp1252_to_utf16le(input, output, capacity);

                if (capacity < required) {
                    if (result.status != STATUS_CODE_ERROR_BUFFER_OVERFLOW ||
                        result.context != 0x12 || result.operation != (capacity == 0 ? 0x03 : 0x06) ||
                        result.detail != 0 || utf16le_byte(output[0], 1) != 0xAA || utf16le_byte(output[0], 0) != 0x55) {
                        std::printf("FAIL: CP1252 -> UTF-16LE capacity at 0x%02X\n", unit);
                        failed++;
                    }
                } else {
                    if (result.status != expected || result.context != 0x12 ||
                        result.operation != 0x07 || result.detail != 0 ||
                        (unit != 0 && (utf16le_byte(output[0], 1) != high || utf16le_byte(output[0], 0) != low)) ||
                        utf16le_byte(output[required - 1], 1) != 0 || utf16le_byte(output[required - 1], 0) != 0) {
                        std::printf("FAIL: CP1252 -> UTF-16LE mapping at 0x%02X\n", unit);
                        failed++;
                    }
                }

                // Neither overflow nor success may write past the converted string or capacity.
                NUINT written = capacity < required ? 0 : required;
                for (NUINT i = written; i < 3; ++i) {
                    if (utf16le_byte(output[i], 1) != 0xAA || utf16le_byte(output[i], 0) != 0x55) {
                        std::printf("FAIL: CP1252 -> UTF-16LE unexpected write at 0x%02X\n", unit);
                        failed++;
                    }
                }
            }
        } while (++unit != 0);
    }

    // ------------------------------------------------------------
    // UTF-8 -> ASCII
    // ------------------------------------------------------------
    {
        BYTE input[] = {
            (BYTE) 0xEFu, (BYTE) 0xBBu, (BYTE) 0xBFu,
            'A',
            (BYTE) 0xE2u, (BYTE) 0x82u, (BYTE) 0xACu,
            (BYTE) 0xF0u, (BYTE) 0x9Fu, (BYTE) 0x98u, (BYTE) 0x80u,
            '\0'
        };
        BYTE output[4];

        result = utf8_to_ascii(input, output, 4);

        if (
            output[0] != 'A' ||
            output[1] != '?' ||
            output[2] != '?' ||
            output[3] != '\0' ||
            result.status != STATUS_CODE_WARNING_PARTIAL || result.context != 0x13 || result.operation != 0x07 || result.detail != 0
        ) {
            std::printf("FAIL: catte_utf8_to_ascii BOM + fallback\n");
            failed++;
        } else {
            std::printf("PASS: catte_utf8_to_ascii BOM + fallback\n");
        }
    }

    {
        BYTE input[] = { 'A', 'B', '\0' };
        BYTE output[2];

        result = utf8_to_ascii(input, output, 2);

        if (result.status != STATUS_CODE_ERROR_BUFFER_OVERFLOW || result.context != 0x13 || result.operation != 0x06 || result.detail != 0) {
            std::printf("FAIL: catte_utf8_to_ascii buffer overflow\n");
            failed++;
        } else {
            std::printf("PASS: catte_utf8_to_ascii buffer overflow\n");
        }
    }

    // ------------------------------------------------------------
    // UTF-8 -> CP1252
    // ------------------------------------------------------------
    {
        BYTE input[] = {
            (BYTE) 0xEFu, (BYTE) 0xBBu, (BYTE) 0xBFu,
            'A',
            (BYTE) 0xE2u, (BYTE) 0x82u, (BYTE) 0xACu,
            (BYTE) 0xF0u, (BYTE) 0x9Fu, (BYTE) 0x98u, (BYTE) 0x80u,
            '\0'
        };
        BYTE output[4];

        result = utf8_to_cp1252(input, output, 4);

        if (
            output[0] != 'A' ||
            output[1] != (BYTE) 0x80u ||
            output[2] != '?' ||
            output[3] != '\0' ||
            result.status != STATUS_CODE_WARNING_PARTIAL || result.context != 0x14 || result.operation != 0x07 || result.detail != 0
        ) {
            std::printf("FAIL: catte_utf8_to_cp1252 BOM + euro + fallback\n");
            failed++;
        } else {
            std::printf("PASS: catte_utf8_to_cp1252 BOM + euro + fallback\n");
        }
    }

    {
        BYTE input[] = { 'A', 'B', '\0' };
        BYTE output[2];

        result = utf8_to_cp1252(input, output, 2);

        if (result.status != STATUS_CODE_ERROR_BUFFER_OVERFLOW || result.context != 0x14 || result.operation != 0x06 || result.detail != 0) {
            std::printf("FAIL: catte_utf8_to_cp1252 buffer overflow\n");
            failed++;
        } else {
            std::printf("PASS: catte_utf8_to_cp1252 buffer overflow\n");
        }
    }

    // ------------------------------------------------------------
    // UTF-8 -> UTF-16LE
    // ------------------------------------------------------------
    {
        BYTE input[] = {
            (BYTE) 0xEFu, (BYTE) 0xBBu, (BYTE) 0xBFu,
            'A',
            (BYTE) 0xE2u, (BYTE) 0x82u, (BYTE) 0xACu,
            (BYTE) 0xF0u, (BYTE) 0x9Fu, (BYTE) 0x98u, (BYTE) 0x80u,
            (BYTE) 0xF0u, (BYTE) 0xA0u, (BYTE) 0x9Cu, (BYTE) 0x8Eu,
            '\0'
        };
        UTF16LE_CODE_UNIT output[7];

        result = utf8_to_utf16le(input, output, 7);

        if (
            utf16le_byte(output[0], 1) != 0x00 || utf16le_byte(output[0], 0) != 'A' ||
            utf16le_byte(output[1], 1) != 0x20 || utf16le_byte(output[1], 0) != 0xAC ||
            utf16le_byte(output[2], 1) != 0xD8 || utf16le_byte(output[2], 0) != 0x3D ||
            utf16le_byte(output[3], 1) != 0xDE || utf16le_byte(output[3], 0) != 0x00 ||
            utf16le_byte(output[4], 1) != 0xD8 || utf16le_byte(output[4], 0) != 0x41 ||
            utf16le_byte(output[5], 1) != 0xDF || utf16le_byte(output[5], 0) != 0x0E ||
            utf16le_byte(output[6], 1) != 0x00 || utf16le_byte(output[6], 0) != 0x00 ||
            result.status != STATUS_CODE_SUCCESS || result.context != 0x15 || result.operation != 0x07 || result.detail != 0
        ) {
            std::printf("FAIL: catte_utf8_to_utf16le BOM + mixed Unicode\n");
            failed++;
        } else {
            std::printf("PASS: catte_utf8_to_utf16le BOM + mixed Unicode\n");
        }
    }

    {
        BYTE input[] = {
            (BYTE) 0xF0u, (BYTE) 0x9Fu, (BYTE) 0x98u, (BYTE) 0x80u,
            '\0'
        };
        UTF16LE_CODE_UNIT output[2];

        result = utf8_to_utf16le(input, output, 2);

        if (result.status != STATUS_CODE_ERROR_BUFFER_OVERFLOW || result.context != 0x15 || result.operation != 0x06 || result.detail != 0) {
            std::printf("FAIL: catte_utf8_to_utf16le buffer overflow\n");
            failed++;
        } else {
            std::printf("PASS: catte_utf8_to_utf16le buffer overflow\n");
        }
    }

    // Verify exact capacity, complete-scalar writes, and the untouched suffix.
    {
        BYTE input[] = {
            'A', (BYTE) 0xC3u, (BYTE) 0xA9u,
            (BYTE) 0xE2u, (BYTE) 0x82u, (BYTE) 0xACu,
            (BYTE) 0xF0u, (BYTE) 0x9Fu, (BYTE) 0x98u, (BYTE) 0x80u, 0
        };
        BYTE expectedHigh[] = { 0, 0, 0x20, 0xD8, 0xDE, 0 };
        BYTE expectedLow[] = { 'A', 0xE9, 0xAC, 0x3D, 0, 0 };
        BYTE written[] = { 0, 0, 1, 2, 3, 3, 6, 6 };

        for (NUINT capacity = 0; capacity <= 7; ++capacity) {
            UTF16LE_CODE_UNIT output[7];
            for (NUINT i = 0; i < 7; ++i) output[i] = UTF16LE_CODE_UNIT(0xAA, 0x55);
            result = utf8_to_utf16le(input, output, capacity);
            if (result.status != (capacity < 6 ? STATUS_CODE_ERROR_BUFFER_OVERFLOW : STATUS_CODE_SUCCESS) ||
                result.context != 0x15 || result.operation != (capacity == 0 ? 0x03 : (capacity < 6 ? 0x06 : 0x07)) ||
                result.detail != 0) {
                std::printf("FAIL: UTF-8 -> UTF-16LE capacity result\n");
                failed++;
            }
            for (NUINT i = 0; i < 7; ++i) {
                BYTE high = i < written[capacity] ? expectedHigh[i] : (BYTE) 0xAA;
                BYTE low = i < written[capacity] ? expectedLow[i] : (BYTE) 0x55;
                if (utf16le_byte(output[i], 1) != high || utf16le_byte(output[i], 0) != low) {
                    std::printf("FAIL: UTF-8 -> UTF-16LE capacity output\n");
                    failed++;
                }
            }
        }
    }

    // A malformed next character is diagnosed even when no output space remains.
    {
        BYTE input[] = { 'A', (BYTE) 0xC2u, 0 };
        UTF16LE_CODE_UNIT output[2];
        output[1] = UTF16LE_CODE_UNIT(0xAA, 0x55);
        result = utf8_to_utf16le(input, output, 2);
        if (result.status != STATUS_CODE_ERROR_MALFORMED_INPUT || result.context != 0x15 ||
            result.operation != 0x04 || result.detail != 0x06 ||
            utf16le_byte(output[0], 1) != 0 || utf16le_byte(output[0], 0) != 'A' ||
            utf16le_byte(output[1], 1) != 0xAA || utf16le_byte(output[1], 0) != 0x55) {
            std::printf("FAIL: UTF-8 -> UTF-16LE malformed input at capacity boundary\n");
            failed++;
        }
    }

    // ------------------------------------------------------------
    // UTF-16LE -> ASCII
    // ------------------------------------------------------------
    {
        UTF16LE_CODE_UNIT input[6];
        BYTE output[4];

        input[0] = UTF16LE_CODE_UNIT(0xFE, 0xFF); // BOM
        input[1] = UTF16LE_CODE_UNIT(0x00, 'A');
        input[2] = UTF16LE_CODE_UNIT(0x20, 0xAC);
        input[3] = UTF16LE_CODE_UNIT(0xD8, 0x3D);
        input[4] = UTF16LE_CODE_UNIT(0xDE, 0x00);
        input[5] = UTF16LE_CODE_UNIT(0x00, 0x00);

        result = utf16le_to_ascii(input, output, 4);

        if (
            output[0] != 'A' ||
            output[1] != '?' ||
            output[2] != '?' ||
            output[3] != '\0' ||
            result.status != STATUS_CODE_WARNING_PARTIAL || result.context != 0x16 || result.operation != 0x07 || result.detail != 0
        ) {
            std::printf("FAIL: catte_utf16le_to_ascii BOM + fallback\n");
            failed++;
        } else {
            std::printf("PASS: catte_utf16le_to_ascii BOM + fallback\n");
        }
    }

    {
        UTF16LE_CODE_UNIT input[3];
        BYTE output[2];

        input[0] = UTF16LE_CODE_UNIT(0x00, 'A');
        input[1] = UTF16LE_CODE_UNIT(0x00, 'B');
        input[2] = UTF16LE_CODE_UNIT(0x00, 0x00);

        result = utf16le_to_ascii(input, output, 2);

        if (result.status != STATUS_CODE_ERROR_BUFFER_OVERFLOW || result.context != 0x16 || result.operation != 0x06 || result.detail != 0) {
            std::printf("FAIL: catte_utf16le_to_ascii buffer overflow\n");
            failed++;
        } else {
            std::printf("PASS: catte_utf16le_to_ascii buffer overflow\n");
        }
    }

    // ------------------------------------------------------------
    // UTF-16LE -> CP1252
    // ------------------------------------------------------------
    {
        UTF16LE_CODE_UNIT input[6];
        BYTE output[4];

        input[0] = UTF16LE_CODE_UNIT(0xFE, 0xFF); // BOM
        input[1] = UTF16LE_CODE_UNIT(0x00, 'A');
        input[2] = UTF16LE_CODE_UNIT(0x20, 0xAC);
        input[3] = UTF16LE_CODE_UNIT(0xD8, 0x3D);
        input[4] = UTF16LE_CODE_UNIT(0xDE, 0x00);
        input[5] = UTF16LE_CODE_UNIT(0x00, 0x00);

        result = utf16le_to_cp1252(input, output, 4);

        if (
            output[0] != 'A' ||
            output[1] != (BYTE) 0x80u ||
            output[2] != '?' ||
            output[3] != '\0' ||
            result.status != STATUS_CODE_WARNING_PARTIAL || result.context != 0x17 || result.operation != 0x07 || result.detail != 0
        ) {
            std::printf("FAIL: catte_utf16le_to_cp1252 BOM + euro + fallback\n");
            failed++;
        } else {
            std::printf("PASS: catte_utf16le_to_cp1252 BOM + euro + fallback\n");
        }
    }

    {
        UTF16LE_CODE_UNIT input[3];
        BYTE output[2];

        input[0] = UTF16LE_CODE_UNIT(0x00, 'A');
        input[1] = UTF16LE_CODE_UNIT(0x00, 'B');
        input[2] = UTF16LE_CODE_UNIT(0x00, 0x00);

        result = utf16le_to_cp1252(input, output, 2);

        if (result.status != STATUS_CODE_ERROR_BUFFER_OVERFLOW || result.context != 0x17 || result.operation != 0x06 || result.detail != 0) {
            std::printf("FAIL: catte_utf16le_to_cp1252 buffer overflow\n");
            failed++;
        } else {
            std::printf("PASS: catte_utf16le_to_cp1252 buffer overflow\n");
        }
    }

    // ------------------------------------------------------------
    // UTF-16LE -> UTF-8
    // ------------------------------------------------------------
    {
        UTF16LE_CODE_UNIT input[7];
        BYTE output[13];

        input[0] = UTF16LE_CODE_UNIT(0xFE, 0xFF); // BOM
        input[1] = UTF16LE_CODE_UNIT(0x00, 'A');
        input[2] = UTF16LE_CODE_UNIT(0x20, 0xAC);
        input[3] = UTF16LE_CODE_UNIT(0xD8, 0x3D);
        input[4] = UTF16LE_CODE_UNIT(0xDE, 0x00);
        input[5] = UTF16LE_CODE_UNIT(0xD8, 0x41);
        input[6] = UTF16LE_CODE_UNIT(0xDF, 0x0E);

        // Need terminator after the CJK pair
        {
            UTF16LE_CODE_UNIT terminated[8];
            unsigned int i;

            for (i = 0; i < 7; ++i) {
                terminated[i] = input[i];
            }
            terminated[7] = UTF16LE_CODE_UNIT(0x00, 0x00);

            result = utf16le_to_utf8(terminated, output, 13);
        }

        if (
            output[0] != 'A' ||
            output[1] != (BYTE) 0xE2u ||
            output[2] != (BYTE) 0x82u ||
            output[3] != (BYTE) 0xACu ||
            output[4] != (BYTE) 0xF0u ||
            output[5] != (BYTE) 0x9Fu ||
            output[6] != (BYTE) 0x98u ||
            output[7] != (BYTE) 0x80u ||
            output[8] != (BYTE) 0xF0u ||
            output[9] != (BYTE) 0xA0u ||
            output[10] != (BYTE) 0x9Cu ||
            output[11] != (BYTE) 0x8Eu ||
            output[12] != '\0' ||
            result.status != STATUS_CODE_SUCCESS || result.context != 0x18 || result.operation != 0x07 || result.detail != 0
        ) {
            std::printf("FAIL: catte_utf16le_to_utf8 BOM + mixed Unicode\n");
            failed++;
        } else {
            std::printf("PASS: catte_utf16le_to_utf8 BOM + mixed Unicode\n");
        }
    }

    {
        UTF16LE_CODE_UNIT input[3];
        BYTE output[4];

        input[0] = UTF16LE_CODE_UNIT(0xD8, 0x3D);
        input[1] = UTF16LE_CODE_UNIT(0xDE, 0x00);
        input[2] = UTF16LE_CODE_UNIT(0x00, 0x00);

        result = utf16le_to_utf8(input, output, 4);

        if (result.status != STATUS_CODE_ERROR_BUFFER_OVERFLOW || result.context != 0x18 || result.operation != 0x06 || result.detail != 0) {
            std::printf("FAIL: catte_utf16le_to_utf8 buffer overflow\n");
            failed++;
        } else {
            std::printf("PASS: catte_utf16le_to_utf8 buffer overflow\n");
        }
    }

    // ------------------------------------------------------------
    // Conversion dependency failure behavior
    // ------------------------------------------------------------

    {
        BYTE input[] = {
            (BYTE) 0xE0u, (BYTE) 0x80u, (BYTE) 0x80u,
            '\0'
        };
        BYTE output[4];

        result = utf8_to_ascii(input, output, 4);

        if (
            result.status != STATUS_CODE_ERROR_MALFORMED_INPUT || result.context != 0x13 || result.operation != 0x04 || result.detail != 0x0C
        ) {
            std::printf("FAIL: catte_utf8_to_ascii dependency failure from UTF-8 decode\n");
            std::printf("  actual status=0x%02X context=0x%02X operation=0x%02X detail=0x%02X\n",
                result.status,
                result.context,
                result.operation,
                result.detail);
            failed++;
        } else {
            std::printf("PASS: catte_utf8_to_ascii dependency failure from UTF-8 decode\n");
        }
    }

    {
        BYTE input[] = {
            (BYTE) 0xE0u, (BYTE) 0x80u, (BYTE) 0x80u,
            '\0'
        };
        BYTE output[4];

        result = utf8_to_cp1252(input, output, 4);

        if (
            result.status != STATUS_CODE_ERROR_MALFORMED_INPUT || result.context != 0x14 || result.operation != 0x04 || result.detail != 0x0C
        ) {
            std::printf("FAIL: catte_utf8_to_cp1252 dependency failure from UTF-8 decode\n");
            std::printf("  actual status=0x%02X context=0x%02X operation=0x%02X detail=0x%02X\n",
                result.status,
                result.context,
                result.operation,
                result.detail);
            failed++;
        } else {
            std::printf("PASS: catte_utf8_to_cp1252 dependency failure from UTF-8 decode\n");
        }
    }

    {
        BYTE input[] = {
            (BYTE) 0xE0u, (BYTE) 0x80u, (BYTE) 0x80u,
            '\0'
        };
        UTF16LE_CODE_UNIT output[4];

        result = utf8_to_utf16le(input, output, 4);

        if (
            result.status != STATUS_CODE_ERROR_MALFORMED_INPUT || result.context != 0x15 || result.operation != 0x04 || result.detail != 0x0C
        ) {
            std::printf("FAIL: catte_utf8_to_utf16le dependency failure from UTF-8 decode\n");
            std::printf("  actual status=0x%02X context=0x%02X operation=0x%02X detail=0x%02X\n",
                result.status,
                result.context,
                result.operation,
                result.detail);
            failed++;
        } else {
            std::printf("PASS: catte_utf8_to_utf16le dependency failure from UTF-8 decode\n");
        }
    }

    {
        UTF16LE_CODE_UNIT input[3];
        BYTE output[4];

        input[0] = UTF16LE_CODE_UNIT(0xD8, 0x3D); // high surrogate
        input[1] = UTF16LE_CODE_UNIT(0x00, 'A');  // invalid low surrogate
        input[2] = UTF16LE_CODE_UNIT(0x00, 0x00);

        result = utf16le_to_ascii(input, output, 4);

        if (
            result.status != STATUS_CODE_ERROR_MALFORMED_INPUT || result.context != 0x16 || result.operation != 0x04 || result.detail != 0x07
        ) {
            std::printf("FAIL: catte_utf16le_to_ascii dependency failure from UTF-16LE decode\n");
            std::printf("  actual status=0x%02X context=0x%02X operation=0x%02X detail=0x%02X\n",
                result.status,
                result.context,
                result.operation,
                result.detail);
            failed++;
        } else {
            std::printf("PASS: catte_utf16le_to_ascii dependency failure from UTF-16LE decode\n");
        }
    }

    {
        UTF16LE_CODE_UNIT input[3];
        BYTE output[4];

        input[0] = UTF16LE_CODE_UNIT(0xD8, 0x3D); // high surrogate
        input[1] = UTF16LE_CODE_UNIT(0x00, 'A');  // invalid low surrogate
        input[2] = UTF16LE_CODE_UNIT(0x00, 0x00);

        result = utf16le_to_cp1252(input, output, 4);

        if (
            result.status != STATUS_CODE_ERROR_MALFORMED_INPUT || result.context != 0x17 || result.operation != 0x04 || result.detail != 0x07
        ) {
            std::printf("FAIL: catte_utf16le_to_cp1252 dependency failure from UTF-16LE decode\n");
            std::printf("  actual status=0x%02X context=0x%02X operation=0x%02X detail=0x%02X\n",
                result.status,
                result.context,
                result.operation,
                result.detail);
            failed++;
        } else {
            std::printf("PASS: catte_utf16le_to_cp1252 dependency failure from UTF-16LE decode\n");
        }
    }

    {
        UTF16LE_CODE_UNIT input[3];
        BYTE output[4];

        input[0] = UTF16LE_CODE_UNIT(0xD8, 0x3D); // high surrogate
        input[1] = UTF16LE_CODE_UNIT(0x00, 'A');  // invalid low surrogate
        input[2] = UTF16LE_CODE_UNIT(0x00, 0x00);

        result = utf16le_to_utf8(input, output, 4);

        if (
            result.status != STATUS_CODE_ERROR_MALFORMED_INPUT || result.context != 0x18 || result.operation != 0x04 || result.detail != 0x07
        ) {
            std::printf("FAIL: catte_utf16le_to_utf8 dependency failure from UTF-16LE decode\n");
            std::printf("  actual status=0x%02X context=0x%02X operation=0x%02X detail=0x%02X\n",
                result.status,
                result.context,
                result.operation,
                result.detail);
            failed++;
        } else {
            std::printf("PASS: catte_utf16le_to_utf8 dependency failure from UTF-16LE decode\n");
        }
    }

    {
        CODEPOINT codepoint(0, 0, 0, 0);
        BYTE output[1] = { 0xFF };
        result = ascii_encode(codepoint, output);
        if (output[0] != 0 || result.status != STATUS_CODE_SUCCESS || result.context != 0x01 || result.operation != 0x03 || result.detail != 0) failed++;
        output[0] = 0xFF;
        ascii_encode(codepoint, output);
        if (output[0] != 0) failed++;
    }

    {
        BYTE truncated3[] = { (BYTE) 0xE2, 0 };
        BYTE truncated4[] = { (BYTE) 0xF0, 0 };
        BYTE truncated4second[] = { (BYTE) 0xF0, (BYTE) 0x9F, 0 };
        CODEPOINT codepoint;
        NUINT consumed = 99;
        NUINT length = 99;
        result = utf8_decode(truncated3, &codepoint, &consumed);
        if (consumed != 0 || result.status != STATUS_CODE_ERROR_MALFORMED_INPUT || result.context != 0x08 || result.operation != 0x09 || result.detail != 1) failed++;
        result = utf8_decode(truncated4, &codepoint, &consumed);
        if (consumed != 0 || result.status != STATUS_CODE_ERROR_MALFORMED_INPUT || result.context != 0x08 || result.operation != 0x0F || result.detail != 1) failed++;
        result = utf8_length(truncated4second, &length);
        if (length != 0 || result.status != STATUS_CODE_ERROR_MALFORMED_INPUT || result.context != 0x09 || result.operation != 0x03 || result.detail != 0x0F) failed++;
        UTF16LE_CODE_UNIT output[4];
        result = utf8_to_utf16le(truncated4second, output, 4);
        if (result.status != STATUS_CODE_ERROR_MALFORMED_INPUT || result.context != 0x15 || result.operation != 0x04 || result.detail != 0x0F) failed++;
    }

    // Verify every Unicode scalar and both complete encoding/decoding Result contracts.
#if TARGET_SIZEOF_VOID_P >= 4
    {
        BYTE high = 0;
        NUINT checked = 0;
        NUINT fingerprint = 0;
        do {
            BYTE middle = 0;
            do {
                BYTE low = 0;
                do {
                    if (high == 0 && middle >= 0xD8 && middle <= 0xDF) continue;
                    CODEPOINT original(0, high, middle, low);
                    CODEPOINT decoded;
                    BYTE utf8[4] = {0xFF, 0xFF, 0xFF, 0xFF};
                    UTF16LE_CODE_UNIT utf16le[2];
                    NUINT produced = 0;
                    NUINT consumed = 0;
                    BYTE expected8 = high != 0 ? 4 : middle >= 8 ? 3 :
                        middle != 0 || low >= 0x80 ? 2 : 1;
                    BYTE expected16 = high != 0 ? 2 : 1;
                    RESULT r = utf8_encode(original, utf8, &produced);
                    if (r.status != STATUS_CODE_SUCCESS || r.context != 0x07 ||
                        r.operation != (expected8 == 1 ? 0x03 : expected8 == 2 ? 0x05 : expected8 == 3 ? 0x08 : 0x09) ||
                        r.detail != 0 || produced != expected8) {
                        std::printf("FAIL: exhaustive UTF-8 encode\n");
                        return 1;
                    }
                    r = utf8_decode(utf8, &decoded, &consumed);
                    if (r.status != STATUS_CODE_SUCCESS || r.context != 0x08 ||
                        r.operation != (expected8 == 1 ? (low == 0 ? 0x04 : 0x05) :
                            expected8 == 2 ? 0x08 : expected8 == 3 ? 0x0E : 0x15) ||
                        r.detail != 0 || consumed != produced ||
                        codepoint_byte(decoded, 0) != 0 || codepoint_byte(decoded, 1) != high || codepoint_byte(decoded, 2) != middle || codepoint_byte(decoded, 3) != low) {
                        std::printf("FAIL: exhaustive UTF-8 roundtrip\n");
                        return 1;
                    }
                    for (BYTE i = 0; i < expected8; ++i)
                        fingerprint = (NUINT) ((fingerprint * (NUINT) 33) ^ utf8[i]);
                    r = utf16le_encode(original, utf16le, &produced);
                    if (r.status != STATUS_CODE_SUCCESS || r.context != 0x0A ||
                        r.operation != (expected16 == 1 ? 0x05 : 0x06) ||
                        r.detail != 0 || produced != expected16) {
                        std::printf("FAIL: exhaustive UTF-16LE encode\n");
                        return 1;
                    }
                    r = utf16le_decode(utf16le, &decoded, &consumed);
                    if (r.status != STATUS_CODE_SUCCESS || r.context != 0x0B ||
                        r.operation != (expected16 == 1 ? (middle == 0 && low == 0 ? 0x04 : 0x06) : 0x08) ||
                        r.detail != 0 || consumed != produced ||
                        codepoint_byte(decoded, 0) != 0 || codepoint_byte(decoded, 1) != high || codepoint_byte(decoded, 2) != middle || codepoint_byte(decoded, 3) != low) {
                        std::printf("FAIL: exhaustive UTF-16LE roundtrip\n");
                        return 1;
                    }
                    for (BYTE i = 0; i < expected16; ++i) {
                        fingerprint = (NUINT) ((fingerprint * (NUINT) 33) ^ utf16le_byte(utf16le[i], 0));
                        fingerprint = (NUINT) ((fingerprint * (NUINT) 33) ^ utf16le_byte(utf16le[i], 1));
                    }
                    ++checked;
                } while (++low != 0);
            } while (++middle != 0);
        } while (++high <= 0x10);
        // Independent reference: Python's UTF-8 and UTF-16LE encoders over every Unicode scalar.
    #if TARGET_SIZEOF_VOID_P == 8
        const NUINT expected_fingerprint = ((NUINT) 0xD880C8CDUL << 32) | (NUINT) 0xC0173000UL;
    #else
        const NUINT expected_fingerprint = (NUINT) 0xC0173000UL;
    #endif
        if (checked != (NUINT) 1112064UL || fingerprint != expected_fingerprint) {
            std::printf("FAIL: exhaustive Unicode scalar count or encoding fingerprint\n");
            return 1;
        }
    #if TARGET_SIZEOF_VOID_P == 8
        std::printf("PASS: exhaustive Unicode scalars=%lu fingerprint=%08lX%08lX\n",
            (unsigned long) checked, (unsigned long) (fingerprint >> 32),
            (unsigned long) (fingerprint & (NUINT) 0xFFFFFFFFUL));
    #else
        std::printf("PASS: exhaustive Unicode scalars=%lu fingerprint=%08lX\n",
            (unsigned long) checked, (unsigned long) fingerprint);
    #endif
    }
#endif

    // Verify the public representations, shared C/C++ array type, and scalar conveniences.
    {
        CODEPOINT codepoint(0x00, 0x10, 0xFF, 0xFF);
#if CATALYST_SUPPORTS_32BIT
        CATALYST_CODEPOINT raw = { (UINT) 0x0010FFFFu };
        if (codepoint.value != raw.value) failed++;
        codepoint = (UINT) 0x12345678u;
        if (codepoint.value != (UINT) 0x12345678u) failed++;
#else
        CATALYST_CODEPOINT raw = { 0x00, 0x10, 0xFF, 0xFF };
        const BYTE* rawBytes = (const BYTE*) &raw;
        if (rawBytes[0] != 0 || rawBytes[1] != 0x10 || rawBytes[2] != 0xFF || rawBytes[3] != 0xFF) failed++;
#endif
        codepoint = raw;
        CODEPOINT copy(raw);
        if (sizeof(CODEPOINT) != sizeof(CATALYST_CODEPOINT) ||
            codepoint_byte(copy, 0) != 0 || codepoint_byte(copy, 1) != 0x10 ||
            codepoint_byte(copy, 2) != 0xFF || codepoint_byte(copy, 3) != 0xFF) failed++;
        RESULT result(0x83, 0x08, 0x0F, 0x02);
        UTF16LE_CODE_UNIT units[2];
        CATALYST_UTF16LEW writable = units;
        UTF16LE_CODE_UNIT zero;
        if (utf16le_byte(zero, 0) != 0 || utf16le_byte(zero, 1) != 0) failed++;
        writable[0] = UTF16LE_CODE_UNIT(0x12, 0x34);
        writable[1] = UTF16LE_CODE_UNIT(0x56, 0x78);
        UTF16LE_CODE_UNIT copied(writable[0]);
        if (utf16le_byte(copied, 0) != 0x34 || utf16le_byte(copied, 1) != 0x12) failed++;
#if CATALYST_SUPPORTS_16BIT
        if (units[0].value != (USHORT) 0x1234u || units[1].value != (USHORT) 0x5678u) failed++;
#else
        const BYTE* bytes = (const BYTE*) units;
        if (bytes[0] != 0x34 || bytes[1] != 0x12 || bytes[2] != 0x78 || bytes[3] != 0x56) failed++;
#endif
        if (sizeof(CATALYST_CODEPOINT) != 4 || sizeof(CATALYST_RESULT) != 4 ||
            sizeof(CATALYST_UTF16LE_CODE_UNIT) != 2 || sizeof(NUINT) != sizeof(void*) ||
            CATALYST_SBYTE_MIN != -128 || CATALYST_SBYTE_MAX != 127) failed++;
#if CATALYST_SUPPORTS_16BIT
        if (sizeof(USHORT) != 2 || CATALYST_SHORT_MIN != -32768L ||
            (USHORT) units[0] != (USHORT) 0x1234u) failed++;
        UTF16LE_CODE_UNIT numeric((USHORT) 0xABCDu);
        if (utf16le_byte(numeric, 1) != 0xAB || utf16le_byte(numeric, 0) != 0xCD) failed++;
        numeric = (USHORT) 0x5678u;
        if ((USHORT) numeric != (USHORT) units[1]) failed++;
#endif
#if CATALYST_SUPPORTS_32BIT
        if (sizeof(UINT) != 4 || CATALYST_INT_MIN != (-2147483647L - 1L) ||
            (UINT) codepoint != (UINT) 0x0010FFFFu ||
            (UINT) result != (UINT) 0x83080F02u) failed++;
        result = (UINT) 0x40120304u;
        if (result.status != 0x40 || result.context != 0x12 ||
            result.operation != 0x03 || result.detail != 0x04) failed++;
#endif
#if CATALYST_SUPPORTS_64BIT
        if (sizeof(ULONG) != 8 || (ULONG) CATALYST_LONG_MAX != (CATALYST_ULONG_MAX >> 1) ||
            CATALYST_LONG_MIN + CATALYST_LONG_MAX != -1) failed++;
#endif
#if CATALYST_SUPPORTS_SINGLE
        if (sizeof(SINGLE) != 4 || !std::numeric_limits<SINGLE>::is_iec559 ||
            !std::numeric_limits<SINGLE>::has_infinity || !std::numeric_limits<SINGLE>::has_quiet_NaN ||
            std::numeric_limits<SINGLE>::has_denorm != std::denorm_present) failed++;
#endif
#if CATALYST_SUPPORTS_DOUBLE
        if (sizeof(DOUBLE) != 8 || !std::numeric_limits<DOUBLE>::is_iec559 ||
            !std::numeric_limits<DOUBLE>::has_infinity || !std::numeric_limits<DOUBLE>::has_quiet_NaN ||
            std::numeric_limits<DOUBLE>::has_denorm != std::denorm_present) failed++;
#endif
    }

    // ------------------------------------------------------------
    // Done
    // ------------------------------------------------------------
    if (failed != 0) {
        std::printf("\n%d CATTELIB test(s) failed.\n", failed);
        return 1;
    }

    std::printf("\nAll CATTELIB tests passed.\n");
    return 0;
}
