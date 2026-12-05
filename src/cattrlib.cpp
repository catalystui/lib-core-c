#include "cattrlib.internal.hpp"
#include "catrllib.internal.hpp"

using namespace catalyst;

/* Result contexts: Process/Thread/Dispatcher 01-10; Event 11-12; Mutex 13-16; Monitor 1B-1D.
 * Keep dependency status/detail and assign a public reporting site.
 * Create/current require unused storage; failed initialization permits free only. */

static const BYTE THREAD_CREATED = 0;
static const BYTE THREAD_STARTED = 1;
static const BYTE THREAD_CAPTURED = 2;
static const BYTE THREAD_JOINED = 3;
static const BYTE THREAD_CLEANUP = 4;

/* Lifecycle changes are externally serialized with all uses. A captured
 * identity must remain live; the backend publishes identity before entry. */
static BOOL cattr_thread_is_current(const THREAD* thread) {
    const CATTRLIB_THREAD_STATE* state = (const CATTRLIB_THREAD_STATE*) thread->state;
    return (state->stage == THREAD_STARTED || state->stage == THREAD_CAPTURED)
        && cattr_platform_thread_is_current(thread->state) ? TRUE : FALSE;
}

/* -------------------------------------------------------------------------------------------------
 * C API :: EVENT OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

void cattr_event_init(EVENT* event) {
    catrl_array_init(&event->subscribers, (NUINT) sizeof(SUBSCRIBER));
}

CATALYST_RESULT cattr_event_subscribe(EVENT* event, POINTERX operation, POINTERW context) {
    ARRAY* subscribers = &event->subscribers;
    if (subscribers->length == subscribers->capacity) {
        NUINT maximum = (NUINT) (CATALYST_NUINT_MAX / (NUINT) sizeof(SUBSCRIBER));
        NUINT capacity = subscribers->capacity;
        if (capacity == maximum) return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x11, 0x01, 0);
        // Double without exceeding the representable byte extent.
        NUINT target = 1;
        if (capacity != 0) {
            target = capacity > (NUINT) (maximum - capacity) ? maximum : (NUINT) (capacity + capacity);
        }
        RESULT expand = catrl_array_expand(subscribers, target);
        if (!status_code_is_success(expand.status)) return RESULT(expand.status, 0x11, 0x02, expand.detail);
    }
    SUBSCRIBER subscriber;
    subscriber.operation = operation;
    subscriber.context = context;
    catrl_array_append(subscribers, &subscriber, (NUINT) sizeof(SUBSCRIBER));
    return RESULT(STATUS_CODE_SUCCESS, 0x11, 0x03, 0);
}

/* Copy one live subscriber into an aligned, non-overlapping object.
 * Fixed-size compiler copies avoid generic transfer overhead. */
static inline void cattr_event_read_subscriber(SUBSCRIBER* subscriber, const BYTE* source) {
#if defined(__GNUC__) || defined(__clang__)
    __builtin_memcpy(subscriber, source, sizeof(SUBSCRIBER));
#else
    catmm_copy(subscriber, source, (NUINT) sizeof(SUBSCRIBER));
#endif
}

CATALYST_BOOL cattr_event_unsubscribe(EVENT* event, POINTERX operation, POINTERW context) {
    ARRAY* subscribers = &event->subscribers;
    NUINT i = subscribers->length;
    if (i == 0) return FALSE;
    const NUINT stride = (NUINT) sizeof(SUBSCRIBER);
    const BYTE* source = (const BYTE*) subscribers->data + (NUINT) (i * stride);
    do {
        --i;
        source -= stride;
        SUBSCRIBER subscriber;
#if defined(_MSC_VER) && !defined(__clang__)
        /* Keep this fixed-size scan copy inline without reading typed
         * fields from untyped Array storage. */
        BYTE* output = (BYTE*) &subscriber;
        for (NUINT byte = 0; byte < stride; ++byte) {
            output[byte] = source[byte];
        }
#else
        cattr_event_read_subscriber(&subscriber, source);
#endif
        if (subscriber.operation == operation && subscriber.context == context) {
            catrl_array_remove_at(subscribers, i, stride);
            return TRUE;
        }
    } while (i != 0);
    return FALSE;
}

void cattr_event_invoke(EVENT* event, POINTERW arguments) {
    const ARRAY* subscribers = &event->subscribers;
    const BYTE* source = (const BYTE*) subscribers->data;
    const NUINT stride = (NUINT) sizeof(SUBSCRIBER);
    NUINT remaining = subscribers->length;
    while (remaining != 0) {
        SUBSCRIBER subscriber;
        cattr_event_read_subscriber(&subscriber, source);
        ((void (*)(POINTERW, POINTERW)) subscriber.operation)(subscriber.context, arguments);
        source += stride;
        --remaining;
    }
}

CATALYST_RESULT cattr_event_free(EVENT* event) {
    RESULT release = catrl_array_free(&event->subscribers);
    return RESULT(release.status, 0x12, 0x01, release.detail);
}

/* -------------------------------------------------------------------------------------------------
 * C API :: PROCESS OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

CATALYST_RESULT cattr_process_current(PROCESS* process) {
    RESULT capture = cattr_platform_process_current(&process->state);
    return RESULT(capture.status, 0x01, 0x01, capture.detail);
}

CATALYST_BOOL cattr_process_equals(const PROCESS* process1, const PROCESS* process2) {
    return cattr_platform_process_equals(process1->state, process2->state);
}

CATALYST_RESULT cattr_process_free(PROCESS* process) {
    if (process->state == 0) return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x03, 0x01, 0);
    RESULT release = cattr_platform_process_free(&process->state);
    return RESULT(release.status, 0x03, 0x02, release.detail);
}

/* -------------------------------------------------------------------------------------------------
 * C API :: THREAD OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

CATALYST_RESULT cattr_thread_create(THREAD* thread, PROCESS* process, POINTERX entry, POINTERW arguments) {
    thread->process = process;
    thread->entry = entry;
    thread->arguments = arguments;
    thread->state = 0;
    if (!cattr_platform_process_is_current(process->state)) return RESULT(STATUS_CODE_ERROR_INVALID_STATE, 0x04, 0x01, 0);
    RESULT allocation = cattr_platform_thread_create(&thread->state);
    if (!status_code_is_success(allocation.status)) return RESULT(allocation.status, 0x04, 0x02, allocation.detail);
    ((CATTRLIB_THREAD_STATE*) thread->state)->stage = THREAD_CREATED;
    return RESULT(STATUS_CODE_SUCCESS, 0x04, 0x03, 0);
}

CATALYST_RESULT cattr_thread_current(THREAD* thread, PROCESS* process) {
    thread->process = process;
    thread->entry = 0;
    thread->arguments = 0;
    thread->state = 0;
    if (!cattr_platform_process_is_current(process->state)) return RESULT(STATUS_CODE_ERROR_INVALID_STATE, 0x05, 0x01, 0);
    RESULT capture = cattr_platform_thread_current(&thread->state);
    if (!status_code_is_success(capture.status)) return RESULT(capture.status, 0x05, 0x03, capture.detail);
    ((CATTRLIB_THREAD_STATE*) thread->state)->stage = THREAD_CAPTURED;
    return RESULT(STATUS_CODE_SUCCESS, 0x05, 0x04, 0);
}

CATALYST_RESULT cattr_thread_start(THREAD* thread) {
    CATTRLIB_THREAD_STATE* state = (CATTRLIB_THREAD_STATE*) thread->state;
    if (state->stage != THREAD_CREATED) return RESULT(STATUS_CODE_ERROR_INVALID_STATE, 0x06, 0x01, 0);
    state->stage = THREAD_STARTED;
    RESULT start = cattr_platform_thread_start(thread);
    if (!status_code_is_success(start.status)) {
        state->stage = THREAD_CLEANUP;
        return RESULT(start.status, 0x06, 0x02, start.detail);
    }
    return RESULT(STATUS_CODE_SUCCESS, 0x06, 0x03, 0);
}

CATALYST_RESULT cattr_thread_wait(THREAD* thread) {
    CATTRLIB_THREAD_STATE* state = (CATTRLIB_THREAD_STATE*) thread->state;
    if (state->stage == THREAD_JOINED) return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x07, 0x01, 0);
    if (state->stage != THREAD_STARTED || cattr_thread_is_current(thread)) return RESULT(STATUS_CODE_ERROR_INVALID_STATE, 0x07, 0x02, 0);
    RESULT wait = cattr_platform_thread_wait(thread->state);
    if (!status_code_is_success(wait.status)) return RESULT(wait.status, 0x07, 0x03, wait.detail);
    state->stage = THREAD_JOINED;
    return RESULT(STATUS_CODE_SUCCESS, 0x07, 0x04, 0);
}

CATALYST_BOOL cattr_thread_equals(const THREAD* thread1, const THREAD* thread2) {
    if (thread1->state == thread2->state) return TRUE;
    if (!cattr_process_equals(thread1->process, thread2->process)) return FALSE;
    const CATTRLIB_THREAD_STATE* first = (const CATTRLIB_THREAD_STATE*) thread1->state;
    const CATTRLIB_THREAD_STATE* second = (const CATTRLIB_THREAD_STATE*) thread2->state;
    if ((first->stage != THREAD_STARTED && first->stage != THREAD_CAPTURED)
        || (second->stage != THREAD_STARTED && second->stage != THREAD_CAPTURED)) return FALSE;
    return cattr_platform_thread_equals(thread1->state, thread2->state);
}

CATALYST_RESULT cattr_thread_free(THREAD* thread) {
    if (thread->state == 0) return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x09, 0x01, 0);
    CATTRLIB_THREAD_STATE* state = (CATTRLIB_THREAD_STATE*) thread->state;
    if (state->stage == THREAD_STARTED) return RESULT(STATUS_CODE_ERROR_INVALID_STATE, 0x09, 0x02, 0);
    state->stage = THREAD_CLEANUP;
    RESULT release = cattr_platform_thread_free(&thread->state);
    if (!status_code_is_success(release.status)) return RESULT(release.status, 0x09, 0x03, release.detail);
    thread->process = 0;
    thread->entry = 0;
    thread->arguments = 0;
    thread->state = 0;
    return RESULT(STATUS_CODE_SUCCESS, 0x09, 0x05, 0);
}

/* -------------------------------------------------------------------------------------------------
 * C API :: MUTEX OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

CATALYST_RESULT cattr_mutex_create(MUTEX* mutex) {
    mutex->state = 0;
    RESULT creation = cattr_platform_mutex_create(&mutex->state);
    if (status_code_is_success(creation.status)) return RESULT(STATUS_CODE_SUCCESS, 0x13, 0x04, 0);
    switch (creation.operation) {
        case CATTRLIB_OP_NATIVE_MUTEX_CREATE_ALLOCATE: return RESULT(creation.status, 0x13, 0x01, creation.detail);
        case CATTRLIB_OP_NATIVE_MUTEX_CREATE_CLEANUP: return RESULT(creation.status, 0x13, 0x03, creation.detail);
        case CATTRLIB_OP_NATIVE_MUTEX_CREATE_INITIALIZE:
        default: return RESULT(creation.status, 0x13, 0x02, creation.detail);
    }
}

CATALYST_RESULT cattr_mutex_lock(MUTEX* mutex) {
    RESULT acquire = cattr_platform_mutex_lock(mutex->state);
    if (!status_code_is_success(acquire.status)) return RESULT(acquire.status, 0x14, 0x01, acquire.detail);
    return RESULT(STATUS_CODE_SUCCESS, 0x14, 0x02, 0);
}

CATALYST_RESULT cattr_mutex_unlock(MUTEX* mutex) {
    RESULT release = cattr_platform_mutex_unlock(mutex->state);
    if (!status_code_is_success(release.status)) return RESULT(release.status, 0x15, 0x01, release.detail);
    return RESULT(STATUS_CODE_SUCCESS, 0x15, 0x02, 0);
}

CATALYST_RESULT cattr_mutex_free(MUTEX* mutex) {
    if (mutex->state == 0) return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x16, 0x01, 0);
    RESULT release = cattr_platform_mutex_free(&mutex->state);
    if (status_code_is_success(release.status)) return RESULT(STATUS_CODE_SUCCESS, 0x16, 0x04, 0);
    switch (release.operation) {
        case CATTRLIB_OP_NATIVE_MUTEX_FREE_DESTROY: return RESULT(release.status, 0x16, 0x02, release.detail);
        case CATTRLIB_OP_NATIVE_MUTEX_FREE_RELEASE:
        default: return RESULT(release.status, 0x16, 0x03, release.detail);
    }
}

/* -------------------------------------------------------------------------------------------------
 * C API :: SEMAPHORE OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

CATALYST_RESULT cattr_semaphore_create(SEMAPHORE* semaphore, NUINT initial_count) {
    semaphore->state = 0;
    if (initial_count > CATTRLIB_SEMAPHORE_LIMIT) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x17, 0x01, 1);
    RESULT created = cattr_platform_semaphore_create(&semaphore->state, initial_count);
    if (status_code_is_success(created.status)) return RESULT(STATUS_CODE_SUCCESS, 0x17, 0x05, 0);
    switch (created.operation) {
        case CATTRLIB_OP_NATIVE_SEMAPHORE_CREATE_ALLOCATE: return RESULT(created.status, 0x17, 0x02, created.detail);
        case CATTRLIB_OP_NATIVE_SEMAPHORE_CREATE_CLEANUP: return RESULT(created.status, 0x17, 0x04, created.detail);
        case CATTRLIB_OP_NATIVE_SEMAPHORE_CREATE_NATIVE_COUNT: return RESULT(created.status, 0x17, 0x06, created.detail);
        case CATTRLIB_OP_NATIVE_SEMAPHORE_CREATE_INITIALIZE:
        default: return RESULT(created.status, 0x17, 0x03, created.detail);
    }
}

CATALYST_RESULT cattr_semaphore_wait(SEMAPHORE* semaphore) {
    RESULT waited = cattr_platform_semaphore_wait(semaphore->state);
    if (status_code_is_success(waited.status)) return RESULT(STATUS_CODE_SUCCESS, 0x18, 0x02, 0);
    switch (waited.operation) {
        case CATTRLIB_OP_NATIVE_SEMAPHORE_WAIT_UNEXPECTED_WAIT: return RESULT(waited.status, 0x18, 0x03, waited.detail);
        case CATTRLIB_OP_NATIVE_SEMAPHORE_WAIT_WAIT:
        default: return RESULT(waited.status, 0x18, 0x01, waited.detail);
    }
}

CATALYST_RESULT cattr_semaphore_post(SEMAPHORE* semaphore) {
    RESULT posted = cattr_platform_semaphore_post(semaphore->state);
    if (status_code_is_success(posted.status)) return RESULT(STATUS_CODE_SUCCESS, 0x19, 0x03, 0);
    switch (posted.operation) {
        case CATTRLIB_OP_NATIVE_SEMAPHORE_POST_OVERFLOW: return RESULT(posted.status, 0x19, 0x02, posted.detail);
        case CATTRLIB_OP_NATIVE_SEMAPHORE_POST_POST:
        default: return RESULT(posted.status, 0x19, 0x01, posted.detail);
    }
}

CATALYST_RESULT cattr_semaphore_free(SEMAPHORE* semaphore) {
    if (semaphore->state == 0) return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x1A, 0x01, 0);
    RESULT released = cattr_platform_semaphore_free(&semaphore->state);
    if (status_code_is_success(released.status)) return RESULT(STATUS_CODE_SUCCESS, 0x1A, 0x04, 0);
    switch (released.operation) {
        case CATTRLIB_OP_NATIVE_SEMAPHORE_FREE_DESTROY: return RESULT(released.status, 0x1A, 0x02, released.detail);
        case CATTRLIB_OP_NATIVE_SEMAPHORE_FREE_RELEASE:
        default: return RESULT(released.status, 0x1A, 0x03, released.detail);
    }
}

/* -------------------------------------------------------------------------------------------------
 * C API :: MONITOR OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

CATALYST_RESULT cattr_monitor_create(MONITOR* monitor) {
    monitor->state = 0;
    RESULT created = cattr_platform_monitor_create(&monitor->state, FALSE);
    if (status_code_is_success(created.status)) return RESULT(STATUS_CODE_SUCCESS, 0x1B, 0x08, 0);
    switch (created.operation) {
        case CATTRLIB_OP_NATIVE_MONITOR_CREATE_INITIALIZE_MUTEX: return RESULT(created.status, 0x1B, 0x02, created.detail);
        case CATTRLIB_OP_NATIVE_MONITOR_CREATE_INITIALIZE_ATTRIBUTES: return RESULT(created.status, 0x1B, 0x03, created.detail);
        case CATTRLIB_OP_NATIVE_MONITOR_CREATE_SELECT_CLOCK: return RESULT(created.status, 0x1B, 0x04, created.detail);
        case CATTRLIB_OP_NATIVE_MONITOR_CREATE_INITIALIZE_CONDITION: return RESULT(created.status, 0x1B, 0x05, created.detail);
        case CATTRLIB_OP_NATIVE_MONITOR_CREATE_DESTROY_ATTRIBUTES: return RESULT(created.status, 0x1B, 0x06, created.detail);
        case CATTRLIB_OP_NATIVE_MONITOR_CREATE_ALLOCATE:
        default: return RESULT(created.status, 0x1B, 0x01, created.detail);
    }
}

void cattr_monitor_lock(MONITOR* monitor) {
    cattr_platform_monitor_lock(monitor->state);
}

void cattr_monitor_unlock(MONITOR* monitor) {
    cattr_platform_monitor_unlock(monitor->state);
}

CATALYST_RESULT cattr_monitor_wait(MONITOR* monitor, NUINT timeout, BOOL (*ready)(POINTERW), POINTERW arguments) {
    if (ready(arguments)) return RESULT(STATUS_CODE_SUCCESS, 0x1C, 0x01, 0);
    if (timeout == 0) return RESULT(STATUS_CODE_ERROR_TIMEOUT, 0x1C, 0x02, 0);
    RESULT wait = cattr_platform_monitor_wait(monitor->state, timeout, ready, arguments);
    switch (wait.operation) {
        case CATTRLIB_OP_NATIVE_MONITOR_WAIT_START_CLOCK: return RESULT(wait.status, 0x1C, 0x03, wait.detail);
        case CATTRLIB_OP_NATIVE_MONITOR_WAIT_CURRENT_CLOCK: return RESULT(wait.status, 0x1C, 0x04, wait.detail);
        case CATTRLIB_OP_NATIVE_MONITOR_WAIT_POSIX_TIMEOUT: return RESULT(wait.status, 0x1C, 0x05, wait.detail);
        case CATTRLIB_OP_NATIVE_MONITOR_WAIT_DEADLINE: return RESULT(wait.status, 0x1C, 0x06, wait.detail);
        case CATTRLIB_OP_NATIVE_MONITOR_WAIT_DEADLINE_CARRY: return RESULT(wait.status, 0x1C, 0x07, wait.detail);
        case CATTRLIB_OP_NATIVE_MONITOR_WAIT_POSIX_READY: return RESULT(STATUS_CODE_SUCCESS, 0x1C, 0x09, 0);
        case CATTRLIB_OP_NATIVE_MONITOR_WAIT_WIN32_TIMEOUT: return RESULT(wait.status, 0x1C, 0x0B, wait.detail);
        case CATTRLIB_OP_NATIVE_MONITOR_WAIT_WIN32_WAIT: return RESULT(wait.status, 0x1C, 0x0C, wait.detail);
        case CATTRLIB_OP_NATIVE_MONITOR_WAIT_WIN32_READY: return RESULT(STATUS_CODE_SUCCESS, 0x1C, 0x0D, 0);
        case CATTRLIB_OP_NATIVE_MONITOR_WAIT_POSIX_WAIT:
        default: return RESULT(wait.status, 0x1C, 0x08, wait.detail);
    }
}

void cattr_monitor_notify_all(MONITOR* monitor) {
    cattr_platform_monitor_notify(monitor->state);
}

CATALYST_RESULT cattr_monitor_free(MONITOR* monitor) {
    if (monitor->state == 0) return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x1D, 0x05, 0);
    RESULT released = cattr_platform_monitor_free(&monitor->state, monitor->state);
    if (status_code_is_success(released.status)) return RESULT(STATUS_CODE_SUCCESS, 0x1D, 0x06, 0);
    switch (released.operation) {
        case CATTRLIB_OP_NATIVE_MONITOR_FREE_DESTROY_CONDITION: return RESULT(released.status, 0x1D, 0x01, released.detail);
        case CATTRLIB_OP_NATIVE_MONITOR_FREE_DESTROY_ATTRIBUTES: return RESULT(released.status, 0x1D, 0x02, released.detail);
        case CATTRLIB_OP_NATIVE_MONITOR_FREE_DESTROY_MUTEX: return RESULT(released.status, 0x1D, 0x03, released.detail);
        case CATTRLIB_OP_NATIVE_MONITOR_FREE_RELEASE:
        default: return RESULT(released.status, 0x1D, 0x04, released.detail);
    }
}

/* -------------------------------------------------------------------------------------------------
 * C API :: DISPATCHER OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/* The fixed-capacity Pool owns records. Custom selection stores distinct
 * pending references in the public Set. FIFO uses a Queue of references.
 * Set order is not relied upon. An awaited record stays acquired until its
 * submitting caller observes completion or cancellation.
 */
static const BYTE INVOCATION_PENDING = 0;
static const BYTE INVOCATION_RUNNING = 1;
static const BYTE INVOCATION_FINISHED = 2;
static const BYTE INVOCATION_CANCELLED = 3;

struct CATTRLIB_INVOCATION {
    POINTERX operation;
    POINTERW arguments;
    NUINT index;
    BOOL awaited;
    BYTE stage;
};

/* Read a stored pointer representation without treating raw bytes as a
 * constructed pointer object. The input identifies one live collection member. */
static CATTRLIB_INVOCATION* cattr_invocation_at(POINTER member) {
    POINTERW value;
    catrl_store(&value, member, (NUINT) sizeof(value));
    return (CATTRLIB_INVOCATION*) value;
}

/* Monitor held. Pending membership has exactly one representation:
 * the Queue for FIFO or the Set for a custom rule. */
static inline NUINT cattr_pending_count(const DISPATCHER* dispatcher, const CATTRLIB_DISPATCHER_STATE* state) {
    return dispatcher->rule == 0 ? state->order.length : dispatcher->work.cardinality;
}

/* Monitor held. Cancel a pending invocation belonging to this dispatcher.
 * Identity points to the submitting caller's original stored reference. */
static void cattr_remove_pending(DISPATCHER* dispatcher, POINTERW* identity) {
    CATTRLIB_DISPATCHER_STATE* state = (CATTRLIB_DISPATCHER_STATE*) dispatcher->state;
    if (dispatcher->rule != 0) {
        catrl_set_remove(&dispatcher->work, identity);
        return;
    }
    /* Cancellation is uncommon and may target any pending member. Rotate
     * exactly the original queue length, retaining relative FIFO order. */
    NUINT length = state->order.length;
    for (NUINT i = 0; i < length; ++i) {
        POINTERW member;
        catrl_queue_pop_front(&state->order, &member, (NUINT) sizeof(member));
        if (member != *identity) catrl_queue_push_back(&state->order, &member, (NUINT) sizeof(member));
    }
}

/* Monitor held, pending set nonempty. The rule is read-only/non-reentrant
 * and returns an opaque record reference, not the address of its Set slot.
 * Both paths remove the selected member from pending storage. */
static CATTRLIB_INVOCATION* cattr_select(DISPATCHER* dispatcher) {
    CATTRLIB_DISPATCHER_STATE* state = (CATTRLIB_DISPATCHER_STATE*) dispatcher->state;
    if (dispatcher->rule == 0) {
        POINTERW identity;
        catrl_queue_pop_front(&state->order, &identity, (NUINT) sizeof(identity));
        return (CATTRLIB_INVOCATION*) identity;
    }
    POINTER selected = dispatcher->rule(&dispatcher->work);
    POINTERW identity = (POINTERW) selected;
    /* Set removal validates membership before dereferencing the result.
     * Custom selection has no separate FIFO bookkeeping. */
    if (!catrl_set_remove(&dispatcher->work, &identity)) return 0;
    return (CATTRLIB_INVOCATION*) identity;
}

CATALYST_RESULT cattr_dispatcher_create(
    DISPATCHER* dispatcher,
    THREAD* thread,
    POINTER (*rule)(const SET*),
    NUINT capacity
) {
    dispatcher->thread = thread;
    dispatcher->rule = rule;
    dispatcher->state = 0;
    catrl_set_init(&dispatcher->work, (NUINT) sizeof(POINTERW));
    cattr_event_init(&dispatcher->submitted);
    cattr_event_init(&dispatcher->executing);
    cattr_event_init(&dispatcher->executed);
    cattr_event_init(&dispatcher->cancelled);
    cattr_event_init(&dispatcher->closed);
    if (capacity == 0) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x0A, 0x01, 3);
    RESULT monitor = cattr_platform_monitor_create(&dispatcher->state, TRUE);
    CATTRLIB_DISPATCHER_STATE* state = (CATTRLIB_DISPATCHER_STATE*) dispatcher->state;
    if (state != 0) {
        state->closed = TRUE;
        state->polling = FALSE;
        state->waiters = 0;
        catrl_pool_init(&state->pool, (NUINT) sizeof(CATTRLIB_INVOCATION));
        catrl_queue_init(&state->order, (NUINT) sizeof(POINTERW));
    }
    if (!status_code_is_success(monitor.status)) return RESULT(monitor.status, 0x0A, 0x06, monitor.detail);
    RESULT pool = catrl_pool_expand(&state->pool, capacity);
    if (!status_code_is_success(pool.status)) return RESULT(pool.status, 0x0A, 0x03, pool.detail);
    if (rule == 0) {
        RESULT order = catrl_queue_expand(&state->order, capacity);
        if (!status_code_is_success(order.status)) return RESULT(order.status, 0x0A, 0x05, order.detail);
    } else {
        RESULT set = catrl_set_expand(&dispatcher->work, capacity);
        if (!status_code_is_success(set.status)) return RESULT(set.status, 0x0A, 0x04, set.detail);
    }
    state->closed = FALSE;
    return RESULT(STATUS_CODE_SUCCESS, 0x0A, 0x07, 0);
}

struct CATTRLIB_SUBMISSION {
    DISPATCHER* dispatcher;
    POINTERX operation;
    POINTERW arguments;
    BOOL awaited;
    /* Store the reference in the same type and representation used by the
     * Set and Queue; an awaited caller retains it through cancellation. */
    POINTERW invocation;
};

/* All waiters enroll under the same lock used to change their predicates.
 * A notification with no enrolled waiter cannot be observed. */
static inline void cattr_notify_waiters(CATTRLIB_DISPATCHER_STATE* state) {
    if (state->waiters != 0) cattr_platform_monitor_notify(state->monitor);
}

static inline RESULT cattr_wait(CATTRLIB_DISPATCHER_STATE* state, NUINT timeout, BOOL (*ready)(POINTERW), POINTERW arguments) {
    if (ready(arguments)) return RESULT(STATUS_CODE_SUCCESS, 0x08, 0x01, 0);
    if (timeout == 0) return RESULT(STATUS_CODE_ERROR_TIMEOUT, 0x08, 0x02, 0);
    ++state->waiters;
    RESULT result = cattr_platform_monitor_wait(state->monitor, timeout, ready, arguments);
    --state->waiters;
    return RESULT(result.status, 0x08, 0x03, result.detail);
}

/* Enter and return locked. Admit once; invoke subscribers outside the monitor.
 * Awaited records remain owned by the submitter across notification. */
static BOOL cattr_submission_ready(POINTERW arguments) {
    CATTRLIB_SUBMISSION* submission = (CATTRLIB_SUBMISSION*) arguments;
    DISPATCHER* dispatcher = submission->dispatcher;
    CATTRLIB_DISPATCHER_STATE* state = (CATTRLIB_DISPATCHER_STATE*) dispatcher->state;
    if (submission->invocation == 0) {
        if (state->closed) return TRUE;
        NUINT index;
        if (!catrl_pool_acquire(&state->pool, &index)) return FALSE;
        CATTRLIB_INVOCATION* invocation = (CATTRLIB_INVOCATION*) catrl_pool_slot(&state->pool, index);
        invocation->operation = submission->operation;
        invocation->arguments = submission->arguments;
        invocation->index = index;
        invocation->awaited = submission->awaited;
        invocation->stage = INVOCATION_PENDING;
        submission->invocation = invocation;
        if (dispatcher->rule == 0) catrl_queue_push_back(&state->order, &submission->invocation, (NUINT) sizeof(submission->invocation));
        else catrl_set_append_known(&dispatcher->work, &submission->invocation);
        if (state->waiters != 0 && cattr_pending_count(dispatcher, state) == 1) cattr_platform_monitor_notify(state->monitor);
        if (dispatcher->submitted.subscribers.length != 0) {
            cattr_platform_monitor_unlock(state->monitor);
            cattr_event_invoke(&dispatcher->submitted, dispatcher);
            cattr_platform_monitor_lock(state->monitor);
        }
        /* Asynchronous records may already have been released or reused. */
    }
    if (!submission->awaited) return TRUE;
    const CATTRLIB_INVOCATION* invocation = (const CATTRLIB_INVOCATION*) submission->invocation;
    return invocation->stage != INVOCATION_PENDING ? TRUE : FALSE;
}

/* An awaited running invocation cannot release its borrowed arguments until
 * completion, even if a native wait fails or its original deadline expires. */
static BOOL cattr_invocation_finished(POINTERW arguments) {
    return ((CATTRLIB_INVOCATION*) arguments)->stage != INVOCATION_RUNNING ? TRUE : FALSE;
}

/* The monitor is held and the cancelled invocation no longer occupies a slot. */
static inline RESULT cattr_report_cancelled(DISPATCHER* dispatcher, CATTRLIB_DISPATCHER_STATE* state, STATUS_CODE status, DETAIL_CODE detail) {
    cattr_platform_monitor_unlock(state->monitor);
    if (dispatcher->cancelled.subscribers.length != 0) cattr_event_invoke(&dispatcher->cancelled, dispatcher);
    return RESULT(status, 0x0B, 0x06, detail);
}

CATALYST_RESULT cattr_dispatcher_submit(DISPATCHER* dispatcher, POINTERX operation, POINTERW arguments, BOOL wait, NUINT timeout) {
    CATTRLIB_DISPATCHER_STATE* state = (CATTRLIB_DISPATCHER_STATE*) dispatcher->state;
    cattr_platform_monitor_lock(state->monitor);
    if (state->closed) {
        cattr_platform_monitor_unlock(state->monitor);
        return RESULT(STATUS_CODE_ERROR_INVALID_STATE, 0x0B, 0x01, 0);
    }
    const CATTRLIB_THREAD_STATE* thread = (const CATTRLIB_THREAD_STATE*) dispatcher->thread->state;
    if (thread->stage == THREAD_JOINED || thread->stage == THREAD_CLEANUP) {
        cattr_platform_monitor_unlock(state->monitor);
        return RESULT(STATUS_CODE_ERROR_INVALID_STATE, 0x0B, 0x0A, 0);
    }
    /* Work already on the associated thread needs no dispatch selection. */
    if (cattr_thread_is_current(dispatcher->thread)) {
        cattr_platform_monitor_unlock(state->monitor);
        ((void (*)(POINTERW)) operation)(arguments);
        return RESULT(STATUS_CODE_SUCCESS, 0x0B, 0x02, 0);
    }
    /* Without a submitted handler, the monitor stays locked from admission
     * through a zero-timeout cancellation. Nobody can observe a pending slot.
     * Full admission still has its distinct timeout result and no cancellation. */
    if (wait && timeout == 0 && dispatcher->submitted.subscribers.length == 0 && state->pool.cardinality < state->pool.capacity) {
        return cattr_report_cancelled(dispatcher, state, STATUS_CODE_ERROR_TIMEOUT, 0);
    }
    CATTRLIB_SUBMISSION submission;
    RESULT admission;
    CATTRLIB_INVOCATION* invocation = 0;
    if (timeout == 0 && state->pool.cardinality == state->pool.capacity) {
        /* With ownership and no admission budget, nothing can free a slot. */
        admission.status = STATUS_CODE_ERROR_TIMEOUT;
        admission.detail = 0;
    } else {
        submission.dispatcher = dispatcher;
        submission.operation = operation;
        submission.arguments = arguments;
        submission.awaited = wait;
        submission.invocation = 0;
        admission = cattr_wait(state, timeout, cattr_submission_ready, &submission);
        invocation = (CATTRLIB_INVOCATION*) submission.invocation;
    }
    if (invocation == 0) {
        cattr_platform_monitor_unlock(state->monitor);
        if (!status_code_is_success(admission.status)) return RESULT(admission.status, 0x0B, 0x03, admission.detail);
        return RESULT(STATUS_CODE_ERROR_INTERRUPTED, 0x0B, 0x04, 0);
    }
    if (!wait) {
        cattr_platform_monitor_unlock(state->monitor);
        return RESULT(STATUS_CODE_SUCCESS, 0x0B, 0x05, 0);
    }
    if (invocation->stage == INVOCATION_PENDING) {
        cattr_remove_pending(dispatcher, &submission.invocation);
        BOOL was_full = state->pool.cardinality == state->pool.capacity ? TRUE : FALSE;
        catrl_pool_release(&state->pool, invocation->index);
        if (was_full) cattr_notify_waiters(state);
        return cattr_report_cancelled(dispatcher, state, admission.status, admission.detail);
    }
    RESULT completion = admission;
    if (completion.status == STATUS_CODE_ERROR_TIMEOUT) completion = RESULT(STATUS_CODE_SUCCESS, 0, 0, 0);
    while (invocation->stage == INVOCATION_RUNNING) {
        RESULT change = cattr_wait(state, CATALYST_NUINT_MAX, cattr_invocation_finished, invocation);
        if (!status_code_is_success(change.status)) {
            if (status_code_is_success(completion.status) || change.status > completion.status) completion = change;
            if (invocation->stage == INVOCATION_RUNNING) {
                cattr_platform_monitor_unlock(state->monitor);
                cattr_platform_yield();
                cattr_platform_monitor_lock(state->monitor);
            }
        }
    }
    BOOL cancelled = invocation->stage == INVOCATION_CANCELLED ? TRUE : FALSE;
    BOOL was_full = state->pool.cardinality == state->pool.capacity ? TRUE : FALSE;
    catrl_pool_release(&state->pool, invocation->index);
    if (was_full) cattr_notify_waiters(state);
    cattr_platform_monitor_unlock(state->monitor);
    if (!status_code_is_success(completion.status)) return RESULT(completion.status, 0x0B, 0x07, completion.detail);
    if (cancelled) return RESULT(STATUS_CODE_ERROR_INTERRUPTED, 0x0B, 0x08, 0);
    return RESULT(STATUS_CODE_SUCCESS, 0x0B, 0x09, 0);
}

void cattr_dispatcher_inspect(POINTER submission, POINTERX* operation, POINTERW* arguments) {
    const CATTRLIB_INVOCATION* invocation = (const CATTRLIB_INVOCATION*) submission;
    *operation = invocation->operation;
    *arguments = invocation->arguments;
}

CATALYST_NUINT cattr_dispatcher_count(const DISPATCHER* dispatcher) {
    CATTRLIB_DISPATCHER_STATE* state = (CATTRLIB_DISPATCHER_STATE*) dispatcher->state;
    cattr_platform_monitor_lock(state->monitor);
    NUINT count = cattr_pending_count(dispatcher, state);
    cattr_platform_monitor_unlock(state->monitor);
    return count;
}

/* Monitor held. Close also satisfies the predicate, interrupting the wait. */
static BOOL cattr_work_available(POINTERW arguments) {
    DISPATCHER* dispatcher = (DISPATCHER*) arguments;
    CATTRLIB_DISPATCHER_STATE* state = (CATTRLIB_DISPATCHER_STATE*) dispatcher->state;
    return state->closed || cattr_pending_count(dispatcher, state) != 0 ? TRUE : FALSE;
}

CATALYST_RESULT cattr_dispatcher_wait(DISPATCHER* dispatcher, NUINT timeout) {
    if (!cattr_thread_is_current(dispatcher->thread)) return RESULT(STATUS_CODE_ERROR_INVALID_STATE, 0x0D, 0x01, 0);
    CATTRLIB_DISPATCHER_STATE* state = (CATTRLIB_DISPATCHER_STATE*) dispatcher->state;
    cattr_platform_monitor_lock(state->monitor);
    RESULT wait = cattr_wait(state, timeout, cattr_work_available, dispatcher);
    BOOL closed = state->closed;
    cattr_platform_monitor_unlock(state->monitor);
    if (!status_code_is_success(wait.status)) return RESULT(wait.status, 0x0D, 0x02, wait.detail);
    if (closed) return RESULT(STATUS_CODE_ERROR_INTERRUPTED, 0x0D, 0x03, 0);
    return RESULT(STATUS_CODE_SUCCESS, 0x0D, 0x04, 0);
}

CATALYST_RESULT cattr_dispatcher_poll(DISPATCHER* dispatcher) {
    if (!cattr_thread_is_current(dispatcher->thread)) return RESULT(STATUS_CODE_ERROR_INVALID_STATE, 0x0E, 0x01, 0);
    CATTRLIB_DISPATCHER_STATE* state = (CATTRLIB_DISPATCHER_STATE*) dispatcher->state;
    cattr_platform_monitor_lock(state->monitor);
    if (state->closed) {
        cattr_platform_monitor_unlock(state->monitor);
        return RESULT(STATUS_CODE_ERROR_INTERRUPTED, 0x0E, 0x02, 0);
    }
    if (state->polling) {
        cattr_platform_monitor_unlock(state->monitor);
        return RESULT(STATUS_CODE_ERROR_INVALID_STATE, 0x0E, 0x03, 0);
    }
    if (cattr_pending_count(dispatcher, state) == 0) {
        cattr_platform_monitor_unlock(state->monitor);
        return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x0E, 0x04, 0);
    }
    CATTRLIB_INVOCATION* invocation = cattr_select(dispatcher);
    if (invocation == 0) {
        cattr_platform_monitor_unlock(state->monitor);
        return RESULT(STATUS_CODE_ERROR_INVALID_STATE, 0x0E, 0x05, 0);
    }
    invocation->stage = INVOCATION_RUNNING;
    state->polling = TRUE;
    /* Completion or the original deadline will wake the awaited caller.
     * Starting work does not release a pool slot. */
    cattr_platform_monitor_unlock(state->monitor);
    if (dispatcher->executing.subscribers.length != 0) cattr_event_invoke(&dispatcher->executing, dispatcher);
    ((void (*)(POINTERW)) invocation->operation)(invocation->arguments);
    if (dispatcher->executed.subscribers.length != 0) cattr_event_invoke(&dispatcher->executed, dispatcher);
    cattr_platform_monitor_lock(state->monitor);
    invocation->stage = INVOCATION_FINISHED;
    BOOL notify = invocation->awaited;
    if (!invocation->awaited) {
        notify = state->pool.cardinality == state->pool.capacity ? TRUE : FALSE;
        catrl_pool_release(&state->pool, invocation->index);
    }
    state->polling = FALSE;
    if (notify) cattr_notify_waiters(state);
    cattr_platform_monitor_unlock(state->monitor);
    return RESULT(STATUS_CODE_SUCCESS, 0x0E, 0x06, 0);
}

/* Monitor held. Pending awaited records remain owned by their submitting
 * callers until they observe cancellation; asynchronous records can be freed. */
static inline void cattr_cancel_invocation(CATTRLIB_DISPATCHER_STATE* state, CATTRLIB_INVOCATION* invocation) {
    if (invocation->awaited) invocation->stage = INVOCATION_CANCELLED;
    else catrl_pool_release(&state->pool, invocation->index);
}

CATALYST_RESULT cattr_dispatcher_close(DISPATCHER* dispatcher) {
    CATTRLIB_DISPATCHER_STATE* state = (CATTRLIB_DISPATCHER_STATE*) dispatcher->state;
    cattr_platform_monitor_lock(state->monitor);
    if (state->closed) {
        cattr_platform_monitor_unlock(state->monitor);
        return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x0F, 0x01, 0);
    }
    state->closed = TRUE;
    NUINT cancelled = cattr_pending_count(dispatcher, state);
    if (dispatcher->rule == 0) {
        POINTERW identity;
        while (catrl_queue_pop_front(&state->order, &identity, (NUINT) sizeof(identity))) {
            cattr_cancel_invocation(state, (CATTRLIB_INVOCATION*) identity);
        }
    } else {
        const BYTE* members = (const BYTE*) dispatcher->work.data;
        for (NUINT i = 0; i < dispatcher->work.cardinality; ++i) {
            cattr_cancel_invocation(state, cattr_invocation_at(members + (NUINT) (i * dispatcher->work.size)));
        }
        catrl_set_clear(&dispatcher->work);
    }
    cattr_notify_waiters(state);
    cattr_platform_monitor_unlock(state->monitor);
    /* Pending records may already have been reclaimed by their awaiters.
     * Report each cancellation without borrowing any invocation record. */
    if (dispatcher->cancelled.subscribers.length != 0) {
        for (; cancelled != 0; --cancelled) {
            cattr_event_invoke(&dispatcher->cancelled, dispatcher);
        }
    }
    if (dispatcher->closed.subscribers.length != 0) cattr_event_invoke(&dispatcher->closed, dispatcher);
    return RESULT(STATUS_CODE_SUCCESS, 0x0F, 0x02, 0);
}

CATALYST_RESULT cattr_dispatcher_free(DISPATCHER* dispatcher) {
    if (dispatcher->state == 0) return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x10, 0x01, 0);
    CATTRLIB_DISPATCHER_STATE* state = (CATTRLIB_DISPATCHER_STATE*) dispatcher->state;
    /* Close and external quiescence precede free; partial creation/release
     * remains retryable, and no further dispatcher access is permitted. */
    if (!state->closed) return RESULT(STATUS_CODE_ERROR_INVALID_STATE, 0x10, 0x02, 0);
    if (dispatcher->rule == 0) {
        RESULT order = catrl_queue_free(&state->order);
        if (!status_code_is_success(order.status)) return RESULT(order.status, 0x10, 0x05, order.detail);
    } else {
        RESULT set = catrl_set_free(&dispatcher->work);
        if (!status_code_is_success(set.status)) return RESULT(set.status, 0x10, 0x04, set.detail);
    }
    RESULT pool = catrl_pool_free(&state->pool);
    if (!status_code_is_success(pool.status)) return RESULT(pool.status, 0x10, 0x06, pool.detail);
    if (dispatcher->submitted.subscribers.data != 0) {
        RESULT submitted = cattr_event_free(&dispatcher->submitted);
        if (!status_code_is_success(submitted.status)) return RESULT(submitted.status, 0x10, 0x09, submitted.detail);
    }
    if (dispatcher->executing.subscribers.data != 0) {
        RESULT executing = cattr_event_free(&dispatcher->executing);
        if (!status_code_is_success(executing.status)) return RESULT(executing.status, 0x10, 0x0A, executing.detail);
    }
    if (dispatcher->executed.subscribers.data != 0) {
        RESULT executed = cattr_event_free(&dispatcher->executed);
        if (!status_code_is_success(executed.status)) return RESULT(executed.status, 0x10, 0x0B, executed.detail);
    }
    if (dispatcher->cancelled.subscribers.data != 0) {
        RESULT cancelled = cattr_event_free(&dispatcher->cancelled);
        if (!status_code_is_success(cancelled.status)) return RESULT(cancelled.status, 0x10, 0x0C, cancelled.detail);
    }
    if (dispatcher->closed.subscribers.data != 0) {
        RESULT closed = cattr_event_free(&dispatcher->closed);
        if (!status_code_is_success(closed.status)) return RESULT(closed.status, 0x10, 0x0D, closed.detail);
    }
    RESULT release = cattr_platform_monitor_free(&dispatcher->state, state->monitor);
    if (!status_code_is_success(release.status)) return RESULT(release.status, 0x10, 0x03, release.detail);
    dispatcher->thread = 0;
    dispatcher->rule = 0;
    dispatcher->state = 0;
    return RESULT(STATUS_CODE_SUCCESS, 0x10, 0x08, 0);
}
