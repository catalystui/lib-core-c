#include <cstdio>
#include <ctime>
#include <stdlib.h>
#include <string.h>
#include "catstlib.hpp"

using namespace catalyst;

#if defined(CLOCKS_PER_SEC)

// Independent native C reference with the same ownership, validation,
// payload capacity, lazy storage and scalar-index contracts.
struct NativeString {
    unsigned char* data;
    size_t size;
    size_t capacity;
};

static const unsigned char native_empty[] = { 0 };

static const unsigned char* native_data(const NativeString* s) {
    return s->data ? s->data : native_empty;
}

static int native_alloc(NativeString** s) {
    *s = (NativeString*) ::calloc(1, sizeof(NativeString));
    return *s != 0;
}

static int native_free(NativeString** s) {
    if (*s) {
        ::free((*s)->data);
        ::free(*s);
        *s = 0;
    }
    return 1;
}

static int native_resize(NativeString* s, size_t capacity) {
    if (capacity == s->capacity) return 1;
    if (capacity == 0) {
        ::free(s->data);
        s->data = 0;
        s->capacity = 0;
        return 1;
    }
    if (capacity == (size_t) -1) return 0;
    size_t old = s->data ? s->capacity + 1 : 0;
    unsigned char* p = (unsigned char*) ::realloc(s->data, capacity + 1);
    if (!p) return 0;
    if (capacity + 1 > old) ::memset(p + old, 0, capacity + 1 - old);
    s->data = p;
    s->capacity = capacity;
    return 1;
}

static int native_expand(NativeString* s, size_t capacity) {
    return capacity <= s->capacity || native_resize(s, capacity);
}

static int native_shrink(NativeString* s) {
    if (!s->size) return native_resize(s, 0);
    size_t half = (s->capacity + 1) / 2 - 1;
    return native_resize(s, half < s->size ? s->size : half);
}

static int native_decode(const unsigned char* p, unsigned long* scalar, size_t* consumed) {
    unsigned char first = p[0];
    size_t width;
    unsigned long value;
    if (first < 0x80) { *scalar = first; *consumed = 1; return 1; }
    if (first >= 0xC2 && first <= 0xDF) { width = 2; value = first & 0x1F; }
    else if (first >= 0xE0 && first <= 0xEF) { width = 3; value = first & 0x0F; }
    else if (first >= 0xF0 && first <= 0xF4) { width = 4; value = first & 7; }
    else return 0;
    for (size_t i = 1; i < width; ++i) {
        unsigned char b = p[i];
        if (b < 0x80 || b > 0xBF) return 0;
        value = (value << 6) | (b & 0x3F);
    }
    if ((width == 3 && value < 0x800UL) || (width == 4 && value < 0x10000UL) ||
        (value >= 0xD800UL && value <= 0xDFFFUL) || value > 0x10FFFFUL) return 0;
    *scalar = value;
    *consumed = width;
    return 1;
}

static size_t native_encode(unsigned long scalar, unsigned char* bytes) {
    if (!scalar || scalar > 0x10FFFFUL || (scalar >= 0xD800UL && scalar <= 0xDFFFUL)) return 0;
    if (scalar < 0x80UL) { bytes[0] = (unsigned char) scalar; return 1; }
    size_t width = scalar < 0x800UL ? 2 : scalar < 0x10000UL ? 3 : 4;
    for (size_t i = width - 1; i != 0; --i) {
        bytes[i] = (unsigned char) (0x80UL | (scalar & 0x3FUL));
        scalar >>= 6;
    }
    bytes[0] = (unsigned char) ((width == 2 ? 0xC0UL : width == 3 ? 0xE0UL : 0xF0UL) | scalar);
    return width;
}

static int native_measure(const unsigned char* p, size_t* size) {
    size_t n = 0;
    while (p[n]) {
        if (p[n] < 0x80) ++n;
        else {
            unsigned long scalar;
            size_t width;
            if (!native_decode(p + n, &scalar, &width)) return 0;
            if (width > (size_t) -1 - 1 - n) return 0;
            n += width;
        }
    }
    *size = n;
    return 1;
}

static size_t native_count(const unsigned char* p, size_t bytes) {
    size_t count = 0;
    for (size_t i = 0; i < bytes; ++i) if ((p[i] & 0xC0) != 0x80) ++count;
    return count;
}

static size_t native_advance(const unsigned char* p, size_t offset, size_t count) {
    while (count--) {
        ++offset;
        while ((p[offset] & 0xC0) == 0x80) ++offset;
    }
    return offset;
}

static int native_replace(NativeString* s, size_t offset, size_t removed, const unsigned char* p, size_t added) {
    size_t remaining = s->size - removed;
    if (added > (size_t) -1 - 1 - remaining) return 0;
    if (!removed && !added) return 1;
    if (!native_expand(s, remaining + added)) return 0;
    if (removed != added) ::memmove(s->data + offset + added, s->data + offset + removed, s->size - offset - removed + 1);
    if (added) ::memcpy(s->data + offset, p, added);
    s->size = remaining + added;
    return 1;
}

static int native_assign(NativeString* s, const unsigned char* p) {
    size_t n;
    return native_measure(p, &n) && native_replace(s, 0, s->size, p, n);
}

static int native_append(NativeString* s, const unsigned char* p) {
    size_t n;
    return native_measure(p, &n) && native_replace(s, s->size, 0, p, n);
}

static int native_insert(NativeString* s, size_t index, const unsigned char* p) {
    size_t n;
    return native_measure(p, &n) && native_replace(s, native_advance(native_data(s), 0, index), 0, p, n);
}

static void native_remove(NativeString* s, size_t index, size_t count) {
    if (!count) return;
    size_t offset = native_advance(native_data(s), 0, index);
    size_t end = native_advance(native_data(s), offset, count);
    ::memmove(s->data + offset, s->data + end, s->size - end + 1);
    s->size -= end - offset;
}

static int native_append_cp(NativeString* s, unsigned long scalar) {
    unsigned char bytes[4];
    size_t n = native_encode(scalar, bytes);
    return n && native_replace(s, s->size, 0, bytes, n);
}

static int native_set(NativeString* s, size_t index, unsigned long scalar) {
    unsigned char bytes[4];
    size_t n = native_encode(scalar, bytes);
    if (!n) return 0;
    size_t offset = native_advance(native_data(s), 0, index);
    size_t end = native_advance(native_data(s), offset, 1);
    return native_replace(s, offset, end - offset, bytes, n);
}

static void native_clear(NativeString* s) {
    if (s->data) s->data[0] = 0;
    s->size = 0;
}

static int native_compare(const NativeString* a, const NativeString* b) {
    size_t common = a->size < b->size ? a->size : b->size;
    int order = ::memcmp(native_data(a), native_data(b), common);
    return order < 0 ? -1 : order > 0 ? 1 : a->size < b->size ? -1 : a->size > b->size ? 1 : 0;
}

static int native_equals(const NativeString* a, const NativeString* b) {
    return a == b || (a->size == b->size && ::memcmp(native_data(a), native_data(b), a->size) == 0);
}

static const unsigned char* native_find_bytes(const NativeString* s, const NativeString* needle) {
    return (const unsigned char*) ::strstr((const char*) native_data(s), (const char*) native_data(needle));
}

static int native_find(const NativeString* s, const NativeString* needle, size_t* index) {
    const unsigned char* match = native_find_bytes(s, needle);
    if (!match) return 0;
    *index = native_count(native_data(s), (size_t) (match - native_data(s)));
    return 1;
}

static int native_starts(const NativeString* s, const NativeString* needle) {
    return needle->size <= s->size && ::memcmp(native_data(s), native_data(needle), needle->size) == 0;
}

static int native_ends(const NativeString* s, const NativeString* needle) {
    return needle->size <= s->size && ::memcmp(native_data(s) + s->size - needle->size, native_data(needle), needle->size) == 0;
}

enum Work {
    ALLOC_FREE, GROW_SHRINK, ASSIGN, APPEND_REMOVE, APPEND_CP_REMOVE,
    INSERT_REMOVE, SET_RESTORE, CLEAR_ASSIGN, DATA, SIZE, LENGTH, CAPACITY,
    EMPTY, GET, COMPARE, EQUALS, CONTAINS, FIND, STARTS, ENDS,
    SET_EQUAL_WIDTH, SET_RUNTIME, APPEND_BATCH, WORK_COUNT
};

static const char* const labels[] = {
    "alloc/free (lazy)", "expand/shrink", "assign", "append/remove",
    "append scalar/remove", "insert/remove", "set/restore", "clear/assign",
    "data", "size", "length", "capacity", "empty", "get scalar",
    "compare", "equals", "contains", "find", "starts with", "ends with",
    "set same width/restore", "set runtime/restore", "append x16/clear"
};

#if TARGET_SIZEOF_ADDRESS >= 4
enum { PERF_TEXT_EXTENT = 257 };
#elif TARGET_SIZEOF_ADDRESS >= 2
enum { PERF_TEXT_EXTENT = 129 };
#else
enum { PERF_TEXT_EXTENT = 65 };
#endif

struct Fixture {
    Work work;
    NUINT bytes;
    BOOL mixed;
    BOOL miss;
    const char* variant;
    BYTE text[PERF_TEXT_EXTENT];
    BYTE needle[PERF_TEXT_EXTENT];
    NUINT scalars;
    NUINT reserve;
};

static void make_fixture(Fixture* f, Work work, NUINT bytes, BOOL mixed, BOOL miss) {
    f->work = work;
    f->bytes = bytes;
    f->mixed = mixed;
    f->miss = miss;
    f->variant = miss ? "miss" : "base";
    f->reserve = (NUINT) (bytes + (NUINT) 8);
    if (work == APPEND_BATCH) {
        f->bytes = 0;
        f->scalars = 0;
        f->reserve = 16;
        f->text[0] = 0;
        f->needle[0] = 0;
        return;
    }
    const BYTE units[] = { 0x61, 0xC3, 0xA9, 0xE2, 0x82, 0xAC, 0x62, 0x63 };
    for (NUINT i = 0; i < bytes; ++i) f->text[i] = mixed ? units[i % (BYTE) 8] : (BYTE) (0x61 + i % (BYTE) 3);
    f->text[bytes - 1] = 0x7A;
    f->text[bytes] = 0;
    f->scalars = mixed ? (NUINT) ((bytes / (NUINT) 8) * (NUINT) 5) : (NUINT) bytes;
    f->needle[0] = miss ? (BYTE) 0x71 : (BYTE) 0x7A;
    f->needle[1] = 0;
    if (work == COMPARE || work == EQUALS) {
        for (NUINT i = 0; i <= bytes; ++i) f->needle[i] = f->text[i];
        if (miss) f->needle[bytes - 1] = 0x71;
    } else if (work == STARTS) {
        f->needle[0] = miss ? (BYTE) 0x71 : f->text[0];
    }
}

static BOOL succeeded(CATALYST_RESULT r) {
    return status_code_is_success(r.status);
}

static BYTE scalar_low(CATALYST_CODEPOINT cp) {
#if CATALYST_SUPPORTS_32BIT
    return (BYTE) cp.value;
#else
    return cp.byte3;
#endif
}

// Each timed dispatch is indirect on both paths, including read-only work,
// so a compiler cannot hoist an invariant native call out of the loop.
struct NativeTrial { NativeString* s; NativeString* needle; const Fixture* f; BYTE turn; };
struct CatalystTrial { STRING* s; STRING* needle; const Fixture* f; BYTE turn; };
static NativeString* volatile native_escape = 0;
static STRING* volatile catalyst_escape = 0;

static BOOL native_step(NativeTrial* t, BYTE* out) {
    NativeString* s = t->s;
    const Fixture* f = t->f;
    const unsigned char* p = f->text;
    size_t n = f->scalars;
    *out = 0;
    switch (f->work) {
        case ALLOC_FREE: {
            NativeString* temporary = 0;
            if (!native_alloc(&temporary)) return FALSE;
            native_escape = temporary;
            *out = native_data(temporary)[0];
            BOOL released = native_free(&temporary) ? TRUE : FALSE;
            native_escape = 0;
            return released;
        }
        case GROW_SHRINK:
            if (!native_expand(s, f->reserve * 2 + 1)) return FALSE;
            *out = (BYTE) s->capacity;
            return native_shrink(s) ? TRUE : FALSE;
        case ASSIGN:
            if (!native_assign(s, p)) return FALSE;
            *out = native_data(s)[f->bytes - 1];
            break;
        case APPEND_REMOVE:
            if (!native_append(s, (const unsigned char*) "x")) return FALSE;
            *out = native_data(s)[f->bytes];
            native_remove(s, n, 1);
            break;
        case APPEND_CP_REMOVE:
            if (!native_append_cp(s, 0x1F30EUL)) return FALSE;
            *out = native_data(s)[f->bytes];
            native_remove(s, n, 1);
            break;
        case INSERT_REMOVE:
            if (!native_insert(s, 1, (const unsigned char*) "x")) return FALSE;
            *out = native_data(s)[1];
            native_remove(s, 1, 1);
            break;
        case SET_RESTORE:
            if (!native_set(s, 0, 0x1F30EUL)) return FALSE;
            *out = native_data(s)[0];
            if (!native_set(s, 0, 0x61UL)) return FALSE;
            break;
        case CLEAR_ASSIGN:
            native_clear(s);
            *out = native_data(s)[0];
            if (!native_assign(s, p)) return FALSE;
            break;
        case SET_EQUAL_WIDTH:
            if (!native_set(s, 0, 0x62UL)) return FALSE;
            *out = native_data(s)[0];
            if (!native_set(s, 0, 0x61UL)) return FALSE;
            break;
        case SET_RUNTIME: {
            const unsigned long values[] = { 0x62UL, 0xE9UL, 0x20ACUL, 0x1F30EUL };
            unsigned long scalar = values[t->turn];
            t->turn = (BYTE) ((t->turn + (BYTE) 1) & (BYTE) 3);
            if (!native_set(s, 0, scalar)) return FALSE;
            *out = native_data(s)[0];
            if (!native_set(s, 0, 0x61UL)) return FALSE;
            break;
        }
        case APPEND_BATCH:
            for (BYTE i = 0; i < 16; ++i) if (!native_append(s, (const unsigned char*) "x")) return FALSE;
            *out = native_data(s)[15];
            native_clear(s);
            break;
        case DATA: *out = native_data(s)[f->bytes - 1]; break;
        case SIZE: *out = (BYTE) s->size; break;
        case LENGTH: *out = (BYTE) native_count(native_data(s), s->size); break;
        case CAPACITY: *out = (BYTE) s->capacity; break;
        case EMPTY: *out = s->size == 0; break;
        case GET: {
            unsigned long scalar;
            size_t consumed;
            if (!native_decode(native_data(s) + native_advance(native_data(s), 0, n - 3), &scalar, &consumed)) return FALSE;
            *out = (BYTE) scalar;
            break;
        }
        case COMPARE: *out = (BYTE) (native_compare(s, t->needle) + 1); break;
        case EQUALS: *out = (BYTE) native_equals(s, t->needle); break;
        case CONTAINS: *out = native_find_bytes(s, t->needle) != 0; break;
        case FIND: {
            size_t index = 99;
            int found = native_find(s, t->needle, &index);
            *out = (BYTE) (index ^ (size_t) found);
            break;
        }
        case STARTS: *out = (BYTE) native_starts(s, t->needle); break;
        case ENDS: *out = (BYTE) native_ends(s, t->needle); break;
        default: return FALSE;
    }
    return TRUE;
}

static BOOL catalyst_step(CatalystTrial* t, BYTE* out) {
    STRING* s = t->s;
    const Fixture* f = t->f;
    NUINT n = f->scalars;
    *out = 0;
    switch (f->work) {
        case ALLOC_FREE: {
            STRING* temporary = 0;
            if (!succeeded(string_alloc(&temporary))) return FALSE;
            catalyst_escape = temporary;
            *out = string_data(temporary)[0];
            BOOL released = succeeded(string_free(&temporary));
            catalyst_escape = 0;
            return released;
        }
        case GROW_SHRINK:
            if (!succeeded(string_expand(s, (NUINT) (f->reserve * (NUINT) 2 + (NUINT) 1)))) return FALSE;
            *out = (BYTE) string_capacity(s);
            return succeeded(string_shrink(s));
        case ASSIGN:
            if (!succeeded(string_assign(s, f->text))) return FALSE;
            *out = string_data(s)[f->bytes - 1];
            break;
        case APPEND_REMOVE:
            if (!succeeded(string_append(s, (UTF8) "x"))) return FALSE;
            *out = string_data(s)[f->bytes];
            string_remove(s, n, 1);
            break;
        case APPEND_CP_REMOVE:
            if (!succeeded(string_append_codepoint(s, CODEPOINT(0, 1, 0xF3, 0x0E)))) return FALSE;
            *out = string_data(s)[f->bytes];
            string_remove(s, n, 1);
            break;
        case INSERT_REMOVE:
            if (!succeeded(string_insert(s, 1, (UTF8) "x"))) return FALSE;
            *out = string_data(s)[1];
            string_remove(s, 1, 1);
            break;
        case SET_RESTORE:
            if (!succeeded(string_set(s, 0, CODEPOINT(0, 1, 0xF3, 0x0E)))) return FALSE;
            *out = string_data(s)[0];
            if (!succeeded(string_set(s, 0, CODEPOINT(0, 0, 0, 0x61)))) return FALSE;
            break;
        case CLEAR_ASSIGN:
            string_clear(s);
            *out = string_data(s)[0];
            if (!succeeded(string_assign(s, f->text))) return FALSE;
            break;
        case SET_EQUAL_WIDTH:
            if (!succeeded(string_set(s, 0, CODEPOINT(0, 0, 0, 0x62)))) return FALSE;
            *out = string_data(s)[0];
            if (!succeeded(string_set(s, 0, CODEPOINT(0, 0, 0, 0x61)))) return FALSE;
            break;
        case SET_RUNTIME: {
            const CODEPOINT values[] = { CODEPOINT(0, 0, 0, 0x62), CODEPOINT(0, 0, 0, 0xE9), CODEPOINT(0, 0, 0x20, 0xAC), CODEPOINT(0, 1, 0xF3, 0x0E) };
            CODEPOINT scalar = values[t->turn];
            t->turn = (BYTE) ((t->turn + (BYTE) 1) & (BYTE) 3);
            if (!succeeded(string_set(s, 0, scalar))) return FALSE;
            *out = string_data(s)[0];
            if (!succeeded(string_set(s, 0, CODEPOINT(0, 0, 0, 0x61)))) return FALSE;
            break;
        }
        case APPEND_BATCH:
            for (BYTE i = 0; i < 16; ++i) if (!succeeded(string_append(s, (UTF8) "x"))) return FALSE;
            *out = string_data(s)[15];
            string_clear(s);
            break;
        case DATA: *out = string_data(s)[f->bytes - 1]; break;
        case SIZE: *out = (BYTE) string_size(s); break;
        case LENGTH: *out = (BYTE) string_length(s); break;
        case CAPACITY: *out = (BYTE) string_capacity(s); break;
        case EMPTY: *out = (BYTE) string_empty(s); break;
        case GET: *out = scalar_low(string_get(s, (NUINT) (n - (NUINT) 3))); break;
        case COMPARE: *out = (BYTE) (string_compare(s, t->needle) + (SBYTE) 1); break;
        case EQUALS: *out = (BYTE) string_equals(s, t->needle); break;
        case CONTAINS: *out = (BYTE) string_contains(s, t->needle); break;
        case FIND: {
            NUINT index = 99;
            BOOL found = string_find(s, t->needle, &index);
            *out = (BYTE) (index ^ (NUINT) found);
            break;
        }
        case STARTS: *out = (BYTE) string_starts_with(s, t->needle); break;
        case ENDS: *out = (BYTE) string_ends_with(s, t->needle); break;
        default: return FALSE;
    }
    return TRUE;
}

enum Measurement { MEASURE_OK, MEASURE_FAIL, MEASURE_CLOCK };

static volatile BYTE observed = 0;

static BOOL elapsed(std::clock_t start, unsigned long* ticks) {
    std::clock_t end = std::clock();
    if (start == (std::clock_t) -1 || end == (std::clock_t) -1 || end < start) return FALSE;
    *ticks = (unsigned long) (end - start);
    return TRUE;
}

template<typename Trial>
static Measurement measure_steps(Trial* trial, BOOL (*step)(Trial*, BYTE*), unsigned long calls, unsigned long* ticks, BYTE* digest) {
    BOOL (*volatile dispatch)(Trial*, BYTE*) = step;
    BYTE sum = 0;
    BYTE value = 0;
    std::clock_t start = std::clock();
    for (unsigned long i = 0; i < calls; ++i) {
        if (!dispatch(trial, &value)) return MEASURE_FAIL;
        sum = (BYTE) (sum + value + (BYTE) 1);
    }
    BOOL clockOk = elapsed(start, ticks);
    observed = sum;
    *digest = (BYTE) (sum ^ value);
    return clockOk ? MEASURE_OK : MEASURE_CLOCK;
}

static Measurement measure_native(const Fixture* f, unsigned long calls, unsigned long* ticks, BYTE* digest) {
    NativeTrial t = { 0, 0, f, 0 };
    Measurement m = MEASURE_FAIL;
    if (native_alloc(&t.s) && native_alloc(&t.needle) && native_expand(t.s, f->reserve) &&
        native_assign(t.s, f->text) && native_assign(t.needle, f->needle)) {
        m = measure_steps(&t, native_step, calls, ticks, digest);
        if (t.s->size != f->bytes || t.s->capacity != f->reserve ||
            ::memcmp(native_data(t.s), f->text, (size_t) f->bytes + 1) != 0) m = MEASURE_FAIL;
    }
    native_free(&t.needle);
    native_free(&t.s);
    return m;
}

static Measurement measure_catalyst(const Fixture* f, unsigned long calls, unsigned long* ticks, BYTE* digest) {
    CatalystTrial t = { 0, 0, f, 0 };
    Measurement m = MEASURE_FAIL;
    if (succeeded(string_alloc(&t.s)) && succeeded(string_alloc(&t.needle)) && succeeded(string_expand(t.s, f->reserve)) &&
        succeeded(string_assign(t.s, f->text)) && succeeded(string_assign(t.needle, f->needle))) {
        m = measure_steps(&t, catalyst_step, calls, ticks, digest);
        if (string_size(t.s) != f->bytes || string_capacity(t.s) != f->reserve || string_length(t.s) != f->scalars) m = MEASURE_FAIL;
        else for (NUINT i = 0; i <= f->bytes; ++i) if (string_data(t.s)[i] != f->text[i]) m = MEASURE_FAIL;
    }
    if (t.needle && !succeeded(string_free(&t.needle))) m = MEASURE_FAIL;
    if (t.s && !succeeded(string_free(&t.s))) m = MEASURE_FAIL;
    return m;
}

static Measurement paired(const Fixture* f, unsigned long calls, unsigned long* n, unsigned long* c, BOOL reverse) {
    BYTE nd, cd;
    Measurement first, second;
    if (reverse) {
        first = measure_catalyst(f, calls, c, &cd);
        second = measure_native(f, calls, n, &nd);
    } else {
        first = measure_native(f, calls, n, &nd);
        second = measure_catalyst(f, calls, c, &cd);
    }
    if (first == MEASURE_FAIL || second == MEASURE_FAIL) return MEASURE_FAIL;
    if (first == MEASURE_CLOCK || second == MEASURE_CLOCK) return MEASURE_CLOCK;
    return nd == cd ? MEASURE_OK : MEASURE_FAIL;
}

static unsigned long median(unsigned long a, unsigned long b, unsigned long c) {
    if (a > b) { unsigned long t = a; a = b; b = t; }
    if (b > c) { unsigned long t = b; b = c; c = t; }
    return a > b ? a : b;
}

struct Summary { unsigned long faster, comparable, slower, review, shortSamples, unavailable, failed; };

static void benchmark(const Fixture* f, Summary* summary) {
    const unsigned long frequency = (unsigned long) CLOCKS_PER_SEC;
    unsigned long target = frequency / 200;
    if (target < 20) target = 20;
    unsigned long minimum = frequency / 1000;
    if (minimum < 20) minimum = 20;
    unsigned long n, c;
    Measurement m = paired(f, 1, &n, &c, FALSE);
    unsigned long calls = 16;
    const unsigned long maximum = 1048576UL;
    std::clock_t start = std::clock();
    while (m == MEASURE_OK) {
        m = paired(f, calls, &n, &c, FALSE);
        if (m != MEASURE_OK) break;
        unsigned long total;
        if (!elapsed(start, &total)) { m = MEASURE_CLOCK; break; }
        if ((n >= target && c >= target) || calls == maximum || total >= frequency / 10) break;
        calls *= 4;
    }
    unsigned long ns[3], cs[3];
    for (BYTE i = 0; i < 3 && m == MEASURE_OK; ++i) m = paired(f, calls, &ns[i], &cs[i], i == 1 ? TRUE : FALSE);
    std::printf("  %-22s %3lu %-5s %-8s ", labels[f->work], (unsigned long) f->bytes, f->mixed ? "UTF8" : "ASCII", f->variant);
    if (m != MEASURE_OK) {
        std::printf("%s\n", m == MEASURE_FAIL ? "FAIL: operation or verification" : "Timing unavailable");
        if (m == MEASURE_FAIL) ++summary->failed;
        else ++summary->unavailable;
        return;
    }
    n = median(ns[0], ns[1], ns[2]);
    c = median(cs[0], cs[1], cs[2]);
    double nativeTime = (double) n / (double) frequency / (double) calls * 1e9;
    double catalystTime = (double) c / (double) frequency / (double) calls * 1e9;
    if (n < minimum || c < minimum) {
        std::printf("%12.2f %12.2f %10s  Short sample\n", nativeTime, catalystTime, "--");
        ++summary->shortSamples;
        return;
    }
    double difference = ((double) c / (double) n - 1.0) * 100.0;
    const char* assessment = difference < -5.0 ? "Faster" : difference <= 5.0 ? "Comparable" : difference >= 20.0 ? "Review" : "Slower";
    if (difference < -5.0) ++summary->faster;
    else if (difference <= 5.0) ++summary->comparable;
    else { ++summary->slower; if (difference >= 20.0) ++summary->review; }
    std::printf("%12.2f %12.2f %+9.1f%%  %s\n", nativeTime, catalystTime, difference, assessment);
}
#endif

int main() {
#if defined(CLOCKS_PER_SEC)
    if (CLOCKS_PER_SEC <= 0 || std::clock() == (std::clock_t) -1) {
        std::printf("CATSTLIB performance unavailable: no usable standard C clock.\n");
        return 2;
    }
    std::printf("CATSTLIB Performance (Release recommended)\n");
    std::printf("Independent native C reference is the baseline; both paths validate UTF-8 and consume outcomes.\n");
    std::printf("Median of three paired samples, nanoseconds per call or named cycle; %lu ticks/second.\n", (unsigned long) CLOCKS_PER_SEC);
    std::printf("Fixtures and final verification are untimed; both timed paths include indirect dispatch and observable results.\n");
    std::printf("Positive difference means Catalyst is slower; short samples are not classified.\n\n");
    std::printf("  %-22s %3s %-5s %-8s %12s %12s %10s  %s\n", "Workload", "B", "Input", "Case", "Native C", "Catalyst", "Difference", "Assessment");
    Summary summary = { 0, 0, 0, 0, 0, 0, 0 };
    const BYTE sizes[] = { 8, 32, 64 };
    for (BYTE work = 0; work <= (BYTE) ENDS; ++work) {
        for (BYTE i = 0; i < (BYTE) sizeof(sizes); ++i) {
            for (BYTE mixed = 0; mixed < 2; ++mixed) {
                if (work == ALLOC_FREE && (i != 0 || mixed != 0)) continue;
                Fixture f;
                make_fixture(&f, (Work) work, sizes[i], mixed ? TRUE : FALSE, FALSE);
                benchmark(&f, &summary);
                if (work >= COMPARE) {
                    make_fixture(&f, (Work) work, sizes[i], mixed ? TRUE : FALSE, TRUE);
                    benchmark(&f, &summary);
                }
            }
        }
    }
    std::printf("\nFaster: %lu; Comparable: %lu; Slower: %lu (%lu review); Short: %lu; Unavailable: %lu; Failed: %lu\n",
        summary.faster, summary.comparable, summary.slower, summary.review, summary.shortSamples, summary.unavailable, summary.failed);

    // Preserve the original 151 cases and report additional workloads separately.
    std::printf("\nSupplemental cases (append batch is a 16-append cycle with one clear).\n");
    Summary extra = { 0, 0, 0, 0, 0, 0, 0 };
    Fixture f;
    make_fixture(&f, APPEND_BATCH, 0, FALSE, FALSE);
    benchmark(&f, &extra);
    const NUINT extraSizes[] = { 8, 32, 64,
#if TARGET_SIZEOF_ADDRESS >= 2
        128,
#endif
#if TARGET_SIZEOF_ADDRESS >= 4
        256,
#endif
    };
    for (BYTE i = 0; i < (BYTE) (sizeof(extraSizes) / sizeof(extraSizes[0])); ++i) {
        NUINT bytes = extraSizes[i];
        for (BYTE mixed = 0; mixed < 2; ++mixed) {
            BOOL utf8 = mixed ? TRUE : FALSE;
            make_fixture(&f, SET_EQUAL_WIDTH, bytes, utf8, FALSE);
            benchmark(&f, &extra);
            make_fixture(&f, SET_RUNTIME, bytes, utf8, FALSE);
            benchmark(&f, &extra);
            for (BYTE work = (BYTE) COMPARE; work <= (BYTE) EQUALS; ++work) {
                make_fixture(&f, (Work) work, bytes, utf8, FALSE);
                f.needle[0] = 0x71;
                f.variant = "first";
                benchmark(&f, &extra);
                make_fixture(&f, (Work) work, bytes, utf8, FALSE);
                // Every eight-byte group begins with ASCII, so this stays valid UTF-8.
                f.needle[(NUINT) ((bytes / (NUINT) 16) * (NUINT) 8)] = 0x71;
                f.variant = "middle";
                benchmark(&f, &extra);
            }
            for (BYTE work = (BYTE) CONTAINS; work <= (BYTE) ENDS; ++work) {
                make_fixture(&f, (Work) work, bytes, utf8, FALSE);
                // A whole eight-byte group is valid, including mixed UTF-8.
                NUINT offset = work == STARTS ? (NUINT) 0 : (NUINT) (bytes - (NUINT) 8);
                for (BYTE j = 0; j < 8; ++j) f.needle[j] = f.text[offset + j];
                f.needle[8] = 0;
                f.variant = "8B hit";
                benchmark(&f, &extra);
                f.needle[0] = 0x71;
                f.variant = "8B miss";
                benchmark(&f, &extra);
            }
            if (bytes > (NUINT) 64) {
                const Work larger[] = { ASSIGN, LENGTH, GET, COMPARE, EQUALS };
                for (BYTE j = 0; j < (BYTE) (sizeof(larger) / sizeof(larger[0])); ++j) {
                    make_fixture(&f, larger[j], bytes, utf8, FALSE);
                    benchmark(&f, &extra);
                }
            }
        }
    }
    std::printf("\nSupplemental: %lu faster; %lu comparable; %lu slower (%lu review); %lu short; %lu unavailable; %lu failed.\n",
        extra.faster, extra.comparable, extra.slower, extra.review, extra.shortSamples, extra.unavailable, extra.failed);
    if (summary.failed || extra.failed) return 1;
    std::printf("All CATSTLIB performance comparisons verified.\n");
    return summary.unavailable || extra.unavailable ? 2 : 0;
#else
    std::printf("CATSTLIB performance unavailable: standard C clock not provided.\n");
    return 2;
#endif
}
