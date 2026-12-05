#include <cstdio>
#include "cattrlib.hpp"

using namespace catalyst;

static BOOL matches(CATALYST_RESULT result, STATUS_CODE status, CONTEXT_CODE context, OPERATION_CODE operation, DETAIL_CODE detail = 0) {
    return result.status == status && result.context == context && result.operation == operation && result.detail == detail ? TRUE : FALSE;
}

static BOOL check(int* failed, BOOL passed, const char* name) {
    std::printf("%s: %s\n", passed ? "PASS" : "FAIL", name);
    if (!passed) ++*failed;
    return passed;
}

struct EVENT_OUTPUT {
    BYTE values[8];
    BYTE length;
};

static void event_record(POINTERW context, POINTERW arguments) {
    EVENT_OUTPUT* output = (EVENT_OUTPUT*) arguments;
    if (output->length < (BYTE) 8) {
        output->values[output->length] = context == 0 ? (BYTE) 0 : *(BYTE*) context;
        ++output->length;
    }
}

static void event_record_alternate(POINTERW context, POINTERW arguments) {
    EVENT_OUTPUT* output = (EVENT_OUTPUT*) arguments;
    if (output->length < (BYTE) 8) {
        output->values[output->length] = (BYTE) (*(BYTE*) context + (BYTE) 10);
        ++output->length;
    }
}

static BOOL event_output_matches(const EVENT_OUTPUT* output, const BYTE* values, BYTE length) {
    if (output->length != length) return FALSE;
    for (BYTE i = 0; i < length; ++i) {
        if (output->values[i] != values[i]) return FALSE;
    }
    return TRUE;
}

static void test_events(int* failed) {
    std::printf("\nEvent subscriptions and invocation\n");
    EVENT event;
    BYTE first = 1, second = 2, third = 3, absent = 4;
    EVENT_OUTPUT output;
    output.length = 0;
    event_init(&event);
    check(failed, event.subscribers.data == 0 && event.subscribers.length == 0 &&
        event.subscribers.capacity == 0 && event.subscribers.size == (NUINT) sizeof(SUBSCRIBER),
        "event initialized without allocation");
    cattr_event_invoke(&event, &output);
    check(failed, output.length == 0, "empty event invocation");
    check(failed, !event_unsubscribe(&event, (POINTERX) event_record, &first), "empty event removal");
    check(failed, matches(cattr_event_free(&event), STATUS_CODE_SUCCESS_NOOP, 0x12, 0x01), "empty event free");

    // Repeat a procedure/context pair with distinct subscribers between copies.
    // Each insertion exercises the same public C ABI through both interfaces.
    const SUBSCRIBER subscribers[] = {
        { (POINTERX) event_record, &first },
        { (POINTERX) event_record, &second },
        { (POINTERX) event_record, &first },
        { (POINTERX) event_record_alternate, &first },
        { (POINTERX) event_record, &third },
        { (POINTERX) event_record, 0 }
    };
    for (BYTE i = 0; i < (BYTE) 6; ++i) {
        RESULT result = i == 0 ?
            cattr_event_subscribe(&event, subscribers[i].operation, subscribers[i].context) :
            event_subscribe(&event, subscribers[i].operation, subscribers[i].context);
        if (!check(failed, matches(result, STATUS_CODE_SUCCESS, 0x11, 0x03), "append subscriber")) {
            event_free(&event);
            return;
        }
    }
    check(failed, event.subscribers.length == 6 && event.subscribers.capacity >= 6, "event capacity expands");
    const BYTE original[] = { 1, 2, 1, 11, 3, 0 };
    event_invoke(&event, &output);
    check(failed, event_output_matches(&output, original, 6), "subscription order, context and duplicate invocation");
    output.length = 0;
    EVENT_OUTPUT other;
    other.length = 0;
    cattr_event_invoke(&event, &other);
    check(failed, event_output_matches(&other, original, 6) && output.length == 0, "persistent subscribers and new invocation arguments");

    NUINT capacity = event.subscribers.capacity;
    check(failed, !cattr_event_unsubscribe(&event, (POINTERX) event_record, &absent), "absent context");
    check(failed, !event_unsubscribe(&event, (POINTERX) event_record_alternate, &second), "absent operation/context pair");
    check(failed, cattr_event_unsubscribe(&event, (POINTERX) event_record, &first), "remove last matching duplicate");
    const BYTE remaining[] = { 1, 2, 11, 3, 0 };
    event_invoke(&event, &output);
    check(failed, event_output_matches(&output, remaining, 5) && event.subscribers.capacity == capacity,
        "removal preserves order and capacity");

    check(failed, event_unsubscribe(&event, (POINTERX) event_record_alternate, &first), "remove different operation with same context");
    check(failed, event_unsubscribe(&event, (POINTERX) event_record, &first), "remove remaining duplicate");
    check(failed, !event_unsubscribe(&event, (POINTERX) event_record, &first), "duplicate exhausted");
    check(failed, event_unsubscribe(&event, (POINTERX) event_record, 0), "remove null context");
    check(failed, event_unsubscribe(&event, (POINTERX) event_record, &second), "remove first remaining subscriber");
    check(failed, event_unsubscribe(&event, (POINTERX) event_record, &third), "remove final subscriber");
    output.length = 0;
    event_invoke(&event, &output);
    check(failed, output.length == 0 && event.subscribers.length == 0 && event.subscribers.capacity == capacity,
        "empty retained allocation");

    check(failed, matches(event_free(&event), STATUS_CODE_SUCCESS, 0x12, 0x01), "release event allocation");
    check(failed, event.subscribers.data == 0 && event.subscribers.length == 0 && event.subscribers.capacity == 0 &&
        event.subscribers.size == (NUINT) sizeof(SUBSCRIBER), "free preserves reusable empty event");
    if (check(failed, matches(event_subscribe(&event, (POINTERX) event_record, &third),
            STATUS_CODE_SUCCESS, 0x11, 0x03), "reuse freed event")) {
        const BYTE reused[] = { 3 };
        event_invoke(&event, &output);
        check(failed, event_output_matches(&output, reused, 1), "invoke reused event");
    }
    check(failed, status_code_is_success(event_free(&event).status), "release reused event");
    check(failed, matches(event_free(&event), STATUS_CODE_SUCCESS_NOOP, 0x12, 0x01), "repeat event free");
}

struct TEST_STATE {
    DISPATCHER* dispatcher;
    PROCESS* process;
    THREAD* thread;
    BOOL identity;
    BYTE executed;
    RESULT outcome;
};

static void increment(POINTERW arguments) {
    ++((TEST_STATE*) arguments)->executed;
}

static void nested_increment(POINTERW arguments) {
    TEST_STATE* state = (TEST_STATE*) arguments;
    ++state->executed;
    state->outcome = dispatcher_submit(state->dispatcher, (POINTERX) increment, state, TRUE, 0);
}

static void worker(POINTERW arguments) {
    TEST_STATE* state = (TEST_STATE*) arguments;
    THREAD current;
    RESULT capture = thread_current(&current, state->process);
    if (status_code_is_success(capture.status)) {
        state->identity = thread_equals(&current, state->thread);
    }
    RESULT release = thread_free(&current);
    if (!status_code_is_success(capture.status)) {
        state->outcome = capture;
        return;
    }
    if (!status_code_is_success(release.status)) {
        state->outcome = release;
        return;
    }
    /* Idle timeout bounds the test even if a submission is lost. */
    for (;;) {
        state->outcome = dispatcher_wait(state->dispatcher, 5000);
        if (!status_code_is_success(state->outcome.status)) return;
        state->outcome = dispatcher_poll(state->dispatcher);
        if (!status_code_is_success(state->outcome.status)) return;
    }
}

/* Results and observations are read only after join. All queued arguments
 * remain alive until execution or cancellation. No platform timing helpers. */
struct ORDER_STATE {
    DISPATCHER* dispatcher;
    BYTE values[3];
    BYTE length;
    RESULT outcome;
};

struct ORDER_ARGUMENT {
    ORDER_STATE* state;
    BYTE value;
};

static void append_value(POINTERW arguments) {
    ORDER_ARGUMENT* item = (ORDER_ARGUMENT*) arguments;
    ORDER_STATE* state = item->state;
    if (state->length < (BYTE) 3) {
        state->values[state->length] = item->value;
    }
    ++state->length;
}

/* Select highest priority using only the public rule inspection contract. */
static POINTER select_last(const SET* work) {
    POINTERW selected = 0;
    BYTE priority = 0;
    for (NUINT i = 0; i < work->cardinality; ++i) {
        POINTERW candidate;
        catmm_copy(&candidate, (const BYTE*) work->data + (NUINT) (i * work->size), (NUINT) sizeof(candidate));
        POINTERX operation;
        POINTERW arguments;
        dispatcher_inspect(candidate, &operation, &arguments);
        if (operation != (POINTERX) append_value) continue;
        BYTE value = ((const ORDER_ARGUMENT*) arguments)->value;
        if (selected == 0 || value > priority) {
            selected = candidate;
            priority = value;
        }
    }
    return selected;
}

static void drain_three(POINTERW arguments) {
    ORDER_STATE* state = (ORDER_STATE*) arguments;
    for (BYTE i = 0; i < (BYTE) 3; ++i) {
        state->outcome = dispatcher_wait(state->dispatcher, 5000);
        if (!matches(state->outcome, STATUS_CODE_SUCCESS, 0x0D, 0x04)) return;
        state->outcome = dispatcher_poll(state->dispatcher);
        if (!matches(state->outcome, STATUS_CODE_SUCCESS, 0x0E, 0x06)) return;
    }
}

/* Fill before starting the worker, so saturation and rule selection cannot
 * depend on scheduling. Use both C ABI and C++ wrapper entry points. */
static BOOL test_order(int* failed, PROCESS* process, POINTER (*rule)(const SET*)) {
    std::printf("\n%s selection\n", rule == 0 ? "FIFO" : "Custom");
    THREAD thread;
    DISPATCHER dispatcher;
    ORDER_STATE state;
    state.dispatcher = &dispatcher;
    state.length = 0;
    state.outcome = RESULT(STATUS_CODE_ERROR, 0, 0, 0);
    ORDER_ARGUMENT items[3];
    for (BYTE i = 0; i < (BYTE) 3; ++i) {
        items[i].state = &state;
        items[i].value = (BYTE) (i + (BYTE) 1);
    }

    RESULT result = cattr_thread_create(&thread, process, (POINTERX) drain_three, &state);
    if (!check(failed, matches(result, STATUS_CODE_SUCCESS, 0x04, 0x03), "create ordering thread")) {
        thread_free(&thread);
        return TRUE;
    }
    result = cattr_dispatcher_create(&dispatcher, &thread, rule, 3);
    if (!check(failed, matches(result, STATUS_CODE_SUCCESS, 0x0A, 0x07), "create bounded dispatcher")) {
        dispatcher_free(&dispatcher);
        thread_free(&thread);
        return TRUE;
    }

    check(failed, rule == 0 ? (dispatcher.work.data == 0 && dispatcher.work.capacity == 0) :
        (dispatcher.work.data != 0 && dispatcher.work.capacity == 3), "allocate only the selected pending representation");
    check(failed, matches(cattr_dispatcher_submit(&dispatcher, (POINTERX) append_value, &items[0], FALSE, 0),
        STATUS_CODE_SUCCESS, 0x0B, 0x05), "enqueue first value");
    check(failed, matches(dispatcher_submit(&dispatcher, (POINTERX) append_value, &items[1], TRUE, 0),
        STATUS_CODE_ERROR_TIMEOUT, 0x0B, 0x06), "cancel pending tail with earlier work retained");
    check(failed, dispatcher_count(&dispatcher) == 1, "cancellation preserves earlier pending work");
    check(failed, matches(dispatcher_submit(&dispatcher, (POINTERX) append_value, &items[1], FALSE, 0),
        STATUS_CODE_SUCCESS, 0x0B, 0x05), "enqueue second value");
    check(failed, matches(dispatcher_submit(&dispatcher, (POINTERX) append_value, &items[2], FALSE, 0),
        STATUS_CODE_SUCCESS, 0x0B, 0x05), "enqueue third value");
    check(failed, cattr_dispatcher_count(&dispatcher) == 3, "dispatcher at capacity");
    check(failed, rule == 0 ? dispatcher.work.cardinality == 0 : dispatcher.work.cardinality == 3,
        "pending Set populated only for custom rules");
    check(failed, matches(dispatcher_submit(&dispatcher, (POINTERX) append_value, &items[0], FALSE, 0),
        STATUS_CODE_ERROR_TIMEOUT, 0x0B, 0x03), "full dispatcher rejects nonblocking admission");
    check(failed, matches(dispatcher_submit(&dispatcher, (POINTERX) append_value, &items[0], TRUE, 10),
        STATUS_CODE_ERROR_TIMEOUT, 0x0B, 0x03), "full dispatcher times out awaiting admission");
    check(failed, dispatcher_count(&dispatcher) == 3 && state.length == 0, "failed admissions preserve pending work");

    result = thread_start(&thread);
    if (check(failed, matches(result, STATUS_CODE_SUCCESS, 0x06, 0x03), "start ordering thread")) {
        if (!check(failed, matches(cattr_thread_wait(&thread), STATUS_CODE_SUCCESS, 0x07, 0x04), "join ordering thread")) return FALSE;
        check(failed, matches(state.outcome, STATUS_CODE_SUCCESS, 0x0E, 0x06), "worker completes three polls");
        check(failed, state.length == 3 && state.values[0] == (rule == 0 ? 1 : 3) &&
            state.values[1] == 2 && state.values[2] == (rule == 0 ? 3 : 1), "selected execution order");
        check(failed, dispatcher_count(&dispatcher) == 0, "all pending work removed");
        check(failed, matches(dispatcher_submit(&dispatcher, (POINTERX) append_value, &items[0], FALSE, 0),
            STATUS_CODE_ERROR_INVALID_STATE, 0x0B, 0x0A), "joined thread rejects submission");
    }
    check(failed, matches(dispatcher_close(&dispatcher), STATUS_CODE_SUCCESS, 0x0F, 0x02), "close ordering dispatcher");
    check(failed, matches(dispatcher_close(&dispatcher), STATUS_CODE_SUCCESS_NOOP, 0x0F, 0x01), "repeat close");
    check(failed, matches(dispatcher_submit(&dispatcher, (POINTERX) append_value, &items[0], FALSE, 0),
        STATUS_CODE_ERROR_INVALID_STATE, 0x0B, 0x01), "closed dispatcher rejects submission");
    check(failed, matches(dispatcher_free(&dispatcher), STATUS_CODE_SUCCESS, 0x10, 0x08), "free ordering dispatcher");
    check(failed, matches(dispatcher_free(&dispatcher), STATUS_CODE_SUCCESS_NOOP, 0x10, 0x01), "repeat dispatcher free");
    check(failed, matches(thread_free(&thread), STATUS_CODE_SUCCESS, 0x09, 0x05), "free ordering thread");
    check(failed, matches(thread_free(&thread), STATUS_CODE_SUCCESS_NOOP, 0x09, 0x01), "repeat thread free");
    return TRUE;
}

/* The associated thread observes pending work, then closes without polling.
 * The awaiting submitter must return interrupted, not execute the callback. */
static void cancel_worker(POINTERW arguments) {
    TEST_STATE* state = (TEST_STATE*) arguments;
    state->outcome = dispatcher_wait(state->dispatcher, 5000);
    if (matches(state->outcome, STATUS_CODE_SUCCESS, 0x0D, 0x04)) {
        state->outcome = dispatcher_close(state->dispatcher);
    }
}

/* Separate contexts avoid sharing mutable counters between event types.
 * Tests below assign each context a single emitting thread and read it only
 * after synchronous completion or join. */
struct DISPATCH_EVENT_COUNT {
    DISPATCHER* dispatcher;
    BYTE calls;
    BOOL valid;
};

static void count_dispatch_event(POINTERW context, POINTERW arguments) {
    DISPATCH_EVENT_COUNT* count = (DISPATCH_EVENT_COUNT*) context;
    if (arguments != count->dispatcher) count->valid = FALSE;
    // Querying the dispatcher from the hook must not deadlock.
    dispatcher_count(count->dispatcher);
    ++count->calls;
}

static BOOL subscribe_dispatch_counts(int* failed, DISPATCHER* dispatcher, DISPATCH_EVENT_COUNT* counts) {
    EVENT* events[] = { &dispatcher->submitted, &dispatcher->executing, &dispatcher->executed,
        &dispatcher->cancelled, &dispatcher->closed };
    BOOL success = TRUE;
    for (BYTE i = 0; i < (BYTE) 5; ++i) {
        counts[i].dispatcher = dispatcher;
        counts[i].calls = 0;
        counts[i].valid = TRUE;
        if (!check(failed, status_code_is_success(event_subscribe(events[i], (POINTERX) count_dispatch_event,
                &counts[i]).status), "subscribe cross-thread event")) success = FALSE;
    }
    return success;
}

static BOOL dispatch_counts_match(const DISPATCH_EVENT_COUNT* counts, BYTE submitted, BYTE executing, BYTE executed, BYTE cancelled, BYTE closed) {
    const BYTE expected[] = { submitted, executing, executed, cancelled, closed };
    for (BYTE i = 0; i < (BYTE) 5; ++i) {
        if (!counts[i].valid || counts[i].calls != expected[i]) return FALSE;
    }
    return TRUE;
}

static BOOL test_cancel(int* failed, PROCESS* process, POINTER (*rule)(const SET*)) {
    std::printf("\nAwaited cancellation\n");
    THREAD thread;
    DISPATCHER dispatcher;
    TEST_STATE state;
    state.dispatcher = &dispatcher;
    state.executed = 0;
    state.outcome = RESULT(STATUS_CODE_ERROR, 0, 0, 0);

    RESULT result = thread_create(&thread, process, (POINTERX) cancel_worker, &state);
    if (!check(failed, matches(result, STATUS_CODE_SUCCESS, 0x04, 0x03), "create cancellation thread")) {
        thread_free(&thread);
        return TRUE;
    }
    result = dispatcher_create(&dispatcher, &thread, rule, 1);
    if (!check(failed, matches(result, STATUS_CODE_SUCCESS, 0x0A, 0x07), "create cancellation dispatcher")) {
        dispatcher_free(&dispatcher);
        thread_free(&thread);
        return TRUE;
    }
    DISPATCH_EVENT_COUNT event_counts[5];
    BOOL subscribed = subscribe_dispatch_counts(failed, &dispatcher, event_counts);
    result = thread_start(&thread);
    if (check(failed, matches(result, STATUS_CODE_SUCCESS, 0x06, 0x03), "start cancellation thread")) {
        check(failed, matches(dispatcher_submit(&dispatcher, (POINTERX) increment, &state, TRUE, 5000),
            STATUS_CODE_ERROR_INTERRUPTED, 0x0B, 0x08), "close interrupts awaited submission");
        if (!check(failed, matches(thread_wait(&thread), STATUS_CODE_SUCCESS, 0x07, 0x04), "join cancellation thread")) return FALSE;
        check(failed, matches(state.outcome, STATUS_CODE_SUCCESS, 0x0F, 0x02), "worker closed dispatcher");
        check(failed, dispatcher_count(&dispatcher) == 0 && state.executed == 0, "cancelled invocation never executed");
        if (subscribed) check(failed, dispatch_counts_match(event_counts, 1, 0, 0, 1, 1),
            "awaited close emits one admission, cancellation and close notification");
    }
    check(failed, status_code_is_success(dispatcher_close(&dispatcher).status), "ensure dispatcher closed");
    check(failed, matches(dispatcher_free(&dispatcher), STATUS_CODE_SUCCESS, 0x10, 0x08), "free cancellation dispatcher");
    check(failed, matches(thread_free(&thread), STATUS_CODE_SUCCESS, 0x09, 0x05), "free cancellation thread");
    return TRUE;
}

/* Submit on a separate thread and join before inspecting queued state.
 * The associated thread deliberately does not poll until this returns. */
struct REMOTE_SUBMISSION {
    DISPATCHER* dispatcher;
    POINTERX operation;
    POINTERW arguments;
    RESULT outcome;
};

static void submit_remote_entry(POINTERW arguments) {
    REMOTE_SUBMISSION* submission = (REMOTE_SUBMISSION*) arguments;
    submission->outcome = dispatcher_submit(submission->dispatcher, submission->operation, submission->arguments, FALSE, 0);
}

static BOOL submit_remote(int* failed, PROCESS* process, DISPATCHER* dispatcher, POINTERX operation, POINTERW arguments, STATUS_CODE status = STATUS_CODE_SUCCESS, OPERATION_CODE code = 0x05) {
    REMOTE_SUBMISSION submission;
    submission.dispatcher = dispatcher;
    submission.operation = operation;
    submission.arguments = arguments;
    THREAD thread;
    if (!check(failed, status_code_is_success(thread_create(&thread, process, (POINTERX) submit_remote_entry, &submission).status), "create remote submitter")) {
        thread_free(&thread);
        return FALSE;
    }
    if (!check(failed, status_code_is_success(thread_start(&thread).status), "start remote submitter")) {
        thread_free(&thread);
        return FALSE;
    }
    if (!check(failed, status_code_is_success(thread_wait(&thread).status), "join remote submitter")) return FALSE;
    check(failed, matches(submission.outcome, status, 0x0B, code), "remote submission outcome");
    return check(failed, status_code_is_success(thread_free(&thread).status), "free remote submitter");
}

/* A separate submitting thread attempts synchronous zero-timeout work
 * while the associated thread deliberately does not poll. */
struct WRAP_CANCEL {
    DISPATCHER* dispatcher;
    ORDER_ARGUMENT* argument;
    RESULT outcome;
};

static void cancel_wrapped(POINTERW arguments) {
    WRAP_CANCEL* state = (WRAP_CANCEL*) arguments;
    state->outcome = dispatcher_submit(state->dispatcher, (POINTERX) append_value, state->argument, TRUE, 0);
}

static BOOL test_wrapped_cancel(int* failed, PROCESS* process) {
    std::printf("\nWrapped FIFO cancellation\n");
    THREAD current;
    if (!check(failed, status_code_is_success(thread_current(&current, process).status), "capture wrapped FIFO thread")) {
        thread_free(&current);
        return TRUE;
    }
    DISPATCHER dispatcher;
    if (!check(failed, status_code_is_success(dispatcher_create(&dispatcher, &current, 0, 3).status), "create wrapped FIFO")) {
        dispatcher_free(&dispatcher);
        thread_free(&current);
        return TRUE;
    }
    ORDER_STATE state;
    state.dispatcher = &dispatcher;
    state.length = 0;
    ORDER_ARGUMENT items[3];
    for (BYTE i = 0; i < (BYTE) 3; ++i) {
        items[i].state = &state;
        items[i].value = (BYTE) (i + (BYTE) 1);
    }
    for (BYTE i = 0; i < (BYTE) 2; ++i) {
        if (!submit_remote(failed, process, &dispatcher, (POINTERX) append_value, &items[i])) return FALSE;
    }
    check(failed, status_code_is_success(dispatcher_poll(&dispatcher).status), "advance FIFO head");
    if (!submit_remote(failed, process, &dispatcher, (POINTERX) append_value, &items[2])) return FALSE;
    WRAP_CANCEL cancellation;
    cancellation.dispatcher = &dispatcher;
    cancellation.argument = &items[0];
    THREAD submitter;
    RESULT created = thread_create(&submitter, process, (POINTERX) cancel_wrapped, &cancellation);
    if (check(failed, status_code_is_success(created.status), "create wrapped canceller") &&
        check(failed, status_code_is_success(thread_start(&submitter).status), "start wrapped canceller")) {
        if (!check(failed, status_code_is_success(thread_wait(&submitter).status), "join wrapped canceller")) return FALSE;
        check(failed, matches(cancellation.outcome, STATUS_CODE_ERROR_TIMEOUT, 0x0B, 0x06), "cancel wrapped tail");
    }
    check(failed, status_code_is_success(thread_free(&submitter).status), "free wrapped canceller");
    check(failed, dispatcher_count(&dispatcher) == 2, "retain two pending members");
    check(failed, status_code_is_success(dispatcher_poll(&dispatcher).status), "poll retained second member");
    check(failed, status_code_is_success(dispatcher_poll(&dispatcher).status), "poll retained third member");
    check(failed, state.length == 3 && state.values[0] == 1 && state.values[1] == 2 && state.values[2] == 3, "wrapped cancellation preserves FIFO order");
    for (BYTE i = 0; i < (BYTE) 3; ++i) {
        if (!submit_remote(failed, process, &dispatcher, (POINTERX) append_value, &items[i])) return FALSE;
    }
    check(failed, status_code_is_success(dispatcher_close(&dispatcher).status), "close wrapped FIFO");
    check(failed, dispatcher_count(&dispatcher) == 0 && state.length == 3, "close cancels all pending FIFO callbacks without executing them");
    check(failed, status_code_is_success(dispatcher_free(&dispatcher).status), "free wrapped FIFO");
    check(failed, status_code_is_success(thread_free(&current).status), "free wrapped FIFO thread");
    return TRUE;
}

struct PRODUCER {
    DISPATCHER* dispatcher;
    BYTE count;
    RESULT outcome;
};

static void count_producer(POINTERW arguments) {
    PRODUCER* producer = (PRODUCER*) arguments;
    ++producer->count;
}

static void submit_many(POINTERW arguments) {
    PRODUCER* producer = (PRODUCER*) arguments;
    /* Alternate asynchronous and awaited work; final awaited work establishes
     * completion of all earlier FIFO submissions from this producer. */
    for (BYTE i = 0; i < (BYTE) 64; ++i) {
        producer->outcome = dispatcher_submit(producer->dispatcher, (POINTERX) count_producer,
            producer, (BOOL) (i & (BYTE) 1), 5000);
        if (!status_code_is_success(producer->outcome.status)) return;
    }
}

static BOOL test_contention(int* failed, PROCESS* process, NUINT capacity) {
    std::printf("\nConcurrent producers\n");
    THREAD execution;
    DISPATCHER dispatcher;
    TEST_STATE state;
    state.dispatcher = &dispatcher;
    state.process = process;
    state.thread = &execution;
    state.identity = FALSE;
    RESULT created = thread_create(&execution, process, (POINTERX) worker, &state);
    if (!check(failed, status_code_is_success(created.status), "create contended worker")) {
        thread_free(&execution);
        return TRUE;
    }
    if (!check(failed, status_code_is_success(dispatcher_create(&dispatcher, &execution, 0, capacity).status), "create contended dispatcher")) {
        dispatcher_free(&dispatcher);
        thread_free(&execution);
        return TRUE;
    }
    if (check(failed, status_code_is_success(thread_start(&execution).status), "start contended worker")) {
        THREAD threads[4];
        PRODUCER producers[4];
        BYTE started = 0;
        for (BYTE i = 0; i < (BYTE) 4; ++i) {
            producers[i].dispatcher = &dispatcher;
            producers[i].count = 0;
            if (!check(failed, status_code_is_success(thread_create(&threads[i], process, (POINTERX) submit_many, &producers[i]).status), "create producer") ||
                !check(failed, status_code_is_success(thread_start(&threads[i]).status), "start producer")) {
                thread_free(&threads[i]);
                break;
            }
            ++started;
        }
        for (BYTE i = 0; i < started; ++i) {
            if (!check(failed, status_code_is_success(thread_wait(&threads[i]).status), "join producer")) return FALSE;
        }
        check(failed, status_code_is_success(dispatcher_close(&dispatcher).status), "close contended dispatcher");
        if (!check(failed, status_code_is_success(thread_wait(&execution).status), "join contended worker")) return FALSE;
        for (BYTE i = 0; i < started; ++i) {
            check(failed, status_code_is_success(producers[i].outcome.status) && producers[i].count == (BYTE) 64, "producer completed exactly 64 callbacks");
            check(failed, status_code_is_success(thread_free(&threads[i]).status), "free producer");
        }
        check(failed, dispatcher_count(&dispatcher) == 0, "no pending work after shutdown");
        check(failed, state.outcome.status == STATUS_CODE_ERROR_INTERRUPTED, "contended worker closed normally");
    } else {
        dispatcher_close(&dispatcher);
    }
    check(failed, status_code_is_success(dispatcher_free(&dispatcher).status), "free contended dispatcher");
    check(failed, status_code_is_success(thread_free(&execution).status), "free contended worker");
    return TRUE;
}

static POINTER reject_selection(const SET* work) {
    (void) work;
    return 0;
}

static BOOL test_invalid_rule(int* failed, PROCESS* process) {
    std::printf("\nInvalid custom selection\n");
    THREAD current;
    if (!check(failed, status_code_is_success(thread_current(&current, process).status), "capture rule thread")) {
        thread_free(&current);
        return TRUE;
    }
    DISPATCHER dispatcher;
    if (check(failed, status_code_is_success(dispatcher_create(&dispatcher, &current, reject_selection, 2).status), "create invalid rule dispatcher")) {
        TEST_STATE state;
        state.executed = 0;
        if (!submit_remote(failed, process, &dispatcher, (POINTERX) increment, &state)) return FALSE;
        check(failed, matches(dispatcher_poll(&dispatcher), STATUS_CODE_ERROR_INVALID_STATE, 0x0E, 0x05), "reject nonmember rule result");
        check(failed, dispatcher_count(&dispatcher) == 1 && state.executed == 0, "rejected rule preserves pending work");
        check(failed, status_code_is_success(dispatcher_close(&dispatcher).status) && state.executed == 0, "close cancels unselected work");
    }
    check(failed, status_code_is_success(dispatcher_free(&dispatcher).status), "free invalid rule dispatcher");
    check(failed, status_code_is_success(thread_free(&current).status), "free rule thread");
    return TRUE;
}

/* Event handlers query count to exercise invocation outside the monitor.
 * No subscription changes occur while dispatcher operations are active. */
struct DISPATCH_EVENT_LOG {
    DISPATCHER* dispatcher;
    BYTE values[12];
    BYTE length;
    BOOL valid;
};

struct DISPATCH_EVENT_CONTEXT {
    DISPATCH_EVENT_LOG* log;
    BYTE value;
};

static void record_dispatch_event(POINTERW context, POINTERW arguments) {
    DISPATCH_EVENT_CONTEXT* item = (DISPATCH_EVENT_CONTEXT*) context;
    DISPATCH_EVENT_LOG* log = item->log;
    if (arguments != log->dispatcher) {
        log->valid = FALSE;
        return;
    }
    NUINT pending = dispatcher_count(log->dispatcher);
    if ((item->value == 1 && pending == 0) ||
        (item->value == 5 && pending != 0)) log->valid = FALSE;
    if (log->length < (BYTE) 12) log->values[log->length++] = item->value;
    else log->valid = FALSE;
}

static void record_dispatch_work(POINTERW arguments) {
    DISPATCH_EVENT_LOG* log = (DISPATCH_EVENT_LOG*) arguments;
    if (log->length < (BYTE) 12) log->values[log->length++] = 6;
    else log->valid = FALSE;
}

static BOOL test_dispatcher_events(int* failed, PROCESS* process, POINTER (*rule)(const SET*)) {
    std::printf("\nDispatcher events (%s)\n", rule == 0 ? "FIFO" : "custom");
    THREAD current;
    if (!check(failed, status_code_is_success(thread_current(&current, process).status), "capture event thread")) {
        thread_free(&current);
        return TRUE;
    }
    DISPATCHER dispatcher;
    if (!check(failed, status_code_is_success(dispatcher_create(&dispatcher, &current, rule, 2).status),
            "create event dispatcher")) {
        dispatcher_free(&dispatcher);
        thread_free(&current);
        return TRUE;
    }
    DISPATCH_EVENT_LOG log;
    log.dispatcher = &dispatcher;
    log.length = 0;
    log.valid = TRUE;
    EVENT* events[] = { &dispatcher.submitted, &dispatcher.executing, &dispatcher.executed,
        &dispatcher.cancelled, &dispatcher.closed };
    DISPATCH_EVENT_CONTEXT contexts[5];
    for (BYTE i = 0; i < (BYTE) 5; ++i) {
        contexts[i].log = &log;
        contexts[i].value = (BYTE) (i + (BYTE) 1);
        if (!check(failed, events[i]->subscribers.length == 0 && events[i]->subscribers.capacity == 0,
                "dispatcher event initialized") ||
            !check(failed, status_code_is_success(event_subscribe(events[i], (POINTERX) record_dispatch_event,
                &contexts[i]).status), "subscribe dispatcher event")) {
            dispatcher_close(&dispatcher);
            dispatcher_free(&dispatcher);
            thread_free(&current);
            return TRUE;
        }
    }
    check(failed, dispatcher_poll(&dispatcher).status == STATUS_CODE_SUCCESS_NOOP, "empty poll has no events");
    check(failed, matches(dispatcher_submit(&dispatcher, (POINTERX) record_dispatch_work, &log, TRUE, 0),
        STATUS_CODE_SUCCESS, 0x0B, 0x02), "direct awaited submission");
    check(failed, matches(cattr_dispatcher_submit(&dispatcher, (POINTERX) record_dispatch_work, &log, FALSE, 0),
        STATUS_CODE_SUCCESS, 0x0B, 0x02), "direct asynchronous submission");
    check(failed, log.length == 2 && log.values[0] == 6 && log.values[1] == 6 &&
        dispatcher_count(&dispatcher) == 0, "direct submissions bypass events and pending work");
    if (!submit_remote(failed, process, &dispatcher, (POINTERX) record_dispatch_work, &log)) return FALSE;
    if (rule == 0) {
        check(failed, dispatcher_poll(&dispatcher).status == STATUS_CODE_SUCCESS, "execute one event work item");
        if (!submit_remote(failed, process, &dispatcher, (POINTERX) record_dispatch_work, &log)) return FALSE;
    } else {
        check(failed, dispatcher_poll(&dispatcher).status == STATUS_CODE_ERROR_INVALID_STATE, "failed selection has no execution events");
    }
    if (!submit_remote(failed, process, &dispatcher, (POINTERX) record_dispatch_work, &log)) return FALSE;
    if (!submit_remote(failed, process, &dispatcher, (POINTERX) record_dispatch_work, &log, STATUS_CODE_ERROR_TIMEOUT, 0x03)) return FALSE;
    check(failed, matches(dispatcher_submit(&dispatcher, (POINTERX) record_dispatch_work, &log, FALSE, CATALYST_NUINT_MAX),
        STATUS_CODE_SUCCESS, 0x0B, 0x02) && dispatcher_count(&dispatcher) == 2, "direct execution bypasses full pool and selection rule");
    check(failed, dispatcher_close(&dispatcher).status == STATUS_CODE_SUCCESS, "close cancels two work items");
    check(failed, dispatcher_close(&dispatcher).status == STATUS_CODE_SUCCESS_NOOP, "repeat close has no events");
    const BYTE fifo[] = { 6, 6, 1, 2, 6, 3, 1, 1, 6, 4, 4, 5 };
    const BYTE custom[] = { 6, 6, 1, 1, 6, 4, 4, 5 };
    const BYTE* expected = rule == 0 ? fifo : custom;
    BYTE length = rule == 0 ? (BYTE) sizeof(fifo) : (BYTE) sizeof(custom);
    BOOL valid = log.valid && log.length == length ? TRUE : FALSE;
    for (BYTE i = 0; valid && i < length; ++i) {
        if (log.values[i] != expected[i]) valid = FALSE;
    }
    check(failed, valid, "dispatcher event order, count and payload");
    check(failed, dispatcher_free(&dispatcher).status == STATUS_CODE_SUCCESS, "free dispatcher event storage");
    for (BYTE i = 0; i < (BYTE) 5; ++i) {
        check(failed, events[i]->subscribers.data == 0 && events[i]->subscribers.length == 0 &&
            events[i]->subscribers.capacity == 0, "dispatcher event released");
    }
    check(failed, status_code_is_success(thread_free(&current).status), "free event thread");
    return TRUE;
}

static BOOL start_sync_worker(int* failed, PROCESS* process, THREAD* thread, void (*entry)(POINTERW), POINTERW args) {
    if (check(failed, status_code_is_success(thread_create(thread, process, (POINTERX) entry, args).status), "create synchronization worker") &&
        check(failed, status_code_is_success(thread_start(thread).status), "start synchronization worker")) return TRUE;
    check(failed, status_code_is_success(thread_free(thread).status), "free unstarted synchronization worker");
    return FALSE;
}

static BOOL join_sync_worker(int* failed, THREAD* thread) {
    if (!check(failed, status_code_is_success(thread_wait(thread).status), "join synchronization worker")) return FALSE;
    check(failed, status_code_is_success(thread_free(thread).status), "free synchronization worker");
    return TRUE;
}

struct MUTEX_TEST {
    MUTEX* mutex;
    NUINT count;
    RESULT acquired;
    RESULT released;
};

static void mutex_test_worker(POINTERW args) {
    MUTEX_TEST* state = (MUTEX_TEST*) args;
    state->acquired = cattr_mutex_lock(state->mutex);
    if (!status_code_is_success(state->acquired.status)) return;
    ++state->count;
    state->released = mutex_unlock(state->mutex);
}

static void test_mutex(int* failed, PROCESS* process) {
    MUTEX mutex;
    RESULT created = cattr_mutex_create(&mutex);
    check(failed, matches(created, STATUS_CODE_SUCCESS, 0x13, 0x04), "mutex creation");
    if (status_code_is_success(created.status)) {
        RESULT acquired = mutex_lock(&mutex);
        check(failed, matches(acquired, STATUS_CODE_SUCCESS, 0x14, 0x02), "mutex acquire");
        if (status_code_is_success(acquired.status)) {
            MUTEX_TEST state = { &mutex, 0, RESULT(0, 0, 0, 0), RESULT(0, 0, 0, 0) };
            THREAD thread;
            BOOL started = start_sync_worker(failed, process, &thread, mutex_test_worker, &state);
            ++state.count;
            check(failed, matches(cattr_mutex_unlock(&mutex), STATUS_CODE_SUCCESS, 0x15, 0x02), "mutex release");
            if (started && join_sync_worker(failed, &thread)) {
                check(failed, matches(state.acquired, STATUS_CODE_SUCCESS, 0x14, 0x02), "mutex acquired by another thread");
                check(failed, matches(state.released, STATUS_CODE_SUCCESS, 0x15, 0x02) && state.count == 2, "mutex protects both updates");
            }
        }
        check(failed, matches(mutex_free(&mutex), STATUS_CODE_SUCCESS, 0x16, 0x04), "mutex free");
    } else {
        mutex_free(&mutex);
    }
    check(failed, matches(cattr_mutex_free(&mutex), STATUS_CODE_SUCCESS_NOOP, 0x16, 0x01), "mutex repeated free");
}

struct SEMAPHORE_TEST {
    SEMAPHORE* semaphore;
    RESULT waited;
};

static void semaphore_test_worker(POINTERW args) {
    SEMAPHORE_TEST* state = (SEMAPHORE_TEST*) args;
    state->waited = cattr_semaphore_wait(state->semaphore);
}

static void test_semaphore(int* failed, PROCESS* process) {
    SEMAPHORE semaphore;
    RESULT created = cattr_semaphore_create(&semaphore, 2);
    check(failed, matches(created, STATUS_CODE_SUCCESS, 0x17, 0x05), "semaphore initial permit count");
    if (status_code_is_success(created.status)) {
        check(failed, matches(semaphore_wait(&semaphore), STATUS_CODE_SUCCESS, 0x18, 0x02), "consume first initial permit");
        check(failed, matches(cattr_semaphore_wait(&semaphore), STATUS_CODE_SUCCESS, 0x18, 0x02), "consume second initial permit");
        check(failed, matches(cattr_semaphore_free(&semaphore), STATUS_CODE_SUCCESS, 0x1A, 0x04), "semaphore free after drain");
    } else {
        semaphore_free(&semaphore);
    }
    check(failed, matches(semaphore_free(&semaphore), STATUS_CODE_SUCCESS_NOOP, 0x1A, 0x01), "semaphore repeated free");

    created = semaphore_create(&semaphore, 0);
    check(failed, matches(created, STATUS_CODE_SUCCESS, 0x17, 0x05), "semaphore starts with no permits");
    if (status_code_is_success(created.status)) {
        SEMAPHORE_TEST state = { &semaphore, RESULT(0, 0, 0, 0) };
        THREAD thread;
        if (start_sync_worker(failed, process, &thread, semaphore_test_worker, &state)) {
            check(failed, matches(semaphore_post(&semaphore), STATUS_CODE_SUCCESS, 0x19, 0x03), "post to another thread without owning a permit");
            if (join_sync_worker(failed, &thread)) {
                check(failed, matches(state.waited, STATUS_CODE_SUCCESS, 0x18, 0x02), "consume the posted permit on another thread");
            }
        }
        check(failed, matches(semaphore_free(&semaphore), STATUS_CODE_SUCCESS, 0x1A, 0x04), "free zero-initialized semaphore after worker");
    } else {
        semaphore_free(&semaphore);
    }

    const NUINT contract_limit = TARGET_SIZEOF_VOID_P < 4 ? (NUINT) CATALYST_NUINT_MAX : (NUINT) 0x7FFFFFFFUL;
    if (contract_limit < (NUINT) CATALYST_NUINT_MAX) {
        created = semaphore_create(&semaphore, (NUINT) (contract_limit + (NUINT) 1));
        check(failed, matches(created, STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x17, 0x01, 1), "semaphore rejects count above contract maximum");
        check(failed, matches(semaphore_free(&semaphore), STATUS_CODE_SUCCESS_NOOP, 0x1A, 0x01), "rejection leaves semaphore empty");
    }

    created = semaphore_create(&semaphore, contract_limit);
#if TARGET_PLATFORM_LINUX
    // The Linux native limit may be lower than the public bound.
    if (matches(created, STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x17, 0x03, 1) ||
        matches(created, STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x17, 0x06, 1)) {
        check(failed, matches(semaphore_free(&semaphore), STATUS_CODE_SUCCESS_NOOP, 0x1A, 0x01), "native permit limit leaves semaphore empty");
        return;
    }
#endif
    check(failed, matches(created, STATUS_CODE_SUCCESS, 0x17, 0x05), "semaphore accepts contract maximum");
    if (status_code_is_success(created.status)) {
        check(failed, matches(cattr_semaphore_post(&semaphore), STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x19, 0x02), "post at maximum reports overflow");
        RESULT waited = semaphore_wait(&semaphore);
        check(failed, matches(waited, STATUS_CODE_SUCCESS, 0x18, 0x02), "overflow preserves available permits");
        if (status_code_is_success(waited.status)) {
            check(failed, matches(semaphore_post(&semaphore), STATUS_CODE_SUCCESS, 0x19, 0x03), "one consumed permit restores room for one post");
        }
        check(failed, matches(semaphore_post(&semaphore), STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x19, 0x02), "posting one permit restores the full count");
        check(failed, matches(semaphore_free(&semaphore), STATUS_CODE_SUCCESS, 0x1A, 0x04), "semaphore free with unspent permits");
    } else {
        semaphore_free(&semaphore);
    }
}

struct MONITOR_TEST {
    MONITOR* monitor;
    BOOL ready;
    BYTE arrived;
    BYTE expected;
    BYTE completed;
};

struct MONITOR_WAITER {
    MONITOR_TEST* state;
    RESULT waited;
};

static BOOL monitor_test_ready(POINTERW args) {
    return ((MONITOR_TEST*) args)->ready;
}

static BOOL monitor_test_arrived(POINTERW args) {
    MONITOR_TEST* state = (MONITOR_TEST*) args;
    return state->arrived == state->expected ? TRUE : FALSE;
}

static void monitor_test_worker(POINTERW args) {
    MONITOR_WAITER* worker = (MONITOR_WAITER*) args;
    MONITOR_TEST* state = worker->state;
    cattr_monitor_lock(state->monitor);
    ++state->arrived;
    monitor_notify_all(state->monitor);
    worker->waited = monitor_wait(state->monitor, 5000, monitor_test_ready, state);
    if (status_code_is_success(worker->waited.status)) ++state->completed;
    cattr_monitor_unlock(state->monitor);
}

static void test_monitor(int* failed, PROCESS* process) {
    MONITOR monitor;
    RESULT created = monitor_create(&monitor);
    check(failed, matches(created, STATUS_CODE_SUCCESS, 0x1B, 0x08), "monitor creation");
    if (!status_code_is_success(created.status)) {
        monitor_free(&monitor);
        return;
    }

#if TARGET_PLATFORM_WIN32
    const OPERATION_CODE timeout_operation = 0x0B;
    const OPERATION_CODE wake_operation = 0x0D;
#else
    const OPERATION_CODE timeout_operation = 0x05;
    const OPERATION_CODE wake_operation = 0x09;
#endif

    MONITOR_TEST state = { &monitor, FALSE, 0, 0, 0 };
    monitor_lock(&monitor);
    check(failed, matches(cattr_monitor_wait(&monitor, 0, monitor_test_ready, &state), STATUS_CODE_ERROR_TIMEOUT, 0x1C, 0x02), "monitor nonblocking wait reports false predicate");
    check(failed, matches(monitor_wait(&monitor, 10, monitor_test_ready, &state), STATUS_CODE_ERROR_TIMEOUT, 0x1C, timeout_operation), "monitor finite timeout reacquires ownership");
    state.ready = TRUE;
    check(failed, matches(monitor_wait(&monitor, 0, monitor_test_ready, &state), STATUS_CODE_SUCCESS, 0x1C, 0x01), "monitor nonblocking wait accepts true predicate");
    check(failed, matches(cattr_monitor_wait(&monitor, CATALYST_NUINT_MAX, monitor_test_ready, &state), STATUS_CODE_SUCCESS, 0x1C, 0x01), "monitor infinite budget accepts already-ready predicate");
    state.ready = FALSE;
    monitor_unlock(&monitor);

    THREAD threads[2];
    MONITOR_WAITER first = { &state, RESULT(0, 0, 0, 0) };
    MONITOR_WAITER second = { &state, RESULT(0, 0, 0, 0) };
    MONITOR_WAITER* waiters[] = { &first, &second };
    for (BYTE i = 0; i < (BYTE) 2; ++i) {
        if (!start_sync_worker(failed, process, &threads[i], monitor_test_worker, waiters[i])) break;
        ++state.expected;
    }
    monitor_lock(&monitor);
    if (state.expected != 0) {
        RESULT arrived = monitor_wait(&monitor, 5000, monitor_test_arrived, &state);
        check(failed, status_code_is_success(arrived.status) && state.arrived == state.expected && state.completed == 0, "monitor waiters enter while predicate is false");
    }
    // Acquiring this lock after each arrival means each waiter released it to wait.
    state.ready = TRUE;
    cattr_monitor_notify_all(&monitor);
    monitor_unlock(&monitor);
    for (BYTE i = 0; i < state.expected; ++i) {
        if (join_sync_worker(failed, &threads[i])) {
            check(failed, matches(waiters[i]->waited, STATUS_CODE_SUCCESS, 0x1C, wake_operation), "notified monitor waiter reacquires and rechecks predicate");
        }
    }
    check(failed, state.expected == 2 && state.completed == 2, "monitor broadcast releases both waiters");
    check(failed, matches(cattr_monitor_free(&monitor), STATUS_CODE_SUCCESS, 0x1D, 0x06), "monitor free");
    check(failed, matches(monitor_free(&monitor), STATUS_CODE_SUCCESS_NOOP, 0x1D, 0x05), "monitor repeated free");
}

int main() {
    int failed = 0;
    test_events(&failed);
    std::printf("Process and thread identity\n");
    PROCESS process;
    PROCESS other;
    RESULT result = process_current(&process);
    if (!check(&failed, matches(result, STATUS_CODE_SUCCESS, 0x01, 0x01), "capture process")) {
        process_free(&process);
        return 1;
    }
    result = process_current(&other);
    if (check(&failed, matches(result, STATUS_CODE_SUCCESS, 0x01, 0x01), "capture same process")) {
        check(&failed, process_equals(&process, &other), "process identity");
    }
    check(&failed, status_code_is_success(process_free(&other).status), "release other process");
    std::printf("\nMutex, semaphore and monitor\n");
    test_mutex(&failed, &process);
    test_semaphore(&failed, &process);
    test_monitor(&failed, &process);


    /* Zero capacity is a reported creation failure, and failed creation is freeable. */
    {
        THREAD current;
        result = thread_current(&current, &process);
        if (check(&failed, matches(result, STATUS_CODE_SUCCESS, 0x05, 0x04), "capture for failed creation")) {
            THREAD same;
            result = cattr_thread_current(&same, &process);
            if (check(&failed, matches(result, STATUS_CODE_SUCCESS, 0x05, 0x04), "second current thread capture")) {
                check(&failed, thread_equals(&current, &same) && thread_equals(&same, &same), "current thread equality");
            }
            check(&failed, status_code_is_success(thread_free(&same).status), "release second capture");
            DISPATCHER invalid;
            check(&failed, matches(dispatcher_create(&invalid, &current, 0, 0),
                STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x0A, 0x01, 3), "zero capacity rejected");
            check(&failed, matches(dispatcher_free(&invalid), STATUS_CODE_SUCCESS_NOOP, 0x10, 0x01), "free failed dispatcher");
        }
        check(&failed, status_code_is_success(thread_free(&current).status), "release capture");
    }

    /* A captured current thread can wait and poll without starting a worker.
     * Exercise a real finite timeout, empty polling, and direct self-submission. */
    {
        THREAD current;
        result = thread_current(&current, &process);
        if (check(&failed, matches(result, STATUS_CODE_SUCCESS, 0x05, 0x04), "capture current thread")) {
            DISPATCHER local;
            result = dispatcher_create(&local, &current, 0, 2);
            if (check(&failed, matches(result, STATUS_CODE_SUCCESS, 0x0A, 0x07), "create local dispatcher")) {
                check(&failed, matches(dispatcher_wait(&local, 10), STATUS_CODE_ERROR_TIMEOUT, 0x0D, 0x02), "finite monotonic wait");
                check(&failed, matches(dispatcher_poll(&local), STATUS_CODE_SUCCESS_NOOP, 0x0E, 0x04), "empty poll");
                TEST_STATE local_state;
                local_state.dispatcher = &local;
                local_state.executed = 0;
                check(&failed, matches(dispatcher_submit(&local, (POINTERX) increment, &local_state, TRUE, 0),
                    STATUS_CODE_SUCCESS, 0x0B, 0x02) && local_state.executed == 1, "same-thread awaited submission executes immediately");
                check(&failed, matches(cattr_dispatcher_submit(&local, (POINTERX) increment, &local_state, FALSE, CATALYST_NUINT_MAX),
                    STATUS_CODE_SUCCESS, 0x0B, 0x02) && local_state.executed == 2, "same-thread asynchronous submission executes immediately");
                check(&failed, matches(dispatcher_submit(&local, (POINTERX) nested_increment, &local_state, FALSE, 0),
                    STATUS_CODE_SUCCESS, 0x0B, 0x02) && matches(local_state.outcome, STATUS_CODE_SUCCESS, 0x0B, 0x02) &&
                    local_state.executed == 4, "nested direct execution");
                check(&failed, dispatcher_count(&local) == 0, "direct execution leaves no pending work");
                check(&failed, matches(dispatcher_poll(&local), STATUS_CODE_SUCCESS_NOOP, 0x0E, 0x04), "poll after direct execution");
                check(&failed, status_code_is_success(dispatcher_close(&local).status), "close local dispatcher");
                check(&failed, matches(dispatcher_submit(&local, (POINTERX) increment, &local_state, TRUE, 0),
                    STATUS_CODE_ERROR_INVALID_STATE, 0x0B, 0x01) && local_state.executed == 4, "closed dispatcher rejects direct execution");
            }
            check(&failed, status_code_is_success(dispatcher_free(&local).status), "release local dispatcher");
        }
        check(&failed, status_code_is_success(thread_free(&current).status), "release current thread");
    }

    std::printf("\nDuplicate submissions and worker lifecycle\n");
    THREAD thread;
    DISPATCHER dispatcher;
    TEST_STATE state;
    state.dispatcher = &dispatcher;
    state.process = &process;
    state.thread = &thread;
    state.identity = FALSE;
    state.executed = 0;
    result = thread_create(&thread, &process, (POINTERX) worker, &state);
    if (!check(&failed, matches(result, STATUS_CODE_SUCCESS, 0x04, 0x03), "create thread")) {
        thread_free(&thread);
        process_free(&process);
        return 1;
    }
    result = dispatcher_create(&dispatcher, &thread, 0, 4);
    if (!check(&failed, matches(result, STATUS_CODE_SUCCESS, 0x0A, 0x07), "create dispatcher")) {
        dispatcher_free(&dispatcher);
        thread_free(&thread);
        process_free(&process);
        return 1;
    }

    DISPATCH_EVENT_COUNT event_counts[5];
    BOOL subscribed = subscribe_dispatch_counts(&failed, &dispatcher, event_counts);
    check(&failed, matches(dispatcher_submit(&dispatcher, (POINTERX) increment, &state, TRUE, 0),
        STATUS_CODE_ERROR_TIMEOUT, 0x0B, 0x06), "pending synchronous timeout");
    if (subscribed) check(&failed, dispatch_counts_match(event_counts, 1, 0, 0, 1, 0),
        "zero-timeout admission and cancellation events");
    check(&failed, dispatcher_count(&dispatcher) == 0, "timeout removes invocation");
    check(&failed, matches(dispatcher_submit(&dispatcher, (POINTERX) increment, &state, FALSE, 0),
        STATUS_CODE_SUCCESS, 0x0B, 0x05), "first submission");
    check(&failed, matches(dispatcher_submit(&dispatcher, (POINTERX) increment, &state, FALSE, 0),
        STATUS_CODE_SUCCESS, 0x0B, 0x05), "duplicate executable submission");
    check(&failed, dispatcher_count(&dispatcher) == 2, "independent pending submissions");

    result = thread_start(&thread);
    if (check(&failed, matches(result, STATUS_CODE_SUCCESS, 0x06, 0x03), "start thread")) {
        /* FIFO ensures this awaited callback follows both asynchronous ones. */
        BOOL completed = check(&failed, matches(dispatcher_submit(&dispatcher, (POINTERX) increment, &state, TRUE, 5000),
            STATUS_CODE_SUCCESS, 0x0B, 0x09), "await third submission");
        if (completed && subscribed) check(&failed, dispatch_counts_match(event_counts, 4, 3, 3, 1, 0),
            "awaited completion includes executed notification");
        check(&failed, matches(dispatcher_close(&dispatcher), STATUS_CODE_SUCCESS, 0x0F, 0x02), "close dispatcher");
        result = thread_wait(&thread);
        if (!check(&failed, matches(result, STATUS_CODE_SUCCESS, 0x07, 0x04), "join thread")) return 1;
        check(&failed, state.identity, "worker sees published identity");
        check(&failed, state.executed == 3, "all three invocations executed");
        if (subscribed) check(&failed, dispatch_counts_match(event_counts, 4, 3, 3, 1, 1),
            "cross-thread dispatcher lifecycle notifications");
        check(&failed, matches(state.outcome, STATUS_CODE_ERROR_INTERRUPTED, 0x0D, 0x03)
            || matches(state.outcome, STATUS_CODE_ERROR_INTERRUPTED, 0x0E, 0x02), "close wakes worker");
        check(&failed, matches(thread_wait(&thread), STATUS_CODE_SUCCESS_NOOP, 0x07, 0x01), "repeat join");
    } else {
        dispatcher_close(&dispatcher);
    }
    check(&failed, matches(dispatcher_free(&dispatcher), STATUS_CODE_SUCCESS, 0x10, 0x08), "release dispatcher");
    check(&failed, matches(thread_free(&thread), STATUS_CODE_SUCCESS, 0x09, 0x05), "release thread");

    if (!test_dispatcher_events(&failed, &process, 0)) return 1;
    if (!test_dispatcher_events(&failed, &process, reject_selection)) return 1;
    if (!test_order(&failed, &process, 0)) return 1;
    if (!test_order(&failed, &process, select_last)) return 1;
    if (!test_cancel(&failed, &process, 0)) return 1;
    if (!test_cancel(&failed, &process, reject_selection)) return 1;
    if (!test_invalid_rule(&failed, &process)) return 1;
    if (!test_wrapped_cancel(&failed, &process)) return 1;
    if (!test_contention(&failed, &process, 2)) return 1;
    if (!test_contention(&failed, &process, 32)) return 1;

    check(&failed, matches(process_free(&process), STATUS_CODE_SUCCESS, 0x03, 0x02), "release process");
    check(&failed, matches(process_free(&process), STATUS_CODE_SUCCESS_NOOP, 0x03, 0x01), "repeat process free");
    std::printf("\nCATTRLIB: %d failed check(s)\n", failed);
    return failed != 0 ? 1 : 0;
}
