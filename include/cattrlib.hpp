#ifndef CATTRLIB_HPP
#define CATTRLIB_HPP
#include "catrllib.hpp"
#include "cattrlib.h"

namespace catalyst {

/* -------------------------------------------------------------------------------------------------
 * C++ API :: EXECUTION UNITS
 * ------------------------------------------------------------------------------------------------- */

/** A reference to executable instructions. */
typedef ::CATTRLIB_POINTERX POINTERX;

/* -------------------------------------------------------------------------------------------------
 * C++ API :: EVENTS
 * ------------------------------------------------------------------------------------------------- */

/** A reference to executable instructions bound to an optional context. */
typedef ::CATTRLIB_SUBSCRIBER SUBSCRIBER;
/** An ordered collection of subscribers invoked upon an occurrence. Owns its Array and borrows subscriber contexts. Do not copy or mutate its storage directly. Callers synchronize access; do not subscribe, unsubscribe or free during invocation. */
typedef ::CATTRLIB_EVENT EVENT;

/* -------------------------------------------------------------------------------------------------
 * C++ API :: THREADING STRUCTURES
 * ------------------------------------------------------------------------------------------------- */

/** A bounded flow of execution which transforms input into output. Owns its captured state; do not copy or free while a thread borrows it. */
typedef ::CATTRLIB_PROCESS PROCESS;
/** A path of execution contained within a process. Owns its state and borrows its process. Keep initialized objects and entry arguments live through execution and cleanup; do not copy or mutate them. */
typedef ::CATTRLIB_THREAD THREAD;
/** A mechanism which selects work for execution on an associated thread. Owns its internal storage and events; borrows the thread until free. Do not copy or mutate its bookkeeping. Subscribe/unsubscribe only with all dispatcher operations quiescent; do not independently invoke or release its events. Event handlers receive the dispatcher as arguments, run outside the monitor, may overlap across threads, and must return normally without blocking on dispatcher progress. Close admission before the associated thread stops servicing work. */
typedef ::CATTRLIB_DISPATCHER DISPATCHER;

/* -------------------------------------------------------------------------------------------------
 * C++ API :: EVENT OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/** Initialize unused event storage without allocation. */
inline void event_init(EVENT* event) {
    ::cattr_event_init(event);
}

/** Append a subscriber to an event, expanding as needed. Operation must reference a void (CATMMLIB_POINTERW, CATMMLIB_POINTERW) function. Keep borrowed contexts live through invocation. Duplicate subscriptions are permitted; failure preserves subscribers. */
inline RESULT event_subscribe(EVENT* event, POINTERX operation, POINTERW context) {
    return ::cattr_event_subscribe(event, operation, context);
}

/** Remove the last subscriber matching the executable reference and context. Return true if a subscriber was removed. */
inline BOOL event_unsubscribe(EVENT* event, POINTERX operation, POINTERW context) {
    return ::cattr_event_unsubscribe(event, operation, context);
}

/** Execute each subscriber in subscription order on the invoking thread, passing its context and the invocation arguments. Subscribers must return normally. */
inline void event_invoke(EVENT* event, POINTERW arguments) {
    ::cattr_event_invoke(event, arguments);
}

/** Release an initialized event, retaining it empty for reuse on success. Failure retains ownership for retry. */
inline RESULT event_free(EVENT* event) {
    return ::cattr_event_free(event);
}

/* -------------------------------------------------------------------------------------------------
 * C++ API :: PROCESS OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/** Retrieve the process associated with the current execution. */
inline RESULT process_current(PROCESS* process) {
    return ::cattr_process_current(process);
}

/** Determine whether two processes represent the same instance of execution. */
inline BOOL process_equals(const PROCESS* process1, const PROCESS* process2) {
    return ::cattr_process_equals(process1, process2);
}

/** Release the resources associated with a process. */
inline RESULT process_free(PROCESS* process) {
    return ::cattr_process_free(process);
}

/* -------------------------------------------------------------------------------------------------
 * C++ API :: THREAD OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/** Establish a thread within the current process. Entry must reference a void (CATMMLIB_POINTERW) function and return normally. Failed creation permits free only. */
inline RESULT thread_create(THREAD* thread, PROCESS* process, POINTERX entry, POINTERW arguments) {
    return ::cattr_thread_create(thread, process, entry, arguments);
}

/** Capture the thread associated with the current execution. The captured native identity must remain live until its last use (except free). */
inline RESULT thread_current(THREAD* thread, PROCESS* process) {
    return ::cattr_thread_current(thread, process);
}

/** Begin execution of a created thread. Serialize startup against other callers; entry may use the thread after native identity publication. Failed startup permits free only. */
inline RESULT thread_start(THREAD* thread) {
    return ::cattr_thread_start(thread);
}

/** Join a started thread from another thread. Serialize joining against external thread and dispatcher operations; the executing entry may continue until joined. */
inline RESULT thread_wait(THREAD* thread) {
    return ::cattr_thread_wait(thread);
}

/** Determine whether two threads represent the same instance of execution. Distinct captures are comparable only while their native identities remain live; a joined object equals only itself. */
inline BOOL thread_equals(const THREAD* thread1, const THREAD* thread2) {
    return ::cattr_thread_equals(thread1, thread2);
}

/** Release a captured, unstarted, joined or failed thread after all users and borrowing dispatchers are finished. */
inline RESULT thread_free(THREAD* thread) {
    return ::cattr_thread_free(thread);
}

/* -------------------------------------------------------------------------------------------------
 * C++ API :: DISPATCHER OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/** Establish a dispatcher with nonzero capacity and a dispatch rule. A null rule selects FIFO order using only the internal Queue. The work field is an empty, unallocated Set in FIFO mode; use dispatcher_count to obtain pending work in either mode. A custom rule receives a nonempty Set of opaque submission references and returns one member (not its storage address). It runs under the monitor and must not reenter the dispatcher or block on it. */
inline RESULT dispatcher_create(DISPATCHER* dispatcher, THREAD* thread, POINTER (*rule)(const SET*), NUINT capacity) {
    return ::cattr_dispatcher_create(dispatcher, thread, rule, capacity);
}

/** Submit an independent invocation for execution. Operation must reference a void (CATMMLIB_POINTERW) function. On the associated thread, awaited submission is invalid and asynchronous admission is nonblocking. Callers must avoid cyclic awaited dependencies between execution threads. Timeout is milliseconds (zero polls, NUINT_MAX is indefinite), covering admission and the pending interval; synchronous submitted handlers can extend the call, and initial admission handlers precede the timed native wait. Once an awaited callback starts, it and its executed handlers complete before return. Readiness observed on reacquiring the monitor wins a race with expiry; the timeout excludes acquiring the monitor. Arguments remain valid through execution or cancellation. Callbacks must return normally. */
inline RESULT dispatcher_submit(DISPATCHER* dispatcher, POINTERX operation, POINTERW arguments, BOOL wait, NUINT timeout) {
    return ::cattr_dispatcher_submit(dispatcher, operation, arguments, wait, timeout);
}

/** Inspect a live submission reference during a dispatch rule. Outputs its executable reference and borrowed arguments. */
inline void dispatcher_inspect(POINTER submission, POINTERX* operation, POINTERW* arguments) {
    ::cattr_dispatcher_inspect(submission, operation, arguments);
}

/** Retrieve the number of submissions awaiting execution. */
inline NUINT dispatcher_count(const DISPATCHER* dispatcher) {
    return ::cattr_dispatcher_count(dispatcher);
}

/** Wait on the associated thread until work becomes available or the dispatcher closes. Do not wait on work that requires the waiting callback to finish. Timeout is milliseconds; zero polls and NUINT_MAX is indefinite. Readiness observed on reacquiring the monitor wins a race with expiry. */
inline RESULT dispatcher_wait(DISPATCHER* dispatcher, NUINT timeout) {
    return ::cattr_dispatcher_wait(dispatcher, timeout);
}

/** Select and execute one pending invocation on the associated thread. The callback must return normally; recursive polling is invalid. */
inline RESULT dispatcher_poll(DISPATCHER* dispatcher) {
    return ::cattr_dispatcher_poll(dispatcher);
}

/** Close admission, cancel pending submissions and awaken waiters. Running callbacks are not interrupted; close does not establish quiescence. */
inline RESULT dispatcher_close(DISPATCHER* dispatcher) {
    return ::cattr_dispatcher_close(dispatcher);
}

/** Release the resources associated with a closed dispatcher after all submissions, waits, polls and other accesses have returned. Failed creation or release permits a subsequent free. */
inline RESULT dispatcher_free(DISPATCHER* dispatcher) {
    return ::cattr_dispatcher_free(dispatcher);
}

} /* namespace catalyst */
#endif /* CATTRLIB_HPP */
