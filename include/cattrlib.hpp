#ifndef CATTRLIB_HPP
#define CATTRLIB_HPP
#include "catrllib.hpp"
#include "cattrlib.h"

namespace catalyst {

/* See cattrlib.h and the CATTRLIB API reference for shared contracts. */

/* -------------------------------------------------------------------------------------------------
 * C++ API :: EXECUTION UNITS
 * ------------------------------------------------------------------------------------------------- */

/** A reference to executable instructions. */
typedef ::CATTRLIB_POINTERX POINTERX;

/* -------------------------------------------------------------------------------------------------
 * C++ API :: EVENTS
 * ------------------------------------------------------------------------------------------------- */

/** An executable reference bound to an optional context. */
typedef ::CATTRLIB_SUBSCRIBER SUBSCRIBER;
/** An ordered collection of subscribers. Owns its Array; borrows contexts. Serialize mutation against invocation. */
typedef ::CATTRLIB_EVENT EVENT;

/* -------------------------------------------------------------------------------------------------
 * C++ API :: THREADING STRUCTURES
 * ------------------------------------------------------------------------------------------------- */

/** A bounded flow of execution. Owns its captured state; keep live while borrowed. */
typedef ::CATTRLIB_PROCESS PROCESS;
/** A path of execution within a process. Owns its state; borrows its process and arguments. */
typedef ::CATTRLIB_THREAD THREAD;
/** An exclusive, non-recursive process-local lock. Owns its native state. */
typedef ::CATTRLIB_MUTEX MUTEX;
#if CATALYST_SUPPORTS_32BIT
/** An unnamed process-local semaphore owning its native permit counter. */
typedef ::CATTRLIB_SEMAPHORE SEMAPHORE;
#endif
/** Exclusive lock with a condition for coordinating waiters. Owns its native state. */
typedef ::CATTRLIB_MONITOR MONITOR;
/** Selects work for an associated thread. Owns its events and storage; borrows the thread. Change subscriptions only at quiescence. */
typedef ::CATTRLIB_DISPATCHER DISPATCHER;

/* -------------------------------------------------------------------------------------------------
 * C++ API :: EVENT OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/** Initialize unused event storage without allocation. */
inline void event_init(EVENT* event) {
    ::cattr_event_init(event);
}

/** Append a subscriber, allowing duplicates. Requires a live context and a void (POINTERW, POINTERW) function. */
inline RESULT event_subscribe(EVENT* event, POINTERX operation, POINTERW context) {
    return ::cattr_event_subscribe(event, operation, context);
}

/** Remove the last matching operation/context pair; return false if absent. */
inline BOOL event_unsubscribe(EVENT* event, POINTERX operation, POINTERW context) {
    return ::cattr_event_unsubscribe(event, operation, context);
}

/** Invoke subscribers in order on the calling thread. Handlers must return normally; do not modify the event. */
inline void event_invoke(EVENT* event, POINTERW arguments) {
    ::cattr_event_invoke(event, arguments);
}

/** Release event storage for reuse; failure retains ownership. */
inline RESULT event_free(EVENT* event) {
    return ::cattr_event_free(event);
}

/* -------------------------------------------------------------------------------------------------
 * C++ API :: PROCESS OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/** Capture the current process into unused storage. */
inline RESULT process_current(PROCESS* process) {
    return ::cattr_process_current(process);
}

/** Determine whether two live captures identify the same process. */
inline BOOL process_equals(const PROCESS* process1, const PROCESS* process2) {
    return ::cattr_process_equals(process1, process2);
}

/** Release the captured process after its borrowers are finished. */
inline RESULT process_free(PROCESS* process) {
    return ::cattr_process_free(process);
}

/* -------------------------------------------------------------------------------------------------
 * C++ API :: THREAD OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/** Establish a thread in the current process. Entry is a void (POINTERW) function that returns normally. */
inline RESULT thread_create(THREAD* thread, PROCESS* process, POINTERX entry, POINTERW arguments) {
    return ::cattr_thread_create(thread, process, entry, arguments);
}

/** Capture the current thread; keep its native identity live through use. */
inline RESULT thread_current(THREAD* thread, PROCESS* process) {
    return ::cattr_thread_current(thread, process);
}

/** Start a created thread. Serialize startup against external access; failure permits free only. */
inline RESULT thread_start(THREAD* thread) {
    return ::cattr_thread_start(thread);
}

/** Join a started thread from another thread; serialize against external access. */
inline RESULT thread_wait(THREAD* thread) {
    return ::cattr_thread_wait(thread);
}

/** Compare live thread identities. A joined record equals only itself. */
inline BOOL thread_equals(const THREAD* thread1, const THREAD* thread2) {
    return ::cattr_thread_equals(thread1, thread2);
}

/** Release a captured, unstarted, joined or failed thread after all borrowers finish. */
inline RESULT thread_free(THREAD* thread) {
    return ::cattr_thread_free(thread);
}

/* -------------------------------------------------------------------------------------------------
 * C++ API :: MUTEX OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/** Establish an unlocked mutex in unused storage. Failure leaves null state or state for free only. */
inline RESULT mutex_create(MUTEX* mutex) {
    return ::cattr_mutex_create(mutex);
}

/** Acquire a live mutex not already owned by the caller, blocking if needed. */
inline RESULT mutex_lock(MUTEX* mutex) {
    return ::cattr_mutex_lock(mutex);
}

/** Release a live mutex owned by the caller. */
inline RESULT mutex_unlock(MUTEX* mutex) {
    return ::cattr_mutex_unlock(mutex);
}

/** Release unlocked mutex resources after all users finish; a failed release permits only retry. */
inline RESULT mutex_free(MUTEX* mutex) {
    return ::cattr_mutex_free(mutex);
}

/* -------------------------------------------------------------------------------------------------
 * C++ API :: SEMAPHORE OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

#if CATALYST_SUPPORTS_32BIT
/** Establish an unnamed semaphore in unused storage with the requested permit count. */
inline RESULT semaphore_create(SEMAPHORE* semaphore, UINT initial_count) {
    return ::cattr_semaphore_create(semaphore, initial_count);
}

/** Consume one permit, blocking at zero until one is available or the native wait fails. */
inline RESULT semaphore_wait(SEMAPHORE* semaphore) {
    return ::cattr_semaphore_wait(semaphore);
}

/** Add one permit without requiring prior acquisition by the caller. */
inline RESULT semaphore_post(SEMAPHORE* semaphore) {
    return ::cattr_semaphore_post(semaphore);
}

/** Release semaphore resources after all users finish; failed release permits only retry. */
inline RESULT semaphore_free(SEMAPHORE* semaphore) {
    return ::cattr_semaphore_free(semaphore);
}
#endif

/* -------------------------------------------------------------------------------------------------
 * C++ API :: MONITOR OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/** Establish an unlocked monitor. Failure leaves null state or state for free only. */
inline RESULT monitor_create(MONITOR* monitor) {
    return ::cattr_monitor_create(monitor);
}

/** Acquire a live monitor not already owned by the calling thread. */
inline void monitor_lock(MONITOR* monitor) {
    ::cattr_monitor_lock(monitor);
}

/** Release the calling thread's ownership of a live monitor. */
inline void monitor_unlock(MONITOR* monitor) {
    ::cattr_monitor_unlock(monitor);
}

/** Wait under ownership for readiness; zero polls, NUINT_MAX waits indefinitely, and all returns retain ownership. */
inline RESULT monitor_wait(MONITOR* monitor, NUINT timeout, BOOL (*ready)(POINTERW), POINTERW arguments) {
    return ::cattr_monitor_wait(monitor, timeout, ready, arguments);
}

/** Wake all current waiters after updating protected state; the caller retains ownership. */
inline void monitor_notify_all(MONITOR* monitor) {
    ::cattr_monitor_notify_all(monitor);
}

/** Release an unlocked monitor after all users finish; a failed release permits only retry. */
inline RESULT monitor_free(MONITOR* monitor) {
    return ::cattr_monitor_free(monitor);
}

/* -------------------------------------------------------------------------------------------------
 * C++ API :: DISPATCHER OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/** Create a dispatcher with nonzero capacity. A null rule selects FIFO; custom rules must return a pending member without reentry. */
inline RESULT dispatcher_create(DISPATCHER* dispatcher, THREAD* thread, POINTER (*rule)(const SET*), NUINT capacity) {
    return ::cattr_dispatcher_create(dispatcher, thread, rule, capacity);
}

/** Execute immediately on the associated thread or submit work from another thread, optionally awaiting completion with a timeout in milliseconds. */
inline RESULT dispatcher_submit(
    DISPATCHER* dispatcher,
    POINTERX operation,
    POINTERW arguments,
    BOOL wait,
    NUINT timeout
) {
    return ::cattr_dispatcher_submit(dispatcher, operation, arguments, wait, timeout);
}

/** Inspect a live rule candidate; output its executable reference and borrowed arguments. */
inline void dispatcher_inspect(POINTER submission, POINTERX* operation, POINTERW* arguments) {
    ::cattr_dispatcher_inspect(submission, operation, arguments);
}

/** Retrieve the number of pending invocations. */
inline NUINT dispatcher_count(const DISPATCHER* dispatcher) {
    return ::cattr_dispatcher_count(dispatcher);
}

/** Wait on the associated thread for work or closure; timeout is in milliseconds. */
inline RESULT dispatcher_wait(DISPATCHER* dispatcher, NUINT timeout) {
    return ::cattr_dispatcher_wait(dispatcher, timeout);
}

/** Execute one pending invocation on the associated thread. Recursive polling is invalid. */
inline RESULT dispatcher_poll(DISPATCHER* dispatcher) {
    return ::cattr_dispatcher_poll(dispatcher);
}

/** Close admission, cancel pending work and wake waiters. Running callbacks continue. */
inline RESULT dispatcher_close(DISPATCHER* dispatcher) {
    return ::cattr_dispatcher_close(dispatcher);
}

/** Release a closed or failed dispatcher after all users finish. Retry failed cleanup. */
inline RESULT dispatcher_free(DISPATCHER* dispatcher) {
    return ::cattr_dispatcher_free(dispatcher);
}

} /* namespace catalyst */
#endif /* CATTRLIB_HPP */
