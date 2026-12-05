#include "cmakecfg.h"
#if TARGET_PLATFORM_DARWIN
#include "cattrlib.internal.hpp"

using namespace catalyst;

struct CATTRLIB_DARWIN_SEMAPHORE {
    MONITOR monitor;
    NUINT count;
};

static CATALYST_BOOL cattr_darwin_semaphore_ready(POINTERW state) {
    return ((CATTRLIB_DARWIN_SEMAPHORE*) state)->count != 0 ? TRUE : FALSE;
}

CATALYST_RESULT cattr_platform_semaphore_create(POINTERW* state, NUINT initial_count) {
    RESULT allocation = catmm_heap_alloc(state, (NUINT) sizeof(CATTRLIB_DARWIN_SEMAPHORE));
    if (!status_code_is_success(allocation.status)) return RESULT(allocation.status, CATTRLIB_CONTEXT_NATIVE_SEMAPHORE_CREATE, CATTRLIB_OP_NATIVE_SEMAPHORE_CREATE_ALLOCATE, allocation.detail);
    CATTRLIB_DARWIN_SEMAPHORE* semaphore = (CATTRLIB_DARWIN_SEMAPHORE*) *state;
    semaphore->count = initial_count;
    RESULT created = cattr_monitor_create(&semaphore->monitor);
    if (!status_code_is_success(created.status)) return RESULT(created.status, CATTRLIB_CONTEXT_NATIVE_SEMAPHORE_CREATE, CATTRLIB_OP_NATIVE_SEMAPHORE_CREATE_INITIALIZE, created.detail);
    return RESULT(STATUS_CODE_SUCCESS, CATTRLIB_CONTEXT_NATIVE_SEMAPHORE_CREATE, CATTRLIB_OP_NATIVE_SEMAPHORE_CREATE_READY, 0);
}

CATALYST_RESULT cattr_platform_semaphore_wait(POINTERW state) {
    CATTRLIB_DARWIN_SEMAPHORE* semaphore = (CATTRLIB_DARWIN_SEMAPHORE*) state;
    cattr_monitor_lock(&semaphore->monitor);
    RESULT waited = cattr_monitor_wait(&semaphore->monitor, CATALYST_NUINT_MAX, cattr_darwin_semaphore_ready, state);
    if (!status_code_is_success(waited.status)) {
        cattr_monitor_unlock(&semaphore->monitor);
        return RESULT(waited.status, CATTRLIB_CONTEXT_NATIVE_SEMAPHORE_WAIT, CATTRLIB_OP_NATIVE_SEMAPHORE_WAIT_WAIT, waited.detail);
    }
    --semaphore->count;
    cattr_monitor_unlock(&semaphore->monitor);
    return RESULT(STATUS_CODE_SUCCESS, CATTRLIB_CONTEXT_NATIVE_SEMAPHORE_WAIT, CATTRLIB_OP_NATIVE_SEMAPHORE_WAIT_ACQUIRED, 0);
}

CATALYST_RESULT cattr_platform_semaphore_post(POINTERW state) {
    CATTRLIB_DARWIN_SEMAPHORE* semaphore = (CATTRLIB_DARWIN_SEMAPHORE*) state;
    cattr_monitor_lock(&semaphore->monitor);
    if (semaphore->count == CATTRLIB_SEMAPHORE_LIMIT) {
        cattr_monitor_unlock(&semaphore->monitor);
        return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, CATTRLIB_CONTEXT_NATIVE_SEMAPHORE_POST, CATTRLIB_OP_NATIVE_SEMAPHORE_POST_OVERFLOW, 0);
    }
    ++semaphore->count;
    if (semaphore->count == 1) cattr_monitor_notify_all(&semaphore->monitor);
    cattr_monitor_unlock(&semaphore->monitor);
    return RESULT(STATUS_CODE_SUCCESS, CATTRLIB_CONTEXT_NATIVE_SEMAPHORE_POST, CATTRLIB_OP_NATIVE_SEMAPHORE_POST_POSTED, 0);
}

CATALYST_RESULT cattr_platform_semaphore_free(POINTERW* state) {
    CATTRLIB_DARWIN_SEMAPHORE* semaphore = (CATTRLIB_DARWIN_SEMAPHORE*) *state;
    RESULT disposed = cattr_monitor_free(&semaphore->monitor);
    if (!status_code_is_success(disposed.status)) return RESULT(disposed.status, CATTRLIB_CONTEXT_NATIVE_SEMAPHORE_FREE, CATTRLIB_OP_NATIVE_SEMAPHORE_FREE_DESTROY, disposed.detail);
    RESULT released = catmm_heap_free(semaphore);
    if (!status_code_is_success(released.status)) return RESULT(released.status, CATTRLIB_CONTEXT_NATIVE_SEMAPHORE_FREE, CATTRLIB_OP_NATIVE_SEMAPHORE_FREE_RELEASE, released.detail);
    *state = 0;
    return RESULT(STATUS_CODE_SUCCESS, CATTRLIB_CONTEXT_NATIVE_SEMAPHORE_FREE, CATTRLIB_OP_NATIVE_SEMAPHORE_FREE_RELEASED, 0);
}
#endif
