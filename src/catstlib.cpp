/* Public Result contexts follow CATSTLIB declaration order.
 * Helpers report directly at their caller's assigned operation site.
 * Dependency status and detail are preserved except for argument-index mapping.
 */
#include "catstlib.hpp"
#include "cattelib.hpp"
#include "cattelib.internal.hpp"
#include "catrllib.hpp"
#include "catrllib.internal.hpp"

using namespace catalyst;

struct CATSTLIB_STRING {
    ARRAY data;
};

/* An unallocated array has length zero; otherwise length includes the NUL. */
static const UTF8_CODE_UNIT catst_empty_text[] = { 0 };

static NUINT catst_size(const STRING* string) {
    return string->data.length == 0 ? (NUINT) 0 : (NUINT) (string->data.length - (NUINT) 1);
}

static UTF8 catst_data(const STRING* string) {
    return string->data.data == 0 ? catst_empty_text : (UTF8) string->data.data;
}

/* Valid UTF-8 has exactly one non-continuation byte per scalar. */
static NUINT catst_count(UTF8 text, NUINT size) {
    NUINT count = 0;
    for (NUINT i = 0; i < size; ++i) {
        if ((text[i] & (BYTE) 0xC0u) != (BYTE) 0x80u) ++count;
    }
    return count;
}

/* Width is known from the leading byte of an already validated scalar. */
static inline BYTE catst_width(BYTE first) {
    return first < (BYTE) 0x80u ? (BYTE) 1 : first < (BYTE) 0xE0u ? (BYTE) 2 : first < (BYTE) 0xF0u ? (BYTE) 3 : (BYTE) 4;
}

/* Advance across scalar boundaries; full word loads stay inside the payload. */
static inline NUINT catst_advance(UTF8 text, NUINT size, NUINT offset, NUINT count) {
    if (count == 0) return offset;
    if (count == 1) return (NUINT) (offset + catst_width(text[offset]));
#if (defined(__GNUC__) || defined(__clang__)) && (CATALYST_SUPPORTS_64BIT || CATALYST_SUPPORTS_32BIT)
    #if CATALYST_SUPPORTS_64BIT
    typedef ULONG CATST_SCAN_WORD;
    const CATST_SCAN_WORD ones = (CATST_SCAN_WORD) (CATALYST_ULONG_MAX / (ULONG) CATALYST_BYTE_MAX);
    #else
    typedef UINT CATST_SCAN_WORD;
    const CATST_SCAN_WORD ones = (CATST_SCAN_WORD) (CATALYST_UINT_MAX / (UINT) CATALYST_BYTE_MAX);
    #endif
    const BYTE width = (BYTE) sizeof(CATST_SCAN_WORD);
    const CATST_SCAN_WORD high = (CATST_SCAN_WORD) (ones << 7);
    if (count < (NUINT) width) {
        if ((NUINT) (size - offset) >= (NUINT) width) {
            CATST_SCAN_WORD word;
            __builtin_memcpy(&word, text + offset, sizeof(word));
            if ((word & high) == 0) return (NUINT) (offset + count);
        }
        while (count != 0) {
            offset = (NUINT) (offset + catst_width(text[offset]));
            --count;
        }
        return offset;
    }
    while (count >= (NUINT) width && (NUINT) (size - offset) >= (NUINT) width) {
        CATST_SCAN_WORD word;
        __builtin_memcpy(&word, text + offset, sizeof(word));
        /* Bit 7 is set only in continuation lanes (10xxxxxx). */
        CATST_SCAN_WORD continuation = (CATST_SCAN_WORD) ((word & ~(word << 1)) & high);
        CATST_SCAN_WORD lanes = (CATST_SCAN_WORD) (continuation >> 7);
        BYTE continuations = (BYTE) ((CATST_SCAN_WORD) (lanes * ones) >> ((width - (BYTE) 1) * (BYTE) 8));
        count = (NUINT) (count - (NUINT) (width - continuations));
        offset = (NUINT) (offset + width);
    }
#else
    (void) size;
#endif
    /* A block can end inside a scalar; count starts, then reach its end. */
    while (count != 0) {
        if ((text[offset] & (BYTE) 0xC0u) != (BYTE) 0x80u) --count;
        ++offset;
    }
    while ((text[offset] & (BYTE) 0xC0u) == (BYTE) 0x80u) ++offset;
    return offset;
}

/* Validate terminated input and measure payload bytes without reconstructing scalars. */
static inline RESULT catst_measure(UTF8 text, NUINT* size, CONTEXT_CODE context) {
    NUINT length = 0;
    const NUINT limit = (NUINT) (CATALYST_NUINT_MAX - (NUINT) 1);
    for (;;) {
        /* A readable terminated input bounds the ASCII run. Its terminator's
         * index is representable even if its inclusive extent is too large. */
        while ((BYTE) (text[length] - (BYTE) 1) < (BYTE) 0x7Fu) ++length;
        if (length > limit || (length == limit && text[length] != 0)) {
            return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, context, 0x01, 0);
        }
        if (text[length] == 0) break;
        NUINT consumed;
        RESULT validated = catte_utf8_decode_scalar<FALSE>(text + length, 0, &consumed);
        if (!status_code_is_success(validated.status)) {
            return RESULT(validated.status, context, 0x01, validated.detail);
        }
        if (consumed > (NUINT) (limit - length)) {
            return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, context, 0x01, 0);
        }
        length = (NUINT) (length + consumed);
    }
    *size = length;
    return RESULT(STATUS_CODE_SUCCESS, context, 0x01, 0);
}

/* Grow to an already checked payload extent strictly larger than current capacity. */
static inline RESULT catst_grow(STRING* string, NUINT capacity, CONTEXT_CODE context, OPERATION_CODE operation) {
    RESULT expanded = catrl_array_expand(&string->data, (NUINT) (capacity + (NUINT) 1));
    return RESULT(expanded.status, context, operation, expanded.detail);
}

/* Copy a known nonempty, non-overlapping payload into sufficient storage. */
static inline void catst_copy(UTF8W destination, UTF8 text, NUINT size) {
    switch (size) {
        case 4: destination[3] = text[3]; /* fall through */
        case 3: destination[2] = text[2]; /* fall through */
        case 2: destination[1] = text[1]; /* fall through */
        case 1: destination[0] = text[0]; break;
        default: catmm_copy(destination, text, size); break;
    }
}

/* Replace unequal-width byte ranges in reserved storage; removed and added differ. */
static inline void catst_replace_bytes(STRING* string, NUINT offset, NUINT removed, UTF8 text, NUINT added) {
    UTF8W data = (UTF8W) string->data.data;
    NUINT end = (NUINT) (offset + removed);
    NUINT length = string->data.length;
    NUINT tail = (NUINT) (length - end);
    NUINT target = (NUINT) (offset + added);
    if (tail == 1) {
        data[target] = 0;
    } else {
        catmm_move(data + target, data + end, tail);
    }
    if (added != 0) catst_copy(data + offset, text, added);
    string->data.length = (NUINT) (length - removed + added);
}

/* Append validated bytes, preserving text on overflow or allocation failure. */
static inline RESULT catst_append_bytes(STRING* string, UTF8 text, NUINT added, CONTEXT_CODE context, OPERATION_CODE operation) {
    if (added == 0) return RESULT(STATUS_CODE_SUCCESS_NOOP, context, operation, 0);
    NUINT offset = catst_size(string);
    /* Capacity includes the terminator; a fitting payload cannot overflow. */
    if (added >= (NUINT) (string->data.capacity - offset)) {
        if (added > (NUINT) (CATALYST_NUINT_MAX - (NUINT) 1 - offset)) {
            return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, context, operation, 0);
        }
        RESULT grown = catst_grow(string, (NUINT) (offset + added), context, operation);
        if (!status_code_is_success(grown.status)) return grown;
    }
    NUINT size = (NUINT) (offset + added);
    UTF8W data = (UTF8W) string->data.data;
    catst_copy(data + offset, text, added);
    data[size] = 0;
    string->data.length = (NUINT) (size + (NUINT) 1);
    return RESULT(STATUS_CODE_SUCCESS, context, operation, 0);
}

/* Replace unequal-width validated ranges in nonempty storage, preserving text on failure. */
static inline RESULT catst_replace(STRING* string, NUINT offset, NUINT removed, UTF8 text, NUINT added, CONTEXT_CODE context, OPERATION_CODE operation) {
    NUINT remaining = (NUINT) (catst_size(string) - removed);
    /* Shrinking ranges already fit; growing ranges need checks only when capacity is insufficient. */
    if (added >= (NUINT) (string->data.capacity - remaining)) {
        if (added > (NUINT) (CATALYST_NUINT_MAX - (NUINT) 1 - remaining)) {
            return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, context, operation, 0);
        }
        RESULT grown = catst_grow(string, (NUINT) (remaining + added), context, operation);
        if (!status_code_is_success(grown.status)) return grown;
    }
    catst_replace_bytes(string, offset, removed, text, added);
    return RESULT(STATUS_CODE_SUCCESS, context, operation, 0);
}

/* Compare valid readable extents, specializing empty and single-byte sequences. */
static inline BOOL catst_equal_bytes(UTF8 first, UTF8 second, NUINT size) {
    if (size == 0) return TRUE;
    if (size == 1) return *first == *second ? TRUE : FALSE;
    return catmm_equals(first, second, size);
}

/* Find an exact UTF-8 byte sequence without decoding or allocating. */
static BOOL catst_find_bytes(const STRING* string, const STRING* text, NUINT* offset) {
    NUINT size = catst_size(string);
    NUINT needleSize = catst_size(text);
    if (needleSize == 0) {
        *offset = 0;
        return TRUE;
    }
    if (needleSize > size) return FALSE;
    UTF8 data = (UTF8) string->data.data;
    UTF8 needle = (UTF8) text->data.data;
    const NUINT last = (NUINT) (needleSize - (NUINT) 1);
    const NUINT candidates = (NUINT) (size - last);
    NUINT i = 0;
    while (i < candidates) {
        /* Search the final byte in bulk before comparing a full candidate. */
        i = (NUINT) (i + catrl_find_byte(data + i + last, (NUINT) (candidates - i), needle[last]));
        if (i == candidates) break;
        if (last == 0 || catrl_key_equal(data + i, needle, needleSize)) {
            *offset = i;
            return TRUE;
        }
        ++i;
    }
    return FALSE;
}

/* -------------------------------------------------------------------------------------------------
 * C API :: STRING LIFETIME
 * ------------------------------------------------------------------------------------------------- */

CATALYST_RESULT catst_string_alloc(CATSTLIB_STRING** string) {
    POINTERW memory = 0;
    RESULT allocated = catmm_heap_alloc(&memory, (NUINT) sizeof(STRING));
    if (!status_code_is_success(allocated.status)) {
        *string = 0;
        return RESULT(allocated.status, 0x01, 0x01, allocated.detail);
    }
    STRING* instance = (STRING*) memory;
    catrl_array_init(&instance->data, (NUINT) 1);
    *string = instance;
    return RESULT(STATUS_CODE_SUCCESS, 0x01, 0x02, 0);
}

CATALYST_RESULT catst_string_free(CATSTLIB_STRING** string) {
    if (*string == 0) {
        return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x02, 0x01, 0);
    }
    RESULT storage = catrl_array_free(&(*string)->data);
    if (!status_code_is_success(storage.status)) {
        return RESULT(storage.status, 0x02, 0x02, storage.detail);
    }
    RESULT released = catmm_heap_free(*string);
    if (!status_code_is_success(released.status)) {
        return RESULT(released.status, 0x02, 0x03, released.detail);
    }
    *string = 0;
    return RESULT(STATUS_CODE_SUCCESS, 0x02, 0x04, 0);
}

/* -------------------------------------------------------------------------------------------------
 * C API :: STRING STORAGE
 * ------------------------------------------------------------------------------------------------- */

CATALYST_RESULT catst_string_expand(CATSTLIB_STRING* string, CATALYST_NUINT capacity) {
    if (capacity == CATALYST_NUINT_MAX) return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x03, 0x01, 0);
    if (capacity == 0 || capacity < string->data.capacity) return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x03, 0x01, 0);
    RESULT grown = catst_grow(string, capacity, 0x03, 0x01);
    if (!status_code_is_success(grown.status)) return grown;
    if (string->data.length == 0) {
        ((UTF8W) string->data.data)[0] = 0;
        string->data.length = 1;
    }
    return RESULT(STATUS_CODE_SUCCESS, 0x03, 0x01, 0);
}

CATALYST_RESULT catst_string_shrink(CATSTLIB_STRING* string) {
    if (catst_size(string) == 0) {
        RESULT released = catrl_array_free(&string->data);
        return RESULT(released.status, 0x04, 0x01, released.detail);
    }
    RESULT shrunk = catrl_array_shrink(&string->data);
    return RESULT(shrunk.status, 0x04, 0x02, shrunk.detail);
}

CATALYST_UTF8 catst_string_data(const CATSTLIB_STRING* string) {
    return catst_data(string);
}

CATALYST_NUINT catst_string_size(const CATSTLIB_STRING* string) {
    return catst_size(string);
}

CATALYST_NUINT catst_string_length(const CATSTLIB_STRING* string) {
    return catst_count(catst_data(string), catst_size(string));
}

CATALYST_NUINT catst_string_capacity(const CATSTLIB_STRING* string) {
    return string->data.capacity == 0 ? (NUINT) 0 : (NUINT) (string->data.capacity - (NUINT) 1);
}

CATALYST_BOOL catst_string_empty(const CATSTLIB_STRING* string) {
    return catst_size(string) == 0 ? TRUE : FALSE;
}

/* -------------------------------------------------------------------------------------------------
 * C API :: STRING OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

CATALYST_RESULT catst_string_assign(CATSTLIB_STRING* string, CATALYST_UTF8 text) {
    NUINT size;
    RESULT measured = catst_measure(text, &size, 0x0A);
    if (!status_code_is_success(measured.status)) return measured;
    if (size == 0 && catst_size(string) == 0) return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x0A, 0x02, 0);
    if (size >= string->data.capacity) {
        RESULT grown = catst_grow(string, size, 0x0A, 0x02);
        if (!status_code_is_success(grown.status)) return grown;
    }
    NUINT extent = (NUINT) (size + (NUINT) 1);
    catst_copy((UTF8W) string->data.data, text, extent);
    string->data.length = extent;
    return RESULT(STATUS_CODE_SUCCESS, 0x0A, 0x02, 0);
}

CATALYST_RESULT catst_string_append(CATSTLIB_STRING* string, CATALYST_UTF8 text) {
    if (text[0] != 0 && text[0] < (BYTE) 0x80u && text[1] == 0) {
        return catst_append_bytes(string, text, (NUINT) 1, 0x0B, 0x02);
    }
    NUINT size;
    RESULT measured = catst_measure(text, &size, 0x0B);
    if (!status_code_is_success(measured.status)) return measured;
    return catst_append_bytes(string, text, size, 0x0B, 0x02);
}

CATALYST_RESULT catst_string_append_codepoint(CATSTLIB_STRING* string, CATALYST_CODEPOINT codepoint) {
    if (catte_utf8_scalar_error(codepoint) != 0) {
        return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x0C, 0x01, 1);
    }
    UTF8_CODE_UNIT text[4];
    BYTE size = encode_utf8_scalar(codepoint, text);
    if (text[0] == 0) {
        return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x0C, 0x02, 1);
    }
    return catst_append_bytes(string, text, size, 0x0C, 0x03);
}

CATALYST_RESULT catst_string_insert(CATSTLIB_STRING* string, CATALYST_NUINT index, CATALYST_UTF8 text) {
    NUINT size;
    RESULT measured = catst_measure(text, &size, 0x0D);
    if (!status_code_is_success(measured.status)) return measured;
    if (size == 0) return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x0D, 0x02, 0);
    const NUINT payload = catst_size(string);
    NUINT offset = index == 0 ? (NUINT) 0 : catst_advance((UTF8) string->data.data, payload, 0, index);
    if (offset == payload) return catst_append_bytes(string, text, size, 0x0D, 0x02);
    return catst_replace(string, offset, 0, text, size, 0x0D, 0x02);
}

void catst_string_remove(CATSTLIB_STRING* string, CATALYST_NUINT index, CATALYST_NUINT length) {
    if (length == 0) return;
    UTF8 data = (UTF8) string->data.data;
    const NUINT payload = (NUINT) (string->data.length - (NUINT) 1);
    NUINT offset = catst_advance(data, payload, 0, index);
    NUINT end = catst_advance(data, payload, offset, length);
    catst_replace_bytes(string, offset, (NUINT) (end - offset), 0, 0);
}

CATALYST_CODEPOINT catst_string_get(const CATSTLIB_STRING* string, CATALYST_NUINT index) {
    UTF8 data = (UTF8) string->data.data;
    NUINT offset = catst_advance(data, (NUINT) (string->data.length - (NUINT) 1), 0, index);
    if (data[offset] < (BYTE) 0x80u) return CODEPOINT(0, 0, 0, data[offset]);
    CATALYST_CODEPOINT codepoint;
    NUINT consumed;
    /* A valid index in validated storage cannot fail decoding. */
    catte_utf8_decode_scalar<TRUE>(data + offset, &codepoint, &consumed);
    return codepoint;
}

CATALYST_RESULT catst_string_set(CATSTLIB_STRING* string, CATALYST_NUINT index, CATALYST_CODEPOINT codepoint) {
    UTF8W data = (UTF8W) string->data.data;
    NUINT offset = catst_advance(data, (NUINT) (string->data.length - (NUINT) 1), 0, index);
    BYTE removed = catst_width(data[offset]);
#if CATALYST_SUPPORTS_32BIT
    if (removed == 1 && codepoint.value != 0 && codepoint.value < (UINT) 0x80u) {
        data[offset] = (BYTE) codepoint.value;
    } else
#endif
    {
        if (catte_utf8_scalar_error(codepoint) != 0) {
            return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x10, 0x01, 2);
        }
        UTF8_CODE_UNIT text[4];
        BYTE size = encode_utf8_scalar(codepoint, text);
        if (text[0] == 0) {
            return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x10, 0x02, 2);
        }
        if (removed != size) return catst_replace(string, offset, removed, text, size, 0x10, 0x03);
        catst_copy(data + offset, text, size);
    }
    return RESULT(STATUS_CODE_SUCCESS, 0x10, 0x03, 0);
}

void catst_string_clear(CATSTLIB_STRING* string) {
    if (string->data.data != 0) {
        ((UTF8W) string->data.data)[0] = 0;
        string->data.length = 1;
    }
}

/* -------------------------------------------------------------------------------------------------
 * C API :: STRING COMPARISON
 * ------------------------------------------------------------------------------------------------- */

CATALYST_SBYTE catst_string_compare(const CATSTLIB_STRING* string1, const CATSTLIB_STRING* string2) {
    /* Comparing through the shorter terminator also orders strict prefixes. */
    NUINT common = string1->data.length < string2->data.length ? string1->data.length : string2->data.length;
    return catmm_compare(catst_data(string1), catst_data(string2), common == 0 ? (NUINT) 1 : common);
}

CATALYST_BOOL catst_string_equals(const CATSTLIB_STRING* string1, const CATSTLIB_STRING* string2) {
    if (string1 == string2) return TRUE;
    NUINT size = catst_size(string1);
    if (size != catst_size(string2)) return FALSE;
    return catst_equal_bytes(catst_data(string1), catst_data(string2), size);
}

CATALYST_BOOL catst_string_contains(const CATSTLIB_STRING* string, const CATSTLIB_STRING* text) {
    NUINT offset;
    return catst_find_bytes(string, text, &offset);
}

CATALYST_BOOL catst_string_find(const CATSTLIB_STRING* string, const CATSTLIB_STRING* text, CATALYST_NUINT* index) {
    NUINT offset;
    if (!catst_find_bytes(string, text, &offset)) return FALSE;
    *index = catst_count(catst_data(string), offset);
    return TRUE;
}

CATALYST_BOOL catst_string_starts_with(const CATSTLIB_STRING* string, const CATSTLIB_STRING* text) {
    NUINT size = catst_size(text);
    if (size > catst_size(string)) return FALSE;
    return catst_equal_bytes(catst_data(string), catst_data(text), size);
}

CATALYST_BOOL catst_string_ends_with(const CATSTLIB_STRING* string, const CATSTLIB_STRING* text) {
    NUINT size = catst_size(string);
    NUINT suffix = catst_size(text);
    if (suffix > size) return FALSE;
    return catst_equal_bytes(catst_data(string) + (NUINT) (size - suffix), catst_data(text), suffix);
}
