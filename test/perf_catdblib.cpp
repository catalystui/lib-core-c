#include <cstdio>
#include <ctime>

#include "catdblib.hpp"

using namespace catalyst;

#if CATALYST_SUPPORTS_32BIT && CATALYST_SUPPORTS_DOUBLE && defined(CLOCKS_PER_SEC)

enum { TRACE_CAPACITY = 32, SAMPLE_COUNT = 6, MAX_CHUNKS = 8 };
static const UINT ITERATIONS = 8388608;
static const DOUBLE TARGET_SAMPLE_SECONDS = (DOUBLE) 0.05;
static const DOUBLE MIN_SAMPLE_SECONDS = (DOUBLE) 0.025;

static STATUS_CODE append_baseline(TRACE* trace, CATALYST_RESULT frame) {
    // Match the ring mutations, returning only the single status byte the consumer uses.
    if (trace->count == trace->capacity) {
        trace->frames[trace->start] = frame;
        ++trace->start;
        if (trace->start == trace->capacity) {
            trace->start = 0;
        }
        if (trace->dropped < CATALYST_NUINT_MAX) {
            ++trace->dropped;
        }
        return STATUS_CODE_WARNING_PARTIAL;
    }
    trace->frames[trace->count] = frame;
    ++trace->count;
    return STATUS_CODE_SUCCESS;
}

static STATUS_CODE consume_status(STATUS_CODE status) {
    return status;
}

static STATUS_CODE consume_status(CATALYST_RESULT result) {
    return result.status;
}

typedef STATUS_CODE (*BASELINE_APPEND)(TRACE*, CATALYST_RESULT);
typedef CATALYST_RESULT (*REPORTED_APPEND)(TRACE*, CATALYST_RESULT);
static BASELINE_APPEND volatile baseline_append = append_baseline;
static REPORTED_APPEND volatile reported_append = catdb_trace_append;

struct SAMPLE {
    CATALYST_RESULT frames[TRACE_CAPACITY];
    TRACE trace;
    UINT status_sum;
    DOUBLE seconds;
};

template<typename APPEND>
static BOOL time_sample(SAMPLE* sample, APPEND append, BOOL evict) {
    const RESULT initial(STATUS_CODE_SUCCESS, 0x20, 0x30, 0x40);
    trace_init(&sample->trace, sample->frames, TRACE_CAPACITY);
    if (evict) {
        for (NUINT i = 0; i < TRACE_CAPACITY; ++i) {
            append(&sample->trace, initial);
        }
    }

    UINT status_sum = 0;
    const std::clock_t start = std::clock();
    for (UINT i = 0; i < ITERATIONS; ++i) {
        if (!evict && (i & (TRACE_CAPACITY - 1)) == 0) {
            trace_init(&sample->trace, sample->frames, TRACE_CAPACITY);
        }
        const RESULT frame(STATUS_CODE_ERROR_INVALID_ARGUMENT, (CONTEXT_CODE) i, 0x31, 0x01);
        status_sum += (UINT) consume_status(append(&sample->trace, frame));
    }
    const std::clock_t stop = std::clock();

    if (start == (std::clock_t) -1 || stop == (std::clock_t) -1 || stop <= start) return FALSE;
    sample->seconds = ((DOUBLE) stop - (DOUBLE) start) / (DOUBLE) CLOCKS_PER_SEC;
    sample->status_sum = status_sum;
    return TRUE;
}

static BOOL verify_sample(const SAMPLE* sample, BOOL evict) {
    const NUINT expected_dropped = evict ? (ITERATIONS > CATALYST_NUINT_MAX ? CATALYST_NUINT_MAX : (NUINT) ITERATIONS) : (NUINT) 0;
    const UINT expected_status = evict ? (UINT) STATUS_CODE_WARNING_PARTIAL : (UINT) STATUS_CODE_SUCCESS;
    if (sample->trace.count != TRACE_CAPACITY || sample->trace.dropped != expected_dropped || sample->status_sum != ITERATIONS * expected_status) return FALSE;

    for (NUINT i = 0; i < TRACE_CAPACITY; ++i) {
        const RESULT frame = trace_get(&sample->trace, i);
        const CONTEXT_CODE expected_context = (CONTEXT_CODE) (ITERATIONS - TRACE_CAPACITY + i);
        if (frame.status != STATUS_CODE_ERROR_INVALID_ARGUMENT || frame.context != expected_context || frame.operation != 0x31 || frame.detail != 0x01) return FALSE;
    }
    return TRUE;
}

template<typename APPEND>
static int measure_samples(const char* name, BOOL evict, NUINT chunks, APPEND append, DOUBLE* seconds) {
    SAMPLE sample;
    // Keep the timed kernel separate from calibration and sample collection.
    BOOL (*volatile time_chunk)(SAMPLE*, APPEND, BOOL) = time_sample<APPEND>;
    DOUBLE elapsed = 0;
    for (NUINT i = 0; i < chunks; ++i) {
        if (!time_chunk(&sample, append, evict)) {
            std::printf("%s: clock unavailable or below its resolution.\n", name);
            return 2;
        }
        if (!verify_sample(&sample, evict)) {
            std::printf("%s: verification failed.\n", name);
            return 1;
        }
        elapsed += sample.seconds;
    }
    *seconds = elapsed;
    return 0;
}

static int measure_pair(const char* name, BOOL evict, NUINT chunks, BOOL reported_first, DOUBLE* baseline_seconds, DOUBLE* reported_seconds) {
    int result;
    if (reported_first) {
        result = measure_samples(name, evict, chunks, reported_append, reported_seconds);
        if (result != 0) return result;
        return measure_samples(name, evict, chunks, baseline_append, baseline_seconds);
    }
    result = measure_samples(name, evict, chunks, baseline_append, baseline_seconds);
    if (result != 0) return result;
    return measure_samples(name, evict, chunks, reported_append, reported_seconds);
}

static DOUBLE sort_and_median(DOUBLE* values) {
    for (NUINT i = 1; i < SAMPLE_COUNT; ++i) {
        const DOUBLE value = values[i];
        NUINT j = i;
        while (j != 0 && value < values[j - 1]) {
            values[j] = values[j - 1];
            --j;
        }
        values[j] = value;
    }
    return (values[SAMPLE_COUNT / 2 - 1] + values[SAMPLE_COUNT / 2]) / (DOUBLE) 2;
}

static int benchmark(const char* name, BOOL evict) {
    NUINT chunks = 1;
    BOOL reported_first = FALSE;
    // These unscored pairs warm both paths and choose one shared iteration count.
    for (;;) {
        DOUBLE baseline;
        DOUBLE reported;
        const int result = measure_pair(name, evict, chunks, reported_first, &baseline, &reported);
        if (result != 0) return result;
        if (chunks == MAX_CHUNKS || (baseline >= TARGET_SAMPLE_SECONDS && reported >= TARGET_SAMPLE_SECONDS)) break;
        chunks = (NUINT) (chunks * 2);
        reported_first = reported_first ? FALSE : TRUE;
    }

    DOUBLE baseline_seconds[SAMPLE_COUNT];
    DOUBLE reported_seconds[SAMPLE_COUNT];
    DOUBLE overhead_percent[SAMPLE_COUNT];
    for (NUINT i = 0; i < SAMPLE_COUNT; ++i) {
        const int result = measure_pair(name, evict, chunks, reported_first, &baseline_seconds[i], &reported_seconds[i]);
        if (result != 0) return result;
        overhead_percent[i] = (reported_seconds[i] / baseline_seconds[i] - (DOUBLE) 1) * (DOUBLE) 100;
        reported_first = reported_first ? FALSE : TRUE;
    }

    const UINT iterations = (UINT) (ITERATIONS * (UINT) chunks);
    const DOUBLE baseline = sort_and_median(baseline_seconds);
    const DOUBLE reported = sort_and_median(reported_seconds);
    const DOUBLE overhead = sort_and_median(overhead_percent);
    const DOUBLE ns_baseline = baseline * (DOUBLE) 1000000000 / (DOUBLE) iterations;
    const DOUBLE ns_reported = reported * (DOUBLE) 1000000000 / (DOUBLE) iterations;
    const DOUBLE baseline_hz = (DOUBLE) iterations / baseline;
    const DOUBLE reported_hz = (DOUBLE) iterations / reported;
    std::printf("%s (%lu appends/sample): baseline %.3f ms, %.3f ns/op, %.0f op/s; Result %.3f ms, %.3f ns/op, %.0f op/s; median paired difference %+.1f%% (range %+.1f%% to %+.1f%%)", name, (unsigned long) iterations, baseline * (DOUBLE) 1000, ns_baseline, baseline_hz, reported * (DOUBLE) 1000, ns_reported, reported_hz, overhead, overhead_percent[0], overhead_percent[SAMPLE_COUNT - 1]);
    if (baseline_seconds[0] < MIN_SAMPLE_SECONDS || reported_seconds[0] < MIN_SAMPLE_SECONDS) {
        std::printf(" (short sample; no classification)\n");
        return 2;
    }
    std::printf("%s\n", overhead >= (DOUBLE) 20 ? " (review)" : overhead >= (DOUBLE) 10 ? " (above target)" : "");
    return 0;
}
#endif

int main() {
#if CATALYST_SUPPORTS_32BIT && CATALYST_SUPPORTS_DOUBLE && defined(CLOCKS_PER_SEC)
    std::printf("CATDBLIB performance: %u timed pairs per case after warm-up, alternating order, %lu clock ticks/s.\n", (unsigned int) SAMPLE_COUNT, (unsigned long) CLOCKS_PER_SEC);
    std::printf("Both paths use an indirect call, update the same ring storage, and consume the status; verification is untimed.\n");
    const int fill = benchmark("Append without eviction (includes one reset per ring)", FALSE);
    const int evict = benchmark("Append with eviction (steady state)", TRUE);
    if (fill == 1 || evict == 1) return 1;
    if (fill == 2 || evict == 2) return 2;
    return 0;
#else
    std::printf("CATDBLIB performance unavailable: requires a usable standard clock and 32-bit integer and double representations.\n");
    return 2;
#endif
}
