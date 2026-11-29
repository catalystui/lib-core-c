/* Context IDs follow the public CATTELIB declaration order, starting at 0x01.
 * Operation IDs identify individual Result return sites in each method.
 * Dependency failure detail identifies the dependency's reporting site.
 */
#include "catalyst.hpp"
#include "cattelib.h"

using namespace catalyst;

CATALYST_RESULT catte_ascii_encode(const CATALYST_CODEPOINT codepoint, CATALYST_ASCIIW asciiw) {
#if CATALYST_SUPPORTS_32BIT
    BYTE codepoint3 = (BYTE) codepoint.value;
    if (codepoint.value >= (UINT) 0x80u) {
#else
    BYTE codepoint3 = codepoint.byte3;
    if (codepoint.byte0 != 0 || codepoint.byte1 != 0 || codepoint.byte2 != 0 || codepoint3 >= (BYTE) 0x80u) {
#endif
        // Not a valid ASCII character
        asciiw[0] = (BYTE) 0x3F;
        return RESULT(STATUS_CODE_WARNING_PARTIAL, 0x01, 0x02, 0);
    } else if (codepoint3 == 0) {
        // Handle U+0000 (NUL)
        asciiw[0] = (BYTE) '\0';
        return RESULT(STATUS_CODE_SUCCESS, 0x01, 0x03, 0);
    } else {
        // Maps directly to ASCII
        asciiw[0] = codepoint3;
        return RESULT(STATUS_CODE_SUCCESS, 0x01, 0x04, 0);
    }
}

CATALYST_CODEPOINT catte_ascii_decode(CATALYST_ASCII ascii) {
    // ASCII maps directly to the least significant codepoint byte.
    return CODEPOINT(0, 0, 0, ascii[0]);
}

CATALYST_NUINT catte_ascii_length(CATALYST_ASCII ascii) {
    NUINT count = 0;
    while (ascii[count] != (BYTE) '\0') {
        ++count;
    }
    return count;
}

CATALYST_RESULT catte_cp1252_encode(const CATALYST_CODEPOINT codepoint, CATALYST_CP1252W cp1252w) {

#if CATALYST_SUPPORTS_32BIT
    BYTE codepoint2 = (BYTE) (codepoint.value >> 8);
    BYTE codepoint3 = (BYTE) codepoint.value;

    if (codepoint.value <= (UINT) 0xFFu) {
#else
    BYTE codepoint2 = codepoint.byte2;
    BYTE codepoint3 = codepoint.byte3;

    if (codepoint.byte0 == 0 && codepoint.byte1 == 0 && codepoint2 == 0) {
#endif
        if (codepoint3 <= (BYTE) 0x7F || codepoint3 >= (BYTE) 0xA0) {
            // U+0000 through U+007F and U+00A0 through U+00FF map directly to CP1252
            cp1252w[0] = codepoint3;
            return RESULT(STATUS_CODE_SUCCESS, 0x04, 0x02, 0);
        }
    }

#if CATALYST_SUPPORTS_32BIT
    if (codepoint.value <= (UINT) 0xFFFFu) {
#else
    if (codepoint.byte0 == 0 && codepoint.byte1 == 0) {
#endif
        switch (codepoint2) {
            case (BYTE) 0x01:
                switch (codepoint3) {
                    case (BYTE) 0x52: cp1252w[0] = (BYTE) 0x8C; return RESULT(STATUS_CODE_SUCCESS, 0x04, 0x03, 0); // U+0152
                    case (BYTE) 0x53: cp1252w[0] = (BYTE) 0x9C; return RESULT(STATUS_CODE_SUCCESS, 0x04, 0x04, 0); // U+0153
                    case (BYTE) 0x60: cp1252w[0] = (BYTE) 0x8A; return RESULT(STATUS_CODE_SUCCESS, 0x04, 0x05, 0); // U+0160
                    case (BYTE) 0x61: cp1252w[0] = (BYTE) 0x9A; return RESULT(STATUS_CODE_SUCCESS, 0x04, 0x06, 0); // U+0161
                    case (BYTE) 0x78: cp1252w[0] = (BYTE) 0x9F; return RESULT(STATUS_CODE_SUCCESS, 0x04, 0x07, 0); // U+0178
                    case (BYTE) 0x7D: cp1252w[0] = (BYTE) 0x8E; return RESULT(STATUS_CODE_SUCCESS, 0x04, 0x08, 0); // U+017D
                    case (BYTE) 0x7E: cp1252w[0] = (BYTE) 0x9E; return RESULT(STATUS_CODE_SUCCESS, 0x04, 0x09, 0); // U+017E
                    case (BYTE) 0x92: cp1252w[0] = (BYTE) 0x83; return RESULT(STATUS_CODE_SUCCESS, 0x04, 0x0A, 0); // U+0192
                }
                break;

            case (BYTE) 0x02:
                switch (codepoint3) {
                    case (BYTE) 0xC6: cp1252w[0] = (BYTE) 0x88; return RESULT(STATUS_CODE_SUCCESS, 0x04, 0x0B, 0); // U+02C6
                    case (BYTE) 0xDC: cp1252w[0] = (BYTE) 0x98; return RESULT(STATUS_CODE_SUCCESS, 0x04, 0x0C, 0); // U+02DC
                }
                break;

            case (BYTE) 0x20:
                switch (codepoint3) {
                    case (BYTE) 0x13: cp1252w[0] = (BYTE) 0x96; return RESULT(STATUS_CODE_SUCCESS, 0x04, 0x0D, 0); // U+2013
                    case (BYTE) 0x14: cp1252w[0] = (BYTE) 0x97; return RESULT(STATUS_CODE_SUCCESS, 0x04, 0x0E, 0); // U+2014
                    case (BYTE) 0x18: cp1252w[0] = (BYTE) 0x91; return RESULT(STATUS_CODE_SUCCESS, 0x04, 0x0F, 0); // U+2018
                    case (BYTE) 0x19: cp1252w[0] = (BYTE) 0x92; return RESULT(STATUS_CODE_SUCCESS, 0x04, 0x10, 0); // U+2019
                    case (BYTE) 0x1A: cp1252w[0] = (BYTE) 0x82; return RESULT(STATUS_CODE_SUCCESS, 0x04, 0x11, 0); // U+201A
                    case (BYTE) 0x1C: cp1252w[0] = (BYTE) 0x93; return RESULT(STATUS_CODE_SUCCESS, 0x04, 0x12, 0); // U+201C
                    case (BYTE) 0x1D: cp1252w[0] = (BYTE) 0x94; return RESULT(STATUS_CODE_SUCCESS, 0x04, 0x13, 0); // U+201D
                    case (BYTE) 0x1E: cp1252w[0] = (BYTE) 0x84; return RESULT(STATUS_CODE_SUCCESS, 0x04, 0x14, 0); // U+201E
                    case (BYTE) 0x20: cp1252w[0] = (BYTE) 0x86; return RESULT(STATUS_CODE_SUCCESS, 0x04, 0x15, 0); // U+2020
                    case (BYTE) 0x21: cp1252w[0] = (BYTE) 0x87; return RESULT(STATUS_CODE_SUCCESS, 0x04, 0x16, 0); // U+2021
                    case (BYTE) 0x22: cp1252w[0] = (BYTE) 0x95; return RESULT(STATUS_CODE_SUCCESS, 0x04, 0x17, 0); // U+2022
                    case (BYTE) 0x26: cp1252w[0] = (BYTE) 0x85; return RESULT(STATUS_CODE_SUCCESS, 0x04, 0x18, 0); // U+2026
                    case (BYTE) 0x30: cp1252w[0] = (BYTE) 0x89; return RESULT(STATUS_CODE_SUCCESS, 0x04, 0x19, 0); // U+2030
                    case (BYTE) 0x39: cp1252w[0] = (BYTE) 0x8B; return RESULT(STATUS_CODE_SUCCESS, 0x04, 0x1A, 0); // U+2039
                    case (BYTE) 0x3A: cp1252w[0] = (BYTE) 0x9B; return RESULT(STATUS_CODE_SUCCESS, 0x04, 0x1B, 0); // U+203A
                    case (BYTE) 0xAC: cp1252w[0] = (BYTE) 0x80; return RESULT(STATUS_CODE_SUCCESS, 0x04, 0x1C, 0); // U+20AC
                }
                break;

            case (BYTE) 0x21:
                switch (codepoint3) {
                    case (BYTE) 0x22: cp1252w[0] = (BYTE) 0x99; return RESULT(STATUS_CODE_SUCCESS, 0x04, 0x1D, 0); // U+2122
                }
                break;
        }
    }

    // Not a valid CP1252 character
    cp1252w[0] = (BYTE) 0x3F;
    return RESULT(STATUS_CODE_WARNING_PARTIAL, 0x04, 0x1E, 0);
}

CATALYST_RESULT catte_cp1252_decode(CATALYST_CP1252 cp1252, CATALYST_CODEPOINT* codepoint) {

    BYTE codeunit0 = cp1252[0];
    *codepoint = CODEPOINT(0, 0, 0, codeunit0);

    if (codeunit0 <= (BYTE) 0x7F || codeunit0 >= (BYTE) 0xA0) {
        // U+0000 through U+007F and U+00A0 through U+00FF map directly from CP1252
        return RESULT(STATUS_CODE_SUCCESS, 0x05, 0x03, 0);
    }

    switch (codeunit0) {
        case (BYTE) 0x80: *codepoint = CODEPOINT(0, 0, (BYTE) 0x20, (BYTE) 0xAC); return RESULT(STATUS_CODE_SUCCESS, 0x05, 0x04, 0); // U+20AC
        case (BYTE) 0x82: *codepoint = CODEPOINT(0, 0, (BYTE) 0x20, (BYTE) 0x1A); return RESULT(STATUS_CODE_SUCCESS, 0x05, 0x05, 0); // U+201A
        case (BYTE) 0x83: *codepoint = CODEPOINT(0, 0, (BYTE) 0x01, (BYTE) 0x92); return RESULT(STATUS_CODE_SUCCESS, 0x05, 0x06, 0); // U+0192
        case (BYTE) 0x84: *codepoint = CODEPOINT(0, 0, (BYTE) 0x20, (BYTE) 0x1E); return RESULT(STATUS_CODE_SUCCESS, 0x05, 0x07, 0); // U+201E
        case (BYTE) 0x85: *codepoint = CODEPOINT(0, 0, (BYTE) 0x20, (BYTE) 0x26); return RESULT(STATUS_CODE_SUCCESS, 0x05, 0x08, 0); // U+2026
        case (BYTE) 0x86: *codepoint = CODEPOINT(0, 0, (BYTE) 0x20, (BYTE) 0x20); return RESULT(STATUS_CODE_SUCCESS, 0x05, 0x09, 0); // U+2020
        case (BYTE) 0x87: *codepoint = CODEPOINT(0, 0, (BYTE) 0x20, (BYTE) 0x21); return RESULT(STATUS_CODE_SUCCESS, 0x05, 0x0A, 0); // U+2021
        case (BYTE) 0x88: *codepoint = CODEPOINT(0, 0, (BYTE) 0x02, (BYTE) 0xC6); return RESULT(STATUS_CODE_SUCCESS, 0x05, 0x0B, 0); // U+02C6
        case (BYTE) 0x89: *codepoint = CODEPOINT(0, 0, (BYTE) 0x20, (BYTE) 0x30); return RESULT(STATUS_CODE_SUCCESS, 0x05, 0x0C, 0); // U+2030
        case (BYTE) 0x8A: *codepoint = CODEPOINT(0, 0, (BYTE) 0x01, (BYTE) 0x60); return RESULT(STATUS_CODE_SUCCESS, 0x05, 0x0D, 0); // U+0160
        case (BYTE) 0x8B: *codepoint = CODEPOINT(0, 0, (BYTE) 0x20, (BYTE) 0x39); return RESULT(STATUS_CODE_SUCCESS, 0x05, 0x0E, 0); // U+2039
        case (BYTE) 0x8C: *codepoint = CODEPOINT(0, 0, (BYTE) 0x01, (BYTE) 0x52); return RESULT(STATUS_CODE_SUCCESS, 0x05, 0x0F, 0); // U+0152
        case (BYTE) 0x8E: *codepoint = CODEPOINT(0, 0, (BYTE) 0x01, (BYTE) 0x7D); return RESULT(STATUS_CODE_SUCCESS, 0x05, 0x10, 0); // U+017D
        case (BYTE) 0x91: *codepoint = CODEPOINT(0, 0, (BYTE) 0x20, (BYTE) 0x18); return RESULT(STATUS_CODE_SUCCESS, 0x05, 0x11, 0); // U+2018
        case (BYTE) 0x92: *codepoint = CODEPOINT(0, 0, (BYTE) 0x20, (BYTE) 0x19); return RESULT(STATUS_CODE_SUCCESS, 0x05, 0x12, 0); // U+2019
        case (BYTE) 0x93: *codepoint = CODEPOINT(0, 0, (BYTE) 0x20, (BYTE) 0x1C); return RESULT(STATUS_CODE_SUCCESS, 0x05, 0x13, 0); // U+201C
        case (BYTE) 0x94: *codepoint = CODEPOINT(0, 0, (BYTE) 0x20, (BYTE) 0x1D); return RESULT(STATUS_CODE_SUCCESS, 0x05, 0x14, 0); // U+201D
        case (BYTE) 0x95: *codepoint = CODEPOINT(0, 0, (BYTE) 0x20, (BYTE) 0x22); return RESULT(STATUS_CODE_SUCCESS, 0x05, 0x15, 0); // U+2022
        case (BYTE) 0x96: *codepoint = CODEPOINT(0, 0, (BYTE) 0x20, (BYTE) 0x13); return RESULT(STATUS_CODE_SUCCESS, 0x05, 0x16, 0); // U+2013
        case (BYTE) 0x97: *codepoint = CODEPOINT(0, 0, (BYTE) 0x20, (BYTE) 0x14); return RESULT(STATUS_CODE_SUCCESS, 0x05, 0x17, 0); // U+2014
        case (BYTE) 0x98: *codepoint = CODEPOINT(0, 0, (BYTE) 0x02, (BYTE) 0xDC); return RESULT(STATUS_CODE_SUCCESS, 0x05, 0x18, 0); // U+02DC
        case (BYTE) 0x99: *codepoint = CODEPOINT(0, 0, (BYTE) 0x21, (BYTE) 0x22); return RESULT(STATUS_CODE_SUCCESS, 0x05, 0x19, 0); // U+2122
        case (BYTE) 0x9A: *codepoint = CODEPOINT(0, 0, (BYTE) 0x01, (BYTE) 0x61); return RESULT(STATUS_CODE_SUCCESS, 0x05, 0x1A, 0); // U+0161
        case (BYTE) 0x9B: *codepoint = CODEPOINT(0, 0, (BYTE) 0x20, (BYTE) 0x3A); return RESULT(STATUS_CODE_SUCCESS, 0x05, 0x1B, 0); // U+203A
        case (BYTE) 0x9C: *codepoint = CODEPOINT(0, 0, (BYTE) 0x01, (BYTE) 0x53); return RESULT(STATUS_CODE_SUCCESS, 0x05, 0x1C, 0); // U+0153
        case (BYTE) 0x9E: *codepoint = CODEPOINT(0, 0, (BYTE) 0x01, (BYTE) 0x7E); return RESULT(STATUS_CODE_SUCCESS, 0x05, 0x1D, 0); // U+017E
        case (BYTE) 0x9F: *codepoint = CODEPOINT(0, 0, (BYTE) 0x01, (BYTE) 0x78); return RESULT(STATUS_CODE_SUCCESS, 0x05, 0x1E, 0); // U+0178
    }

    // Undefined CP1252 code unit
    *codepoint = CODEPOINT(0, 0, 0, (BYTE) 0x3F);
    return RESULT(STATUS_CODE_WARNING_PARTIAL, 0x05, 0x1F, 0);
}

CATALYST_NUINT catte_cp1252_length(CATALYST_CP1252 cp1252) {
    NUINT count = 0;
    while (cp1252[count] != (BYTE) '\0') {
        ++count;
    }
    return count;
}

/* Encode a known Unicode scalar into four writable UTF-8 units. */
static BYTE encode_utf8_scalar(const CATALYST_CODEPOINT codepoint, CATALYST_UTF8W utf8w) {
#if CATALYST_SUPPORTS_32BIT
    UINT value = codepoint.value;
    if (value < (UINT) 0x80u) {
        utf8w[0] = (BYTE) value;
        return 1;
    }
    if (value < (UINT) 0x800u) {
        utf8w[0] = (BYTE) ((UINT) 0xC0u | (value >> 6));
        utf8w[1] = (BYTE) ((UINT) 0x80u | (value & (UINT) 0x3Fu));
        return 2;
    }
    if (value < (UINT) 0x10000u) {
        utf8w[0] = (BYTE) ((UINT) 0xE0u | (value >> 12));
        utf8w[1] = (BYTE) ((UINT) 0x80u | ((value >> 6) & (UINT) 0x3Fu));
        utf8w[2] = (BYTE) ((UINT) 0x80u | (value & (UINT) 0x3Fu));
        return 3;
    }
    utf8w[0] = (BYTE) ((UINT) 0xF0u | (value >> 18));
    utf8w[1] = (BYTE) ((UINT) 0x80u | ((value >> 12) & (UINT) 0x3Fu));
    utf8w[2] = (BYTE) ((UINT) 0x80u | ((value >> 6) & (UINT) 0x3Fu));
    utf8w[3] = (BYTE) ((UINT) 0x80u | (value & (UINT) 0x3Fu));
    return 4;
#elif CATALYST_SUPPORTS_16BIT
    USHORT value = (USHORT) (((USHORT) codepoint.byte2 << 8) | (USHORT) codepoint.byte3);
    if (codepoint.byte1 == 0) {
        if (value < (USHORT) 0x80u) {
            utf8w[0] = (BYTE) value;
            return 1;
        }
        if (value < (USHORT) 0x800u) {
            utf8w[0] = (BYTE) ((USHORT) 0xC0u | (value >> 6));
            utf8w[1] = (BYTE) ((USHORT) 0x80u | (value & (USHORT) 0x3Fu));
            return 2;
        }
        utf8w[0] = (BYTE) ((USHORT) 0xE0u | (value >> 12));
        utf8w[1] = (BYTE) ((USHORT) 0x80u | ((value >> 6) & (USHORT) 0x3Fu));
        utf8w[2] = (BYTE) ((USHORT) 0x80u | (value & (USHORT) 0x3Fu));
        return 3;
    }
    utf8w[0] = (BYTE) ((BYTE) 0xF0u | (codepoint.byte1 >> 2));
    utf8w[1] = (BYTE) ((USHORT) 0x80u | ((USHORT) (codepoint.byte1 & (BYTE) 0x03u) << 4) | (value >> 12));
    utf8w[2] = (BYTE) ((USHORT) 0x80u | ((value >> 6) & (USHORT) 0x3Fu));
    utf8w[3] = (BYTE) ((USHORT) 0x80u | (value & (USHORT) 0x3Fu));
    return 4;
#else
    // Prepare code units
    BYTE codepoint1 = codepoint.byte1;
    BYTE codepoint2 = codepoint.byte2;
    BYTE codepoint3 = codepoint.byte3;

    // 1-byte ASCII
    if (codepoint1 == 0 && codepoint2 == 0 && codepoint3 < (BYTE) 0x80u) {
        utf8w[0] = codepoint3;
        return 1;
    }

    // 2-byte sequence
    if (codepoint1 == 0 && codepoint2 <= (BYTE) 0x07u) {
        BYTE t0 = (BYTE) (((codepoint2 & (BYTE) 0x07u) << 2) | (codepoint3 >> 6));
        BYTE t1 = (BYTE) (codepoint3 & (BYTE) 0x3Fu);
        utf8w[0] = (BYTE) ((BYTE) 0xC0u | t0);
        utf8w[1] = (BYTE) ((BYTE) 0x80u | t1);
        return 2;
    }

    // 3-byte sequence
    if (codepoint1 == 0) {
        BYTE t0 = (BYTE) (codepoint2 >> 4);
        BYTE t1 = (BYTE) (((codepoint2 & (BYTE) 0x0Fu) << 2) | (codepoint3 >> 6));
        BYTE t2 = (BYTE) (codepoint3 & (BYTE) 0x3Fu);
        utf8w[0] = (BYTE) ((BYTE) 0xE0u | t0);
        utf8w[1] = (BYTE) ((BYTE) 0x80u | t1);
        utf8w[2] = (BYTE) ((BYTE) 0x80u | t2);
        return 3;
    }

    // 4-byte sequence
    {
        BYTE t0 = (BYTE) ((codepoint1 & (BYTE) 0x1Cu) >> 2);
        BYTE t1 = (BYTE) (((codepoint1 & (BYTE) 0x03u) << 4) | (codepoint2 >> 4));
        BYTE t2 = (BYTE) (((codepoint2 & (BYTE) 0x0Fu) << 2) | (codepoint3 >> 6));
        BYTE t3 = (BYTE) (codepoint3 & (BYTE) 0x3Fu);
        utf8w[0] = (BYTE) ((BYTE) 0xF0u | t0);
        utf8w[1] = (BYTE) ((BYTE) 0x80u | t1);
        utf8w[2] = (BYTE) ((BYTE) 0x80u | t2);
        utf8w[3] = (BYTE) ((BYTE) 0x80u | t3);
        return 4;
    }
#endif
}

CATALYST_RESULT catte_utf8_encode(const CATALYST_CODEPOINT codepoint, CATALYST_UTF8W utf8w, CATALYST_NUINT* produced) {
    *produced = 0;
#if CATALYST_SUPPORTS_32BIT
    UINT value = codepoint.value;
    if (value > (UINT) 0x10FFFFu) {
#else
    if (codepoint.byte0 != 0 || codepoint.byte1 > (BYTE) 0x10u) {
#endif
        return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x07, 0x0A, 0);
    }
#if CATALYST_SUPPORTS_32BIT
    if (value >= (UINT) 0xD800u && value <= (UINT) 0xDFFFu) {
#else
    if (codepoint.byte1 == 0 && codepoint.byte2 >= (BYTE) 0xD8u && codepoint.byte2 <= (BYTE) 0xDFu) {
#endif
        return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x07, 0x07, 0);
    }
    BYTE count = encode_utf8_scalar(codepoint, utf8w);
    *produced = count;
    if (count == 1) return RESULT(STATUS_CODE_SUCCESS, 0x07, 0x03, 0);
    if (count == 2) return RESULT(STATUS_CODE_SUCCESS, 0x07, 0x05, 0);
    if (count == 3) return RESULT(STATUS_CODE_SUCCESS, 0x07, 0x08, 0);
    return RESULT(STATUS_CODE_SUCCESS, 0x07, 0x09, 0);
}

CATALYST_RESULT catte_utf8_decode(CATALYST_UTF8 utf8, CATALYST_CODEPOINT* codepoint, CATALYST_NUINT* consumed) {
    *consumed = 0;

    // Zero out the codepoint
    BYTE codeunit0 = utf8[0];
    *codepoint = CODEPOINT();

    // NUL '\0' character
    if (codeunit0 == (BYTE) '\0') {
        *consumed = 1;
        return RESULT(STATUS_CODE_SUCCESS, 0x08, 0x04, 0);
    }

    // 1-byte ASCII
    if (codeunit0 < (BYTE) 0x80) {
        *codepoint = CODEPOINT(0, 0, 0, codeunit0);
        *consumed = 1;
        return RESULT(STATUS_CODE_SUCCESS, 0x08, 0x05, 0);
    }

    // 2-byte sequence
    if (codeunit0 >= (BYTE) 0xC2u && codeunit0 <= (BYTE) 0xDFu) {
        BYTE codeunit1 = utf8[1];
        if (codeunit1 == 0) {
            // Unexpected end of input
            return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x08, 0x06, 0);
        }
        if (codeunit1 < (BYTE) 0x80u || codeunit1 > (BYTE) 0xBFu) {
            // Invalid continuation byte
            return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x08, 0x07, 0);
        }
#if CATALYST_SUPPORTS_32BIT
        codepoint->value = ((UINT) (codeunit0 & (BYTE) 0x1Fu) << 6) |
                           (UINT) (codeunit1 & (BYTE) 0x3Fu);
#elif CATALYST_SUPPORTS_16BIT
        USHORT value = (USHORT) (((USHORT) (codeunit0 & (BYTE) 0x1Fu) << 6) | (USHORT) (codeunit1 & (BYTE) 0x3Fu));
        codepoint->byte2 = (BYTE) (value >> 8);
        codepoint->byte3 = (BYTE) value;
#else
        BYTE t0 = (BYTE) (codeunit0 & (BYTE) 0x1Fu);
        BYTE t1 = (BYTE) (codeunit1 & (BYTE) 0x3Fu);
        codepoint->byte2 = (BYTE) (t0 >> 2);
        codepoint->byte3 = (BYTE) (((t0 & (BYTE) 0x03u) << 6) | t1);
#endif
        *consumed = 2;
        return RESULT(STATUS_CODE_SUCCESS, 0x08, 0x08, 0);
    }

    // 3-byte sequence
    if (codeunit0 >= (BYTE) 0xE0u && codeunit0 <= (BYTE) 0xEFu) {
        BYTE codeunit1 = utf8[1];
        // A NUL ends the readable string; never fetch another byte beyond it.
        BYTE codeunit2 = codeunit1 == 0 ? 0 : utf8[2];
        if (codeunit1 == 0 || codeunit2 == 0) {
            // Unexpected end of input
            return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x08, 0x09, codeunit1 == 0 ? 1 : 2);
        }
        if (codeunit1 < (BYTE) 0x80u || codeunit1 > (BYTE) 0xBFu) {
            // Invalid continuation byte
            return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x08, 0x0A, 0);
        }
        if (codeunit2 < (BYTE) 0x80u || codeunit2 > (BYTE) 0xBFu) {
            // Invalid continuation byte
            return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x08, 0x0B, 0);
        }
        if (codeunit0 == (BYTE) 0xE0u && codeunit1 < (BYTE) 0xA0u) {
            // Overlong encoding
            return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x08, 0x0C, 0);
        }
        if (codeunit0 == (BYTE) 0xEDu && codeunit1 >= (BYTE) 0xA0u) {
            // Invalid surrogate codepoint
            return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x08, 0x0D, 0);
        }
#if CATALYST_SUPPORTS_32BIT
        codepoint->value = ((UINT) (codeunit0 & (BYTE) 0x0Fu) << 12) |
                           ((UINT) (codeunit1 & (BYTE) 0x3Fu) << 6) |
                           (UINT) (codeunit2 & (BYTE) 0x3Fu);
#elif CATALYST_SUPPORTS_16BIT
        USHORT value = (USHORT) (((USHORT) (codeunit0 & (BYTE) 0x0Fu) << 12) | ((USHORT) (codeunit1 & (BYTE) 0x3Fu) << 6) | (USHORT) (codeunit2 & (BYTE) 0x3Fu));
        codepoint->byte2 = (BYTE) (value >> 8);
        codepoint->byte3 = (BYTE) value;
#else
        BYTE t0 = (BYTE) (codeunit0 & (BYTE) 0x0Fu);
        BYTE t1 = (BYTE) (codeunit1 & (BYTE) 0x3Fu);
        BYTE t2 = (BYTE) (codeunit2 & (BYTE) 0x3Fu);
        codepoint->byte2 = (BYTE) ((t0 << 4) | (t1 >> 2));
        codepoint->byte3 = (BYTE) (((t1 & (BYTE) 0x03u) << 6) | t2);
#endif
        *consumed = 3;
        return RESULT(STATUS_CODE_SUCCESS, 0x08, 0x0E, 0);
    }

    // 4-byte sequence
    if (codeunit0 >= (BYTE) 0xF0u && codeunit0 <= (BYTE) 0xF4u) {
        BYTE codeunit1 = utf8[1];
        BYTE codeunit2 = codeunit1 == 0 ? 0 : utf8[2];
        BYTE codeunit3 = codeunit2 == 0 ? 0 : utf8[3];
        if (codeunit1 == 0 || codeunit2 == 0 || codeunit3 == 0) {
            // Unexpected end of input
            return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x08, 0x0F, codeunit1 == 0 ? 1 : (codeunit2 == 0 ? 2 : 3));
        }
        if (codeunit1 < 0x80u || codeunit1 > 0xBFu) {
            // Invalid continuation byte
            return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x08, 0x10, 0);
        }
        if (codeunit2 < 0x80u || codeunit2 > 0xBFu) {
            // Invalid continuation byte
            return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x08, 0x11, 0);
        }
        if (codeunit3 < 0x80u || codeunit3 > 0xBFu) {
            // Invalid continuation byte
            return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x08, 0x12, 0);
        }
        if (codeunit0 == 0xF0u && codeunit1 < 0x90u) {
            // Overlong encoding
            return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x08, 0x13, 0);
        }
        if (codeunit0 == 0xF4u && codeunit1 > 0x8Fu) {
            // Codepoints above U+10FFFF
            return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x08, 0x14, 0);
        }
#if CATALYST_SUPPORTS_32BIT
        codepoint->value = ((UINT) (codeunit0 & (BYTE) 0x07u) << 18) |
                           ((UINT) (codeunit1 & (BYTE) 0x3Fu) << 12) |
                           ((UINT) (codeunit2 & (BYTE) 0x3Fu) << 6) |
                           (UINT) (codeunit3 & (BYTE) 0x3Fu);
#elif CATALYST_SUPPORTS_16BIT
        USHORT value = (USHORT) (((USHORT) (codeunit1 & (BYTE) 0x0Fu) << 12) | ((USHORT) (codeunit2 & (BYTE) 0x3Fu) << 6) | (USHORT) (codeunit3 & (BYTE) 0x3Fu));
        codepoint->byte1 = (BYTE) (((codeunit0 & (BYTE) 0x07u) << 2) | ((codeunit1 & (BYTE) 0x30u) >> 4));
        codepoint->byte2 = (BYTE) (value >> 8);
        codepoint->byte3 = (BYTE) value;
#else
        BYTE t0 = (BYTE) (codeunit0 & (BYTE) 0x07u);
        BYTE t1 = (BYTE) (codeunit1 & (BYTE) 0x3Fu);
        BYTE t2 = (BYTE) (codeunit2 & (BYTE) 0x3Fu);
        BYTE t3 = (BYTE) (codeunit3 & (BYTE) 0x3Fu);
        codepoint->byte0 = 0;
        codepoint->byte1 = (BYTE) ((t0 << 2) | (t1 >> 4));
        codepoint->byte2 = (BYTE) (((t1 & (BYTE) 0x0Fu) << 4) | (t2 >> 2));
        codepoint->byte3 = (BYTE) (((t2 & (BYTE) 0x03u) << 6) | t3);
#endif
        *consumed = 4;
        return RESULT(STATUS_CODE_SUCCESS, 0x08, 0x15, 0); // Valid 4-byte sequence
    }

    // Invalid leading code unit
    return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x08, 0x16, 0);
}

CATALYST_RESULT catte_utf8_length(CATALYST_UTF8 utf8, CATALYST_NUINT* length) {
    *length = 0;

    // Skip BOM if present
    if (utf8[0] == (BYTE) 0xEFu && utf8[1] == (BYTE) 0xBBu && utf8[2] == (BYTE) 0xBFu) {
        utf8 += 3;
    }

    NUINT count = 0;
    while (*utf8) {
        if (*utf8 < (BYTE) 0x80u) {
            ++count;
            ++utf8;
            continue;
        }
        CODEPOINT codepoint;
        NUINT consumed;
        RESULT decodeResult;
        decodeResult = catte_utf8_decode(utf8, &codepoint, &consumed);
        if (!status_code_is_success(decodeResult.status)) {
            return RESULT(decodeResult.status, 0x09, 0x03, decodeResult.operation);
        }
        ++count;
        utf8 += consumed;
    }
    *length = count;
    return RESULT(STATUS_CODE_SUCCESS, 0x09, 0x05, 0);
}

/* Encode a known Unicode scalar into two writable UTF-16LE units. */
static BYTE encode_utf16le_scalar(const CATALYST_CODEPOINT codepoint, CATALYST_UTF16LEW utf16lew) {
#if CATALYST_SUPPORTS_32BIT
    UINT value = codepoint.value;
    if (value < (UINT) 0x10000u) {
#if CATALYST_SUPPORTS_16BIT
        utf16lew[0].value = (USHORT) value;
#else
        utf16lew[0] = UTF16LE_CODE_UNIT((BYTE) (value >> 8), (BYTE) value);
#endif
        return 1;
    }
    value -= (UINT) 0x10000u;
    UINT high = (UINT) 0xD800u | (value >> 10);
    UINT low = (UINT) 0xDC00u | (value & (UINT) 0x03FFu);
#if CATALYST_SUPPORTS_16BIT
    utf16lew[0].value = (USHORT) high;
    utf16lew[1].value = (USHORT) low;
#else
    utf16lew[0] = UTF16LE_CODE_UNIT((BYTE) (high >> 8), (BYTE) high);
    utf16lew[1] = UTF16LE_CODE_UNIT((BYTE) (low >> 8), (BYTE) low);
#endif
    return 2;
#elif CATALYST_SUPPORTS_16BIT
    USHORT value = (USHORT) (((USHORT) codepoint.byte2 << 8) | (USHORT) codepoint.byte3);
    if (codepoint.byte1 == 0) {
        utf16lew[0].value = value;
        return 1;
    }
    USHORT high = (USHORT) ((USHORT) 0xD800u | ((USHORT) (codepoint.byte1 - (BYTE) 1) << 6) | (value >> 10));
    USHORT low = (USHORT) ((USHORT) 0xDC00u | (value & (USHORT) 0x03FFu));
    utf16lew[0].value = high;
    utf16lew[1].value = low;
    return 2;
#else
    // Prepare code units
    BYTE codepoint1 = codepoint.byte1;
    BYTE codepoint2 = codepoint.byte2;
    BYTE codepoint3 = codepoint.byte3;

    // Single UTF-16 code unit
    if (codepoint1 == 0) {
        utf16lew[0].msb = codepoint2;
        utf16lew[0].lsb = codepoint3;
        return 1;
    }

    // Surrogate pair
    BYTE x2 = (BYTE) (codepoint1 - (BYTE) 0x01u);
    BYTE x1 = codepoint2;
    BYTE x0 = codepoint3;

    // High surrogate: 0xD800 + ((codepoint - 0x10000) >> 10)
    BYTE hs_hi2 = (BYTE) (x2 >> 2);
    BYTE hs_lo8 = (BYTE) (((x2 & (BYTE) 0x03u) << 6) | (x1 >> 2));

    // Low surrogate: 0xDC00 + ((codepoint - 0x10000) & 0x03FF)
    BYTE ls_hi2 = (BYTE) (x1 & (BYTE) 0x03u);
    BYTE ls_lo8 = x0;

    utf16lew[0].msb = (BYTE) ((BYTE) 0xD8u | hs_hi2);
    utf16lew[0].lsb = hs_lo8;
    utf16lew[1].msb = (BYTE) ((BYTE) 0xDCu | ls_hi2);
    utf16lew[1].lsb = ls_lo8;
    return 2;
#endif
}

CATALYST_RESULT catte_utf16le_encode(const CATALYST_CODEPOINT codepoint, CATALYST_UTF16LEW utf16lew, CATALYST_NUINT* produced) {
    *produced = 0;
#if CATALYST_SUPPORTS_32BIT
    UINT value = codepoint.value;
    if (value > (UINT) 0x10FFFFu) {
#else
    if (codepoint.byte0 != 0 || codepoint.byte1 > (BYTE) 0x10u) {
#endif
        return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x0A, 0x03, 0);
    }
#if CATALYST_SUPPORTS_32BIT
    if (value >= (UINT) 0xD800u && value <= (UINT) 0xDFFFu) {
#else
    if (codepoint.byte1 == 0 && codepoint.byte2 >= (BYTE) 0xD8u && codepoint.byte2 <= (BYTE) 0xDFu) {
#endif
        return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x0A, 0x04, 0);
    }
    BYTE count = encode_utf16le_scalar(codepoint, utf16lew);
    *produced = count;
    if (count == 1) return RESULT(STATUS_CODE_SUCCESS, 0x0A, 0x05, 0);
    return RESULT(STATUS_CODE_SUCCESS, 0x0A, 0x06, 0);
}

CATALYST_RESULT catte_utf16le_decode(CATALYST_UTF16LE utf16le, CATALYST_CODEPOINT* codepoint, CATALYST_NUINT* consumed) {
    *consumed = 0;

    // Zero out the codepoint
#if CATALYST_SUPPORTS_16BIT
    USHORT first = utf16le[0].value;
    USHORT type = (USHORT) (first >> 10);
#else
    BYTE codeunit0 = utf16le[0].msb;
    BYTE codeunit1 = utf16le[0].lsb;
#endif
    *codepoint = CODEPOINT();

    // NUL '\0' character
#if CATALYST_SUPPORTS_16BIT
    if (first == 0) {
#else
    if (codeunit0 == 0 && codeunit1 == 0) {
#endif
        *consumed = 1;
        return RESULT(STATUS_CODE_SUCCESS, 0x0B, 0x04, 0);
    }

    // Low surrogate without preceding high surrogate
#if CATALYST_SUPPORTS_16BIT
    if (type == (USHORT) 0x37u) {
#else
    if (codeunit0 >= (BYTE) 0xDCu && codeunit0 <= (BYTE) 0xDFu) {
#endif
        return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x0B, 0x05, 0);
    }

    // Not a surrogate pair, single code unit
#if CATALYST_SUPPORTS_16BIT
    if (type != (USHORT) 0x36u) {
#if CATALYST_SUPPORTS_32BIT
        codepoint->value = (UINT) first;
#else
        *codepoint = CODEPOINT(0, 0, (BYTE) (first >> 8), (BYTE) first);
#endif
#else
    if (codeunit0 < (BYTE) 0xD8u || codeunit0 > (BYTE) 0xDBu) {
        *codepoint = CODEPOINT(0, 0, codeunit0, codeunit1);
#endif
        *consumed = 1;
        return RESULT(STATUS_CODE_SUCCESS, 0x0B, 0x06, 0);
    }

    // Surrogate pair, must be followed by a low surrogate
#if CATALYST_SUPPORTS_16BIT
    USHORT second = utf16le[1].value;
    if ((USHORT) (second >> 10) != (USHORT) 0x37u) {
#else
    BYTE codeunit2 = utf16le[1].msb;
    BYTE codeunit3 = utf16le[1].lsb;
    if (!(codeunit2 >= (BYTE) 0xDCu && codeunit2 <= (BYTE) 0xDFu)) {
#endif
        return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x0B, 0x07, 0);
    }

    // Extract the 20-bit codepoint from the surrogate pair
#if CATALYST_SUPPORTS_32BIT
#if CATALYST_SUPPORTS_16BIT
    UINT high = (UINT) first & (UINT) 0x03FFu;
    UINT low = (UINT) second & (UINT) 0x03FFu;
#else
    UINT high = ((UINT) (codeunit0 & (BYTE) 0x03u) << 8) | (UINT) codeunit1;
    UINT low = ((UINT) (codeunit2 & (BYTE) 0x03u) << 8) | (UINT) codeunit3;
#endif
    codepoint->value = (UINT) 0x10000u + ((high << 10) | low);
#elif CATALYST_SUPPORTS_16BIT
    USHORT high = (USHORT) (first & (USHORT) 0x03FFu);
    USHORT low = (USHORT) (second & (USHORT) 0x03FFu);
    USHORT value = (USHORT) (((high & (USHORT) 0x3Fu) << 10) | low);
    codepoint->byte1 = (BYTE) ((high >> 6) + (USHORT) 1);
    codepoint->byte2 = (BYTE) (value >> 8);
    codepoint->byte3 = (BYTE) value;
#else
    BYTE hs_hi = (BYTE) (codeunit0 & (BYTE) 0x03u);
    BYTE hs_lo = codeunit1;
    BYTE ls_hi = (BYTE) (codeunit2 & (BYTE) 0x03u);
    BYTE ls_lo = codeunit3;

    BYTE p0 = ls_lo;
    BYTE p1 = (BYTE) (((hs_lo & (BYTE) 0x3Fu) << 2) | ls_hi);
    BYTE p2 = (BYTE) (((hs_hi & (BYTE) 0x03u) << 2) | (hs_lo >> 6));

    codepoint->byte0 = 0;
    codepoint->byte1 = (BYTE) (p2 + (BYTE) 0x01u);
    codepoint->byte2 = p1;
    codepoint->byte3 = p0;
#endif
    *consumed = 2;
    return RESULT(STATUS_CODE_SUCCESS, 0x0B, 0x08, 0);
}

CATALYST_RESULT catte_utf16le_length(CATALYST_UTF16LE utf16le, CATALYST_NUINT* length) {
    *length = 0;

    // Skip BOM if present
#if CATALYST_SUPPORTS_16BIT
    if (utf16le[0].value == (USHORT) 0xFEFFu) {
#else
    if (utf16le[0].msb == (BYTE) 0xFEu && utf16le[0].lsb == (BYTE) 0xFFu) {
#endif
        utf16le += 1;
    }

    NUINT count = 0;
#if CATALYST_SUPPORTS_16BIT
    while (utf16le[0].value != 0) {
#else
    while (utf16le[0].msb != 0 || utf16le[0].lsb != 0) {
#endif
#if CATALYST_SUPPORTS_16BIT
        if (utf16le[0].value < (USHORT) 0xD800u || utf16le[0].value > (USHORT) 0xDFFFu) {
#else
        if (utf16le[0].msb < (BYTE) 0xD8u || utf16le[0].msb > (BYTE) 0xDFu) {
#endif
            ++count;
            ++utf16le;
            continue;
        }
        CODEPOINT codepoint;
        NUINT consumed;
        RESULT decodeResult;
        decodeResult = catte_utf16le_decode(utf16le, &codepoint, &consumed);
        if (!status_code_is_success(decodeResult.status)) {
            return RESULT(decodeResult.status, 0x0C, 0x03, decodeResult.operation); // Invalid UTF-16LE sequence
        }
        ++count;
        utf16le += consumed;
    }
    *length = count;
    return RESULT(STATUS_CODE_SUCCESS, 0x0C, 0x05, 0);
}

CATALYST_RESULT catte_ascii_to_cp1252(CATALYST_ASCII ascii, CATALYST_CP1252W cp1252w) {

    STATUS_CODE status = STATUS_CODE_SUCCESS;
    NUINT index = 0;

    while (ascii[index] != (BYTE) '\0') {
        if (ascii[index] < (BYTE) 0x80u) {
            cp1252w[index] = ascii[index];
        } else {
            cp1252w[index] = (BYTE) 0x3F;
            status = STATUS_CODE_WARNING_PARTIAL;
        }

        ++index;
    }

    cp1252w[index] = (BYTE) '\0';
    return RESULT(status, 0x0D, 0x04, 0);
}

CATALYST_RESULT catte_ascii_to_utf8(CATALYST_ASCII ascii, CATALYST_UTF8W utf8w, CATALYST_NUINT capacity) {
    if (capacity == 0) {
        return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x0E, 0x03, 0);
    }

    STATUS_CODE status = STATUS_CODE_SUCCESS;
    NUINT read = 0;
    NUINT write = 0;

    while (ascii[read] != (BYTE) '\0') {
        if ((capacity - write) <= 1) {
            return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x0E, 0x04, 0);
        }

        if (ascii[read] < (BYTE) 0x80u) {
            utf8w[write] = ascii[read];
        } else {
            utf8w[write] = (BYTE) 0x3F;
            status = STATUS_CODE_WARNING_PARTIAL;
        }

        ++read;
        ++write;
    }

    utf8w[write] = (BYTE) '\0';
    return RESULT(status, 0x0E, 0x05, 0);
}

CATALYST_RESULT catte_ascii_to_utf16le(CATALYST_ASCII ascii, CATALYST_UTF16LEW utf16lew, CATALYST_NUINT capacity) {
    if (capacity == 0) {
        return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x0F, 0x03, 0);
    }

    STATUS_CODE status = STATUS_CODE_SUCCESS;
    NUINT read = 0;
    NUINT write = 0;

    while (ascii[read] != (BYTE) '\0') {
        if ((capacity - write) <= 1) {
            return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x0F, 0x04, 0);
        }

        if (ascii[read] < (BYTE) 0x80u) {
            utf16lew[write] = UTF16LE_CODE_UNIT(0, ascii[read]);
        } else {
            utf16lew[write] = UTF16LE_CODE_UNIT(0, (BYTE) 0x3F);
            status = STATUS_CODE_WARNING_PARTIAL;
        }

        ++read;
        ++write;
    }

    utf16lew[write] = UTF16LE_CODE_UNIT();
    return RESULT(status, 0x0F, 0x05, 0);
}

CATALYST_RESULT catte_cp1252_to_ascii(CATALYST_CP1252 cp1252, CATALYST_ASCIIW asciiw) {
    STATUS_CODE status = STATUS_CODE_SUCCESS;
    NUINT index = 0;
    while (cp1252[index] != (BYTE) '\0') {
        if (cp1252[index] < (BYTE) 0x80u) {
            asciiw[index] = cp1252[index];
        } else {
            asciiw[index] = (BYTE) 0x3F;
            status = STATUS_CODE_WARNING_PARTIAL;
        }
        ++index;
    }
    asciiw[index] = (BYTE) '\0';
    return RESULT(status, 0x10, 0x06, 0);
}

CATALYST_RESULT catte_cp1252_to_utf8(CATALYST_CP1252 cp1252, CATALYST_UTF8W utf8w, CATALYST_NUINT capacity) {
    if (capacity == 0) {
        return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x11, 0x03, 0);
    }

    STATUS_CODE status = STATUS_CODE_SUCCESS;
    NUINT read = 0;
    NUINT write = 0;

    while (cp1252[read] != (BYTE) '\0') {
        CODEPOINT codepoint;
        BYTE output[4];
        NUINT produced;
        RESULT decodeResult;
        NUINT i;

        if (cp1252[read] < (BYTE) 0x80u) {
            output[0] = cp1252[read];
            produced = 1;
        } else {
            decodeResult = catte_cp1252_decode(cp1252 + read, &codepoint);
            if (status_code_is_warning(decodeResult.status)) {
                status = STATUS_CODE_WARNING_PARTIAL;
            }

            produced = encode_utf8_scalar(codepoint, output);
        }

        if (produced >= (capacity - write)) {
            return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x11, 0x06, 0);
        }

        for (i = 0; i < produced; ++i) {
            utf8w[write + i] = output[i];
        }

        ++read;
        write += produced;
    }

    utf8w[write] = (BYTE) '\0';
    return RESULT(status, 0x11, 0x07, 0);
}

CATALYST_RESULT catte_cp1252_to_utf16le(CATALYST_CP1252 cp1252, CATALYST_UTF16LEW utf16lew, CATALYST_NUINT capacity) {
    if (capacity == 0) {
        return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x12, 0x03, 0);
    }

    STATUS_CODE status = STATUS_CODE_SUCCESS;
    NUINT index = 0;

    while (cp1252[index] != (BYTE) '\0') {
        if ((capacity - index) <= 1) {
            return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x12, 0x06, 0);
        }

        BYTE unit = cp1252[index];

        if (unit < (BYTE) 0x80u || unit >= (BYTE) 0xA0u) {
            // Directly mapped code units need no intermediate codepoint.
            utf16lew[index] = UTF16LE_CODE_UNIT(0, unit);
        } else {
            CODEPOINT codepoint;
            RESULT decodeResult = catte_cp1252_decode(cp1252 + index, &codepoint);
            if (status_code_is_warning(decodeResult.status)) {
                status = STATUS_CODE_WARNING_PARTIAL;
            }

#if CATALYST_SUPPORTS_32BIT
#if CATALYST_SUPPORTS_16BIT
            utf16lew[index].value = (USHORT) codepoint.value;
#else
            utf16lew[index] = UTF16LE_CODE_UNIT((BYTE) (codepoint.value >> 8), (BYTE) codepoint.value);
#endif
#else
            utf16lew[index] = UTF16LE_CODE_UNIT(codepoint.byte2, codepoint.byte3);
#endif
        }

        ++index;
    }

    utf16lew[index] = UTF16LE_CODE_UNIT();
    return RESULT(status, 0x12, 0x07, 0);
}
CATALYST_RESULT catte_utf8_to_ascii(CATALYST_UTF8 utf8, CATALYST_ASCIIW asciiw, CATALYST_NUINT capacity) {
    if (capacity == 0) {
        return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x13, 0x03, 0);
    }

    // Skip BOM if present
    if (utf8[0] == (BYTE) 0xEFu && utf8[1] == (BYTE) 0xBBu && utf8[2] == (BYTE) 0xBFu) {
        utf8 += 3;
    }

    STATUS_CODE status = STATUS_CODE_SUCCESS;
    NUINT write = 0;

    while (utf8[0] != (BYTE) '\0') {
        CODEPOINT codepoint;
        BYTE output[1];
        NUINT consumed;
        RESULT decodeResult;
        RESULT encodeResult;

        if (utf8[0] < (BYTE) 0x80u) {
            consumed = 1;
            output[0] = utf8[0];
        } else {
            decodeResult = catte_utf8_decode(utf8, &codepoint, &consumed);
            if (!status_code_is_success(decodeResult.status)) {
                return RESULT(decodeResult.status, 0x13, 0x04, decodeResult.operation);
            }

            encodeResult = catte_ascii_encode(codepoint, output);
            if (status_code_is_warning(encodeResult.status)) {
                status = STATUS_CODE_WARNING_PARTIAL;
            }
        }

        if ((capacity - write) <= 1) {
            return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x13, 0x06, 0);
        }

        asciiw[write] = output[0];
        utf8 += consumed;
        ++write;
    }

    asciiw[write] = (BYTE) '\0';
    return RESULT(status, 0x13, 0x07, 0);
}

CATALYST_RESULT catte_utf8_to_cp1252(CATALYST_UTF8 utf8, CATALYST_CP1252W cp1252w, CATALYST_NUINT capacity) {
    if (capacity == 0) {
        return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x14, 0x03, 0);
    }

    // Skip BOM if present
    if (utf8[0] == (BYTE) 0xEFu && utf8[1] == (BYTE) 0xBBu && utf8[2] == (BYTE) 0xBFu) {
        utf8 += 3;
    }

    STATUS_CODE status = STATUS_CODE_SUCCESS;
    NUINT write = 0;

    while (utf8[0] != (BYTE) '\0') {
        CODEPOINT codepoint;
        BYTE output[1];
        NUINT consumed;
        RESULT decodeResult;
        RESULT encodeResult;

        if (utf8[0] < (BYTE) 0x80u) {
            consumed = 1;
            output[0] = utf8[0];
        } else {
            decodeResult = catte_utf8_decode(utf8, &codepoint, &consumed);
            if (!status_code_is_success(decodeResult.status)) {
                return RESULT(decodeResult.status, 0x14, 0x04, decodeResult.operation);
            }

            encodeResult = catte_cp1252_encode(codepoint, output);
            if (status_code_is_warning(encodeResult.status)) {
                status = STATUS_CODE_WARNING_PARTIAL;
            }
        }

        if ((capacity - write) <= 1) {
            return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x14, 0x06, 0);
        }

        cp1252w[write] = output[0];
        utf8 += consumed;
        ++write;
    }

    cp1252w[write] = (BYTE) '\0';
    return RESULT(status, 0x14, 0x07, 0);
}

CATALYST_RESULT catte_utf8_to_utf16le(CATALYST_UTF8 utf8, CATALYST_UTF16LEW utf16lew, CATALYST_NUINT capacity) {
    if (capacity == 0) {
        return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x15, 0x03, 0);
    }

    // Skip BOM if present
    if (utf8[0] == (BYTE) 0xEFu && utf8[1] == (BYTE) 0xBBu && utf8[2] == (BYTE) 0xBFu) {
        utf8 += 3;
    }

    NUINT write = 0;

    while (utf8[0] != (BYTE) '\0') {
        BYTE first = utf8[0];
        CATALYST_CODEPOINT codepoint;
        NUINT consumed = 1;
        BYTE produced = 1;

        if (first >= (BYTE) 0x80u) {
            RESULT decodeResult = catte_utf8_decode(utf8, &codepoint, &consumed);
            if (!status_code_is_success(decodeResult.status)) {
                return RESULT(decodeResult.status, 0x15, 0x04, decodeResult.operation);
            }

            // Only a valid four-byte UTF-8 sequence requires a surrogate pair.
            produced = consumed == 4 ? (BYTE) 2 : (BYTE) 1;
        }

        if (produced >= (capacity - write)) {
            return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x15, 0x06, 0);
        }

        if (first < (BYTE) 0x80u) {
            utf16lew[write] = UTF16LE_CODE_UNIT(0, first);
        } else {
            encode_utf16le_scalar(codepoint, utf16lew + write);
        }

        utf8 += consumed;
        write += produced;
    }

    utf16lew[write] = UTF16LE_CODE_UNIT();
    return RESULT(STATUS_CODE_SUCCESS, 0x15, 0x07, 0);
}

CATALYST_RESULT catte_utf16le_to_ascii(CATALYST_UTF16LE utf16le, CATALYST_ASCIIW asciiw, CATALYST_NUINT capacity) {
    if (capacity == 0) {
        return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x16, 0x03, 0);
    }

    // Skip BOM if present
#if CATALYST_SUPPORTS_16BIT
    if (utf16le[0].value == (USHORT) 0xFEFFu) {
#else
    if (utf16le[0].msb == (BYTE) 0xFEu && utf16le[0].lsb == (BYTE) 0xFFu) {
#endif
        utf16le += 1;
    }

    STATUS_CODE status = STATUS_CODE_SUCCESS;
    NUINT write = 0;

#if CATALYST_SUPPORTS_16BIT
    while (utf16le[0].value != 0) {
#else
    while (utf16le[0].msb != 0 || utf16le[0].lsb != 0) {
#endif
        CODEPOINT codepoint;
        BYTE output[1];
        NUINT consumed;
        RESULT decodeResult;
        RESULT encodeResult;

        decodeResult = catte_utf16le_decode(utf16le, &codepoint, &consumed);
        if (!status_code_is_success(decodeResult.status)) {
            return RESULT(decodeResult.status, 0x16, 0x04, decodeResult.operation);
        }

        encodeResult = catte_ascii_encode(codepoint, output);
        if (status_code_is_warning(encodeResult.status)) {
            status = STATUS_CODE_WARNING_PARTIAL;
        }

        if ((capacity - write) <= 1) {
            return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x16, 0x06, 0);
        }

        asciiw[write] = output[0];
        utf16le += consumed;
        ++write;
    }

    asciiw[write] = (BYTE) '\0';
    return RESULT(status, 0x16, 0x07, 0);
}

CATALYST_RESULT catte_utf16le_to_cp1252(CATALYST_UTF16LE utf16le, CATALYST_CP1252W cp1252w, CATALYST_NUINT capacity) {
    if (capacity == 0) {
        return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x17, 0x03, 0);
    }

    // Skip BOM if present
#if CATALYST_SUPPORTS_16BIT
    if (utf16le[0].value == (USHORT) 0xFEFFu) {
#else
    if (utf16le[0].msb == (BYTE) 0xFEu && utf16le[0].lsb == (BYTE) 0xFFu) {
#endif
        utf16le += 1;
    }

    STATUS_CODE status = STATUS_CODE_SUCCESS;
    NUINT write = 0;

#if CATALYST_SUPPORTS_16BIT
    while (utf16le[0].value != 0) {
#else
    while (utf16le[0].msb != 0 || utf16le[0].lsb != 0) {
#endif
        CODEPOINT codepoint;
        BYTE output[1];
        NUINT consumed;
        RESULT decodeResult;
        RESULT encodeResult;

#if CATALYST_SUPPORTS_16BIT
        if (utf16le[0].value < (USHORT) 0x80u) {
            output[0] = (BYTE) utf16le[0].value;
#else
        if (utf16le[0].msb == 0 && utf16le[0].lsb < (BYTE) 0x80u) {
            output[0] = utf16le[0].lsb;
#endif
            consumed = 1;
        } else {
            decodeResult = catte_utf16le_decode(utf16le, &codepoint, &consumed);
            if (!status_code_is_success(decodeResult.status)) {
                return RESULT(decodeResult.status, 0x17, 0x04, decodeResult.operation);
            }

            encodeResult = catte_cp1252_encode(codepoint, output);
            if (status_code_is_warning(encodeResult.status)) {
                status = STATUS_CODE_WARNING_PARTIAL;
            }
        }

        if ((capacity - write) <= 1) {
            return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x17, 0x06, 0);
        }

        cp1252w[write] = output[0];
        utf16le += consumed;
        ++write;
    }

    cp1252w[write] = (BYTE) '\0';
    return RESULT(status, 0x17, 0x07, 0);
}

CATALYST_RESULT catte_utf16le_to_utf8(CATALYST_UTF16LE utf16le, CATALYST_UTF8W utf8w, CATALYST_NUINT capacity) {
    if (capacity == 0) {
        return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x18, 0x03, 0);
    }

    // Skip BOM if present
#if CATALYST_SUPPORTS_16BIT
    if (utf16le[0].value == (USHORT) 0xFEFFu) {
#else
    if (utf16le[0].msb == (BYTE) 0xFEu && utf16le[0].lsb == (BYTE) 0xFFu) {
#endif
        utf16le += 1;
    }

    NUINT write = 0;

#if CATALYST_SUPPORTS_16BIT
    while (utf16le[0].value != 0) {
#else
    while (utf16le[0].msb != 0 || utf16le[0].lsb != 0) {
#endif
        CODEPOINT codepoint;
        BYTE output[4];
        NUINT consumed;
        NUINT produced;
        RESULT decodeResult;
        NUINT i;

        decodeResult = catte_utf16le_decode(utf16le, &codepoint, &consumed);
        if (!status_code_is_success(decodeResult.status)) {
            return RESULT(decodeResult.status, 0x18, 0x04, decodeResult.operation);
        }

        produced = encode_utf8_scalar(codepoint, output);

        if (produced >= (capacity - write)) {
            return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x18, 0x06, 0);
        }

        for (i = 0; i < produced; ++i) {
            utf8w[write + i] = output[i];
        }

        utf16le += consumed;
        write += produced;
    }

    utf8w[write] = (BYTE) '\0';
    return RESULT(STATUS_CODE_SUCCESS, 0x18, 0x07, 0);
}
