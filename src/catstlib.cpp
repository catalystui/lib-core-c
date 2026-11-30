/* Public Result contexts follow CATSTLIB declaration order.
 * Private contexts 0x80-0x82 identify validation, reservation, and replacement.
 * Each reporting site has its own operation ID; dependency status and detail
 * are preserved except when an invalid argument must be mapped to this API.
 */
#include "catstlib.hpp"
#include "cattelib.hpp"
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

/* Advance across count complete scalars in an already validated string. */
static NUINT catst_advance(UTF8 text, NUINT offset, NUINT count) {
    while (count != 0) {
        ++offset;
        while ((text[offset] & (BYTE) 0xC0u) == (BYTE) 0x80u) ++offset;
        --count;
    }
    return offset;
}

/* Validate terminated input before any mutation, including room for its NUL. */
static RESULT catst_measure(UTF8 text, NUINT* size) {
    NUINT length = 0;
    const NUINT limit = (NUINT) (CATALYST_NUINT_MAX - (NUINT) 1);
    while (text[length] != 0) {
        if (length == limit) {
            return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x80, 0x01, 0);
        }
        if (text[length] < (BYTE) 0x80u) {
            ++length;
        } else {
            CATALYST_CODEPOINT codepoint;
            NUINT consumed;
            RESULT decoded = catte_utf8_decode(text + length, &codepoint, &consumed);
            if (!status_code_is_success(decoded.status)) {
                return RESULT(decoded.status, 0x80, 0x02, decoded.detail);
            }
            if (consumed > (NUINT) (limit - length)) {
                return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x80, 0x03, 0);
            }
            length = (NUINT) (length + consumed);
        }
    }
    *size = length;
    return RESULT(STATUS_CODE_SUCCESS, 0x80, 0x04, 0);
}

/* Reserve payload capacity without changing the logical text. */
static RESULT catst_reserve(STRING* string, NUINT capacity) {
    if (capacity == CATALYST_NUINT_MAX) {
        return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x81, 0x01, 0);
    }
    if (capacity == 0 || capacity < string->data.capacity) {
        return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x81, 0x02, 0);
    }
    RESULT expanded = catrl_array_expand(&string->data, (NUINT) (capacity + (NUINT) 1));
    if (!status_code_is_success(expanded.status)) {
        return RESULT(expanded.status, 0x81, 0x03, expanded.detail);
    }
    if (string->data.length == 0) {
        const BYTE terminator = 0;
        catrl_array_add(&string->data, &terminator);
    }
    return RESULT(STATUS_CODE_SUCCESS, 0x81, 0x04, 0);
}

/* Replace a complete byte range with validated non-overlapping input after reservation. */
static void catst_replace_bytes(STRING* string, NUINT offset, NUINT removed, UTF8 text, NUINT added) {
    UTF8W data = (UTF8W) string->data.data;
    NUINT end = (NUINT) (offset + removed);
    NUINT tail = (NUINT) (string->data.length - end);
    if (removed != added) {
        catmm_move(data + (NUINT) (offset + added), data + end, tail);
    }
    if (added != 0) catmm_copy(data + offset, text, added);
    string->data.length = (NUINT) (string->data.length - removed + added);
}

/* Replace a complete range, leaving existing text intact on failure. */
static RESULT catst_replace(STRING* string, NUINT offset, NUINT removed, UTF8 text, NUINT added) {
    NUINT remaining = (NUINT) (catst_size(string) - removed);
    const NUINT limit = (NUINT) (CATALYST_NUINT_MAX - (NUINT) 1);
    if (added > (NUINT) (limit - remaining)) {
        return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x82, 0x01, 0);
    }
    if (removed == 0 && added == 0) {
        return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x82, 0x02, 0);
    }
    RESULT reserved = catst_reserve(string, (NUINT) (remaining + added));
    if (!status_code_is_success(reserved.status)) {
        return RESULT(reserved.status, 0x82, 0x03, reserved.detail);
    }
    catst_replace_bytes(string, offset, removed, text, added);
    return RESULT(STATUS_CODE_SUCCESS, 0x82, 0x04, 0);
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
        if (data[i] == needle[0] && catmm_compare(data + i, needle, needleSize) == 0) {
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
    RESULT reserved = catst_reserve(string, capacity);
    return RESULT(reserved.status, 0x03, 0x01, reserved.detail);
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
    RESULT measured = catst_measure(text, &size);
    if (!status_code_is_success(measured.status)) {
        return RESULT(measured.status, 0x0A, 0x01, measured.detail);
    }
    RESULT replaced = catst_replace(string, 0, catst_size(string), text, size);
    return RESULT(replaced.status, 0x0A, 0x02, replaced.detail);
}

CATALYST_RESULT catst_string_append(CATSTLIB_STRING* string, CATALYST_UTF8 text) {
    NUINT size;
    RESULT measured = catst_measure(text, &size);
    if (!status_code_is_success(measured.status)) {
        return RESULT(measured.status, 0x0B, 0x01, measured.detail);
    }
    RESULT replaced = catst_replace(string, catst_size(string), 0, text, size);
    return RESULT(replaced.status, 0x0B, 0x02, replaced.detail);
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
    RESULT replaced = catst_replace(string, catst_size(string), 0, text, size);
    return RESULT(replaced.status, 0x0C, 0x03, replaced.detail);
}

CATALYST_RESULT catst_string_insert(CATSTLIB_STRING* string, CATALYST_NUINT index, CATALYST_UTF8 text) {
    NUINT size;
    RESULT measured = catst_measure(text, &size);
    if (!status_code_is_success(measured.status)) {
        return RESULT(measured.status, 0x0D, 0x01, measured.detail);
    }
    NUINT offset = catst_advance(catst_data(string), 0, index);
    RESULT replaced = catst_replace(string, offset, 0, text, size);
    return RESULT(replaced.status, 0x0D, 0x02, replaced.detail);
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
    CATALYST_CODEPOINT codepoint;
    NUINT consumed;
    /* A valid index in validated storage cannot fail decoding. */
    catte_utf8_decode(data + offset, &codepoint, &consumed);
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
    RESULT replaced = catst_replace(string, offset, (NUINT) (end - offset), text, size);
    return RESULT(replaced.status, 0x10, 0x03, replaced.detail);
}

void catst_string_clear(CATSTLIB_STRING* string) {
    if (string->data.data != 0) {
        const BYTE terminator = 0;
        catrl_array_clear(&string->data);
        catrl_array_add(&string->data, &terminator);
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
    return catmm_compare(catst_data(string1), catst_data(string2), size) == 0 ? TRUE : FALSE;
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
    return catmm_compare(catst_data(string), catst_data(text), size) == 0 ? TRUE : FALSE;
}

CATALYST_BOOL catst_string_ends_with(const CATSTLIB_STRING* string, const CATSTLIB_STRING* text) {
    NUINT size = catst_size(string);
    NUINT suffix = catst_size(text);
    if (suffix > size) return FALSE;
    return catmm_compare(catst_data(string) + (NUINT) (size - suffix), catst_data(text), suffix) == 0 ? TRUE : FALSE;
}
