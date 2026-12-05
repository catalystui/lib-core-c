#ifndef CATTRLIB_H
#define CATTRLIB_H
#include "catalyst.h"
#include "catmmlib.h"
#include "catrllib.h"
#ifdef __cplusplus
extern "C" {
#endif

/* Export API */
#if defined(_WIN32) || defined(__CYGWIN__)
    #if defined(CATTRLIB_EXPORTS)
        #define CATTRLIB_API __declspec(dllexport)
    #elif defined(CATTRLIB_USE_DLL)
        #define CATTRLIB_API __declspec(dllimport)
    #else
        #define CATTRLIB_API
    #endif
#else
    #define CATTRLIB_API
#endif

/* Owning records are not copyable. Keep borrowed objects live through use.
 * Initialize unused storage; failed creation or cleanup permits free only.
 * Standalone Events require caller synchronization; dispatchers synchronize
 * their operations internally. Change dispatcher subscriptions only at
 * quiescence; do not independently invoke or free owned events.
 * Dispatcher handlers receive the dispatcher pointer, may overlap across
 * threads, and must not block on dispatcher progress. All callbacks return
 * normally. Close admission before the associated thread stops servicing.
 * See the CATTRLIB API reference for complete contracts and timeout rules.
 */

/* -------------------------------------------------------------------------------------------------
 * C API :: EXECUTION UNITS
 * ------------------------------------------------------------------------------------------------- */

/** A reference to executable instructions. */
typedef void (*CATTRLIB_POINTERX)(void);

/* -------------------------------------------------------------------------------------------------
 * C API :: EVENTS
 * ------------------------------------------------------------------------------------------------- */

/** An executable reference bound to an optional context. */
typedef struct CATTRLIB_SUBSCRIBER {
    CATTRLIB_POINTERX operation;
    CATMMLIB_POINTERW context;
} CATTRLIB_SUBSCRIBER;

/** An ordered collection of subscribers. Owns its Array; borrows contexts. Serialize mutation against invocation. */
typedef struct CATTRLIB_EVENT {
    CATRLLIB_ARRAY subscribers;
} CATTRLIB_EVENT;

/* -------------------------------------------------------------------------------------------------
 * C API :: THREADING STRUCTURES
 * ------------------------------------------------------------------------------------------------- */

/** A bounded flow of execution. Owns its captured state; keep live while borrowed. */
typedef struct CATTRLIB_PROCESS {
    CATMMLIB_POINTERW state;
} CATTRLIB_PROCESS;

/** A path of execution within a process. Owns its state; borrows its process and arguments. */
typedef struct CATTRLIB_THREAD {
    CATTRLIB_PROCESS* process;
    CATTRLIB_POINTERX entry;
    CATMMLIB_POINTERW arguments;
    CATMMLIB_POINTERW state;
} CATTRLIB_THREAD;

/** An exclusive, non-recursive process-local lock. Owns its native state. */
typedef struct CATTRLIB_MUTEX {
    CATMMLIB_POINTERW state;
} CATTRLIB_MUTEX;

#if CATALYST_SUPPORTS_32BIT
/** An unnamed process-local semaphore owning its native permit counter. */
typedef struct CATTRLIB_SEMAPHORE {
    CATMMLIB_POINTERW state;
} CATTRLIB_SEMAPHORE;
#endif

/** Exclusive lock with a condition for coordinating waiters. Owns its native state. */
typedef struct CATTRLIB_MONITOR {
    CATMMLIB_POINTERW state;
} CATTRLIB_MONITOR;

/** Selects work for an associated thread. Owns its events and storage; borrows the thread. Change subscriptions only at quiescence. */
typedef struct CATTRLIB_DISPATCHER {
    CATTRLIB_THREAD* thread;
    CATRLLIB_SET work;
    CATMMLIB_POINTER (*rule)(const CATRLLIB_SET*);
    CATTRLIB_EVENT submitted;
    CATTRLIB_EVENT executing;
    CATTRLIB_EVENT executed;
    CATTRLIB_EVENT cancelled;
    CATTRLIB_EVENT closed;
    CATMMLIB_POINTERW state;
} CATTRLIB_DISPATCHER;

/* -------------------------------------------------------------------------------------------------
 * C API :: EVENT OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/** Initialize unused event storage without allocation. */
CATTRLIB_API void cattr_event_init(CATTRLIB_EVENT* event);

/** Append a subscriber, allowing duplicates. Requires a live context and a void (CATMMLIB_POINTERW, CATMMLIB_POINTERW) function. */
CATTRLIB_API CATALYST_RESULT cattr_event_subscribe(
    CATTRLIB_EVENT* event,
    CATTRLIB_POINTERX operation,
    CATMMLIB_POINTERW context
);

/** Remove the last matching operation/context pair; return false if absent. */
CATTRLIB_API CATALYST_BOOL cattr_event_unsubscribe(
    CATTRLIB_EVENT* event,
    CATTRLIB_POINTERX operation,
    CATMMLIB_POINTERW context
);

/** Invoke subscribers in order on the calling thread. Handlers must return normally; do not modify the event. */
CATTRLIB_API void cattr_event_invoke(CATTRLIB_EVENT* event, CATMMLIB_POINTERW arguments);

/** Release event storage for reuse; failure retains ownership. */
CATTRLIB_API CATALYST_RESULT cattr_event_free(CATTRLIB_EVENT* event);

/* -------------------------------------------------------------------------------------------------
 * C API :: PROCESS OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/** Capture the current process into unused storage. */
CATTRLIB_API CATALYST_RESULT cattr_process_current(CATTRLIB_PROCESS* process);

/** Determine whether two live captures identify the same process. */
CATTRLIB_API CATALYST_BOOL cattr_process_equals(const CATTRLIB_PROCESS* process1, const CATTRLIB_PROCESS* process2);

/** Release the captured process after its borrowers are finished. */
CATTRLIB_API CATALYST_RESULT cattr_process_free(CATTRLIB_PROCESS* process);

/* -------------------------------------------------------------------------------------------------
 * C API :: THREAD OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/** Establish a thread in the current process. Entry is a void (CATMMLIB_POINTERW) function that returns normally. */
CATTRLIB_API CATALYST_RESULT cattr_thread_create(
    CATTRLIB_THREAD* thread,
    CATTRLIB_PROCESS* process,
    CATTRLIB_POINTERX entry,
    CATMMLIB_POINTERW arguments
);

/** Capture the current thread; keep its native identity live through use. */
CATTRLIB_API CATALYST_RESULT cattr_thread_current(CATTRLIB_THREAD* thread, CATTRLIB_PROCESS* process);

/** Start a created thread. Serialize startup against external access; failure permits free only. */
CATTRLIB_API CATALYST_RESULT cattr_thread_start(CATTRLIB_THREAD* thread);

/** Join a started thread from another thread; serialize against external access. */
CATTRLIB_API CATALYST_RESULT cattr_thread_wait(CATTRLIB_THREAD* thread);

/** Compare live thread identities. A joined record equals only itself. */
CATTRLIB_API CATALYST_BOOL cattr_thread_equals(const CATTRLIB_THREAD* thread1, const CATTRLIB_THREAD* thread2);

/** Release a captured, unstarted, joined or failed thread after all borrowers finish. */
CATTRLIB_API CATALYST_RESULT cattr_thread_free(CATTRLIB_THREAD* thread);

/* -------------------------------------------------------------------------------------------------
 * C API :: MUTEX OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/** Establish an unlocked mutex in unused storage. Failure leaves null state or state for free only. */
CATTRLIB_API CATALYST_RESULT cattr_mutex_create(CATTRLIB_MUTEX* mutex);

/** Acquire a live mutex not already owned by the caller, blocking if needed. */
CATTRLIB_API CATALYST_RESULT cattr_mutex_lock(CATTRLIB_MUTEX* mutex);

/** Release a live mutex owned by the caller. */
CATTRLIB_API CATALYST_RESULT cattr_mutex_unlock(CATTRLIB_MUTEX* mutex);

/** Release unlocked mutex resources after all users finish; a failed release permits only retry. */
CATTRLIB_API CATALYST_RESULT cattr_mutex_free(CATTRLIB_MUTEX* mutex);

/* -------------------------------------------------------------------------------------------------
 * C API :: SEMAPHORE OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

#if CATALYST_SUPPORTS_32BIT
/** Establish an unnamed semaphore in unused storage with the requested permit count. */
CATTRLIB_API CATALYST_RESULT cattr_semaphore_create(CATTRLIB_SEMAPHORE* semaphore, CATALYST_UINT initial_count);

/** Consume one permit, blocking at zero until one is available or the native wait fails. */
CATTRLIB_API CATALYST_RESULT cattr_semaphore_wait(CATTRLIB_SEMAPHORE* semaphore);

/** Add one permit without requiring prior acquisition by the caller. */
CATTRLIB_API CATALYST_RESULT cattr_semaphore_post(CATTRLIB_SEMAPHORE* semaphore);

/** Release semaphore resources after all users finish; failed release permits only retry. */
CATTRLIB_API CATALYST_RESULT cattr_semaphore_free(CATTRLIB_SEMAPHORE* semaphore);
#endif

/* -------------------------------------------------------------------------------------------------
 * C API :: MONITOR OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/** Establish an unlocked monitor. Failure leaves null state or state for free only. */
CATTRLIB_API CATALYST_RESULT cattr_monitor_create(CATTRLIB_MONITOR* monitor);

/** Acquire a live monitor not already owned by the calling thread. */
CATTRLIB_API void cattr_monitor_lock(CATTRLIB_MONITOR* monitor);

/** Release the calling thread's ownership of a live monitor. */
CATTRLIB_API void cattr_monitor_unlock(CATTRLIB_MONITOR* monitor);

/** Wait under ownership for readiness; zero polls, NUINT_MAX waits indefinitely, and all returns retain ownership. */
CATTRLIB_API CATALYST_RESULT cattr_monitor_wait(CATTRLIB_MONITOR* monitor, CATALYST_NUINT timeout, CATALYST_BOOL (*ready)(CATMMLIB_POINTERW), CATMMLIB_POINTERW arguments);

/** Wake all current waiters after updating protected state; the caller retains ownership. */
CATTRLIB_API void cattr_monitor_notify_all(CATTRLIB_MONITOR* monitor);

/** Release an unlocked monitor after all users finish; a failed release permits only retry. */
CATTRLIB_API CATALYST_RESULT cattr_monitor_free(CATTRLIB_MONITOR* monitor);

/* -------------------------------------------------------------------------------------------------
 * C API :: DISPATCHER OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/** Create a dispatcher with nonzero capacity. A null rule selects FIFO; custom rules must return a pending member without reentry. */
CATTRLIB_API CATALYST_RESULT cattr_dispatcher_create(
    CATTRLIB_DISPATCHER* dispatcher,
    CATTRLIB_THREAD* thread,
    CATMMLIB_POINTER (*rule)(const CATRLLIB_SET*),
    CATALYST_NUINT capacity
);

/** Execute immediately on the associated thread or submit work from another thread, optionally awaiting completion with a timeout in milliseconds. */
CATTRLIB_API CATALYST_RESULT cattr_dispatcher_submit(
    CATTRLIB_DISPATCHER* dispatcher,
    CATTRLIB_POINTERX operation,
    CATMMLIB_POINTERW arguments,
    CATALYST_BOOL wait,
    CATALYST_NUINT timeout
);

/** Inspect a live rule candidate; output its executable reference and borrowed arguments. */
CATTRLIB_API void cattr_dispatcher_inspect(
    CATMMLIB_POINTER submission,
    CATTRLIB_POINTERX* operation,
    CATMMLIB_POINTERW* arguments
);

/** Retrieve the number of pending invocations. */
CATTRLIB_API CATALYST_NUINT cattr_dispatcher_count(const CATTRLIB_DISPATCHER* dispatcher);

/** Wait on the associated thread for work or closure; timeout is in milliseconds. */
CATTRLIB_API CATALYST_RESULT cattr_dispatcher_wait(CATTRLIB_DISPATCHER* dispatcher, CATALYST_NUINT timeout);

/** Execute one pending invocation on the associated thread. Recursive polling is invalid. */
CATTRLIB_API CATALYST_RESULT cattr_dispatcher_poll(CATTRLIB_DISPATCHER* dispatcher);

/** Close admission, cancel pending work and wake waiters. Running callbacks continue. */
CATTRLIB_API CATALYST_RESULT cattr_dispatcher_close(CATTRLIB_DISPATCHER* dispatcher);

/** Release a closed or failed dispatcher after all users finish. Retry failed cleanup. */
CATTRLIB_API CATALYST_RESULT cattr_dispatcher_free(CATTRLIB_DISPATCHER* dispatcher);

#ifdef __cplusplus
} /* extern C */
#endif
#endif /* CATTRLIB_H */
