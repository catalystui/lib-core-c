#ifndef CATTELIB_INTERNAL_HPP
#define CATTELIB_INTERNAL_HPP
#include "catalyst.hpp"

namespace catalyst {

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
