/* Public Result contexts follow CATSTLIB declaration order.
 * Helpers report directly at their caller's assigned operation site.
 * Dependency status and detail are preserved except for argument-index mapping.
 */
#include "catstlib.hpp"
#include "cattelib.hpp"
#include "cattelib.internal.hpp"
#include "catrllib.hpp"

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

/* Advance across complete scalars in already validated storage. */
static inline NUINT catst_advance(UTF8 text, NUINT offset, NUINT count) {
    while (count != 0) {
        BYTE first = text[offset];
        BYTE width = first < (BYTE) 0x80u ? (BYTE) 1 : first < (BYTE) 0xE0u ? (BYTE) 2 : first < (BYTE) 0xF0u ? (BYTE) 3 : (BYTE) 4;
        offset = (NUINT) (offset + width);
        --count;
    }
    return offset;
}

/* Validate terminated input and measure payload bytes without reconstructing scalars. */
static inline RESULT catst_measure(UTF8 text, NUINT* size, CONTEXT_CODE context) {
    NUINT length = 0;
    const NUINT limit = (NUINT) (CATALYST_NUINT_MAX - (NUINT) 1);
    for (;;) {
        BYTE first = text[length];
        if (first == 0) break;
        if (length == limit) {
            return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, context, 0x01, 0);
        }
        if (first < (BYTE) 0x80u) {
            ++length;
        } else {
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
    if (size == 1) {
        *destination = *text;
    } else {
        catmm_copy(destination, text, size);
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
    if (added > (NUINT) (CATALYST_NUINT_MAX - (NUINT) 1 - offset)) {
        return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, context, operation, 0);
    }
    NUINT size = (NUINT) (offset + added);
    if (size >= string->data.capacity) {
        RESULT grown = catst_grow(string, size, context, operation);
        if (!status_code_is_success(grown.status)) return grown;
    }
    UTF8W data = (UTF8W) string->data.data;
    catst_copy(data + offset, text, added);
    data[size] = 0;
    string->data.length = (NUINT) (size + (NUINT) 1);
    return RESULT(STATUS_CODE_SUCCESS, context, operation, 0);
}

/* Replace unequal-width validated ranges in nonempty storage, preserving text on failure. */
static inline RESULT catst_replace(STRING* string, NUINT offset, NUINT removed, UTF8 text, NUINT added, CONTEXT_CODE context, OPERATION_CODE operation) {
    NUINT remaining = (NUINT) (catst_size(string) - removed);
    if (added > (NUINT) (CATALYST_NUINT_MAX - (NUINT) 1 - remaining)) {
        return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, context, operation, 0);
    }
    NUINT size = (NUINT) (remaining + added);
    if (size >= string->data.capacity) {
        RESULT grown = catst_grow(string, size, context, operation);
        if (!status_code_is_success(grown.status)) return grown;
    }
    catst_replace_bytes(string, offset, removed, text, added);
    return RESULT(STATUS_CODE_SUCCESS, context, operation, 0);
}

/* Compare valid readable extents, specializing empty and single-byte sequences. */
static inline BOOL catst_equal_bytes(UTF8 first, UTF8 second, NUINT size) {
    if (size == 0) return TRUE;
    if (size == 1) return *first == *second ? TRUE : FALSE;
    return catmm_compare(first, second, size) == 0 ? TRUE : FALSE;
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
    UTF8 data = catst_data(string);
    UTF8 needle = catst_data(text);
    NUINT limit = (NUINT) (size - needleSize);
    for (NUINT i = 0; i <= limit; ++i) {
        if (data[i] == needle[0] && (needleSize == 1 || catst_equal_bytes(data + i + 1, needle + 1, (NUINT) (needleSize - (NUINT) 1)))) {
            *offset = i;
            return TRUE;
        }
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
    NUINT size;
    RESULT measured = catst_measure(text, &size, 0x0B);
    if (!status_code_is_success(measured.status)) return measured;
    return catst_append_bytes(string, text, size, 0x0B, 0x02);
}

CATALYST_RESULT catst_string_append_codepoint(CATSTLIB_STRING* string, CATALYST_CODEPOINT codepoint) {
    UTF8_CODE_UNIT text[4];
    NUINT size;
    RESULT encoded = catte_utf8_encode(codepoint, text, &size);
    if (!status_code_is_success(encoded.status)) {
        return RESULT(encoded.status, 0x0C, 0x01, encoded.status == STATUS_CODE_ERROR_INVALID_ARGUMENT ? (BYTE) 1 : encoded.detail);
    }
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
    NUINT offset = catst_advance(catst_data(string), 0, index);
    if (offset == catst_size(string)) return catst_append_bytes(string, text, size, 0x0D, 0x02);
    return catst_replace(string, offset, 0, text, size, 0x0D, 0x02);
}

void catst_string_remove(CATSTLIB_STRING* string, CATALYST_NUINT index, CATALYST_NUINT length) {
    if (length == 0) return;
    UTF8 data = catst_data(string);
    NUINT offset = catst_advance(data, 0, index);
    NUINT end = catst_advance(data, offset, length);
    catst_replace_bytes(string, offset, (NUINT) (end - offset), 0, 0);
}

CATALYST_CODEPOINT catst_string_get(const CATSTLIB_STRING* string, CATALYST_NUINT index) {
    UTF8 data = catst_data(string);
    NUINT offset = catst_advance(data, 0, index);
    if (data[offset] < (BYTE) 0x80u) return CODEPOINT(0, 0, 0, data[offset]);
    CATALYST_CODEPOINT codepoint;
    NUINT consumed;
    /* A valid index in validated storage cannot fail decoding. */
    catte_utf8_decode_scalar<TRUE>(data + offset, &codepoint, &consumed);
    return codepoint;
}

CATALYST_RESULT catst_string_set(CATSTLIB_STRING* string, CATALYST_NUINT index, CATALYST_CODEPOINT codepoint) {
    UTF8_CODE_UNIT text[4];
    NUINT size;
    RESULT encoded = catte_utf8_encode(codepoint, text, &size);
    if (!status_code_is_success(encoded.status)) {
        return RESULT(encoded.status, 0x10, 0x01, encoded.status == STATUS_CODE_ERROR_INVALID_ARGUMENT ? (BYTE) 2 : encoded.detail);
    }
    if (text[0] == 0) {
        return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x10, 0x02, 2);
    }
    UTF8 data = catst_data(string);
    NUINT offset = catst_advance(data, 0, index);
    NUINT end = catst_advance(data, offset, 1);
    NUINT removed = (NUINT) (end - offset);
    if (removed == size) {
        catst_copy((UTF8W) string->data.data + offset, text, size);
        return RESULT(STATUS_CODE_SUCCESS, 0x10, 0x03, 0);
    }
    return catst_replace(string, offset, removed, text, size, 0x10, 0x03);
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
    if (string1 == string2) return (SBYTE) 0;
    NUINT size1 = catst_size(string1);
    NUINT size2 = catst_size(string2);
    NUINT common = size1 < size2 ? size1 : size2;
    SBYTE order = catmm_compare(catst_data(string1), catst_data(string2), common);
    if (order != 0) return order;
    if (size1 == size2) return (SBYTE) 0;
    return size1 < size2 ? (SBYTE) -1 : (SBYTE) 1;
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
