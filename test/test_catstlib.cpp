#include <cstdio>
#include "catstlib.hpp"

using namespace catalyst;

static BOOL matches(CATALYST_RESULT r, STATUS_CODE status, CONTEXT_CODE context, OPERATION_CODE operation, DETAIL_CODE detail = 0) {
    return r.status == status && r.context == context && r.operation == operation && r.detail == detail ? TRUE : FALSE;
}

static BOOL text_matches(const STRING* s, UTF8 expected, NUINT bytes, NUINT scalars) {
    if (string_size(s) != bytes || string_length(s) != scalars || string_capacity(s) < bytes) return FALSE;
    if (string_empty(s) != (bytes == 0 ? TRUE : FALSE)) return FALSE;
    UTF8 actual = string_data(s);
    if (actual == 0) return FALSE;
    for (NUINT i = 0; i < bytes; ++i) {
        if (actual[i] != expected[i]) return FALSE;
    }
    return actual[bytes] == 0 ? TRUE : FALSE;
}

static BOOL scalar_matches(CATALYST_CODEPOINT a, CATALYST_CODEPOINT b) {
#if CATALYST_SUPPORTS_32BIT
    return a.value == b.value ? TRUE : FALSE;
#else
    return a.byte0 == b.byte0 && a.byte1 == b.byte1 && a.byte2 == b.byte2 && a.byte3 == b.byte3 ? TRUE : FALSE;
#endif
}

#define EXPECT(expression) do { if (!(expression)) { std::printf("  line %d: %s\n", __LINE__, #expression); return FALSE; } } while (0)

static BOOL test_storage(STRING* s, STRING* other) {
    EXPECT(text_matches(s, (UTF8) "", 0, 0));
    EXPECT(string_capacity(s) == 0 && string_data(s) == string_data(other));
    EXPECT(matches(string_expand(s, 0), STATUS_CODE_SUCCESS_NOOP, 0x03, 0x01));
    EXPECT(matches(string_shrink(s), STATUS_CODE_SUCCESS_NOOP, 0x04, 0x01));
    EXPECT(matches(string_assign(s, (UTF8) ""), STATUS_CODE_SUCCESS_NOOP, 0x0A, 0x02));
    EXPECT(matches(string_expand(s, 31), STATUS_CODE_SUCCESS, 0x03, 0x01));
    EXPECT(string_capacity(s) == 31 && text_matches(s, (UTF8) "", 0, 0));
    EXPECT(matches(string_expand(s, 10), STATUS_CODE_SUCCESS_NOOP, 0x03, 0x01));
    EXPECT(matches(string_assign(s, (UTF8) "abc"), STATUS_CODE_SUCCESS, 0x0A, 0x02));
    EXPECT(matches(string_shrink(s), STATUS_CODE_SUCCESS, 0x04, 0x02));
    EXPECT(string_capacity(s) == 15 && text_matches(s, (UTF8) "abc", 3, 3));
    EXPECT(matches(string_expand(s, CATALYST_NUINT_MAX), STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x03, 0x01));
    EXPECT(string_capacity(s) == 15 && text_matches(s, (UTF8) "abc", 3, 3));
    string_clear(s);
    EXPECT(text_matches(s, (UTF8) "", 0, 0) && string_capacity(s) == 15);
    EXPECT(matches(string_shrink(s), STATUS_CODE_SUCCESS, 0x04, 0x01));
    EXPECT(string_capacity(s) == 0 && string_data(s) == string_data(other));
    EXPECT(matches(string_assign(s, (UTF8) "a"), STATUS_CODE_SUCCESS, 0x0A, 0x02));
    EXPECT(string_capacity(s) == 1);
    EXPECT(matches(string_shrink(s), STATUS_CODE_SUCCESS_NOOP, 0x04, 0x02));
    EXPECT(matches(string_assign(s, (UTF8) ""), STATUS_CODE_SUCCESS, 0x0A, 0x02));
    EXPECT(string_capacity(s) == 1 && text_matches(s, (UTF8) "", 0, 0));
    return TRUE;
}

static BOOL test_mutation(STRING* s, STRING*) {
    const UTF8_CODE_UNIT mixed[] = { 0x41, 0xC3, 0xA9, 0xE2, 0x82, 0xAC, 0xF0, 0x9F, 0x8C, 0x8E, 0 };
    const UTF8_CODE_UNIT inserted[] = { 0x41, 0xC3, 0xA9, 0x78, 0xE2, 0x82, 0xAC, 0xF0, 0x9F, 0x8C, 0x8E, 0 };
    const UTF8_CODE_UNIT replaced[] = { 0x41, 0xF0, 0x9F, 0x8C, 0x8E, 0xE2, 0x82, 0xAC, 0xF0, 0x9F, 0x8C, 0x8E, 0 };
    const UTF8_CODE_UNIT bom[] = { 0xEF, 0xBB, 0xBF, 0x41, 0 };
    EXPECT(matches(string_assign(s, mixed), STATUS_CODE_SUCCESS, 0x0A, 0x02));
    EXPECT(text_matches(s, mixed, 10, 4));
    EXPECT(scalar_matches(string_get(s, 0), CODEPOINT(0, 0, 0, 0x41)));
    EXPECT(scalar_matches(string_get(s, 1), CODEPOINT(0, 0, 0, 0xE9)));
    EXPECT(scalar_matches(string_get(s, 2), CODEPOINT(0, 0, 0x20, 0xAC)));
    EXPECT(scalar_matches(string_get(s, 3), CODEPOINT(0, 1, 0xF3, 0x0E)));
    EXPECT(matches(string_insert(s, 2, (UTF8) "x"), STATUS_CODE_SUCCESS, 0x0D, 0x02));
    EXPECT(text_matches(s, inserted, 11, 5));
    string_remove(s, 2, 1);
    EXPECT(text_matches(s, mixed, 10, 4));
    EXPECT(matches(string_set(s, 1, CODEPOINT(0, 1, 0xF3, 0x0E)), STATUS_CODE_SUCCESS, 0x10, 0x03));
    EXPECT(text_matches(s, replaced, 12, 4));
    EXPECT(matches(string_set(s, 1, CODEPOINT(0, 0, 0, 0xE9)), STATUS_CODE_SUCCESS, 0x10, 0x03));
    EXPECT(text_matches(s, mixed, 10, 4));
    EXPECT(matches(string_append(s, (UTF8) "!"), STATUS_CODE_SUCCESS, 0x0B, 0x02));
    EXPECT(string_size(s) == 11 && string_length(s) == 5 && string_data(s)[10] == 0x21);
    EXPECT(matches(string_append_codepoint(s, CODEPOINT(0, 0, 0x20, 0xAC)), STATUS_CODE_SUCCESS, 0x0C, 0x03));
    EXPECT(string_size(s) == 14 && string_length(s) == 6);
    string_remove(s, 4, 2);
    EXPECT(text_matches(s, mixed, 10, 4));
    EXPECT(matches(string_insert(s, 0, (UTF8) "x"), STATUS_CODE_SUCCESS, 0x0D, 0x02));
    string_remove(s, 0, 1);
    EXPECT(matches(string_insert(s, 4, (UTF8) "x"), STATUS_CODE_SUCCESS, 0x0D, 0x02));
    string_remove(s, 4, 1);
    string_remove(s, 4, 0);
    EXPECT(matches(string_insert(s, 4, (UTF8) ""), STATUS_CODE_SUCCESS_NOOP, 0x0D, 0x02));
    EXPECT(matches(string_append(s, (UTF8) ""), STATUS_CODE_SUCCESS_NOOP, 0x0B, 0x02));
    EXPECT(text_matches(s, mixed, 10, 4));
    string_remove(s, 0, 4);
    EXPECT(text_matches(s, (UTF8) "", 0, 0) && string_capacity(s) >= 10);
    EXPECT(matches(string_assign(s, bom), STATUS_CODE_SUCCESS, 0x0A, 0x02));
    EXPECT(text_matches(s, bom, 4, 2) && scalar_matches(string_get(s, 0), CODEPOINT(0, 0, 0xFE, 0xFF)));
    return TRUE;
}

static BOOL test_failures(STRING* s, STRING*) {
    const UTF8_CODE_UNIT malformed[][5] = {
        { 0x80, 0 }, { 0xC0, 0xAF, 0 }, { 0xE0, 0x80, 0x80, 0 },
        { 0xED, 0xA0, 0x80, 0 }, { 0xF4, 0x90, 0x80, 0x80, 0 },
        { 0xE2, 0 }, { 0xE2, 0x82, 0 }, { 0xF0, 0x9F, 0x8C, 0 }
    };
    const BYTE details[] = { 0, 0, 0, 0, 0, 1, 2, 3 };
    EXPECT(matches(string_assign(s, (UTF8) "keep"), STATUS_CODE_SUCCESS, 0x0A, 0x02));
    NUINT capacity = string_capacity(s);
    for (BYTE i = 0; i < (BYTE) (sizeof(details) / sizeof(details[0])); ++i) {
        EXPECT(matches(string_assign(s, malformed[i]), STATUS_CODE_ERROR_MALFORMED_INPUT, 0x0A, 0x01, details[i]));
        EXPECT(matches(string_append(s, malformed[i]), STATUS_CODE_ERROR_MALFORMED_INPUT, 0x0B, 0x01, details[i]));
        EXPECT(matches(string_insert(s, 2, malformed[i]), STATUS_CODE_ERROR_MALFORMED_INPUT, 0x0D, 0x01, details[i]));
        EXPECT(text_matches(s, (UTF8) "keep", 4, 4) && string_capacity(s) == capacity);
    }
    EXPECT(matches(string_append_codepoint(s, CODEPOINT()), STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x0C, 0x02, 1));
    EXPECT(matches(string_set(s, 0, CODEPOINT()), STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x10, 0x02, 2));
    EXPECT(matches(string_append_codepoint(s, CODEPOINT(0, 0, 0xD8, 0)), STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x0C, 0x01, 1));
    EXPECT(matches(string_set(s, 0, CODEPOINT(0, 0x11, 0, 0)), STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x10, 0x01, 2));
    EXPECT(text_matches(s, (UTF8) "keep", 4, 4) && string_capacity(s) == capacity);
    return TRUE;
}

static BOOL test_comparison(STRING* s, STRING* other) {
    const UTF8_CODE_UNIT haystack[] = { 0xC3, 0xA9, 0x41, 0xF0, 0x9F, 0x8C, 0x8E, 0x41, 0 };
    const UTF8_CODE_UNIT composed[] = { 0xC3, 0xA9, 0 };
    const UTF8_CODE_UNIT decomposed[] = { 0x65, 0xCC, 0x81, 0 };
    NUINT index = 99;
    EXPECT(string_equals(s, other) && string_compare(s, other) == 0);
    EXPECT(string_contains(s, other) && string_starts_with(s, other) && string_ends_with(s, other));
    EXPECT(string_find(s, other, &index) && index == 0);
    EXPECT(status_code_is_success(string_assign(s, haystack).status));
    EXPECT(status_code_is_success(string_assign(other, haystack).status));
    EXPECT(string_equals(s, other) && string_compare(s, other) == 0 && string_equals(s, s));
    EXPECT(status_code_is_success(string_assign(other, (UTF8) "A").status));
    EXPECT(!string_equals(s, other) && string_compare(s, other) == 1 && string_compare(other, s) == -1);
    EXPECT(string_contains(s, other) && string_find(s, other, &index) && index == 1);
    EXPECT(!string_starts_with(s, other) && string_ends_with(s, other));
    EXPECT(status_code_is_success(string_assign(other, composed).status));
    EXPECT(string_starts_with(s, other) && !string_ends_with(s, other));
    EXPECT(status_code_is_success(string_assign(other, (UTF8) "missing").status));
    index = 99;
    EXPECT(!string_find(s, other, &index) && index == 99 && !string_contains(s, other));
    EXPECT(!string_starts_with(s, other) && !string_ends_with(s, other));
    EXPECT(status_code_is_success(string_assign(s, composed).status));
    EXPECT(status_code_is_success(string_assign(other, decomposed).status));
    EXPECT(!string_equals(s, other) && string_compare(s, other) == 1);
    EXPECT(status_code_is_success(string_assign(s, (UTF8) "abc").status));
    EXPECT(status_code_is_success(string_assign(other, (UTF8) "abcd").status));
    EXPECT(string_compare(s, other) == -1 && string_starts_with(other, s) && !string_contains(s, other));
    string_clear(other);
    EXPECT(string_contains(s, other) && string_find(s, other, &index) && index == 0);
    EXPECT(string_starts_with(s, other) && string_ends_with(s, other));
    return TRUE;
}

static BOOL test_boundaries(STRING* s, STRING*) {
    const CATALYST_CODEPOINT values[] = {
        CODEPOINT(0, 0, 0, 1), CODEPOINT(0, 0, 0, 0x7F),
        CODEPOINT(0, 0, 0, 0x80), CODEPOINT(0, 0, 7, 0xFF),
        CODEPOINT(0, 0, 8, 0), CODEPOINT(0, 0, 0xD7, 0xFF),
        CODEPOINT(0, 0, 0xE0, 0), CODEPOINT(0, 0, 0xFF, 0xFF),
        CODEPOINT(0, 1, 0, 0), CODEPOINT(0, 0x10, 0xFF, 0xFF)
    };
    const UTF8_CODE_UNIT expected[] = {
        1, 0x7F, 0xC2, 0x80, 0xDF, 0xBF, 0xE0, 0xA0, 0x80,
        0xED, 0x9F, 0xBF, 0xEE, 0x80, 0x80, 0xEF, 0xBF, 0xBF,
        0xF0, 0x90, 0x80, 0x80, 0xF4, 0x8F, 0xBF, 0xBF, 0
    };
    for (BYTE i = 0; i < 10; ++i) {
        EXPECT(matches(string_append_codepoint(s, values[i]), STATUS_CODE_SUCCESS, 0x0C, 0x03));
        EXPECT(scalar_matches(string_get(s, i), values[i]));
    }
    EXPECT(text_matches(s, expected, 26, 10));
    return TRUE;
}

static BOOL test_block_indexing(STRING* s, STRING* other) {
    const UTF8_CODE_UNIT units[][5] = {
        { 0x61, 0 }, { 0xC3, 0xA9, 0 }, { 0xE2, 0x82, 0xAC, 0 }, { 0xF0, 0x9F, 0x8C, 0x8E, 0 }
    };
    const CODEPOINT scalars[] = { CODEPOINT(0, 0, 0, 0x61), CODEPOINT(0, 0, 0, 0xE9), CODEPOINT(0, 0, 0x20, 0xAC), CODEPOINT(0, 1, 0xF3, 0x0E) };
    BYTE expected[81];
    BYTE offsets[33];
    BYTE kinds[32];
    BYTE bytes = 0;
    for (BYTE i = 0; i < 32; ++i) {
        BYTE kind = (BYTE) ((i + i / (BYTE) 4) % (BYTE) 4);
        kinds[i] = kind;
        offsets[i] = bytes;
        for (BYTE j = 0; j <= kind; ++j) expected[bytes++] = units[kind][j];
    }
    offsets[32] = bytes;
    expected[bytes] = 0;
    EXPECT(matches(string_assign(s, expected), STATUS_CODE_SUCCESS, 0x0A, 0x02));
    EXPECT(matches(string_assign(other, expected), STATUS_CODE_SUCCESS, 0x0A, 0x02));
    for (BYTE i = 0; i < 32; ++i) {
        BYTE kind = kinds[i];
        EXPECT(scalar_matches(string_get(s, i), scalars[kind]));
        EXPECT(matches(string_set(s, i, scalars[kind]), STATUS_CODE_SUCCESS, 0x10, 0x03));
        EXPECT(string_equals(s, other));
        EXPECT(matches(string_insert(s, i, units[kind]), STATUS_CODE_SUCCESS, 0x0D, 0x02));
        EXPECT(scalar_matches(string_get(s, i), scalars[kind]));
        string_remove(s, i, 1);
        EXPECT(string_equals(s, other));
        EXPECT(string_size(s) == bytes);
    }
    for (BYTE i = 0; i <= 32; ++i) {
        EXPECT(matches(string_assign(s, expected), STATUS_CODE_SUCCESS, 0x0A, 0x02));
        string_remove(s, i, (NUINT) (32 - i));
        EXPECT(string_size(s) == offsets[i] && string_length(s) == i);
        for (BYTE j = 0; j < offsets[i]; ++j) EXPECT(string_data(s)[j] == expected[j]);
        EXPECT(string_data(s)[offsets[i]] == 0);
    }
    EXPECT(matches(string_assign(s, expected), STATUS_CODE_SUCCESS, 0x0A, 0x02));
    EXPECT(matches(string_assign(other, units[3]), STATUS_CODE_SUCCESS, 0x0A, 0x02));
    NUINT index = 99;
    EXPECT(string_contains(s, other) && string_find(s, other, &index) && index == 3);
    return TRUE;
}

typedef BOOL (*Test)(STRING*, STRING*);

static BOOL run_test(const char* name, Test test) {
    STRING* s = 0;
    STRING* other = 0;
    BOOL passed = matches(catst_string_alloc(&s), STATUS_CODE_SUCCESS, 0x01, 0x02) && s != 0;
    if (passed) passed = matches(string_alloc(&other), STATUS_CODE_SUCCESS, 0x01, 0x02) && other != 0;
    if (passed) passed = test(s, other);
    if (s != 0 && (!matches(catst_string_free(&s), STATUS_CODE_SUCCESS, 0x02, 0x04) || s != 0)) passed = FALSE;
    if (other != 0 && (!matches(string_free(&other), STATUS_CODE_SUCCESS, 0x02, 0x04) || other != 0)) passed = FALSE;
    if (s == 0 && !matches(string_free(&s), STATUS_CODE_SUCCESS_NOOP, 0x02, 0x01)) passed = FALSE;
    std::printf("%s: %s\n", passed ? "PASS" : "FAIL", name);
    return passed;
}

int main() {
    int failed = 0;
    if (!run_test("lifetime, lazy storage, capacity and overflow", test_storage)) ++failed;
    if (!run_test("UTF-8 mutation, scalar indexing and BOM", test_mutation)) ++failed;
    if (!run_test("malformed input, invalid scalars and failure preservation", test_failures)) ++failed;
    if (!run_test("exact comparison, prefixes, suffixes and search", test_comparison)) ++failed;
    if (!run_test("Unicode scalar boundaries", test_boundaries)) ++failed;
    if (!run_test("block indexing, same-width replacement and multibyte search", test_block_indexing)) ++failed;
    if (failed != 0) {
        std::printf("\n%d CATSTLIB test group(s) failed.\n", failed);
        return 1;
    }
    std::printf("\nAll CATSTLIB tests passed.\n");
    return 0;
}
