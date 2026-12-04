#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <cerrno>
#include <limits>
#include <stddef.h>

#include "catcvlib.hpp"

using namespace catalyst;

// Native-C baselines use native scalars, checked arithmetic, and C formatting
// facilities; Catalyst paths invoke only the public conversion API.
enum { NATIVE_OK = 0x00, NATIVE_RANGE = 0x80, NATIVE_INVALID = 0x81, NATIVE_MALFORMED = 0x83, NATIVE_CAPACITY = 0x90 };
enum { TEXT_CAPACITY = 72, BINARY_CAPACITY = 32, BINARY_TEXT_CAPACITY = 65 };

static void reset_bytes(unsigned char* bytes, size_t count) {
    for (size_t i = 0; i < count; ++i) bytes[i] = 0xA5;
}

static BOOL equal_bytes(const unsigned char* a, const unsigned char* b, size_t count) {
    for (size_t i = 0; i < count; ++i) if (a[i] != b[i]) return FALSE;
    return TRUE;
}

static void copy_text(unsigned char* output, const unsigned char* input) {
    while (*input != 0) *output++ = *input++;
    *output = 0;
}

static unsigned char native_digit(unsigned char unit) {
    if (unit >= 0x30 && unit <= 0x39) return (unsigned char) (unit - 0x30);
    if (unit >= 0x41 && unit <= 0x46) return (unsigned char) (unit - 0x41 + 10);
    if (unit >= 0x61 && unit <= 0x66) return (unsigned char) (unit - 0x61 + 10);
    return 0xFF;
}

static unsigned char native_unit(unsigned char digit, int uppercase) {
    return (unsigned char) (digit < 10 ? 0x30 + digit : (uppercase ? 0x41 : 0x61) + digit - 10);
}

static unsigned char native_radix(unsigned char format) {
    const unsigned char radices[] = { 10, 2, 8, 16 };
    return radices[format & 3];
}

static unsigned char native_prefix(unsigned char radix, int uppercase) {
    unsigned char unit = radix == 2 ? 0x62 : radix == 8 ? 0x6F : 0x78;
    return (unsigned char) (uppercase ? unit - 0x20 : unit);
}

static unsigned char native_format_valid(unsigned char format) {
    return (format & 0x8C) == 0 && ((format & 0x40) == 0 || (format & 3) != 0);
}

// ------------------------------------------------------------
// Native integer reference: unsigned magnitudes and division.
// ------------------------------------------------------------
template<typename T, typename U>
struct IntegerFixture {
    T input;
    T numeric;
    U maximum;
    U negative_limit;
    BOOL signed_value;
    FORMAT format;
    NUINT precision;
    NUINT capacity;
    UTF8_CODE_UNIT text[TEXT_CAPACITY];
    UTF8_CODE_UNIT encoded[TEXT_CAPACITY];
    unsigned char status;
    RESULT (*parse)(UTF8, FORMAT, T*);
    RESULT (*write)(T, FORMAT, NUINT, UTF8W, NUINT);
};

template<typename T, typename U>
static unsigned char native_integer_parse(IntegerFixture<T, U>* f) {
    if (!native_format_valid(f->format)) return NATIVE_INVALID;
    const unsigned char* p = f->text;
    int negative = *p == 0x2D;
    if (*p == 0x2B || *p == 0x2D) ++p;
    if (negative && !f->signed_value) return NATIVE_MALFORMED;
    unsigned char radix = native_radix(f->format);
    if (f->format & 0x40) {
        if (*p++ != 0x30) return NATIVE_MALFORMED;
        if (*p != native_prefix(radix, 0) && *p != native_prefix(radix, 1)) return NATIVE_MALFORMED;
        ++p;
    }
    if (*p == 0) return NATIVE_MALFORMED;
    U limit = negative ? f->negative_limit : f->maximum;
    U result = 0;
    int overflow = 0;
    while (*p != 0) {
        unsigned char digit = native_digit(*p++);
        if (digit >= radix) return NATIVE_MALFORMED;
        if (!overflow) {
            if ((U) digit > limit || result > (U) ((limit - (U) digit) / (U) radix)) overflow = 1;
            else result = (U) (result * (U) radix + (U) digit);
        }
    }
    if (overflow) return NATIVE_RANGE;
    f->numeric = negative && result != 0 ? (T) (-(T) (result - (U) 1) - (T) 1) : (T) result;
    return NATIVE_OK;
}

template<typename T, typename U>
static unsigned char native_integer_write(IntegerFixture<T, U>* f) {
    if (!native_format_valid(f->format)) return NATIVE_INVALID;
    if (f->input > (T) f->maximum) return NATIVE_INVALID;
    int negative = f->signed_value && f->input < (T) 0;
    U value = negative ? (U) ((U) (-(f->input + (T) 1)) + (U) 1) : (U) f->input;
    unsigned char radix = native_radix(f->format);
    unsigned char digits[64];
    size_t count = 0;
    do {
        digits[count++] = native_unit((unsigned char) (value % (U) radix), f->format & 0x10);
        value = (U) (value / (U) radix);
    } while (value != 0);
    size_t width = f->precision > count ? (size_t) f->precision : count;
    size_t overhead = 1 + (negative || (f->format & 0x20) ? 1 : 0) + (f->format & 0x40 ? 2 : 0);
    if (f->capacity < overhead || width > (size_t) f->capacity - overhead) return NATIVE_CAPACITY;
    unsigned char* output = f->encoded;
    if (negative || (f->format & 0x20)) *output++ = negative ? 0x2D : 0x2B;
    if (f->format & 0x40) {
        *output++ = 0x30;
        *output++ = native_prefix(radix, f->format & 0x10);
    }
    for (size_t i = count; i < width; ++i) *output++ = 0x30;
    while (count != 0) *output++ = digits[--count];
    *output = 0;
    return NATIVE_OK;
}

// The same observable result consumption is performed for both timed paths.
template<typename T>
static unsigned long number_digest(T value, unsigned char status) {
    const unsigned char* bytes = (const unsigned char*) &value;
    return (unsigned long) status + bytes[0] + bytes[sizeof(T) - 1];
}

static unsigned long text_digest(const unsigned char* text, size_t capacity, unsigned char status) {
    return (unsigned long) status + text[0] + text[capacity == 0 ? 0 : capacity - 1];
}

// Open Watcom cannot reliably take the address of a free function template specialization.
// Static members of class templates preserve the same typed callback dispatch.
template<typename T, typename U>
struct native_parse_step_callbacks {
    static unsigned long native_parse_step(void* state) {
        IntegerFixture<T, U>* f = (IntegerFixture<T, U>*) state;
        f->status = native_integer_parse(f);
        return number_digest(f->numeric, f->status);
    }

    static unsigned long catalyst_parse_step(void* state) {
        IntegerFixture<T, U>* f = (IntegerFixture<T, U>*) state;
        f->status = f->parse(f->text, f->format, &f->numeric).status;
        return number_digest(f->numeric, f->status);
    }

    static unsigned long native_write_step(void* state) {
        IntegerFixture<T, U>* f = (IntegerFixture<T, U>*) state;
        f->status = native_integer_write(f);
        return text_digest(f->encoded, f->capacity, f->status);
    }

    static unsigned long catalyst_write_step(void* state) {
        IntegerFixture<T, U>* f = (IntegerFixture<T, U>*) state;
        f->status = f->write(f->input, f->format, f->precision, f->encoded, f->capacity).status;
        return text_digest(f->encoded, f->capacity, f->status);
    }
};

template<typename T, typename U>
static BOOL matches(const IntegerFixture<T, U>* a, const IntegerFixture<T, U>* b) {
    return a->status == b->status && a->numeric == b->numeric && equal_bytes(a->encoded, b->encoded, TEXT_CAPACITY) ? TRUE : FALSE;
}

// ------------------------------------------------------------
// BIT and BOOL reference.
// ------------------------------------------------------------
struct LogicalFixture {
    BYTE input;
    BYTE numeric;
    BOOL boolean;
    NUINT capacity;
    UTF8_CODE_UNIT text[6];
    UTF8_CODE_UNIT encoded[6];
    unsigned char status;
};

static const unsigned char native_true[] = { 0x74, 0x72, 0x75, 0x65, 0 };
static const unsigned char native_false[] = { 0x66, 0x61, 0x6C, 0x73, 0x65, 0 };

static int native_token(const unsigned char* input, const unsigned char* token) {
    while (*input == *token) {
        if (*token == 0) return 1;
        ++input;
        ++token;
    }
    return 0;
}

static unsigned long native_logical_parse(void* state) {
    LogicalFixture* f = (LogicalFixture*) state;
    f->status = NATIVE_MALFORMED;
    if (f->boolean) {
        if (native_token(f->text, native_true)) {
            f->numeric = 1;
            f->status = NATIVE_OK;
        } else if (native_token(f->text, native_false)) {
            f->numeric = 0;
            f->status = NATIVE_OK;
        }
    } else if ((f->text[0] == 0x30 || f->text[0] == 0x31) && f->text[1] == 0) {
        f->numeric = (BYTE) (f->text[0] - 0x30);
        f->status = NATIVE_OK;
    }
    return number_digest(f->numeric, f->status);
}

static unsigned long catalyst_logical_parse(void* state) {
    LogicalFixture* f = (LogicalFixture*) state;
    f->status = (f->boolean ? utf8_to_bool(f->text, &f->numeric) : utf8_to_bit(f->text, &f->numeric)).status;
    return number_digest(f->numeric, f->status);
}

static unsigned long native_logical_write(void* state) {
    LogicalFixture* f = (LogicalFixture*) state;
    size_t length = f->boolean ? (f->input ? 4 : 5) : 1;
    if (f->input > 1) f->status = NATIVE_INVALID;
    else if (f->capacity <= length) f->status = NATIVE_CAPACITY;
    else {
        if (f->boolean) copy_text(f->encoded, f->input ? native_true : native_false);
        else {
            f->encoded[0] = (unsigned char) (0x30 + f->input);
            f->encoded[1] = 0;
        }
        f->status = NATIVE_OK;
    }
    return text_digest(f->encoded, f->capacity, f->status);
}

static unsigned long catalyst_logical_write(void* state) {
    LogicalFixture* f = (LogicalFixture*) state;
    f->status = (f->boolean ? bool_to_utf8(f->input, f->encoded, f->capacity) : bit_to_utf8(f->input, f->encoded, f->capacity)).status;
    return text_digest(f->encoded, f->capacity, f->status);
}

static BOOL matches(const LogicalFixture* a, const LogicalFixture* b) {
    return a->status == b->status && a->numeric == b->numeric && equal_bytes(a->encoded, b->encoded, 6) ? TRUE : FALSE;
}

// ------------------------------------------------------------
// Native real baseline: standard C strtod and sprintf.
// The SINGLE corpus avoids double-rounding ambiguities of strtod + cast.
// Formatting inputs are bounded ordinary numbers; the C90 sprintf scratch
// buffer has ample space for every selected value and precision.
// ------------------------------------------------------------
#if CATALYST_SUPPORTS_SINGLE || (CATALYST_SUPPORTS_DOUBLE && TARGET_SIZEOF_VOID_P > 1)
template<typename T>
struct RealFixture {
    T input;
    T numeric;
    FORMAT format;
    NUINT precision;
    NUINT capacity;
    BYTE roundtrip_digits;
    UTF8_CODE_UNIT text[TEXT_CAPACITY];
    UTF8_CODE_UNIT encoded[TEXT_CAPACITY];
    unsigned char status;
    RESULT (*parse)(UTF8, T*);
    RESULT (*write)(T, FORMAT, NUINT, UTF8W, NUINT);
};

template<typename T>
struct native_real_parse_callbacks {
    static unsigned long native_real_parse(void* state) {
        RealFixture<T>* f = (RealFixture<T>*) state;
        const char* input = (const char*) f->text;
        char* end = 0;
        errno = 0;
        double parsed = std::strtod(input, &end);
        if (end == input || *end != 0) f->status = NATIVE_MALFORMED;
        else if (parsed > (double) std::numeric_limits<T>::max() || parsed < -(double) std::numeric_limits<T>::max()) f->status = NATIVE_RANGE;
        else {
            T value = (T) parsed;
            if (value == (T) 0 && (parsed != 0 || errno == ERANGE)) f->status = NATIVE_RANGE;
            else {
                f->numeric = value;
                f->status = NATIVE_OK;
            }
        }
        return number_digest(f->numeric, f->status);
    }

    static unsigned long catalyst_real_parse(void* state) {
        RealFixture<T>* f = (RealFixture<T>*) state;
        f->status = f->parse(f->text, &f->numeric).status;
        return number_digest(f->numeric, f->status);
    }
};

static void normalize_exponent(char* text) {
    char* p = text;
    while (*p != 0 && *p != 0x65 && *p != 0x45) ++p;
    if (*p == 0) return;
    char* output = ++p;
    if (*p == 0x2D) *output++ = *p++;
    else if (*p == 0x2B) ++p;
    while (*p == 0x30 && p[1] != 0) ++p;
    while (*p != 0) *output++ = *p++;
    *output = 0;
}

template<typename T>
struct native_real_write_callbacks {
    static unsigned long native_real_write(void* state) {
        RealFixture<T>* f = (RealFixture<T>*) state;
        char temporary[TEXT_CAPACITY];
        int count = -1;
        if ((f->format & FORMAT_NOTATION_MASK) == FORMAT_FIXED) {
            count = std::sprintf(temporary, "%.*f", (int) f->precision, (double) f->input);
        } else if ((f->format & FORMAT_NOTATION_MASK) == FORMAT_SCIENTIFIC) {
            count = std::sprintf(temporary, "%.*e", (int) f->precision, (double) f->input);
        } else {
            // Find the first C significant-digit representation that round-trips.
            for (unsigned char digits = 1; digits <= f->roundtrip_digits; ++digits) {
                count = std::sprintf(temporary, "%.*g", (int) digits, (double) f->input);
                if (count < 0 || (T) std::strtod(temporary, 0) == f->input) break;
            }
        }
        if (count < 0) f->status = NATIVE_RANGE;
        else {
            normalize_exponent(temporary);
            size_t length = 0;
            while (temporary[length] != 0) ++length;
            if (length >= f->capacity) f->status = NATIVE_CAPACITY;
            else {
                copy_text(f->encoded, (const unsigned char*) temporary);
                f->status = NATIVE_OK;
            }
        }
        return text_digest(f->encoded, f->capacity, f->status);
    }

    static unsigned long catalyst_real_write(void* state) {
        RealFixture<T>* f = (RealFixture<T>*) state;
        f->status = f->write(f->input, f->format, f->precision, f->encoded, f->capacity).status;
        return text_digest(f->encoded, f->capacity, f->status);
    }
};

template<typename T>
static BOOL matches(const RealFixture<T>* a, const RealFixture<T>* b) {
    return a->status == b->status && a->numeric == b->numeric && equal_bytes(a->encoded, b->encoded, TEXT_CAPACITY) ? TRUE : FALSE;
}
#endif

// ------------------------------------------------------------
// Native binary reference: nibble arithmetic and 24-bit groups.
// ------------------------------------------------------------
struct BinaryFixture {
    BOOL base64;
    NUINT length;
    NUINT capacity;
    NUINT produced;
    BYTE bytes[BINARY_CAPACITY];
    BYTE decoded[BINARY_CAPACITY];
    UTF8_CODE_UNIT text[BINARY_TEXT_CAPACITY];
    UTF8_CODE_UNIT encoded[BINARY_TEXT_CAPACITY];
    unsigned char status;
};

static unsigned char native_b64_unit(unsigned long value) {
    if (value < 26) return (unsigned char) (0x41 + value);
    if (value < 52) return (unsigned char) (0x61 + value - 26);
    if (value < 62) return (unsigned char) (0x30 + value - 52);
    return value == 62 ? 0x2B : 0x2F;
}

static unsigned char native_b64_digit(unsigned char unit) {
    if (unit >= 0x41 && unit <= 0x5A) return (unsigned char) (unit - 0x41);
    if (unit >= 0x61 && unit <= 0x7A) return (unsigned char) (unit - 0x61 + 26);
    if (unit >= 0x30 && unit <= 0x39) return (unsigned char) (unit - 0x30 + 52);
    if (unit == 0x2B) return 62;
    if (unit == 0x2F) return 63;
    return 0xFF;
}

static unsigned char native_binary_encode(BinaryFixture* f) {
    size_t length = f->length;
    size_t required = f->base64 ? ((length + 2) / 3) * 4 : length * 2;
    if (required >= f->capacity) return NATIVE_CAPACITY;
    unsigned char* output = f->encoded;
    if (!f->base64) {
        for (size_t i = 0; i < length; ++i) {
            *output++ = native_unit((unsigned char) (f->bytes[i] / 16), 1);
            *output++ = native_unit((unsigned char) (f->bytes[i] % 16), 1);
        }
    } else {
        for (size_t i = 0; i < length; i += 3) {
            size_t remaining = length - i;
            unsigned long value = (unsigned long) f->bytes[i] << 16;
            if (remaining > 1) value |= (unsigned long) f->bytes[i + 1] << 8;
            if (remaining > 2) value |= f->bytes[i + 2];
            *output++ = native_b64_unit((value >> 18) & 63UL);
            *output++ = native_b64_unit((value >> 12) & 63UL);
            *output++ = remaining > 1 ? native_b64_unit((value >> 6) & 63UL) : 0x3D;
            *output++ = remaining > 2 ? native_b64_unit(value & 63UL) : 0x3D;
        }
    }
    *output = 0;
    return NATIVE_OK;
}

static unsigned char native_binary_decode(BinaryFixture* f) {
    const unsigned char* input = f->text;
    unsigned char temporary[BINARY_CAPACITY];
    size_t count = 0;
    while (*input != 0) {
        if (!f->base64) {
            unsigned char high = native_digit(*input++);
            unsigned char low = native_digit(*input);
            if (high >= 16 || low >= 16) return NATIVE_MALFORMED;
            ++input;
            if (count == f->capacity) return NATIVE_CAPACITY;
            temporary[count++] = (unsigned char) (high * 16 + low);
        } else {
            unsigned char digits[4];
            for (unsigned char i = 0; i < 4; ++i) {
                if (*input == 0) return NATIVE_MALFORMED;
                digits[i] = *input == 0x3D ? (unsigned char) 64 : native_b64_digit(*input);
                ++input;
                if (digits[i] > 64) return NATIVE_MALFORMED;
            }
            if (digits[0] >= 64 || digits[1] >= 64 || (digits[2] == 64 && digits[3] != 64)) return NATIVE_MALFORMED;
            size_t amount = digits[2] == 64 ? 1 : digits[3] == 64 ? 2 : 3;
            if (amount != 3 && *input != 0) return NATIVE_MALFORMED;
            if ((amount == 1 && (digits[1] & 15) != 0) || (amount == 2 && (digits[2] & 3) != 0)) return NATIVE_MALFORMED;
            if (amount > (size_t) f->capacity - count) return NATIVE_CAPACITY;
            unsigned long value = ((unsigned long) digits[0] << 18) | ((unsigned long) digits[1] << 12);
            if (amount > 1) value |= (unsigned long) digits[2] << 6;
            if (amount > 2) value |= digits[3];
            temporary[count++] = (unsigned char) (value >> 16);
            if (amount > 1) temporary[count++] = (unsigned char) (value >> 8);
            if (amount > 2) temporary[count++] = (unsigned char) value;
        }
    }
    for (size_t i = 0; i < count; ++i) f->decoded[i] = temporary[i];
    f->produced = (NUINT) count;
    return NATIVE_OK;
}

static unsigned long native_binary_write(void* state) {
    BinaryFixture* f = (BinaryFixture*) state;
    f->status = native_binary_encode(f);
    return text_digest(f->encoded, f->capacity, f->status);
}

static unsigned long catalyst_binary_write(void* state) {
    BinaryFixture* f = (BinaryFixture*) state;
    f->status = (f->base64 ? bytes_to_base64(f->bytes, f->length, f->encoded, f->capacity) : bytes_to_hex(f->bytes, f->length, f->encoded, f->capacity)).status;
    return text_digest(f->encoded, f->capacity, f->status);
}

static unsigned long native_binary_read(void* state) {
    BinaryFixture* f = (BinaryFixture*) state;
    f->status = native_binary_decode(f);
    return (unsigned long) f->status + f->produced + f->decoded[0];
}

static unsigned long catalyst_binary_read(void* state) {
    BinaryFixture* f = (BinaryFixture*) state;
    f->status = (f->base64 ? base64_to_bytes(f->text, f->decoded, f->capacity, &f->produced) : hex_to_bytes(f->text, f->decoded, f->capacity, &f->produced)).status;
    return (unsigned long) f->status + f->produced + f->decoded[0];
}

static BOOL matches(const BinaryFixture* a, const BinaryFixture* b) {
    return a->status == b->status && a->produced == b->produced && equal_bytes(a->decoded, b->decoded, BINARY_CAPACITY) && equal_bytes(a->encoded, b->encoded, BINARY_TEXT_CAPACITY) ? TRUE : FALSE;
}

// ------------------------------------------------------------
// Paired, adaptive timing. Use native clock/counter types only here.
// ------------------------------------------------------------
#if defined(CLOCKS_PER_SEC)
typedef unsigned long (*Step)(void*);

struct Summary {
    unsigned long faster;
    unsigned long comparable;
    unsigned long slower;
    unsigned long review;
    unsigned long short_samples;
    unsigned long unavailable;
    unsigned long failed;
};

static volatile unsigned long perf_sink = 0;

static BOOL measure(Step step, void* state, unsigned long calls, double* ticks) {
    Step volatile dispatch = step;
    unsigned long sum = 0;
    std::clock_t start = std::clock();
    if (start == (std::clock_t) -1) return FALSE;
    for (unsigned long i = 0; i < calls; ++i) sum = sum * 33UL + dispatch(state);
    std::clock_t end = std::clock();
    perf_sink = sum;
    if (end == (std::clock_t) -1 || end < start) return FALSE;
    *ticks = (double) end - (double) start;
    return TRUE;
}

static BOOL calibrate(Step step, void* state, unsigned long* calls, double target) {
    const unsigned long maximum = 67108864UL;
    *calls = 1;
    for (;;) {
        double ticks = 0;
        if (!measure(step, state, *calls, &ticks)) return FALSE;
        if (ticks >= target * 2.0 || *calls == maximum) return TRUE;
        *calls *= 2;
    }
}

static double median(double a, double b, double c) {
    if (a > b) { double t = a; a = b; b = t; }
    if (b > c) { double t = b; b = c; c = t; }
    return a > b ? a : b;
}

template<typename Fixture>
static void benchmark(const char* method, const char* variant, Step native, Step catalyst_step, const Fixture* initial, unsigned char expected, Summary* summary) {
    Fixture native_state = *initial;
    Fixture catalyst_state = *initial;
    native(&native_state);
    catalyst_step(&catalyst_state);
    if (native_state.status != expected || !matches(&native_state, &catalyst_state)) {
        std::printf("  %-24s %-14s FAIL: native status %02X, Catalyst status %02X, output mismatch or unexpected result\n", method, variant, (unsigned int) native_state.status, (unsigned int) catalyst_state.status);
        ++summary->failed;
        return;
    }
    double target = (double) CLOCKS_PER_SEC / 100.0;
    if (target < 1.0) target = 1.0;
    unsigned long native_calls, catalyst_calls;
    if (!calibrate(native, &native_state, &native_calls, target) || !calibrate(catalyst_step, &catalyst_state, &catalyst_calls, target)) {
        std::printf("  %-24s %-14s Unavailable\n", method, variant);
        ++summary->unavailable;
        return;
    }
    double n[3], c[3];
    for (BYTE i = 0; i < 3; ++i) {
        BOOL ok;
        if (i % 2 == 0) ok = measure(native, &native_state, native_calls, n + i) && measure(catalyst_step, &catalyst_state, catalyst_calls, c + i) ? TRUE : FALSE;
        else ok = measure(catalyst_step, &catalyst_state, catalyst_calls, c + i) && measure(native, &native_state, native_calls, n + i) ? TRUE : FALSE;
        if (!ok) {
            std::printf("  %-24s %-14s Unavailable\n", method, variant);
            ++summary->unavailable;
            return;
        }
        if (native_state.status != expected || !matches(&native_state, &catalyst_state)) {
            std::printf("  %-24s %-14s FAIL: timed output or status mismatch\n", method, variant);
            ++summary->failed;
            return;
        }
    }
    double nt = median(n[0], n[1], n[2]);
    double ct = median(c[0], c[1], c[2]);
    if (nt <= 0 || ct <= 0) {
        std::printf("  %-24s %-14s Unavailable (clock resolution)\n", method, variant);
        ++summary->unavailable;
        return;
    }
    double nn = (nt / (double) CLOCKS_PER_SEC) * 1000000000.0 / (double) native_calls;
    double cn = (ct / (double) CLOCKS_PER_SEC) * 1000000000.0 / (double) catalyst_calls;
    double delta = (cn / nn - 1.0) * 100.0;
    const char* assessment;
    if (nt < target || ct < target) {
        ++summary->short_samples;
        assessment = "Short sample";
    } else if (delta >= -5.0 && delta <= 5.0) {
        ++summary->comparable;
        assessment = "Comparable";
    } else if (delta < 0) {
        ++summary->faster;
        assessment = "Faster";
    } else {
        ++summary->slower;
        if (delta >= 20.0) {
            ++summary->review;
            assessment = "Review";
        } else assessment = "Slower";
    }
    std::printf("  %-24s %-14s %12.2f %12.2f %+10.1f%% %9lu %9lu  %s\n", method, variant, nn, cn, delta, native_calls, catalyst_calls, assessment);
    std::fflush(stdout);
}

template<typename T, typename U>
static void integer_workloads(const char* parse_name, const char* write_name, T minimum, T maximum, BOOL signed_value, RESULT (*parse)(UTF8, FORMAT, T*), RESULT (*write)(T, FORMAT, NUINT, UTF8W, NUINT), Summary* summary) {
    IntegerFixture<T, U> f;
    f.maximum = (U) maximum;
    f.negative_limit = signed_value ? (U) ((U) maximum + (U) 1) : (U) maximum;
    f.signed_value = signed_value;
    f.parse = parse;
    f.write = write;
    f.numeric = (T) 0;
    f.capacity = TEXT_CAPACITY;
    f.status = NATIVE_OK;
    reset_bytes(f.text, TEXT_CAPACITY);
    reset_bytes(f.encoded, TEXT_CAPACITY);
    const FORMAT formats[] = { FORMAT_DEFAULT, (FORMAT) (FORMAT_HEXADECIMAL | FORMAT_UPPERCASE | FORMAT_RADIX_PREFIX) };
    const char* variants[] = { "decimal max", "hex prefix" };
    for (BYTE i = 0; i < 2; ++i) {
        f.input = i == 0 || !signed_value ? maximum : minimum;
        f.format = formats[i];
        f.precision = i == 0 ? (NUINT) 0 : (NUINT) 4;
        reset_bytes(f.encoded, TEXT_CAPACITY);
        if (native_integer_write(&f) != NATIVE_OK) {
            ++summary->failed;
            return;
        }
        copy_text(f.text, f.encoded);
        reset_bytes(f.encoded, TEXT_CAPACITY);
        benchmark(parse_name, variants[i], &native_parse_step_callbacks<T, U>::native_parse_step, &native_parse_step_callbacks<T, U>::catalyst_parse_step, &f, NATIVE_OK, summary);
        benchmark(write_name, variants[i], &native_parse_step_callbacks<T, U>::native_write_step, &native_parse_step_callbacks<T, U>::catalyst_write_step, &f, NATIVE_OK, summary);
    }
    f.format = FORMAT_DEFAULT;
    f.text[0] = 0x31;
    f.text[1] = 0x78;
    f.text[2] = 0;
    benchmark(parse_name, "malformed", &native_parse_step_callbacks<T, U>::native_parse_step, &native_parse_step_callbacks<T, U>::catalyst_parse_step, &f, NATIVE_MALFORMED, summary);
    f.capacity = 1;
    benchmark(write_name, "capacity", &native_parse_step_callbacks<T, U>::native_write_step, &native_parse_step_callbacks<T, U>::catalyst_write_step, &f, NATIVE_CAPACITY, summary);
}

static void logical_workloads(Summary* summary) {
    LogicalFixture f;
    f.numeric = 0;
    f.input = 1;
    f.capacity = 6;
    f.status = NATIVE_OK;
    for (BYTE kind = 0; kind < 2; ++kind) {
        f.boolean = kind != 0 ? TRUE : FALSE;
        reset_bytes(f.text, 6);
        reset_bytes(f.encoded, 6);
        native_logical_write(&f);
        copy_text(f.text, f.encoded);
        reset_bytes(f.encoded, 6);
        benchmark(kind ? "utf8_to_bool" : "utf8_to_bit", "valid", native_logical_parse, catalyst_logical_parse, &f, NATIVE_OK, summary);
        benchmark(kind ? "bool_to_utf8" : "bit_to_utf8", "valid", native_logical_write, catalyst_logical_write, &f, NATIVE_OK, summary);
    }
}

#if CATALYST_SUPPORTS_SINGLE || (CATALYST_SUPPORTS_DOUBLE && TARGET_SIZEOF_VOID_P > 1)
template<typename T>
static void real_workloads(const char* parse_name, const char* write_name, BYTE digits, UTF8 difficult, RESULT (*parse)(UTF8, T*), RESULT (*write)(T, FORMAT, NUINT, UTF8W, NUINT), Summary* summary) {
    const UTF8_CODE_UNIT ordinary[] = { 0x39, 0x36, 0x2E, 0x32, 0x35, 0 };
    RealFixture<T> f;
    f.input = (T) 96.25;
    f.numeric = (T) 0;
    f.format = FORMAT_DEFAULT;
    f.precision = 0;
    f.capacity = TEXT_CAPACITY;
    f.roundtrip_digits = digits;
    f.status = NATIVE_OK;
    f.parse = parse;
    f.write = write;
    reset_bytes(f.text, TEXT_CAPACITY);
    reset_bytes(f.encoded, TEXT_CAPACITY);
    copy_text(f.text, ordinary);
    benchmark(parse_name, "ordinary", &native_real_parse_callbacks<T>::native_real_parse, &native_real_parse_callbacks<T>::catalyst_real_parse, &f, NATIVE_OK, summary);
    copy_text(f.text, difficult);
    benchmark(parse_name, "subnormal", &native_real_parse_callbacks<T>::native_real_parse, &native_real_parse_callbacks<T>::catalyst_real_parse, &f, NATIVE_OK, summary);
    f.input = (T) 0.1;
    benchmark(write_name, "shortest", &native_real_write_callbacks<T>::native_real_write, &native_real_write_callbacks<T>::catalyst_real_write, &f, NATIVE_OK, summary);
    f.input = (T) 96.25;
    f.format = (FORMAT) (FORMAT_FIXED | FORMAT_TRAILING_ZEROS);
    f.precision = 3;
    benchmark(write_name, "fixed 3", &native_real_write_callbacks<T>::native_real_write, &native_real_write_callbacks<T>::catalyst_real_write, &f, NATIVE_OK, summary);
    f.input = (T) 1250;
    f.format = (FORMAT) (FORMAT_SCIENTIFIC | FORMAT_TRAILING_ZEROS);
    f.precision = 2;
    benchmark(write_name, "scientific 2", &native_real_write_callbacks<T>::native_real_write, &native_real_write_callbacks<T>::catalyst_real_write, &f, NATIVE_OK, summary);
}
#endif

static void binary_workloads(Summary* summary) {
    BinaryFixture f;
    const NUINT sizes[] = { 0, 1, 2, 3, 15, 32 };
    const char* variants[] = { "empty", "1 byte", "2 bytes", "3 bytes", "15 bytes", "32 bytes" };
    f.status = NATIVE_OK;
    f.produced = 0;
    for (BYTE i = 0; i < BINARY_CAPACITY; ++i) f.bytes[i] = (BYTE) ((BYTE) (i << 3) ^ (BYTE) 0xA7);
    for (BYTE kind = 0; kind < 2; ++kind) {
        f.base64 = kind != 0 ? TRUE : FALSE;
        for (BYTE i = 0; i < (BYTE) (sizeof(sizes) / sizeof(sizes[0])); ++i) {
            f.length = sizes[i];
            f.capacity = BINARY_TEXT_CAPACITY;
            reset_bytes(f.text, BINARY_TEXT_CAPACITY);
            reset_bytes(f.encoded, BINARY_TEXT_CAPACITY);
            reset_bytes(f.decoded, BINARY_CAPACITY);
            if (native_binary_encode(&f) != NATIVE_OK) {
                ++summary->failed;
                continue;
            }
            copy_text(f.text, f.encoded);
            reset_bytes(f.encoded, BINARY_TEXT_CAPACITY);
            benchmark(kind ? "bytes_to_base64" : "bytes_to_hex", variants[i], native_binary_write, catalyst_binary_write, &f, NATIVE_OK, summary);
            f.capacity = f.length;
            benchmark(kind ? "base64_to_bytes" : "hex_to_bytes", variants[i], native_binary_read, catalyst_binary_read, &f, NATIVE_OK, summary);
        }
    }
}
#endif

int main() {
#if defined(CLOCKS_PER_SEC)
    if (CLOCKS_PER_SEC <= 0 || std::clock() == (std::clock_t) -1) {
        std::printf("CATCVLIB performance unavailable: no usable standard C clock.\n");
        return 2;
    }
    std::printf("CATCVLIB Performance (Release recommended)\n");
    std::printf("Native C reference is the baseline; real conversions use C strtod/sprintf.\n");
    std::printf("Fixtures and full output/status verification are untimed. Both paths include output storage, status consumption and indirect dispatch.\n");
    std::printf("Median of three paired samples; %lu clock ticks/second. Independent call counts calibrate to 20 ms for a 10 ms minimum sample.\n", (unsigned long) CLOCKS_PER_SEC);
    std::printf("Positive difference means Catalyst is slower. Review begins at +20%%; short samples are excluded from classification.\n\n");
    std::printf("  %-24s %-14s %12s %12s %11s %9s %9s  %s\n", "Method", "Case", "Native C ns", "Catalyst ns", "Difference", "C calls", "CAT calls", "Assessment");
    Summary summary = { 0, 0, 0, 0, 0, 0, 0 };
    logical_workloads(&summary);
    integer_workloads<NIBBLE, BYTE>("utf8_to_nibble", "nibble_to_utf8", CATALYST_NIBBLE_MIN, CATALYST_NIBBLE_MAX, FALSE, utf8_to_nibble, nibble_to_utf8, &summary);
    integer_workloads<BYTE, BYTE>("utf8_to_byte", "byte_to_utf8", CATALYST_BYTE_MIN, CATALYST_BYTE_MAX, FALSE, utf8_to_byte, byte_to_utf8, &summary);
    integer_workloads<SBYTE, BYTE>("utf8_to_sbyte", "sbyte_to_utf8", CATALYST_SBYTE_MIN, CATALYST_SBYTE_MAX, TRUE, utf8_to_sbyte, sbyte_to_utf8, &summary);
#if CATALYST_SUPPORTS_16BIT
    integer_workloads<SHORT, USHORT>("utf8_to_short", "short_to_utf8", CATALYST_SHORT_MIN, CATALYST_SHORT_MAX, TRUE, utf8_to_short, short_to_utf8, &summary);
    integer_workloads<USHORT, USHORT>("utf8_to_ushort", "ushort_to_utf8", CATALYST_USHORT_MIN, CATALYST_USHORT_MAX, FALSE, utf8_to_ushort, ushort_to_utf8, &summary);
#endif
#if CATALYST_SUPPORTS_32BIT
    integer_workloads<INT, UINT>("utf8_to_int", "int_to_utf8", CATALYST_INT_MIN, CATALYST_INT_MAX, TRUE, utf8_to_int, int_to_utf8, &summary);
    integer_workloads<UINT, UINT>("utf8_to_uint", "uint_to_utf8", CATALYST_UINT_MIN, CATALYST_UINT_MAX, FALSE, utf8_to_uint, uint_to_utf8, &summary);
#endif
#if CATALYST_SUPPORTS_64BIT
    integer_workloads<LONG, ULONG>("utf8_to_long", "long_to_utf8", CATALYST_LONG_MIN, CATALYST_LONG_MAX, TRUE, utf8_to_long, long_to_utf8, &summary);
    integer_workloads<ULONG, ULONG>("utf8_to_ulong", "ulong_to_utf8", CATALYST_ULONG_MIN, CATALYST_ULONG_MAX, FALSE, utf8_to_ulong, ulong_to_utf8, &summary);
#endif
    integer_workloads<NINT, NUINT>("utf8_to_nint", "nint_to_utf8", CATALYST_NINT_MIN, CATALYST_NINT_MAX, TRUE, utf8_to_nint, nint_to_utf8, &summary);
    integer_workloads<NUINT, NUINT>("utf8_to_nuint", "nuint_to_utf8", CATALYST_NUINT_MIN, CATALYST_NUINT_MAX, FALSE, utf8_to_nuint, nuint_to_utf8, &summary);
#if CATALYST_SUPPORTS_SINGLE || (CATALYST_SUPPORTS_DOUBLE && TARGET_SIZEOF_VOID_P > 1)
    // The native C baseline uses the execution encoding, unlike CATCVLIB.
    // Only compare native C decimal text directly on an ASCII-compatible host.
#if '0' == 0x30 && '9' == 0x39 && '.' == 0x2E && 'e' == 0x65 && '+' == 0x2B && '-' == 0x2D
#if CATALYST_SUPPORTS_SINGLE
    const UTF8_CODE_UNIT single_subnormal[] = { 0x31, 0x65, 0x2D, 0x34, 0x35, 0 };
    real_workloads<SINGLE>("utf8_to_single", "single_to_utf8", 9, single_subnormal, utf8_to_single, single_to_utf8, &summary);
#endif
#if CATALYST_SUPPORTS_DOUBLE && TARGET_SIZEOF_VOID_P > 1
    const UTF8_CODE_UNIT double_subnormal[] = { 0x35, 0x65, 0x2D, 0x33, 0x32, 0x34, 0 };
    real_workloads<DOUBLE>("utf8_to_double", "double_to_utf8", 17, double_subnormal, utf8_to_double, double_to_utf8, &summary);
#endif
#else
    std::printf("Real comparisons unavailable: native execution encoding is not ASCII-compatible.\n");
#endif
#endif
#if CATALYST_SUPPORTS_DOUBLE && TARGET_SIZEOF_VOID_P == 1
    std::printf("DOUBLE conversions unavailable: insufficient addressable workspace.\n");
#endif
    binary_workloads(&summary);
    std::printf("\nFaster: %lu; Comparable: %lu; Slower: %lu (%lu review); Short: %lu; Unavailable: %lu; Failed: %lu\n", summary.faster, summary.comparable, summary.slower, summary.review, summary.short_samples, summary.unavailable, summary.failed);
    if (summary.failed) return 1;
    if (summary.unavailable) return 2;
    std::printf("All CATCVLIB performance comparisons verified.\n");
    return 0;
#else
    std::printf("CATCVLIB performance unavailable: standard C clock not provided.\n");
    return 2;
#endif
}
