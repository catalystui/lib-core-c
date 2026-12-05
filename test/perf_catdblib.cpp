#include <cstdio>
#include <ctime>

#include "catdblib.hpp"

using namespace catalyst;

#if CATALYST_SUPPORTS_32BIT && CATALYST_SUPPORTS_DOUBLE && defined(CLOCKS_PER_SEC)

enum { TRACE_CAPACITY = 32, SAMPLE_COUNT = 3 };
static const UINT ITERATIONS = 8388608;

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

static DOUBLE median(DOUBLE first, DOUBLE second, DOUBLE third) {
    if (first > second) {
        const DOUBLE temp = first;
        first = second;
        second = temp;
    }
    if (third < first) return first;
    if (third < second) return third;
    return second;
}

static int benchmark(const char* name, BOOL evict) {
    DOUBLE baseline_seconds[SAMPLE_COUNT];
    DOUBLE reported_seconds[SAMPLE_COUNT];
    for (NUINT i = 0; i < SAMPLE_COUNT; ++i) {
        SAMPLE baseline;
        SAMPLE reported;
        BOOL baseline_timed;
        BOOL reported_timed;
        if ((i & 1) == 0) {
            baseline_timed = time_sample(&baseline, baseline_append, evict);
            reported_timed = time_sample(&reported, reported_append, evict);
        } else {
            reported_timed = time_sample(&reported, reported_append, evict);
            baseline_timed = time_sample(&baseline, baseline_append, evict);
        }
        if (!baseline_timed || !reported_timed) {
            std::printf("%s: clock unavailable or below its resolution.\n", name);
            return 2;
        }
        if (!verify_sample(&baseline, evict) || !verify_sample(&reported, evict)) {
            std::printf("%s: verification failed.\n", name);
            return 1;
        }
        baseline_seconds[i] = baseline.seconds;
        reported_seconds[i] = reported.seconds;
    }

    const DOUBLE baseline = median(baseline_seconds[0], baseline_seconds[1], baseline_seconds[2]);
    const DOUBLE reported = median(reported_seconds[0], reported_seconds[1], reported_seconds[2]);
    const DOUBLE ns_baseline = baseline * (DOUBLE) 1000000000 / (DOUBLE) ITERATIONS;
    const DOUBLE ns_reported = reported * (DOUBLE) 1000000000 / (DOUBLE) ITERATIONS;
    const DOUBLE overhead = ((reported - baseline) / baseline) * (DOUBLE) 100;
    const DOUBLE baseline_hz = (DOUBLE) ITERATIONS / baseline;
    const DOUBLE reported_hz = (DOUBLE) ITERATIONS / reported;
    std::printf("%s: baseline %.3f ms, %.3f ns/op, %.0f op/s; Result %.3f ms, %.3f ns/op, %.0f op/s; difference %+.1f%%", name, baseline * (DOUBLE) 1000, ns_baseline, baseline_hz, reported * (DOUBLE) 1000, ns_reported, reported_hz, overhead);
    if (baseline < (DOUBLE) 0.01 || reported < (DOUBLE) 0.01) {
        std::printf(" (short sample; no classification)\n");
        return 2;
    }
    std::printf("%s\n", overhead >= (DOUBLE) 20 ? " (review)" : overhead >= (DOUBLE) 10 ? " (above target)" : "");
    return 0;
}
#endif

int main() {
#if CATALYST_SUPPORTS_32BIT && CATALYST_SUPPORTS_DOUBLE && defined(CLOCKS_PER_SEC)
    std::printf("CATDBLIB performance: median of three samples, %lu appends per sample, %lu clock ticks/s.\n", (unsigned long) ITERATIONS, (unsigned long) CLOCKS_PER_SEC);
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
