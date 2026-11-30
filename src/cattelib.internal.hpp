#ifndef CATTELIB_INTERNAL_HPP
#define CATTELIB_INTERNAL_HPP
#include "catalyst.hpp"

namespace catalyst {

/* Identify the original encoder's invalid-scalar reporting site, or zero for a valid scalar. */
static inline OPERATION_CODE catte_utf8_scalar_error(CATALYST_CODEPOINT codepoint) {
#if CATALYST_SUPPORTS_32BIT
    UINT value = codepoint.value;
    if (value > (UINT) 0x10FFFFu) return 0x0A;
    if (value >= (UINT) 0xD800u && value <= (UINT) 0xDFFFu) return 0x07;
#else
    if (codepoint.byte0 != 0 || codepoint.byte1 > (BYTE) 0x10u) return 0x0A;
    if (codepoint.byte1 == 0 && codepoint.byte2 >= (BYTE) 0xD8u && codepoint.byte2 <= (BYTE) 0xDFu) return 0x07;
#endif
    return 0;
}

/* Encode a known Unicode scalar into four writable UTF-8 units. */
static inline BYTE encode_utf8_scalar(const CATALYST_CODEPOINT codepoint, CATALYST_UTF8W utf8w) {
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

/* Validate one readable UTF-8 sequence; Decode selects whether the caller needs its scalar value. */
template<BOOL Decode>
static inline RESULT catte_utf8_decode_scalar(CATALYST_UTF8 utf8, CATALYST_CODEPOINT* codepoint, CATALYST_NUINT* consumed) {
    *consumed = 0;

    // Zero out the codepoint
    BYTE codeunit0 = utf8[0];
    if (Decode) *codepoint = CODEPOINT();

    // NUL '\0' character
    if (codeunit0 == (BYTE) '\0') {
        *consumed = 1;
        return RESULT(STATUS_CODE_SUCCESS, 0x08, 0x04, 0);
    }

    // 1-byte ASCII
    if (codeunit0 < (BYTE) 0x80) {
        if (Decode) *codepoint = CODEPOINT(0, 0, 0, codeunit0);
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
        if (Decode) {
#if CATALYST_SUPPORTS_32BIT
            codepoint->value = ((UINT) (codeunit0 & (BYTE) 0x1Fu) << 6) | (UINT) (codeunit1 & (BYTE) 0x3Fu);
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
        }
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
        if (Decode) {
#if CATALYST_SUPPORTS_32BIT
            codepoint->value = ((UINT) (codeunit0 & (BYTE) 0x0Fu) << 12) | ((UINT) (codeunit1 & (BYTE) 0x3Fu) << 6) | (UINT) (codeunit2 & (BYTE) 0x3Fu);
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
        }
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
        if (Decode) {
#if CATALYST_SUPPORTS_32BIT
            codepoint->value = ((UINT) (codeunit0 & (BYTE) 0x07u) << 18) | ((UINT) (codeunit1 & (BYTE) 0x3Fu) << 12) | ((UINT) (codeunit2 & (BYTE) 0x3Fu) << 6) | (UINT) (codeunit3 & (BYTE) 0x3Fu);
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
        }
        *consumed = 4;
        return RESULT(STATUS_CODE_SUCCESS, 0x08, 0x15, 0); // Valid 4-byte sequence
    }

    // Invalid leading code unit
    return RESULT(STATUS_CODE_ERROR_MALFORMED_INPUT, 0x08, 0x16, 0);
}

} /* namespace catalyst */
#endif /* CATTELIB_INTERNAL_HPP */
