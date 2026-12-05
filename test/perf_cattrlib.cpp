#include <cstdio>
#include <cstdlib>
#include "cattrlib.hpp"

#if TARGET_PLATFORM_WIN32
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #include <windows.h>
    #undef TRUE
    #undef FALSE
#elif TARGET_PLATFORM_LINUX || TARGET_PLATFORM_DARWIN
    #include <pthread.h>
    #if TARGET_PLATFORM_LINUX
        #include <semaphore.h>
    #endif
    #include <unistd.h>
    #include <time.h>
#endif

using namespace catalyst;

#if TARGET_PLATFORM_WIN32 || TARGET_PLATFORM_LINUX || TARGET_PLATFORM_DARWIN

typedef CATALYST_BOOL Flag;
typedef CATALYST_BYTE Octet;
typedef CATALYST_STATUS_CODE Status;
typedef void (*Entry)(POINTERW);

typedef void (*EventEntry)(POINTERW, POINTERW);

static void require(Flag condition, const char* message) {
    if (condition) return;
    std::printf("\nFAIL: %s\n", message);
    std::exit(1);
}

static void expect(Status actual, Status expected) {
    if (actual == expected) return;
    std::printf("\nFAIL: expected status 0x%02X, got 0x%02X\n",
        (unsigned int) expected, (unsigned int) actual);
    std::exit(1);
}

// ------------------------------------------------------------
// Native-C baseline. Caller-owned native handles and a bounded
// FIFO ring; no Catalyst allocation or collection calls.
// Only zero and infinite timeouts are needed by these workloads.
// One submitting caller and one associated execution thread.
// ------------------------------------------------------------
    #if TARGET_PLATFORM_WIN32
typedef DWORD NativePid;
typedef DWORD NativeId;
struct NativeMonitor {
    SRWLOCK lock;
    CONDITION_VARIABLE changed;
};
    #else
typedef pid_t NativePid;
typedef pthread_t NativeId;
struct NativeMonitor {
    pthread_mutex_t lock;
    pthread_cond_t changed;
};
    #endif

static void monitor_init(NativeMonitor* m) {
    #if TARGET_PLATFORM_WIN32
    InitializeSRWLock(&m->lock);
    InitializeConditionVariable(&m->changed);
    #else
    require(pthread_mutex_init(&m->lock, 0) == 0, "native mutex init");
    require(pthread_cond_init(&m->changed, 0) == 0, "native condition init");
    #endif
}

static void monitor_free(NativeMonitor* m) {
    #if TARGET_PLATFORM_WIN32
    (void) m;
    #else
    require(pthread_cond_destroy(&m->changed) == 0, "native condition free");
    require(pthread_mutex_destroy(&m->lock) == 0, "native mutex free");
    #endif
}

static void monitor_lock(NativeMonitor* m) {
    #if TARGET_PLATFORM_WIN32
    AcquireSRWLockExclusive(&m->lock);
    #else
    require(pthread_mutex_lock(&m->lock) == 0, "native lock");
    #endif
}

static void monitor_unlock(NativeMonitor* m) {
    #if TARGET_PLATFORM_WIN32
    ReleaseSRWLockExclusive(&m->lock);
    #else
    require(pthread_mutex_unlock(&m->lock) == 0, "native unlock");
    #endif
}

static void monitor_notify(NativeMonitor* m) {
    #if TARGET_PLATFORM_WIN32
    WakeAllConditionVariable(&m->changed);
    #else
    require(pthread_cond_broadcast(&m->changed) == 0, "native notify");
    #endif
}

static void monitor_wait(NativeMonitor* m) {
    #if TARGET_PLATFORM_WIN32
    require(SleepConditionVariableSRW(&m->changed, &m->lock, INFINITE, 0) != 0, "native wait");
    #else
    require(pthread_cond_wait(&m->changed, &m->lock) == 0, "native wait");
    #endif
}

struct NativeProcess {
    NativePid id;
};

struct NativeThread {
    NativeId id;
    #if TARGET_PLATFORM_WIN32
    HANDLE handle;
    #endif
    #if TARGET_PLATFORM_WIN32
    SRWLOCK gate;
    #else
    pthread_mutex_t gate;
    #endif
    Entry entry;
    POINTERW arguments;
    Flag started;
    Flag captured;
};

static NativeId native_current_id() {
    #if TARGET_PLATFORM_WIN32
    return GetCurrentThreadId();
    #else
    return pthread_self();
    #endif
}

static Flag native_id_equals(NativeId first, NativeId second) {
    #if TARGET_PLATFORM_WIN32
    return first == second ? TRUE : FALSE;
    #else
    return pthread_equal(first, second) ? TRUE : FALSE;
    #endif
}

static Flag native_is_current(const NativeThread* thread) {
    if (!thread->started && !thread->captured) return FALSE;
    return native_id_equals(thread->id, native_current_id());
}

    #if TARGET_PLATFORM_WIN32
static DWORD WINAPI native_entry(LPVOID arguments) {
    #else
static void* native_entry(void* arguments) {
    #endif
    NativeThread* thread = (NativeThread*) arguments;
    #if TARGET_PLATFORM_WIN32
    AcquireSRWLockExclusive(&thread->gate);
    ReleaseSRWLockExclusive(&thread->gate);
    #else
    require(pthread_mutex_lock(&thread->gate) == 0, "native gate lock");
    require(pthread_mutex_unlock(&thread->gate) == 0, "native gate unlock");
    #endif
    thread->entry(thread->arguments);
    return 0;
}

static const NUINT native_max_capacity = (NUINT) 128;
static const Octet completion_pending = 0;
static const Octet completion_done = 1;
static const Octet completion_cancelled = 2;

struct NativeInvocation {
    Entry entry;
    POINTERW arguments;
    Octet* completion;
};

/* Priority fixture used by both independent selection algorithms.
 * All priority arguments are distinct and live through their batch. */
struct PriorityArgument {
    NUINT priority;
    NUINT* next;
};

static void verify_priority(POINTERW arguments) {
    PriorityArgument* argument = (PriorityArgument*) arguments;
    require(*argument->next != 0 && argument->priority == (NUINT) (*argument->next - (NUINT) 1),
        "priority selection order");
    --*argument->next;
}

struct NativeDispatcher {
    NativeThread* thread;
    NativeMonitor monitor;
    NativeInvocation entries[native_max_capacity];
    NUINT capacity;
    NUINT head;
    NUINT length;
    NUINT occupied;
    Flag closed;
    Flag priority;
};

// Native-C event baseline: a managed, ordered contiguous subscriber list.
// No Catalyst collection or allocation operations are used.
struct NativeSubscriber {
    EventEntry entry;
    POINTERW context;
};

struct NativeEvent {
    NativeSubscriber* subscribers;
    NUINT length;
    NUINT capacity;
};

// Benchmark adapters normalize outcomes for identical verification.
// Native lifecycle uses caller storage, not managed Catalyst handles.
struct Native {
    typedef NativeProcess Process;
    typedef NativeThread Thread;
    typedef NativeDispatcher Dispatcher;

    typedef NativeEvent Event;

    static void event_init(Event* event) {
        event->subscribers = 0;
        event->length = 0;
        event->capacity = 0;
    }
    static Status event_subscribe(Event* event, EventEntry entry, POINTERW context) {
        if (event->length == event->capacity) {
            NUINT maximum = (NUINT) (CATALYST_NUINT_MAX / sizeof(NativeSubscriber));
            NUINT capacity = event->capacity;
            if (capacity == maximum) return STATUS_CODE_ERROR_BUFFER_OVERFLOW;
            NUINT target = capacity == 0 ? (NUINT) 1 :
                (capacity > (NUINT) (maximum - capacity) ? maximum : (NUINT) (capacity + capacity));
            NativeSubscriber* resized = (NativeSubscriber*) std::realloc(event->subscribers,
                target * sizeof(NativeSubscriber));
            if (resized == 0) return STATUS_CODE_ERROR_ALLOCATION_FAILED;
            event->subscribers = resized;
            event->capacity = target;
        }
        NativeSubscriber* subscriber = &event->subscribers[event->length++];
        subscriber->entry = entry;
        subscriber->context = context;
        return STATUS_CODE_SUCCESS;
    }
    static Flag event_unsubscribe(Event* event, EventEntry entry, POINTERW context) {
        for (NUINT i = event->length; i != 0;) {
            --i;
            if (event->subscribers[i].entry == entry && event->subscribers[i].context == context) {
                --event->length;
                for (NUINT j = i; j < event->length; ++j)
                    event->subscribers[j] = event->subscribers[j + (NUINT) 1];
                return TRUE;
            }
        }
        return FALSE;
    }
    static void event_invoke(Event* event, POINTERW arguments) {
        for (NUINT i = 0; i < event->length; ++i)
            event->subscribers[i].entry(event->subscribers[i].context, arguments);
    }
    static Status event_free(Event* event) {
        if (event->subscribers == 0) return STATUS_CODE_SUCCESS_NOOP;
        std::free(event->subscribers);
        event_init(event);
        return STATUS_CODE_SUCCESS;
    }

    static Status process_current(Process* p) {
    #if TARGET_PLATFORM_WIN32
        p->id = GetCurrentProcessId();
    #else
        p->id = getpid();
    #endif
        return STATUS_CODE_SUCCESS;
    }
    static Flag process_equals(const Process* a, const Process* b) {
        // Read each identity on every iteration, even under Release IPO.
        const volatile NativePid* first = &a->id;
        const volatile NativePid* second = &b->id;
        return *first == *second ? TRUE : FALSE;
    }
    static Status process_free(Process*) { return STATUS_CODE_SUCCESS; }

    static Status thread_current(Thread* t, Process*) {
        t->id = native_current_id();
        t->started = FALSE;
        t->captured = TRUE;
        return STATUS_CODE_SUCCESS;
    }
    static Flag thread_equals(const Thread* a, const Thread* b) {
        const volatile NativeId* first = &a->id;
        const volatile NativeId* second = &b->id;
        return native_id_equals(*first, *second);
    }
    static Status thread_create(Thread* t, Process*, Entry entry, POINTERW args) {
        t->entry = entry;
        t->arguments = args;
        t->started = FALSE;
        t->captured = FALSE;
        return STATUS_CODE_SUCCESS;
    }
    static Status thread_start(Thread* t) {
        t->started = TRUE;
    #if TARGET_PLATFORM_WIN32
        InitializeSRWLock(&t->gate);
        AcquireSRWLockExclusive(&t->gate);
        t->handle = CreateThread(0, 0, native_entry, t, 0, &t->id);
        require(t->handle != 0, "native CreateThread");
        ReleaseSRWLockExclusive(&t->gate);
    #else
        require(pthread_mutex_init(&t->gate, 0) == 0, "native gate init");
        require(pthread_mutex_lock(&t->gate) == 0, "native gate lock");
        require(pthread_create(&t->id, 0, native_entry, t) == 0, "native pthread_create");
        require(pthread_mutex_unlock(&t->gate) == 0, "native gate unlock");
    #endif
        return STATUS_CODE_SUCCESS;
    }
    static Status thread_wait(Thread* t) {
    #if TARGET_PLATFORM_WIN32
        require(WaitForSingleObject(t->handle, INFINITE) == WAIT_OBJECT_0, "native join");
    #else
        require(pthread_join(t->id, 0) == 0, "native join");
    #endif
        return STATUS_CODE_SUCCESS;
    }
    static Status thread_free(Thread* t) {
        if (t->started) {
    #if TARGET_PLATFORM_WIN32
            require(CloseHandle(t->handle) != 0, "native close handle");
    #else
            require(pthread_mutex_destroy(&t->gate) == 0, "native gate free");
    #endif
        }
        t->started = FALSE;
        t->captured = FALSE;
        return STATUS_CODE_SUCCESS;
    }
    static Status dispatcher_create(Dispatcher* d, Thread* t, NUINT capacity, Flag priority = FALSE) {
        require(capacity != 0 && capacity <= native_max_capacity, "native capacity");
        monitor_init(&d->monitor);
        d->thread = t;
        d->capacity = capacity;
        d->head = 0;
        d->length = 0;
        d->occupied = 0;
        d->closed = FALSE;
        d->priority = priority;
        return STATUS_CODE_SUCCESS;
    }
    static Status dispatcher_submit(Dispatcher* d, Entry entry, POINTERW args, Flag wait, NUINT timeout) {
        monitor_lock(&d->monitor);
        if (d->closed) {
            monitor_unlock(&d->monitor);
            return STATUS_CODE_ERROR_INVALID_STATE;
        }
        if (native_is_current(d->thread)) {
            monitor_unlock(&d->monitor);
            entry(args);
            return STATUS_CODE_SUCCESS;
        }
        while (d->occupied == d->capacity && !d->closed) {
            if (timeout == 0) {
                monitor_unlock(&d->monitor);
                return STATUS_CODE_ERROR_TIMEOUT;
            }
            monitor_wait(&d->monitor);
        }
        if (d->closed) {
            monitor_unlock(&d->monitor);
            return STATUS_CODE_ERROR_INTERRUPTED;
        }
        Octet completion = completion_pending;
        NUINT index = (NUINT) ((d->head + d->length) % d->capacity);
        d->entries[index].entry = entry;
        d->entries[index].arguments = args;
        d->entries[index].completion = wait ? &completion : 0;
        Flag was_empty = d->length == 0 ? TRUE : FALSE;
        ++d->length;
        ++d->occupied;
        if (was_empty) monitor_notify(&d->monitor);
        if (!wait) {
            monitor_unlock(&d->monitor);
            return STATUS_CODE_SUCCESS;
        }
        // A zero-timeout synchronous submission cannot begin while this
        // lock is held. Remove the tail and return without borrowing args.
        if (timeout == 0) {
            --d->length;
            Flag was_full = d->occupied == d->capacity ? TRUE : FALSE;
            --d->occupied;
            if (was_full) monitor_notify(&d->monitor);
            monitor_unlock(&d->monitor);
            return STATUS_CODE_ERROR_TIMEOUT;
        }
        while (completion == completion_pending) monitor_wait(&d->monitor);
        Flag was_full = d->occupied == d->capacity ? TRUE : FALSE;
        --d->occupied;
        if (was_full) monitor_notify(&d->monitor);
        monitor_unlock(&d->monitor);
        return completion == completion_done ? STATUS_CODE_SUCCESS : STATUS_CODE_ERROR_INTERRUPTED;
    }
    static NUINT dispatcher_count(Dispatcher* d) {
        monitor_lock(&d->monitor);
        NUINT count = d->length;
        monitor_unlock(&d->monitor);
        return count;
    }
    static Status dispatcher_wait(Dispatcher* d, NUINT timeout) {
        require(native_is_current(d->thread), "native wait on associated thread");
        monitor_lock(&d->monitor);
        while (d->length == 0 && !d->closed) {
            if (timeout == 0) {
                monitor_unlock(&d->monitor);
                return STATUS_CODE_ERROR_TIMEOUT;
            }
            monitor_wait(&d->monitor);
        }
        Status result = d->closed ? STATUS_CODE_ERROR_INTERRUPTED : STATUS_CODE_SUCCESS;
        monitor_unlock(&d->monitor);
        return result;
    }
    static Status dispatcher_poll(Dispatcher* d) {
        require(native_is_current(d->thread), "native poll on associated thread");
        monitor_lock(&d->monitor);
        if (d->closed || d->length == 0) {
            Status result = d->closed ? STATUS_CODE_ERROR_INTERRUPTED : STATUS_CODE_SUCCESS_NOOP;
            monitor_unlock(&d->monitor);
            return result;
        }
        NativeInvocation work;
        if (d->priority) {
            // Independent contiguous priority scan with unordered removal.
            NUINT selected = 0;
            for (NUINT i = 1; i < d->length; ++i) {
                if (((const PriorityArgument*) d->entries[i].arguments)->priority >
                    ((const PriorityArgument*) d->entries[selected].arguments)->priority) selected = i;
            }
            work = d->entries[selected];
            --d->length;
            if (selected != d->length) d->entries[selected] = d->entries[d->length];
        } else {
            work = d->entries[d->head];
            d->head = (NUINT) ((d->head + (NUINT) 1) % d->capacity);
            --d->length;
        }
        monitor_unlock(&d->monitor);
        work.entry(work.arguments);
        monitor_lock(&d->monitor);
        Flag notify = work.completion != 0 ? TRUE : FALSE;
        if (work.completion != 0) *work.completion = completion_done;
        else {
            notify = d->occupied == d->capacity ? TRUE : FALSE;
            --d->occupied;
        }
        if (notify) monitor_notify(&d->monitor);
        monitor_unlock(&d->monitor);
        return STATUS_CODE_SUCCESS;
    }
    static Status dispatcher_close(Dispatcher* d) {
        monitor_lock(&d->monitor);
        if (d->closed) {
            monitor_unlock(&d->monitor);
            return STATUS_CODE_SUCCESS_NOOP;
        }
        d->closed = TRUE;
        while (d->length != 0) {
            NativeInvocation* work = &d->entries[d->head];
            if (work->completion != 0) *work->completion = completion_cancelled;
            else --d->occupied;
            d->head = (NUINT) ((d->head + (NUINT) 1) % d->capacity);
            --d->length;
        }
        monitor_notify(&d->monitor);
        monitor_unlock(&d->monitor);
        return STATUS_CODE_SUCCESS;
    }
    static Status dispatcher_free(Dispatcher* d) {
        require(d->closed && d->occupied == 0, "native dispatcher quiescence");
        monitor_free(&d->monitor);
        return STATUS_CODE_SUCCESS;
    }
};

static POINTER select_priority(const SET* work) {
    POINTERW selected = 0;
    NUINT priority = 0;
    for (NUINT i = 0; i < work->cardinality; ++i) {
        POINTERW candidate;
        catmm_copy(&candidate, (const BYTE*) work->data + (NUINT) (i * work->size), (NUINT) sizeof(candidate));
        POINTERX operation;
        POINTERW arguments;
        dispatcher_inspect(candidate, &operation, &arguments);
        require(operation == (POINTERX) verify_priority, "priority executable");
        NUINT value = ((const PriorityArgument*) arguments)->priority;
        if (selected == 0 || value > priority) {
            selected = candidate;
            priority = value;
        }
    }
    return selected;
}

// The comparison uses only exported Catalyst functionality.
struct Catalyst {
    typedef PROCESS Process;
    typedef THREAD Thread;
    typedef DISPATCHER Dispatcher;
    typedef EVENT Event;
    static void event_init(Event* event) { catalyst::event_init(event); }
    static Status event_subscribe(Event* event, EventEntry entry, POINTERW context) {
        return catalyst::event_subscribe(event, (POINTERX) entry, context).status;
    }
    static Flag event_unsubscribe(Event* event, EventEntry entry, POINTERW context) {
        return catalyst::event_unsubscribe(event, (POINTERX) entry, context);
    }
    static void event_invoke(Event* event, POINTERW arguments) { catalyst::event_invoke(event, arguments); }
    static Status event_free(Event* event) { return catalyst::event_free(event).status; }
    static Status process_current(Process* p) { return catalyst::process_current(p).status; }
    static Flag process_equals(const Process* a, const Process* b) { return catalyst::process_equals(a, b); }
    static Status process_free(Process* p) { return catalyst::process_free(p).status; }
    static Status thread_current(Thread* t, Process* p) { return catalyst::thread_current(t, p).status; }
    static Flag thread_equals(const Thread* a, const Thread* b) { return catalyst::thread_equals(a, b); }
    static Status thread_create(Thread* t, Process* p, Entry e, POINTERW a) { return catalyst::thread_create(t, p, (POINTERX) e, a).status; }
    static Status thread_start(Thread* t) { return catalyst::thread_start(t).status; }
    static Status thread_wait(Thread* t) { return catalyst::thread_wait(t).status; }
    static Status thread_free(Thread* t) { return catalyst::thread_free(t).status; }
    static Status dispatcher_create(Dispatcher* d, Thread* t, NUINT c, Flag priority = FALSE) { return catalyst::dispatcher_create(d, t, priority ? select_priority : 0, c).status; }
    static Status dispatcher_submit(Dispatcher* d, Entry e, POINTERW a, Flag w, NUINT timeout) {
        return catalyst::dispatcher_submit(d, (POINTERX) e, a, w, timeout).status;
    }
    static NUINT dispatcher_count(Dispatcher* d) { return catalyst::dispatcher_count(d); }
    static Status dispatcher_wait(Dispatcher* d, NUINT timeout) { return catalyst::dispatcher_wait(d, timeout).status; }
    static Status dispatcher_poll(Dispatcher* d) { return catalyst::dispatcher_poll(d).status; }
    static Status dispatcher_close(Dispatcher* d) { return catalyst::dispatcher_close(d).status; }
    static Status dispatcher_free(Dispatcher* d) { return catalyst::dispatcher_free(d).status; }
};

// ------------------------------------------------------------
// Common fixtures. Native clocks and floating-point formatting
// are measurement-only, not part of either implementation.
// ------------------------------------------------------------
static double now_seconds() {
    #if TARGET_PLATFORM_WIN32
    LARGE_INTEGER frequency, now;
    require(QueryPerformanceFrequency(&frequency) != 0 && frequency.QuadPart > 0, "performance frequency");
    require(QueryPerformanceCounter(&now) != 0, "performance counter");
    return (double) now.QuadPart / (double) frequency.QuadPart;
    #else
    timespec now;
    require(clock_gettime(CLOCK_MONOTONIC, &now) == 0, "monotonic clock");
    return (double) now.tv_sec + (double) now.tv_nsec / 1000000000.0;
    #endif
}

// Exact callback counts, represented as bytes so the callback requires no
// optional-width Catalyst integer type. Three bytes cover all sample limits.
struct CallbackCount {
    volatile Octet bytes[3];
};

static void increment(POINTERW args) {
    CallbackCount* count = (CallbackCount*) args;
    for (Octet i = 0; i < (Octet) 3; ++i) {
        count->bytes[i] = (Octet) (count->bytes[i] + (Octet) 1);
        if (count->bytes[i] != 0) return;
    }
}

static Flag count_matches(const CallbackCount* count, unsigned long expected) {
    for (Octet i = 0; i < (Octet) 3; ++i) {
        if (count->bytes[i] != (Octet) (expected % 256UL)) return FALSE;
        expected /= 256UL;
    }
    return expected == 0 ? TRUE : FALSE;
}

static void event_increment(POINTERW context, POINTERW arguments) {
    increment(context);
    increment(arguments);
}

template<class API> struct Worker {
    typename API::Dispatcher* dispatcher;
    Status outcome;
};

// Open Watcom cannot reliably take the address of a free function template specialization.
// Static members of class templates preserve the same typed callback dispatch.
template<class API>
struct worker_entry_callbacks {
    static void worker_entry(POINTERW args) {
        Worker<API>* worker = (Worker<API>*) args;
        for (;;) {
            worker->outcome = API::dispatcher_wait(worker->dispatcher, CATALYST_NUINT_MAX);
            if (worker->outcome != STATUS_CODE_SUCCESS) return;
            worker->outcome = API::dispatcher_poll(worker->dispatcher);
            if (worker->outcome != STATUS_CODE_SUCCESS && worker->outcome != STATUS_CODE_SUCCESS_NOOP) return;
        }
    }
};

template<class API> struct Producer {
    typename API::Dispatcher* dispatcher;
    unsigned long calls;
    CallbackCount count;
};

template<class API>
struct producer_entry_callbacks {
    static void producer_entry(POINTERW arguments) {
        Producer<API>* producer = (Producer<API>*) arguments;
        for (unsigned long i = 0; i < producer->calls; ++i) {
            expect(API::dispatcher_submit(producer->dispatcher, increment, &producer->count,
                i + 1 == producer->calls || (i & 1UL) != 0 ? TRUE : FALSE, CATALYST_NUINT_MAX), STATUS_CODE_SUCCESS);
        }
    }
};

/* Shared benchmark-only handoff: fill the entire priority batch before
 * allowing selection, and wait for its drain before reusing arguments. */
template<class API> struct PriorityWorker {
    typename API::Dispatcher* dispatcher;
    NativeMonitor gate;
    NUINT capacity;
    unsigned long calls;
    Flag ready;
};

template<class API>
struct priority_worker_entry_callbacks {
    static void priority_worker_entry(POINTERW args) {
        PriorityWorker<API>* worker = (PriorityWorker<API>*) args;
        for (unsigned long i = 0; i < worker->calls; ++i) {
            monitor_lock(&worker->gate);
            while (!worker->ready) monitor_wait(&worker->gate);
            monitor_unlock(&worker->gate);
            for (NUINT j = 0; j < worker->capacity; ++j)
                expect(API::dispatcher_poll(worker->dispatcher), STATUS_CODE_SUCCESS);
            monitor_lock(&worker->gate);
            worker->ready = FALSE;
            monitor_notify(&worker->gate);
            monitor_unlock(&worker->gate);
        }
    }
};

enum Kind {
    EVENT_LIFECYCLE, EVENT_GROW, EVENT_REUSE, EVENT_REMOVE_FIRST, EVENT_MISS, EVENT_INVOKE,
    PROCESS_CAPTURE, PROCESS_EQUAL, THREAD_CAPTURE, THREAD_EQUAL, THREAD_LIFECYCLE,
    DISPATCHER_LIFECYCLE, COUNT_EMPTY, WAIT_EMPTY, POLL_EMPTY, INLINE_SUBMIT, INLINE_AWAIT,
    PENDING_TIMEOUT, FULL_ADMISSION, SYNC_ROUNDTRIP, BATCH_FIFO, DIRECT_BATCH, PRIORITY_BATCH, CONTENTION, CLOSE_JOIN,
    MUTEX_CYCLE, SEMAPHORE_CYCLE, MONITOR_POLL
};

struct Benchmark {
    const char* name;
    Kind kind;
    NUINT capacity;
    NUINT operations;
    unsigned long limit;
};

static const Benchmark benchmarks[] = {
    { "event init/free (empty)", EVENT_LIFECYCLE, 0, 1, 1048576UL },
    { "event init/subscribe/free (1)", EVENT_GROW, 1, 1, 1048576UL },
    { "event init/subscribe/free (8)", EVENT_GROW, 8, 1, 262144UL },
    { "event init/subscribe/free (32)", EVENT_GROW, 32, 1, 65536UL },
    { "event subscribe/unsubscribe (retained)", EVENT_REUSE, 1, 1, 1048576UL },
    { "event remove first/reappend (32)", EVENT_REMOVE_FIRST, 32, 1, 262144UL },
    { "event unsubscribe (absent, 32)", EVENT_MISS, 32, 1, 262144UL },
    { "event invoke (empty)", EVENT_INVOKE, 0, 1, 1048576UL },
    { "event invoke (1)", EVENT_INVOKE, 1, 1, 1048576UL },
    { "event invoke (8)", EVENT_INVOKE, 8, 1, 262144UL },
    { "event invoke (32)", EVENT_INVOKE, 32, 1, 262144UL },
    { "process current / free", PROCESS_CAPTURE, 1, 1, 8388608UL },
    { "process equals", PROCESS_EQUAL, 1, 1, 8388608UL },
    { "thread current / free", THREAD_CAPTURE, 1, 1, 8388608UL },
    { "thread equals", THREAD_EQUAL, 1, 1, 8388608UL },
    { "thread create/start/wait/free", THREAD_LIFECYCLE, 1, 1, 1024UL },
    { "dispatcher create/close/free (1)", DISPATCHER_LIFECYCLE, 1, 1, 1048576UL },
    { "dispatcher create/close/free (32)", DISPATCHER_LIFECYCLE, 32, 1, 1048576UL },
    { "dispatcher create/close/free (128)", DISPATCHER_LIFECYCLE, 128, 1, 262144UL },
    { "dispatcher count (empty)", COUNT_EMPTY, 1, 1, 8388608UL },
    { "dispatcher wait (zero timeout)", WAIT_EMPTY, 1, 1, 8388608UL },
    { "dispatcher poll (empty)", POLL_EMPTY, 1, 1, 8388608UL },
    { "dispatcher submit (same thread)", INLINE_SUBMIT, 1, 1, 8388608UL },
    { "dispatcher awaited (same thread)", INLINE_AWAIT, 1, 1, 8388608UL },
    { "dispatcher submit (pending timeout)", PENDING_TIMEOUT, 1, 1, 1048576UL },
    { "dispatcher submit (full, zero wait)", FULL_ADMISSION, 1, 1, 1048576UL },
    { "dispatcher synchronous round trip", SYNC_ROUNDTRIP, 1, 1, 4096UL },
    { "dispatcher FIFO batch (8)", BATCH_FIFO, 8, 8, 4096UL },
    { "dispatcher FIFO batch (32)", BATCH_FIFO, 32, 32, 4096UL },
    { "dispatcher FIFO batch (128)", BATCH_FIFO, 128, 128, 1024UL },
    { "direct submission batch (8)", DIRECT_BATCH, 8, 8, 32768UL },
    { "direct submission batch (32)", DIRECT_BATCH, 32, 32, 8192UL },
    { "direct submission batch (128)", DIRECT_BATCH, 128, 128, 2048UL },
    { "priority batch (32)", PRIORITY_BATCH, 32, 32, 4096UL },
    { "priority batch (128)", PRIORITY_BATCH, 128, 128, 1024UL },
    { "4 producers / capacity 2", CONTENTION, 2, 4, 4096UL },
    { "4 producers / capacity 128", CONTENTION, 128, 4, 4096UL },
    { "dispatcher close / worker join", CLOSE_JOIN, 1, 1, 1024UL },
    { "mutex lock / update / unlock", MUTEX_CYCLE, 1, 1, 1048576UL },
    { "semaphore wait / update / post", SEMAPHORE_CYCLE, 1, 1, 1048576UL },
    { "monitor lock / predicate poll / unlock", MONITOR_POLL, 1, 1, 1048576UL }
};

// Both paths perform a protected update or predicate check and consume the
// returned statuses; the timings are API costs, not isolated Result overhead.
static Flag synchronization_ready(POINTERW arguments) {
    return *(const Flag*) arguments;
}

struct NativeSynchronization {
    typedef NativeMonitor Mutex;
    typedef NativeMonitor Monitor;
    #if TARGET_PLATFORM_WIN32
    typedef HANDLE Semaphore;
    #elif TARGET_PLATFORM_LINUX
    typedef sem_t Semaphore;
    #else
    struct Semaphore {
        NativeMonitor monitor;
        NUINT count;
    };
    #endif

    static void mutex_init(Mutex* mutex) { monitor_init(mutex); }
    static Status mutex_lock(Mutex* mutex) {
        monitor_lock(mutex);
        return STATUS_CODE_SUCCESS;
    }
    static Status mutex_unlock(Mutex* mutex) {
        monitor_unlock(mutex);
        return STATUS_CODE_SUCCESS;
    }
    static void mutex_free(Mutex* mutex) { monitor_free(mutex); }

    static void semaphore_init(Semaphore* semaphore) {
        #if TARGET_PLATFORM_WIN32
        *semaphore = CreateSemaphoreW(0, 1, 0x7FFFFFFF, 0);
        require(*semaphore != 0, "native semaphore init");
        #elif TARGET_PLATFORM_LINUX
        require(sem_init(semaphore, 0, 1) == 0, "native semaphore init");
        #else
        monitor_init(&semaphore->monitor);
        semaphore->count = 1;
        #endif
    }
    static Status semaphore_wait(Semaphore* semaphore) {
        #if TARGET_PLATFORM_WIN32
        return WaitForSingleObject(*semaphore, INFINITE) == WAIT_OBJECT_0 ? STATUS_CODE_SUCCESS : STATUS_CODE_ERROR_INVALID_STATE;
        #elif TARGET_PLATFORM_LINUX
        return sem_wait(semaphore) == 0 ? STATUS_CODE_SUCCESS : STATUS_CODE_ERROR_INVALID_STATE;
        #else
        monitor_lock(&semaphore->monitor);
        while (semaphore->count == 0) monitor_wait(&semaphore->monitor);
        --semaphore->count;
        monitor_unlock(&semaphore->monitor);
        return STATUS_CODE_SUCCESS;
        #endif
    }
    static Status semaphore_post(Semaphore* semaphore) {
        #if TARGET_PLATFORM_WIN32
        return ReleaseSemaphore(*semaphore, 1, 0) != 0 ? STATUS_CODE_SUCCESS : STATUS_CODE_ERROR_INVALID_STATE;
        #elif TARGET_PLATFORM_LINUX
        return sem_post(semaphore) == 0 ? STATUS_CODE_SUCCESS : STATUS_CODE_ERROR_INVALID_STATE;
        #else
        monitor_lock(&semaphore->monitor);
        const NUINT contract_limit = TARGET_SIZEOF_VOID_P < 4 ? (NUINT) CATALYST_NUINT_MAX : (NUINT) 0x7FFFFFFFUL;
        if (semaphore->count == contract_limit) {
            monitor_unlock(&semaphore->monitor);
            return STATUS_CODE_ERROR_BUFFER_OVERFLOW;
        }
        ++semaphore->count;
        if (semaphore->count == 1) monitor_notify(&semaphore->monitor);
        monitor_unlock(&semaphore->monitor);
        return STATUS_CODE_SUCCESS;
        #endif
    }
    static void semaphore_free(Semaphore* semaphore) {
        #if TARGET_PLATFORM_WIN32
        require(CloseHandle(*semaphore) != 0, "native semaphore free");
        #elif TARGET_PLATFORM_LINUX
        require(sem_destroy(semaphore) == 0, "native semaphore free");
        #else
        monitor_free(&semaphore->monitor);
        #endif
    }

    static void monitor_create(Monitor* monitor) { monitor_init(monitor); }
    static void monitor_acquire(Monitor* monitor) { monitor_lock(monitor); }
    static Status monitor_poll(Monitor*, Flag (*ready)(POINTERW), POINTERW arguments) {
        return ready(arguments) ? STATUS_CODE_SUCCESS : STATUS_CODE_ERROR_TIMEOUT;
    }
    static void monitor_release(Monitor* monitor) { monitor_unlock(monitor); }
    static void monitor_destroy(Monitor* monitor) { monitor_free(monitor); }
};

struct CatalystSynchronization {
    typedef MUTEX Mutex;
    typedef SEMAPHORE Semaphore;
    typedef MONITOR Monitor;

    static void mutex_init(Mutex* mutex) { expect(cattr_mutex_create(mutex).status, STATUS_CODE_SUCCESS); }
    static Status mutex_lock(Mutex* mutex) { return cattr_mutex_lock(mutex).status; }
    static Status mutex_unlock(Mutex* mutex) { return cattr_mutex_unlock(mutex).status; }
    static void mutex_free(Mutex* mutex) { expect(cattr_mutex_free(mutex).status, STATUS_CODE_SUCCESS); }
    static void semaphore_init(Semaphore* semaphore) { expect(cattr_semaphore_create(semaphore, 1).status, STATUS_CODE_SUCCESS); }
    static Status semaphore_wait(Semaphore* semaphore) { return cattr_semaphore_wait(semaphore).status; }
    static Status semaphore_post(Semaphore* semaphore) { return cattr_semaphore_post(semaphore).status; }
    static void semaphore_free(Semaphore* semaphore) { expect(cattr_semaphore_free(semaphore).status, STATUS_CODE_SUCCESS); }
    static void monitor_create(Monitor* monitor) { expect(cattr_monitor_create(monitor).status, STATUS_CODE_SUCCESS); }
    static void monitor_acquire(Monitor* monitor) { cattr_monitor_lock(monitor); }
    static Status monitor_poll(Monitor* monitor, Flag (*ready)(POINTERW), POINTERW arguments) { return cattr_monitor_wait(monitor, 0, ready, arguments).status; }
    static void monitor_release(Monitor* monitor) { cattr_monitor_unlock(monitor); }
    static void monitor_destroy(Monitor* monitor) { expect(cattr_monitor_free(monitor).status, STATUS_CODE_SUCCESS); }
};

template<class API> static double measure_synchronization(Kind kind, unsigned long calls) {
    double start, end;
    CallbackCount value = { { 0, 0, 0 } };
    volatile Status acquired = STATUS_CODE_SUCCESS;
    volatile Status released = STATUS_CODE_SUCCESS;
    if (kind == MUTEX_CYCLE) {
        typename API::Mutex mutex;
        API::mutex_init(&mutex);
        start = now_seconds();
        for (unsigned long i = 0; i < calls; ++i) {
            acquired = API::mutex_lock(&mutex);
            expect(acquired, STATUS_CODE_SUCCESS);
            increment(&value);
            released = API::mutex_unlock(&mutex);
            expect(released, STATUS_CODE_SUCCESS);
        }
        end = now_seconds();
        API::mutex_free(&mutex);
    } else if (kind == SEMAPHORE_CYCLE) {
        typename API::Semaphore semaphore;
        API::semaphore_init(&semaphore);
        start = now_seconds();
        for (unsigned long i = 0; i < calls; ++i) {
            acquired = API::semaphore_wait(&semaphore);
            expect(acquired, STATUS_CODE_SUCCESS);
            increment(&value);
            released = API::semaphore_post(&semaphore);
            expect(released, STATUS_CODE_SUCCESS);
        }
        end = now_seconds();
        API::semaphore_free(&semaphore);
    } else {
        typename API::Monitor monitor;
        API::monitor_create(&monitor);
        Status (*volatile poll)(typename API::Monitor*, Flag (*)(POINTERW), POINTERW) = &API::monitor_poll;
        Flag ready = FALSE;
        start = now_seconds();
        for (unsigned long i = 0; i < calls; ++i) {
            API::monitor_acquire(&monitor);
            ready = !ready ? TRUE : FALSE;
            acquired = poll(&monitor, synchronization_ready, &ready);
            expect(acquired, ready ? STATUS_CODE_SUCCESS : STATUS_CODE_ERROR_TIMEOUT);
            increment(&value);
            API::monitor_release(&monitor);
        }
        end = now_seconds();
        API::monitor_destroy(&monitor);
    }
    require(count_matches(&value, calls), "synchronization workload updates");
    require(end >= start, "monotonic synchronization elapsed");
    return end - start;
}

// Both implementations use the same indirect API calls to prevent the
// compiler from eliminating empty or invariant operations in Release builds.
// Event invocation rows time the entire subscriber list, not each callback.
template<class API> static double measure_event(const Benchmark* b, unsigned long calls) {
    typedef typename API::Event Event;
    Event event;
    CallbackCount context = { { 0, 0, 0 } };
    CallbackCount arguments = { { 0, 0, 0 } };
    CallbackCount first = { { 0, 0, 0 } };
    Octet distinct[32];
    NUINT cursor = 0;
    void (*volatile init)(Event*) = &API::event_init;
    Status (*volatile subscribe)(Event*, EventEntry, POINTERW) = &API::event_subscribe;
    Flag (*volatile unsubscribe)(Event*, EventEntry, POINTERW) = &API::event_unsubscribe;
    void (*volatile invoke)(Event*, POINTERW) = &API::event_invoke;
    Status (*volatile release)(Event*) = &API::event_free;

    if (b->kind != EVENT_LIFECYCLE && b->kind != EVENT_GROW) {
        init(&event);
        for (NUINT j = 0; j < b->capacity; ++j) {
            expect(subscribe(&event, event_increment,
                b->kind == EVENT_REMOVE_FIRST ? (POINTERW) &distinct[j] : (POINTERW) &context), STATUS_CODE_SUCCESS);
        }
        if (b->kind == EVENT_REUSE)
            require(unsubscribe(&event, event_increment, &context), "event retained storage setup");
    }

    double start = now_seconds();
    for (unsigned long i = 0; i < calls; ++i) {
        switch (b->kind) {
            case EVENT_LIFECYCLE:
                init(&event);
                expect(release(&event), STATUS_CODE_SUCCESS_NOOP);
                break;
            case EVENT_GROW:
                init(&event);
                for (NUINT j = 0; j < b->capacity; ++j)
                    expect(subscribe(&event, event_increment, &context), STATUS_CODE_SUCCESS);
                expect(release(&event), STATUS_CODE_SUCCESS);
                break;
            case EVENT_REUSE:
                expect(subscribe(&event, event_increment, &context), STATUS_CODE_SUCCESS);
                require(unsubscribe(&event, event_increment, &context), "event remove retained subscriber");
                break;
            case EVENT_REMOVE_FIRST:
                // Rotate distinct context identities: each iteration
                // removes the first slot, shifts the remaining entries,
                // and appends the removed identity to the end.
                require(unsubscribe(&event, event_increment, &distinct[cursor]), "event remove first subscriber");
                expect(subscribe(&event, event_increment, &distinct[cursor]), STATUS_CODE_SUCCESS);
                ++cursor;
                if (cursor == b->capacity) cursor = 0;
                break;
            case EVENT_MISS:
                require(!unsubscribe(&event, event_increment, &first), "event absent subscriber");
                break;
            case EVENT_INVOKE:
                invoke(&event, &arguments);
                break;
            default:
                require(FALSE, "unrecognized event workload");
        }
    }
    double end = now_seconds();
    unsigned long expected = b->kind == EVENT_INVOKE ? calls * (unsigned long) b->capacity : 0;
    require(count_matches(&context, expected) && count_matches(&arguments, expected) &&
        count_matches(&first, 0), "event callback contexts and arguments");
    if (b->kind != EVENT_LIFECYCLE && b->kind != EVENT_GROW) {
        expect(release(&event), b->capacity == 0 ? STATUS_CODE_SUCCESS_NOOP : STATUS_CODE_SUCCESS);
    }
    require(end >= start, "monotonic event elapsed");
    return end - start;
}

template<class API> static double measure(const Benchmark* b, unsigned long calls) {
    if (b->kind >= EVENT_LIFECYCLE && b->kind <= EVENT_INVOKE) return measure_event<API>(b, calls);
    typedef typename API::Process Process;
    typedef typename API::Thread Thread;
    typedef typename API::Dispatcher Dispatcher;
    Process process, other;
    Thread thread, current;
    Dispatcher dispatcher;
    CallbackCount value = { { 0, 0, 0 } };
    double start, end;
    expect(API::process_current(&process), STATUS_CODE_SUCCESS);

    if (b->kind == PROCESS_CAPTURE || b->kind == PROCESS_EQUAL) {
        if (b->kind == PROCESS_EQUAL) expect(API::process_current(&other), STATUS_CODE_SUCCESS);
        // Volatile function-pointer dispatch prevents IPO from hoisting or
        // deleting the invariant equality operation in either implementation.
        Flag (*volatile equal)(const Process*, const Process*) = &API::process_equals;
        start = now_seconds();
        for (unsigned long i = 0; i < calls; ++i) {
            if (b->kind == PROCESS_CAPTURE) {
                expect(API::process_current(&other), STATUS_CODE_SUCCESS);
                expect(API::process_free(&other), STATUS_CODE_SUCCESS);
            } else {
                require(equal(&process, &other), "process equality");
            }
        }
        end = now_seconds();
        if (b->kind == PROCESS_EQUAL) expect(API::process_free(&other), STATUS_CODE_SUCCESS);
    } else if (b->kind == THREAD_CAPTURE || b->kind == THREAD_EQUAL || b->kind == THREAD_LIFECYCLE) {
        if (b->kind == THREAD_EQUAL) {
            expect(API::thread_current(&current, &process), STATUS_CODE_SUCCESS);
            expect(API::thread_current(&thread, &process), STATUS_CODE_SUCCESS);
        }
        Flag (*volatile equal)(const Thread*, const Thread*) = &API::thread_equals;
        start = now_seconds();
        for (unsigned long i = 0; i < calls; ++i) {
            if (b->kind == THREAD_CAPTURE) {
                expect(API::thread_current(&thread, &process), STATUS_CODE_SUCCESS);
                expect(API::thread_free(&thread), STATUS_CODE_SUCCESS);
            } else if (b->kind == THREAD_EQUAL) {
                require(equal(&current, &thread), "thread equality");
            } else {
                expect(API::thread_create(&thread, &process, increment, &value), STATUS_CODE_SUCCESS);
                expect(API::thread_start(&thread), STATUS_CODE_SUCCESS);
                expect(API::thread_wait(&thread), STATUS_CODE_SUCCESS);
                expect(API::thread_free(&thread), STATUS_CODE_SUCCESS);
            }
        }
        end = now_seconds();
        if (b->kind == THREAD_EQUAL) {
            expect(API::thread_free(&thread), STATUS_CODE_SUCCESS);
            expect(API::thread_free(&current), STATUS_CODE_SUCCESS);
        }
        if (b->kind == THREAD_LIFECYCLE) require(count_matches(&value, calls), "thread callback output");
    } else if (b->kind == PRIORITY_BATCH) {
        PriorityWorker<API> worker;
        worker.dispatcher = &dispatcher;
        worker.capacity = b->capacity;
        worker.calls = calls;
        worker.ready = FALSE;
        monitor_init(&worker.gate);
        expect(API::thread_create(&thread, &process, &priority_worker_entry_callbacks<API>::priority_worker_entry, &worker), STATUS_CODE_SUCCESS);
        expect(API::dispatcher_create(&dispatcher, &thread, b->capacity, TRUE), STATUS_CODE_SUCCESS);
        expect(API::thread_start(&thread), STATUS_CODE_SUCCESS);
        PriorityArgument arguments[native_max_capacity];
        NUINT next = 0;
        for (NUINT i = 0; i < b->capacity; ++i) {
            arguments[i].priority = i;
            arguments[i].next = &next;
        }
        start = now_seconds();
        for (unsigned long i = 0; i < calls; ++i) {
            next = b->capacity;
            for (NUINT j = 0; j < b->capacity; ++j) {
                expect(API::dispatcher_submit(&dispatcher, verify_priority, &arguments[j], FALSE, 0), STATUS_CODE_SUCCESS);
            }
            require(API::dispatcher_count(&dispatcher) == b->capacity, "complete priority batch pending");
            monitor_lock(&worker.gate);
            worker.ready = TRUE;
            monitor_notify(&worker.gate);
            while (worker.ready) monitor_wait(&worker.gate);
            monitor_unlock(&worker.gate);
            require(next == 0, "all priority work completed");
        }
        end = now_seconds();
        require(API::dispatcher_count(&dispatcher) == 0, "priority pending count");
        expect(API::dispatcher_close(&dispatcher), STATUS_CODE_SUCCESS);
        expect(API::thread_wait(&thread), STATUS_CODE_SUCCESS);
        monitor_free(&worker.gate);
        expect(API::dispatcher_free(&dispatcher), STATUS_CODE_SUCCESS);
        expect(API::thread_free(&thread), STATUS_CODE_SUCCESS);
    } else if (b->kind == CONTENTION) {
        Worker<API> worker;
        worker.dispatcher = &dispatcher;
        worker.outcome = STATUS_CODE_ERROR;
        expect(API::thread_create(&thread, &process, &worker_entry_callbacks<API>::worker_entry, &worker), STATUS_CODE_SUCCESS);
        expect(API::dispatcher_create(&dispatcher, &thread, b->capacity), STATUS_CODE_SUCCESS);
        expect(API::thread_start(&thread), STATUS_CODE_SUCCESS);
        Thread producers[4];
        Producer<API> contexts[4];
        for (Octet i = 0; i < (Octet) 4; ++i) {
            contexts[i].dispatcher = &dispatcher;
            contexts[i].calls = calls;
            for (Octet j = 0; j < (Octet) 3; ++j) contexts[i].count.bytes[j] = 0;
            expect(API::thread_create(&producers[i], &process, &producer_entry_callbacks<API>::producer_entry, &contexts[i]), STATUS_CODE_SUCCESS);
        }
        start = now_seconds();
        for (Octet i = 0; i < (Octet) 4; ++i) expect(API::thread_start(&producers[i]), STATUS_CODE_SUCCESS);
        for (Octet i = 0; i < (Octet) 4; ++i) expect(API::thread_wait(&producers[i]), STATUS_CODE_SUCCESS);
        end = now_seconds();
        require(API::dispatcher_count(&dispatcher) == 0, "contended pending count");
        expect(API::dispatcher_close(&dispatcher), STATUS_CODE_SUCCESS);
        expect(API::thread_wait(&thread), STATUS_CODE_SUCCESS);
        require(worker.outcome == STATUS_CODE_ERROR_INTERRUPTED, "contended worker shutdown");
        for (Octet i = 0; i < (Octet) 4; ++i) {
            require(count_matches(&contexts[i].count, calls), "contended callback count");
            expect(API::thread_free(&producers[i]), STATUS_CODE_SUCCESS);
        }
        expect(API::dispatcher_free(&dispatcher), STATUS_CODE_SUCCESS);
        expect(API::thread_free(&thread), STATUS_CODE_SUCCESS);
    } else if (b->kind == CLOSE_JOIN) {
        // Measure close/join alone; setup and resource release are outside
        // each interval. The worker may already be waiting or about to wait.
        double total = 0.0;
        for (unsigned long i = 0; i < calls; ++i) {
            Worker<API> worker;
            worker.dispatcher = &dispatcher;
            worker.outcome = STATUS_CODE_ERROR;
            expect(API::thread_create(&thread, &process, &worker_entry_callbacks<API>::worker_entry, &worker), STATUS_CODE_SUCCESS);
            expect(API::dispatcher_create(&dispatcher, &thread, b->capacity), STATUS_CODE_SUCCESS);
            expect(API::thread_start(&thread), STATUS_CODE_SUCCESS);
            start = now_seconds();
            expect(API::dispatcher_close(&dispatcher), STATUS_CODE_SUCCESS);
            expect(API::thread_wait(&thread), STATUS_CODE_SUCCESS);
            end = now_seconds();
            require(end >= start, "monotonic elapsed");
            total += end - start;
            require(worker.outcome == STATUS_CODE_ERROR_INTERRUPTED, "worker close outcome");
            expect(API::dispatcher_free(&dispatcher), STATUS_CODE_SUCCESS);
            expect(API::thread_free(&thread), STATUS_CODE_SUCCESS);
        }
        expect(API::process_free(&process), STATUS_CODE_SUCCESS);
        return total;
    } else {
        Worker<API> worker;
        worker.dispatcher = &dispatcher;
        worker.outcome = STATUS_CODE_ERROR;
        Flag remote = b->kind == SYNC_ROUNDTRIP || b->kind == BATCH_FIFO ? TRUE : FALSE;
        Flag pending = b->kind == PENDING_TIMEOUT || b->kind == FULL_ADMISSION ? TRUE : FALSE;
        if (remote || pending) {
            expect(API::thread_create(&thread, &process, &worker_entry_callbacks<API>::worker_entry, &worker), STATUS_CODE_SUCCESS);
        } else {
            expect(API::thread_current(&thread, &process), STATUS_CODE_SUCCESS);
        }
        if (b->kind != DISPATCHER_LIFECYCLE) {
            expect(API::dispatcher_create(&dispatcher, &thread, b->capacity), STATUS_CODE_SUCCESS);
            if (b->kind == FULL_ADMISSION) {
                expect(API::dispatcher_submit(&dispatcher, increment, &value, FALSE, 0), STATUS_CODE_SUCCESS);
            }
            if (remote) expect(API::thread_start(&thread), STATUS_CODE_SUCCESS);
        }

        start = now_seconds();
        for (unsigned long i = 0; i < calls; ++i) {
            switch (b->kind) {
                case DISPATCHER_LIFECYCLE:
                    expect(API::dispatcher_create(&dispatcher, &thread, b->capacity), STATUS_CODE_SUCCESS);
                    expect(API::dispatcher_close(&dispatcher), STATUS_CODE_SUCCESS);
                    expect(API::dispatcher_free(&dispatcher), STATUS_CODE_SUCCESS);
                    break;
                case COUNT_EMPTY:
                    require(API::dispatcher_count(&dispatcher) == 0, "empty count");
                    break;
                case WAIT_EMPTY:
                    expect(API::dispatcher_wait(&dispatcher, 0), STATUS_CODE_ERROR_TIMEOUT);
                    break;
                case POLL_EMPTY:
                    expect(API::dispatcher_poll(&dispatcher), STATUS_CODE_SUCCESS_NOOP);
                    break;
                case INLINE_SUBMIT:
                    expect(API::dispatcher_submit(&dispatcher, increment, &value, FALSE, 0), STATUS_CODE_SUCCESS);
                    break;
                case INLINE_AWAIT:
                    expect(API::dispatcher_submit(&dispatcher, increment, &value, TRUE, CATALYST_NUINT_MAX), STATUS_CODE_SUCCESS);
                    break;
                case DIRECT_BATCH:
                    for (NUINT j = 0; j < b->operations; ++j)
                        expect(API::dispatcher_submit(&dispatcher, increment, &value, FALSE, 0), STATUS_CODE_SUCCESS);
                    break;
                case PENDING_TIMEOUT:
                    expect(API::dispatcher_submit(&dispatcher, increment, &value, TRUE, 0), STATUS_CODE_ERROR_TIMEOUT);
                    break;
                case FULL_ADMISSION:
                    expect(API::dispatcher_submit(&dispatcher, increment, &value, FALSE, 0), STATUS_CODE_ERROR_TIMEOUT);
                    break;
                case SYNC_ROUNDTRIP:
                    expect(API::dispatcher_submit(&dispatcher, increment, &value, TRUE, CATALYST_NUINT_MAX), STATUS_CODE_SUCCESS);
                    break;
                case BATCH_FIFO:
                    // The last synchronous invocation is the completion
                    // barrier for all earlier FIFO submissions in this batch.
                    for (NUINT j = 1; j < b->operations; ++j) {
                        expect(API::dispatcher_submit(&dispatcher, increment, &value, FALSE, CATALYST_NUINT_MAX), STATUS_CODE_SUCCESS);
                    }
                    expect(API::dispatcher_submit(&dispatcher, increment, &value, TRUE, CATALYST_NUINT_MAX), STATUS_CODE_SUCCESS);
                    break;
                default: require(FALSE, "unrecognized workload");
            }
        }
        end = now_seconds();

        if (b->kind != DISPATCHER_LIFECYCLE) {
            require(API::dispatcher_count(&dispatcher) == (b->kind == FULL_ADMISSION ? 1 : 0), "final pending count");
            expect(API::dispatcher_close(&dispatcher), STATUS_CODE_SUCCESS);
            if (remote) {
                expect(API::thread_wait(&thread), STATUS_CODE_SUCCESS);
                require(worker.outcome == STATUS_CODE_ERROR_INTERRUPTED, "worker shutdown");
            }
            expect(API::dispatcher_free(&dispatcher), STATUS_CODE_SUCCESS);
        }
        expect(API::thread_free(&thread), STATUS_CODE_SUCCESS);
        if (remote || b->kind == INLINE_SUBMIT || b->kind == INLINE_AWAIT || b->kind == DIRECT_BATCH) {
            require(count_matches(&value, calls * (unsigned long) b->operations), "dispatcher callback output");
        } else {
            require(count_matches(&value, 0), "cancelled or absent callback");
        }
    }

    expect(API::process_free(&process), STATUS_CODE_SUCCESS);
    require(end >= start, "monotonic elapsed");
    return end - start;
}

static double median(double a, double b, double c) {
    if (a > b) {
        double t = a;
        a = b;
        b = t;
    }
    if (b > c) {
        double t = b;
        b = c;
        c = t;
    }
    return a > b ? a : b;
}

static void pair(const Benchmark* b, unsigned long calls, Flag reverse, double* native, double* comparison) {
    if (b->kind >= MUTEX_CYCLE && b->kind <= MONITOR_POLL) {
        if (reverse) {
            *comparison = measure_synchronization<CatalystSynchronization>(b->kind, calls);
            *native = measure_synchronization<NativeSynchronization>(b->kind, calls);
        } else {
            *native = measure_synchronization<NativeSynchronization>(b->kind, calls);
            *comparison = measure_synchronization<CatalystSynchronization>(b->kind, calls);
        }
        return;
    }

    if (reverse) {
        *comparison = measure<Catalyst>(b, calls);
        *native = measure<Native>(b, calls);
    } else {
        *native = measure<Native>(b, calls);
        *comparison = measure<Catalyst>(b, calls);
    }
}

int main() {
    std::printf("CATTRLIB Performance (Release recommended)\n");
    std::printf("Native-C / OS baseline versus public Catalyst API. Lower time is better.\n");
    std::printf("Monotonic wall-clock, median of three paired samples; adaptive equal work counts.\n");
    std::printf("Event rows compare managed, geometrically growing native and Catalyst arrays; whole event cycles are timed.\n");
    std::printf("Event API calls use identical indirect dispatch; invoke rows include every subscriber callback.\n");
    std::printf("Native caller-owned handles and fixed FIFO storage; Catalyst owns its bookkeeping.\n");
    std::printf("Cross-thread rows include scheduling and completion; batch rows divide by completed invocations.\n");
    std::printf("Four-producer rows include producer startup/join and mixed async/awaited work.\n");
    std::printf("Direct submission rows time immediate callbacks without pending storage or polling.\n");
    std::printf("Priority rows include cross-thread handoff, full-batch selection/drain, and descending-priority verification.\n");
    std::printf("Equality rows include an identical indirect call to prevent invariant-call elimination.\n");
    std::printf("Lifecycle rows report the named group, not individual calls. Close/join includes clock overhead.\n");
    std::printf("Zero-timeout rows measure nonblocking outcomes, not timer accuracy.\n");
    std::printf("Synchronization cycles are uncontended; monitor polls alternate ready and timeout.\n");
    std::printf("Relative difference includes algorithm and ownership costs, not Result reporting alone.\n\n");
    std::printf("%-42s %13s %13s %12s %13s %s\n", "Workload", "Native ns/op", "Catalyst ns/op", "Difference", "Catalyst op/s", "Assessment");
    const NUINT count = (NUINT) (sizeof(benchmarks) / sizeof(benchmarks[0]));
    NUINT review = 0, short_samples = 0;
    for (NUINT i = 0; i < count; ++i) {
        const Benchmark* b = &benchmarks[i];
        unsigned long calls = 8;
        double native, comparison;
        for (;;) {
            pair(b, calls, FALSE, &native, &comparison);
            if ((native >= 0.005 && comparison >= 0.005) || native >= 0.1 || comparison >= 0.1 || calls >= b->limit) break;
            calls *= 2;
        }
        double n[3], c[3];
        for (Octet sample = 0; sample < (Octet) 3; ++sample) {
            pair(b, calls, sample == (Octet) 1 ? TRUE : FALSE, &n[sample], &c[sample]);
        }
        native = median(n[0], n[1], n[2]);
        comparison = median(c[0], c[1], c[2]);
        double operations = (double) calls * (double) b->operations;
        std::printf("%-42s %13.2f %13.2f", b->name, native * 1e9 / operations, comparison * 1e9 / operations);
        if (native <= 0.0 || comparison <= 0.0) {
            ++short_samples;
            std::printf(" %12s %13s  Clock resolution", "-", "-");
        } else {
            double change = (comparison / native - 1.0) * 100.0;
            std::printf(" %+11.1f%% %13.0f", change, operations / comparison);
            if (native < 0.001 || comparison < 0.001) {
                ++short_samples;
                std::printf("  Short sample");
            } else if (change >= 20.0) {
                ++review;
                std::printf("  Review");
            } else if (change > 5.0) {
                std::printf("  Slower");
            } else if (change < -5.0) {
                std::printf("  Faster");
            } else {
                std::printf("  Comparable");
            }
        }
        std::printf(" (%lu cycles)\n", calls);
        std::fflush(stdout);
    }
    std::printf("\n%u workload(s) >=20%% slower; %u short/unresolved sample(s).\n",
        (unsigned int) review, (unsigned int) short_samples);
    std::printf("All measured outcomes and callback outputs verified.\n");
    return 0;
}

#else
int main() {
    std::printf("CATTRLIB performance unavailable: no native threading backend for this target.\n");
    return 2;
}
#endif
