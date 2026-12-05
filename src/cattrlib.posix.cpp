#include "cmakecfg.h"
#if TARGET_PLATFORM_LINUX || TARGET_PLATFORM_DARWIN
#include "cattrlib.internal.hpp"
#include <pthread.h>
#include <unistd.h>
#include <time.h>
#include <errno.h>
#include <sched.h>
#if TARGET_PLATFORM_LINUX
#include <semaphore.h>
#endif

using namespace catalyst;

/* Backend results are remapped at the shared API boundary. Native error
 * numbers are not Catalyst detail codes. */
static STATUS_CODE cattr_posix_status(int error) {
    switch (error) {
        case EAGAIN:
        case ENOMEM: return STATUS_CODE_ERROR_ALLOCATION_FAILED;
        case EPERM:
        case EACCES: return STATUS_CODE_ERROR_ACCESS_DENIED;
        case ETIMEDOUT: return STATUS_CODE_ERROR_TIMEOUT;
        case EINTR: return STATUS_CODE_ERROR_INTERRUPTED;
        case ENOTSUP: return STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED;
        default: return STATUS_CODE_ERROR_INVALID_STATE;
    }
}

static RESULT cattr_posix_release(POINTERW* state) {
    RESULT result = catmm_heap_free(*state);
    if (status_code_is_success(result.status)) *state = 0;
    return result;
}

/* -------------------------------------------------------------------------------------------------
 * MUTEX
 * ------------------------------------------------------------------------------------------------- */

struct CATTRLIB_POSIX_MUTEX {
    pthread_mutex_t native;
    BOOL initialized;
};

CATALYST_RESULT cattr_platform_mutex_create(POINTERW* state) {
    RESULT allocation = catmm_heap_alloc(state, (NUINT) sizeof(CATTRLIB_POSIX_MUTEX));
    if (!status_code_is_success(allocation.status)) return RESULT(allocation.status, CATTRLIB_CONTEXT_NATIVE_MUTEX_CREATE, CATTRLIB_OP_NATIVE_MUTEX_CREATE_ALLOCATE, allocation.detail);
    CATTRLIB_POSIX_MUTEX* mutex = (CATTRLIB_POSIX_MUTEX*) *state;
    mutex->initialized = FALSE;
    int error = pthread_mutex_init(&mutex->native, 0);
    if (error != 0) {
        RESULT cleanup = cattr_posix_release(state);
        if (!status_code_is_success(cleanup.status)) return RESULT(cleanup.status, CATTRLIB_CONTEXT_NATIVE_MUTEX_CREATE, CATTRLIB_OP_NATIVE_MUTEX_CREATE_CLEANUP, cleanup.detail);
        return RESULT(cattr_posix_status(error), CATTRLIB_CONTEXT_NATIVE_MUTEX_CREATE, CATTRLIB_OP_NATIVE_MUTEX_CREATE_INITIALIZE, 0);
    }
    mutex->initialized = TRUE;
    return RESULT(STATUS_CODE_SUCCESS, CATTRLIB_CONTEXT_NATIVE_MUTEX_CREATE, CATTRLIB_OP_NATIVE_MUTEX_CREATE_READY, 0);
}

CATALYST_RESULT cattr_platform_mutex_lock(POINTERW state) {
    int error = pthread_mutex_lock(&((CATTRLIB_POSIX_MUTEX*) state)->native);
    if (error != 0) return RESULT(cattr_posix_status(error), CATTRLIB_CONTEXT_NATIVE_MUTEX_LOCK, CATTRLIB_OP_NATIVE_MUTEX_LOCK_ACQUIRE, 0);
    return RESULT(STATUS_CODE_SUCCESS, CATTRLIB_CONTEXT_NATIVE_MUTEX_LOCK, CATTRLIB_OP_NATIVE_MUTEX_LOCK_ACQUIRED, 0);
}

CATALYST_RESULT cattr_platform_mutex_unlock(POINTERW state) {
    int error = pthread_mutex_unlock(&((CATTRLIB_POSIX_MUTEX*) state)->native);
    if (error != 0) return RESULT(cattr_posix_status(error), CATTRLIB_CONTEXT_NATIVE_MUTEX_UNLOCK, CATTRLIB_OP_NATIVE_MUTEX_UNLOCK_RELEASE, 0);
    return RESULT(STATUS_CODE_SUCCESS, CATTRLIB_CONTEXT_NATIVE_MUTEX_UNLOCK, CATTRLIB_OP_NATIVE_MUTEX_UNLOCK_RELEASED, 0);
}

CATALYST_RESULT cattr_platform_mutex_free(POINTERW* state) {
    CATTRLIB_POSIX_MUTEX* mutex = (CATTRLIB_POSIX_MUTEX*) *state;
    if (mutex->initialized) {
        int error = pthread_mutex_destroy(&mutex->native);
        if (error != 0) return RESULT(cattr_posix_status(error), CATTRLIB_CONTEXT_NATIVE_MUTEX_FREE, CATTRLIB_OP_NATIVE_MUTEX_FREE_DESTROY, 0);
        mutex->initialized = FALSE;
    }
    RESULT release = cattr_posix_release(state);
    if (!status_code_is_success(release.status)) return RESULT(release.status, CATTRLIB_CONTEXT_NATIVE_MUTEX_FREE, CATTRLIB_OP_NATIVE_MUTEX_FREE_RELEASE, release.detail);
    return RESULT(STATUS_CODE_SUCCESS, CATTRLIB_CONTEXT_NATIVE_MUTEX_FREE, CATTRLIB_OP_NATIVE_MUTEX_FREE_RELEASED, 0);
}

/* -------------------------------------------------------------------------------------------------
 * SEMAPHORE
 * ------------------------------------------------------------------------------------------------- */

#if TARGET_PLATFORM_LINUX
struct CATTRLIB_POSIX_SEMAPHORE {
    sem_t native;
    BOOL initialized;
};

CATALYST_RESULT cattr_platform_semaphore_create(POINTERW* state, NUINT initial_count) {
    unsigned int nativeCount = (unsigned int) initial_count;
    if ((NUINT) nativeCount != initial_count) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, CATTRLIB_CONTEXT_NATIVE_SEMAPHORE_CREATE, CATTRLIB_OP_NATIVE_SEMAPHORE_CREATE_NATIVE_COUNT, 1);
    RESULT allocation = catmm_heap_alloc(state, (NUINT) sizeof(CATTRLIB_POSIX_SEMAPHORE));
    if (!status_code_is_success(allocation.status)) return RESULT(allocation.status, CATTRLIB_CONTEXT_NATIVE_SEMAPHORE_CREATE, CATTRLIB_OP_NATIVE_SEMAPHORE_CREATE_ALLOCATE, allocation.detail);
    CATTRLIB_POSIX_SEMAPHORE* semaphore = (CATTRLIB_POSIX_SEMAPHORE*) *state;
    semaphore->initialized = FALSE;
    if (sem_init(&semaphore->native, 0, nativeCount) != 0) {
        int error = errno;
        RESULT released = cattr_posix_release(state);
        if (!status_code_is_success(released.status)) return RESULT(released.status, CATTRLIB_CONTEXT_NATIVE_SEMAPHORE_CREATE, CATTRLIB_OP_NATIVE_SEMAPHORE_CREATE_CLEANUP, released.detail);
        STATUS_CODE status = cattr_posix_status(error);
        if (error == EINVAL) status = STATUS_CODE_ERROR_INVALID_ARGUMENT;
        else if (error == ENOSPC) status = STATUS_CODE_ERROR_ALLOCATION_FAILED;
        else if (error == ENOSYS) status = STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED;
        return RESULT(status, CATTRLIB_CONTEXT_NATIVE_SEMAPHORE_CREATE, CATTRLIB_OP_NATIVE_SEMAPHORE_CREATE_INITIALIZE, error == EINVAL ? (BYTE) 1 : (BYTE) 0);
    }
    semaphore->initialized = TRUE;
    return RESULT(STATUS_CODE_SUCCESS, CATTRLIB_CONTEXT_NATIVE_SEMAPHORE_CREATE, CATTRLIB_OP_NATIVE_SEMAPHORE_CREATE_READY, 0);
}

CATALYST_RESULT cattr_platform_semaphore_wait(POINTERW state) {
    sem_t* native = &((CATTRLIB_POSIX_SEMAPHORE*) state)->native;
    if (sem_wait(native) != 0) return RESULT(cattr_posix_status(errno), CATTRLIB_CONTEXT_NATIVE_SEMAPHORE_WAIT, CATTRLIB_OP_NATIVE_SEMAPHORE_WAIT_WAIT, 0);
    return RESULT(STATUS_CODE_SUCCESS, CATTRLIB_CONTEXT_NATIVE_SEMAPHORE_WAIT, CATTRLIB_OP_NATIVE_SEMAPHORE_WAIT_ACQUIRED, 0);
}

CATALYST_RESULT cattr_platform_semaphore_post(POINTERW state) {
    sem_t* native = &((CATTRLIB_POSIX_SEMAPHORE*) state)->native;
    if (sem_post(native) != 0) {
        int error = errno;
        if (error == EOVERFLOW) return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, CATTRLIB_CONTEXT_NATIVE_SEMAPHORE_POST, CATTRLIB_OP_NATIVE_SEMAPHORE_POST_OVERFLOW, 0);
        return RESULT(cattr_posix_status(error), CATTRLIB_CONTEXT_NATIVE_SEMAPHORE_POST, CATTRLIB_OP_NATIVE_SEMAPHORE_POST_POST, 0);
    }
    return RESULT(STATUS_CODE_SUCCESS, CATTRLIB_CONTEXT_NATIVE_SEMAPHORE_POST, CATTRLIB_OP_NATIVE_SEMAPHORE_POST_POSTED, 0);
}

CATALYST_RESULT cattr_platform_semaphore_free(POINTERW* state) {
    CATTRLIB_POSIX_SEMAPHORE* semaphore = (CATTRLIB_POSIX_SEMAPHORE*) *state;
    if (semaphore->initialized) {
        if (sem_destroy(&semaphore->native) != 0) return RESULT(cattr_posix_status(errno), CATTRLIB_CONTEXT_NATIVE_SEMAPHORE_FREE, CATTRLIB_OP_NATIVE_SEMAPHORE_FREE_DESTROY, 0);
        semaphore->initialized = FALSE;
    }
    RESULT released = cattr_posix_release(state);
    if (!status_code_is_success(released.status)) return RESULT(released.status, CATTRLIB_CONTEXT_NATIVE_SEMAPHORE_FREE, CATTRLIB_OP_NATIVE_SEMAPHORE_FREE_RELEASE, released.detail);
    return RESULT(STATUS_CODE_SUCCESS, CATTRLIB_CONTEXT_NATIVE_SEMAPHORE_FREE, CATTRLIB_OP_NATIVE_SEMAPHORE_FREE_RELEASED, 0);
}
#endif

/* -------------------------------------------------------------------------------------------------
 * PROCESS IDENTITY
 * ------------------------------------------------------------------------------------------------- */

CATALYST_RESULT cattr_platform_process_current(POINTERW* state) {
    RESULT allocation = catmm_heap_alloc(state, (NUINT) sizeof(pid_t));
    if (!status_code_is_success(allocation.status)) return RESULT(allocation.status, 0x01, 0x01, allocation.detail);
    *(pid_t*) *state = getpid();
    return RESULT(STATUS_CODE_SUCCESS, 0x01, 0x02, 0);
}

CATALYST_BOOL cattr_platform_process_equals(POINTER first, POINTER second) {
    return *(const pid_t*) first == *(const pid_t*) second ? TRUE : FALSE;
}

CATALYST_BOOL cattr_platform_process_is_current(POINTER state) {
    return *(const pid_t*) state == getpid() ? TRUE : FALSE;
}

CATALYST_RESULT cattr_platform_process_free(POINTERW* state) {
    RESULT release = cattr_posix_release(state);
    return RESULT(release.status, 0x02, 0x01, release.detail);
}

/* -------------------------------------------------------------------------------------------------
 * THREAD EXECUTION
 * ------------------------------------------------------------------------------------------------- */

struct CATTRLIB_POSIX_IDENTITY {
    CATTRLIB_THREAD_STATE common;
    BOOL gate_initialized;
    pthread_t identity;
};

/* Current-thread captures need identity storage only. Created threads also
 * own the startup gate, which survives a failed destroy for cleanup retry. */
struct CATTRLIB_POSIX_THREAD {
    CATTRLIB_POSIX_IDENTITY capture;
    pthread_mutex_t gate;
};

/* The creator holds the gate until pthread_create publishes the identity.
 * The entry borrows state through completion; free follows join. */
static void* cattr_posix_entry(void* arguments) {
    THREAD* thread = (THREAD*) arguments;
    CATTRLIB_POSIX_THREAD* state = (CATTRLIB_POSIX_THREAD*) thread->state;
    pthread_mutex_lock(&state->gate);
    pthread_mutex_unlock(&state->gate);
    ((void (*)(POINTERW)) thread->entry)(thread->arguments);
    return 0;
}

CATALYST_RESULT cattr_platform_thread_create(POINTERW* state) {
    RESULT allocation = catmm_heap_alloc(state, (NUINT) sizeof(CATTRLIB_POSIX_THREAD));
    if (!status_code_is_success(allocation.status)) return RESULT(allocation.status, 0x0A, 0x01, allocation.detail);
    CATTRLIB_POSIX_THREAD* thread = (CATTRLIB_POSIX_THREAD*) *state;
    thread->capture.gate_initialized = FALSE;
    return RESULT(STATUS_CODE_SUCCESS, 0x0A, 0x02, 0);
}

CATALYST_RESULT cattr_platform_thread_current(POINTERW* state) {
    RESULT allocation = catmm_heap_alloc(state, (NUINT) sizeof(CATTRLIB_POSIX_IDENTITY));
    if (!status_code_is_success(allocation.status)) return RESULT(allocation.status, 0x03, 0x01, allocation.detail);
    CATTRLIB_POSIX_IDENTITY* capture = (CATTRLIB_POSIX_IDENTITY*) *state;
    capture->gate_initialized = FALSE;
    capture->identity = pthread_self();
    return RESULT(STATUS_CODE_SUCCESS, 0x03, 0x02, 0);
}

CATALYST_RESULT cattr_platform_thread_start(THREAD* owner) {
    CATTRLIB_POSIX_THREAD* thread = (CATTRLIB_POSIX_THREAD*) owner->state;
    thread->capture.gate_initialized = FALSE;
    int error = pthread_mutex_init(&thread->gate, 0);
    if (error != 0) return RESULT(cattr_posix_status(error), 0x04, 0x02, 0);
    thread->capture.gate_initialized = TRUE;
    error = pthread_mutex_lock(&thread->gate);
    if (error != 0) return RESULT(cattr_posix_status(error), 0x04, 0x05, 0);
    error = pthread_create(&thread->capture.identity, 0, cattr_posix_entry, owner);
    pthread_mutex_unlock(&thread->gate);
    if (error != 0) return RESULT(cattr_posix_status(error), 0x04, 0x03, 0);
    return RESULT(STATUS_CODE_SUCCESS, 0x04, 0x04, 0);
}

CATALYST_RESULT cattr_platform_thread_wait(POINTERW state) {
    int error = pthread_join(((CATTRLIB_POSIX_IDENTITY*) state)->identity, 0);
    if (error != 0) return RESULT(cattr_posix_status(error), 0x05, 0x01, 0);
    return RESULT(STATUS_CODE_SUCCESS, 0x05, 0x02, 0);
}

CATALYST_BOOL cattr_platform_thread_equals(POINTER first, POINTER second) {
    return pthread_equal(((const CATTRLIB_POSIX_IDENTITY*) first)->identity, ((const CATTRLIB_POSIX_IDENTITY*) second)->identity) ? TRUE : FALSE;
}

CATALYST_BOOL cattr_platform_thread_is_current(POINTER state) {
    return pthread_equal(((const CATTRLIB_POSIX_IDENTITY*) state)->identity, pthread_self()) ? TRUE : FALSE;
}

CATALYST_RESULT cattr_platform_thread_free(POINTERW* state) {
    CATTRLIB_POSIX_IDENTITY* capture = (CATTRLIB_POSIX_IDENTITY*) *state;
    if (capture->gate_initialized) {
        int error = pthread_mutex_destroy(&((CATTRLIB_POSIX_THREAD*) *state)->gate);
        if (error != 0) return RESULT(cattr_posix_status(error), 0x06, 0x01, 0);
        capture->gate_initialized = FALSE;
    }
    RESULT release = cattr_posix_release(state);
    return RESULT(release.status, 0x06, 0x02, release.detail);
}

/* -------------------------------------------------------------------------------------------------
 * MONITOR
 * ------------------------------------------------------------------------------------------------- */

struct CATTRLIB_POSIX_MONITOR {
    pthread_mutex_t mutex;
    pthread_cond_t condition;
    #if TARGET_PLATFORM_LINUX
    pthread_condattr_t attributes;
    BOOL attributes_initialized;
    #endif
    BOOL mutex_initialized;
    BOOL condition_initialized;
};

struct CATTRLIB_POSIX_DISPATCHER {
    CATTRLIB_DISPATCHER_STATE common;
    CATTRLIB_POSIX_MONITOR monitor;
};

CATALYST_RESULT cattr_platform_monitor_create(POINTERW* state, CATALYST_BOOL for_dispatcher) {
    const NUINT extent = for_dispatcher ? (NUINT) sizeof(CATTRLIB_POSIX_DISPATCHER) : (NUINT) sizeof(CATTRLIB_POSIX_MONITOR);
    RESULT allocation = catmm_heap_alloc(state, extent);
    if (!status_code_is_success(allocation.status)) return RESULT(allocation.status, CATTRLIB_CONTEXT_NATIVE_MONITOR_CREATE, CATTRLIB_OP_NATIVE_MONITOR_CREATE_ALLOCATE, allocation.detail);
    CATTRLIB_POSIX_MONITOR* monitor;
    if (for_dispatcher) {
        CATTRLIB_POSIX_DISPATCHER* dispatcher = (CATTRLIB_POSIX_DISPATCHER*) *state;
        monitor = &dispatcher->monitor;
        dispatcher->common.monitor = monitor;
    } else {
        monitor = (CATTRLIB_POSIX_MONITOR*) *state;
    }
    monitor->mutex_initialized = FALSE;
    monitor->condition_initialized = FALSE;
    #if TARGET_PLATFORM_LINUX
    monitor->attributes_initialized = FALSE;
    #endif
    int error = pthread_mutex_init(&monitor->mutex, 0);
    if (error != 0) return RESULT(cattr_posix_status(error), CATTRLIB_CONTEXT_NATIVE_MONITOR_CREATE, CATTRLIB_OP_NATIVE_MONITOR_CREATE_INITIALIZE_MUTEX, 0);
    monitor->mutex_initialized = TRUE;
    #if TARGET_PLATFORM_LINUX
    error = pthread_condattr_init(&monitor->attributes);
    if (error != 0) return RESULT(cattr_posix_status(error), CATTRLIB_CONTEXT_NATIVE_MONITOR_CREATE, CATTRLIB_OP_NATIVE_MONITOR_CREATE_INITIALIZE_ATTRIBUTES, 0);
    monitor->attributes_initialized = TRUE;
    error = pthread_condattr_setclock(&monitor->attributes, CLOCK_MONOTONIC);
    if (error != 0) return RESULT(cattr_posix_status(error), CATTRLIB_CONTEXT_NATIVE_MONITOR_CREATE, CATTRLIB_OP_NATIVE_MONITOR_CREATE_SELECT_CLOCK, 0);
    error = pthread_cond_init(&monitor->condition, &monitor->attributes);
    #else
    error = pthread_cond_init(&monitor->condition, 0);
    #endif
    if (error != 0) return RESULT(cattr_posix_status(error), CATTRLIB_CONTEXT_NATIVE_MONITOR_CREATE, CATTRLIB_OP_NATIVE_MONITOR_CREATE_INITIALIZE_CONDITION, 0);
    monitor->condition_initialized = TRUE;
    #if TARGET_PLATFORM_LINUX
    error = pthread_condattr_destroy(&monitor->attributes);
    if (error != 0) return RESULT(cattr_posix_status(error), CATTRLIB_CONTEXT_NATIVE_MONITOR_CREATE, CATTRLIB_OP_NATIVE_MONITOR_CREATE_DESTROY_ATTRIBUTES, 0);
    monitor->attributes_initialized = FALSE;
    #endif
    return RESULT(STATUS_CODE_SUCCESS, CATTRLIB_CONTEXT_NATIVE_MONITOR_CREATE, CATTRLIB_OP_NATIVE_MONITOR_CREATE_READY, 0);
}

void cattr_platform_monitor_lock(POINTERW state) {
    pthread_mutex_lock(&((CATTRLIB_POSIX_MONITOR*) state)->mutex);
}

void cattr_platform_monitor_unlock(POINTERW state) {
    pthread_mutex_unlock(&((CATTRLIB_POSIX_MONITOR*) state)->mutex);
}

void cattr_platform_monitor_notify(POINTERW state) {
    pthread_cond_broadcast(&((CATTRLIB_POSIX_MONITOR*) state)->condition);
}

/* Finite timeout is milliseconds. Compute elapsed time from the original
 * monotonic sample, not from the last wake. Use bounded native wait slices
 * so a pointer-width timeout need never fit into a native absolute deadline.
 * Native seconds/nanoseconds are confined to the POSIX boundary.
 */
static BOOL cattr_posix_remaining(NUINT timeout, const timespec* start, const timespec* now, timespec* relative) {
    time_t elapsed_seconds = now->tv_sec - start->tv_sec;
    long elapsed_nanos = now->tv_nsec - start->tv_nsec;
    if (elapsed_nanos < 0) {
        --elapsed_seconds;
        elapsed_nanos += 1000000000L;
    }
    NUINT seconds = (NUINT) (timeout / (NUINT) 1000);
    long nanos = (long) (timeout % (NUINT) 1000) * 1000000L;
    /* Both sides are nonnegative. Avoid narrowing elapsed native seconds. */
    if (elapsed_seconds > seconds || (elapsed_seconds == seconds && elapsed_nanos >= nanos)) return FALSE;
    seconds = (NUINT) (seconds - (NUINT) elapsed_seconds);
    nanos -= elapsed_nanos;
    if (nanos < 0) {
        --seconds;
        nanos += 1000000000L;
    }
    if (seconds > (NUINT) 60) {
        relative->tv_sec = 60;
        relative->tv_nsec = 0;
    } else {
        relative->tv_sec = (time_t) seconds;
        relative->tv_nsec = nanos;
    }
    return TRUE;
}

CATALYST_RESULT cattr_platform_monitor_wait(POINTERW state, NUINT timeout, CATALYST_BOOL (*ready)(POINTERW), POINTERW arguments) {
    CATTRLIB_POSIX_MONITOR* monitor = (CATTRLIB_POSIX_MONITOR*) state;
    timespec start;
    if (timeout != CATALYST_NUINT_MAX && clock_gettime(CLOCK_MONOTONIC, &start) != 0)
        return RESULT(cattr_posix_status(errno), CATTRLIB_CONTEXT_NATIVE_MONITOR_WAIT, CATTRLIB_OP_NATIVE_MONITOR_WAIT_START_CLOCK, 0);
    for (;;) {
        int error;
        if (timeout == CATALYST_NUINT_MAX) {
            error = pthread_cond_wait(&monitor->condition, &monitor->mutex);
        } else {
            timespec now;
            timespec relative;
            if (clock_gettime(CLOCK_MONOTONIC, &now) != 0)
                return RESULT(cattr_posix_status(errno), CATTRLIB_CONTEXT_NATIVE_MONITOR_WAIT, CATTRLIB_OP_NATIVE_MONITOR_WAIT_CURRENT_CLOCK, 0);
            if (!cattr_posix_remaining(timeout, &start, &now, &relative))
                return RESULT(STATUS_CODE_ERROR_TIMEOUT, CATTRLIB_CONTEXT_NATIVE_MONITOR_WAIT, CATTRLIB_OP_NATIVE_MONITOR_WAIT_POSIX_TIMEOUT, 0);
    #if TARGET_PLATFORM_LINUX
            timespec deadline;
            deadline.tv_nsec = now.tv_nsec + relative.tv_nsec;
            if (__builtin_add_overflow(now.tv_sec, relative.tv_sec, &deadline.tv_sec))
                return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, CATTRLIB_CONTEXT_NATIVE_MONITOR_WAIT, CATTRLIB_OP_NATIVE_MONITOR_WAIT_DEADLINE, 0);
            if (deadline.tv_nsec >= 1000000000L) {
                deadline.tv_nsec -= 1000000000L;
                if (__builtin_add_overflow(deadline.tv_sec, (time_t) 1, &deadline.tv_sec))
                    return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, CATTRLIB_CONTEXT_NATIVE_MONITOR_WAIT, CATTRLIB_OP_NATIVE_MONITOR_WAIT_DEADLINE_CARRY, 0);
            }
            error = pthread_cond_timedwait(&monitor->condition, &monitor->mutex, &deadline);
    #else
            error = pthread_cond_timedwait_relative_np(&monitor->condition, &monitor->mutex, &relative);
    #endif
        }
        /* The predicate can admit work. Do not invoke it after a genuine
         * native failure; timeout/spurious wakes still recheck readiness. */
        if (error != 0 && error != ETIMEDOUT)
            return RESULT(cattr_posix_status(error), CATTRLIB_CONTEXT_NATIVE_MONITOR_WAIT, CATTRLIB_OP_NATIVE_MONITOR_WAIT_POSIX_WAIT, 0);
        if (ready(arguments)) return RESULT(STATUS_CODE_SUCCESS, CATTRLIB_CONTEXT_NATIVE_MONITOR_WAIT, CATTRLIB_OP_NATIVE_MONITOR_WAIT_POSIX_READY, 0);
    }
}

CATALYST_RESULT cattr_platform_monitor_free(POINTERW* state, POINTERW native) {
    CATTRLIB_POSIX_MONITOR* monitor = (CATTRLIB_POSIX_MONITOR*) native;
    if (monitor->condition_initialized) {
        int error = pthread_cond_destroy(&monitor->condition);
        if (error != 0) return RESULT(cattr_posix_status(error), CATTRLIB_CONTEXT_NATIVE_MONITOR_FREE, CATTRLIB_OP_NATIVE_MONITOR_FREE_DESTROY_CONDITION, 0);
        monitor->condition_initialized = FALSE;
    }
    #if TARGET_PLATFORM_LINUX
    if (monitor->attributes_initialized) {
        int error = pthread_condattr_destroy(&monitor->attributes);
        if (error != 0) return RESULT(cattr_posix_status(error), CATTRLIB_CONTEXT_NATIVE_MONITOR_FREE, CATTRLIB_OP_NATIVE_MONITOR_FREE_DESTROY_ATTRIBUTES, 0);
        monitor->attributes_initialized = FALSE;
    }
    #endif
    if (monitor->mutex_initialized) {
        int error = pthread_mutex_destroy(&monitor->mutex);
        if (error != 0) return RESULT(cattr_posix_status(error), CATTRLIB_CONTEXT_NATIVE_MONITOR_FREE, CATTRLIB_OP_NATIVE_MONITOR_FREE_DESTROY_MUTEX, 0);
        monitor->mutex_initialized = FALSE;
    }
    RESULT release = cattr_posix_release(state);
    return RESULT(release.status, CATTRLIB_CONTEXT_NATIVE_MONITOR_FREE, CATTRLIB_OP_NATIVE_MONITOR_FREE_RELEASE, release.detail);
}

void cattr_platform_yield() {
    sched_yield();
}
#endif /* TARGET_PLATFORM_LINUX || TARGET_PLATFORM_DARWIN */
