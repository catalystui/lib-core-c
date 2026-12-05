#ifndef CATTRLIB_INTERNAL_HPP
#define CATTRLIB_INTERNAL_HPP
#include "cattrlib.hpp"

/* Private backend boundaries. Capture/start publish a live native identity
 * on success. Failure leaves null or a state releasable by the matching
 * free operation; release failure retains a releasable state, success clears
 * the slot. Equality/current predicates receive live identities only.
 * Native types and time representations remain inside the backend.
 */
#if !TARGET_PLATFORM_WIN32 && (defined(__GNUC__) || defined(__clang__))
#define CATTRLIB_PRIVATE __attribute__((visibility("hidden")))
#else
#define CATTRLIB_PRIVATE
#endif

CATTRLIB_PRIVATE CATALYST_RESULT cattr_platform_process_current(CATMMLIB_POINTERW* state);
CATTRLIB_PRIVATE CATALYST_BOOL cattr_platform_process_equals(CATMMLIB_POINTER first, CATMMLIB_POINTER second);
CATTRLIB_PRIVATE CATALYST_BOOL cattr_platform_process_is_current(CATMMLIB_POINTER state);
CATTRLIB_PRIVATE CATALYST_RESULT cattr_platform_process_free(CATMMLIB_POINTERW* state);

/* A native thread allocation begins with this shared lifecycle record. */
struct CATTRLIB_THREAD_STATE {
    CATALYST_BYTE stage;
};

CATTRLIB_PRIVATE CATALYST_RESULT cattr_platform_thread_create(CATMMLIB_POINTERW* state);
CATTRLIB_PRIVATE CATALYST_RESULT cattr_platform_thread_current(CATMMLIB_POINTERW* state);
/* Publish identity before entry can execute. Failure starts no entry. */
CATTRLIB_PRIVATE CATALYST_RESULT cattr_platform_thread_start(CATTRLIB_THREAD* thread);
CATTRLIB_PRIVATE CATALYST_RESULT cattr_platform_thread_wait(CATMMLIB_POINTERW state);
CATTRLIB_PRIVATE CATALYST_BOOL cattr_platform_thread_equals(CATMMLIB_POINTER first, CATMMLIB_POINTER second);
CATTRLIB_PRIVATE CATALYST_BOOL cattr_platform_thread_is_current(CATMMLIB_POINTER state);
CATTRLIB_PRIVATE CATALYST_RESULT cattr_platform_thread_free(CATMMLIB_POINTERW* state);

/* Private CATTRLIB Result contexts, shared across native backends. */
#define CATTRLIB_CONTEXT_NATIVE_MUTEX_CREATE ((CATALYST_BYTE) 0x1E)
#define CATTRLIB_CONTEXT_NATIVE_MUTEX_LOCK ((CATALYST_BYTE) 0x1F)
#define CATTRLIB_CONTEXT_NATIVE_MUTEX_UNLOCK ((CATALYST_BYTE) 0x20)
#define CATTRLIB_CONTEXT_NATIVE_MUTEX_FREE ((CATALYST_BYTE) 0x21)
#define CATTRLIB_CONTEXT_NATIVE_SEMAPHORE_CREATE ((CATALYST_BYTE) 0x22)
#define CATTRLIB_CONTEXT_NATIVE_SEMAPHORE_WAIT ((CATALYST_BYTE) 0x23)
#define CATTRLIB_CONTEXT_NATIVE_SEMAPHORE_POST ((CATALYST_BYTE) 0x24)
#define CATTRLIB_CONTEXT_NATIVE_SEMAPHORE_FREE ((CATALYST_BYTE) 0x25)
#define CATTRLIB_CONTEXT_NATIVE_MONITOR_CREATE ((CATALYST_BYTE) 0x26)
#define CATTRLIB_CONTEXT_NATIVE_MONITOR_WAIT ((CATALYST_BYTE) 0x27)
#define CATTRLIB_CONTEXT_NATIVE_MONITOR_FREE ((CATALYST_BYTE) 0x28)

/* Native sites are private; public wrappers assign their own operation codes. */
enum {
    CATTRLIB_OP_NATIVE_MUTEX_CREATE_ALLOCATE = 0x01,
    CATTRLIB_OP_NATIVE_MUTEX_CREATE_INITIALIZE = 0x02,
    CATTRLIB_OP_NATIVE_MUTEX_CREATE_CLEANUP = 0x03,
    CATTRLIB_OP_NATIVE_MUTEX_CREATE_READY = 0x04
};
enum {
    CATTRLIB_OP_NATIVE_MUTEX_LOCK_ACQUIRE = 0x01,
    CATTRLIB_OP_NATIVE_MUTEX_LOCK_ACQUIRED = 0x02
};
enum {
    CATTRLIB_OP_NATIVE_MUTEX_UNLOCK_RELEASE = 0x01,
    CATTRLIB_OP_NATIVE_MUTEX_UNLOCK_RELEASED = 0x02
};
enum {
    CATTRLIB_OP_NATIVE_MUTEX_FREE_DESTROY = 0x02,
    CATTRLIB_OP_NATIVE_MUTEX_FREE_RELEASE = 0x03,
    CATTRLIB_OP_NATIVE_MUTEX_FREE_RELEASED = 0x04
};
enum {
    CATTRLIB_OP_NATIVE_SEMAPHORE_CREATE_ALLOCATE = 0x02,
    CATTRLIB_OP_NATIVE_SEMAPHORE_CREATE_INITIALIZE = 0x03,
    CATTRLIB_OP_NATIVE_SEMAPHORE_CREATE_CLEANUP = 0x04,
    CATTRLIB_OP_NATIVE_SEMAPHORE_CREATE_READY = 0x05,
    CATTRLIB_OP_NATIVE_SEMAPHORE_CREATE_NATIVE_COUNT = 0x06
};
enum {
    CATTRLIB_OP_NATIVE_SEMAPHORE_WAIT_WAIT = 0x01,
    CATTRLIB_OP_NATIVE_SEMAPHORE_WAIT_ACQUIRED = 0x02,
    CATTRLIB_OP_NATIVE_SEMAPHORE_WAIT_UNEXPECTED_WAIT = 0x03
};
enum {
    CATTRLIB_OP_NATIVE_SEMAPHORE_POST_POST = 0x01,
    CATTRLIB_OP_NATIVE_SEMAPHORE_POST_OVERFLOW = 0x02,
    CATTRLIB_OP_NATIVE_SEMAPHORE_POST_POSTED = 0x03
};
enum {
    CATTRLIB_OP_NATIVE_SEMAPHORE_FREE_DESTROY = 0x02,
    CATTRLIB_OP_NATIVE_SEMAPHORE_FREE_RELEASE = 0x03,
    CATTRLIB_OP_NATIVE_SEMAPHORE_FREE_RELEASED = 0x04
};
enum {
    CATTRLIB_OP_NATIVE_MONITOR_CREATE_ALLOCATE = 0x01,
    CATTRLIB_OP_NATIVE_MONITOR_CREATE_INITIALIZE_MUTEX = 0x02,
    CATTRLIB_OP_NATIVE_MONITOR_CREATE_INITIALIZE_ATTRIBUTES = 0x03,
    CATTRLIB_OP_NATIVE_MONITOR_CREATE_SELECT_CLOCK = 0x04,
    CATTRLIB_OP_NATIVE_MONITOR_CREATE_INITIALIZE_CONDITION = 0x05,
    CATTRLIB_OP_NATIVE_MONITOR_CREATE_DESTROY_ATTRIBUTES = 0x06,
    CATTRLIB_OP_NATIVE_MONITOR_CREATE_READY = 0x07
};
enum {
    CATTRLIB_OP_NATIVE_MONITOR_WAIT_START_CLOCK = 0x01,
    CATTRLIB_OP_NATIVE_MONITOR_WAIT_CURRENT_CLOCK = 0x02,
    CATTRLIB_OP_NATIVE_MONITOR_WAIT_POSIX_TIMEOUT = 0x03,
    CATTRLIB_OP_NATIVE_MONITOR_WAIT_DEADLINE = 0x04,
    CATTRLIB_OP_NATIVE_MONITOR_WAIT_DEADLINE_CARRY = 0x05,
    CATTRLIB_OP_NATIVE_MONITOR_WAIT_POSIX_WAIT = 0x06,
    CATTRLIB_OP_NATIVE_MONITOR_WAIT_POSIX_READY = 0x07,
    CATTRLIB_OP_NATIVE_MONITOR_WAIT_WIN32_TIMEOUT = 0x08,
    CATTRLIB_OP_NATIVE_MONITOR_WAIT_WIN32_WAIT = 0x09,
    CATTRLIB_OP_NATIVE_MONITOR_WAIT_WIN32_READY = 0x0A
};
enum {
    CATTRLIB_OP_NATIVE_MONITOR_FREE_DESTROY_CONDITION = 0x01,
    CATTRLIB_OP_NATIVE_MONITOR_FREE_DESTROY_ATTRIBUTES = 0x02,
    CATTRLIB_OP_NATIVE_MONITOR_FREE_DESTROY_MUTEX = 0x03,
    CATTRLIB_OP_NATIVE_MONITOR_FREE_RELEASE = 0x04
};

/* A mutex is exclusive and non-recursive. Lock/unlock require live state.
 * Create and free preserve cleanup-only storage when a release fails. */
CATTRLIB_PRIVATE CATALYST_RESULT cattr_platform_mutex_create(CATMMLIB_POINTERW* state);
CATTRLIB_PRIVATE CATALYST_RESULT cattr_platform_mutex_lock(CATMMLIB_POINTERW state);
CATTRLIB_PRIVATE CATALYST_RESULT cattr_platform_mutex_unlock(CATMMLIB_POINTERW state);
CATTRLIB_PRIVATE CATALYST_RESULT cattr_platform_mutex_free(CATMMLIB_POINTERW* state);

/* 2^31 - 1, reduced to the maximum representable count on narrower pointers. */
#define CATTRLIB_SEMAPHORE_LIMIT ((CATALYST_NUINT) 0x7FFFFFFF)

/* Wait and post borrow live state; failed creation or release permits cleanup only. */
CATTRLIB_PRIVATE CATALYST_RESULT cattr_platform_semaphore_create(CATMMLIB_POINTERW* state, CATALYST_NUINT initial_count);
CATTRLIB_PRIVATE CATALYST_RESULT cattr_platform_semaphore_wait(CATMMLIB_POINTERW state);
CATTRLIB_PRIVATE CATALYST_RESULT cattr_platform_semaphore_post(CATMMLIB_POINTERW state);
CATTRLIB_PRIVATE CATALYST_RESULT cattr_platform_semaphore_free(CATMMLIB_POINTERW* state);

/* Monitor operations require initialized native state. Unlock, notify and
 * wait require ownership; wait returns locked even on failure.
 * Shared code checks the initial predicate under lock. Enter backend wait
 * only for a false predicate and nonzero timeout; recheck after each wake.
 * Predicates return locked; admission may temporarily unlock for notification.
 * Predicates must not wait on dispatcher progress.
 * One monotonic deadline follows the initial predicate; zero polls and
 * NUINT_MAX waits indefinitely. Notify wakes all waiters.
 * Free requires quiescence; partial creation remains freeable. */
/* Dispatcher creation stores the native monitor within the same allocation.
 * Its first member remains the portable state. Standalone monitors do not allocate dispatcher state. */
struct CATTRLIB_DISPATCHER_STATE {
    CATMMLIB_POINTERW monitor;
    CATRLLIB_POOL pool;
    CATRLLIB_QUEUE order;
    CATALYST_NUINT waiters;
    CATALYST_BOOL closed;
    CATALYST_BOOL polling;
};

CATTRLIB_PRIVATE CATALYST_RESULT cattr_platform_monitor_create(CATMMLIB_POINTERW* state, CATALYST_BOOL for_dispatcher);
CATTRLIB_PRIVATE void cattr_platform_monitor_lock(CATMMLIB_POINTERW state);
CATTRLIB_PRIVATE void cattr_platform_monitor_unlock(CATMMLIB_POINTERW state);
CATTRLIB_PRIVATE void cattr_platform_monitor_notify(CATMMLIB_POINTERW state);
CATTRLIB_PRIVATE CATALYST_RESULT cattr_platform_monitor_wait(CATMMLIB_POINTERW state, CATALYST_NUINT timeout, CATALYST_BOOL (*ready)(CATMMLIB_POINTERW), CATMMLIB_POINTERW arguments);
CATTRLIB_PRIVATE CATALYST_RESULT cattr_platform_monitor_free(CATMMLIB_POINTERW* allocation, CATMMLIB_POINTERW monitor);
/* Give a running callback an opportunity to complete after wait failure. */
CATTRLIB_PRIVATE void cattr_platform_yield();

#undef CATTRLIB_PRIVATE
#endif /* CATTRLIB_INTERNAL_HPP */
