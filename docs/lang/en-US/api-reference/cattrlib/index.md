# CATTRLIB

Provides Event, Process, Thread, Mutex, Semaphore, Monitor and Dispatcher operations for notification, execution, synchronization and work selection.

**C Header:** `cattrlib.h`  
**C++ Header:** `cattrlib.hpp`  
**Namespace:** `catalyst`  
**Library:** `cattr`  
**Dependencies:** [CATALYST](../catalyst/index.md), [CATMMLIB](../catmmlib/index.md), [CATRLLIB](../catrllib/index.md)  
**Specification:** [FRELSPEC Revision 2.1](https://catalystui.org/specifications/languages/frelspec/)

## Contents

- [Usage Notes](#usage-notes)
- [Summary](#summary)
- [Macros](#macros-1)
- [Types](#types-1)
- [Functions](#functions-1)

## Usage Notes

CATTRLIB implements FRELSPEC Process, Thread, and Dispatcher relationships. Catalyst memory and collections provide bookkeeping; POSIX (Linux/macOS) or Win32 (Windows) provides execution and synchronization. CMake builds CATTRLIB only on these targets.

Standalone Events own ordered subscriber Arrays, borrow contexts, and invoke synchronously on the calling thread without native event handles. Synchronize mutation against all access; unchanged Events allow concurrent invocation with synchronized contexts. Do not change subscriptions or free during invocation.

Initialize unused storage; do not shallow-copy owners, change fields, or free allocations separately. Processes outlive borrowing Threads, which outlive borrowing Dispatchers. Preserve executable/argument lifetimes and serialize lifecycle changes against external use. Dispatchers synchronize submission, counting, waiting, polling, and closing internally.

Standalone mutexes provide exclusive, process-local ownership. Successful unlock and subsequent lock synchronize access to protected data between threads. Acquisition may block; no fairness or acquisition order is guaranteed. Mutexes are non-recursive and do not remain useful after their owning thread exits without unlocking.

The associated thread services its dispatcher through wait and poll; the dispatcher neither starts nor joins it. Same-thread submissions execute directly without queue selection. Close admission before service ends if callers may submit or wait; establish quiescence before free. Callbacks must return normally; native cancellation, forced termination, and cyclic awaited dependencies are outside the contract.

Invocations remain distinct even with identical executables and arguments. A Pool reserves invocation records; FIFO uses only a Queue, custom selection only a Set. Count works in both modes. Custom rules receive live references under the monitor; do not mutate pending storage or reenter the dispatcher.

Native failures map to Catalyst statuses, not native error numbers in Result detail. Allocation and collection failures retain applicable status/detail. Result tables describe mapped outcomes; native failure availability depends on backend and operation.

For Core-wide requirements, see [Assumptions](../../assumptions/index.md).

## Summary

### Macros

| Macro | Meaning |
| --- | --- |
| [CATTRLIB_API](#cattrlib_api) | Native symbol export/import annotation. |

### Types

| Type | Meaning |
| --- | --- |
| [CATTRLIB_POINTERX](#cattrlib_pointerx) | Reference to executable instructions. |
| [CATTRLIB_SUBSCRIBER](#cattrlib_subscriber) | Executable reference with optional context. |
| [CATTRLIB_EVENT](#cattrlib_event) | Ordered collection of subscribers. |
| [CATTRLIB_PROCESS](#cattrlib_process) | Bounded flow of execution. |
| [CATTRLIB_THREAD](#cattrlib_thread) | Path of execution within a process. |
| [CATTRLIB_MUTEX](#cattrlib_mutex) | Exclusive, non-recursive lock. |
| [CATTRLIB_SEMAPHORE](#cattrlib_semaphore) | Unnamed process-local permit counter. |
| [CATTRLIB_MONITOR](#cattrlib_monitor) | Exclusive lock with a condition for coordinating waiters. |
| [CATTRLIB_DISPATCHER](#cattrlib_dispatcher) | Mechanism selecting work for a thread. |

### Functions

#### Event

| Function | Behavior |
| --- | --- |
| [cattr_event_init](#cattr_event_init) | Initialize an empty Event. |
| [cattr_event_subscribe](#cattr_event_subscribe) | Append a subscriber. |
| [cattr_event_unsubscribe](#cattr_event_unsubscribe) | Remove the last matching subscriber. |
| [cattr_event_invoke](#cattr_event_invoke) | Invoke all subscribers. |
| [cattr_event_free](#cattr_event_free) | Release Event storage. |

#### Process

| Function | Behavior |
| --- | --- |
| [cattr_process_current](#cattr_process_current) | Capture current process identity. |
| [cattr_process_equals](#cattr_process_equals) | Compare process identities. |
| [cattr_process_free](#cattr_process_free) | Release process identity storage. |

#### Thread

| Function | Behavior |
| --- | --- |
| [cattr_thread_create](#cattr_thread_create) | Establish an unstarted thread. |
| [cattr_thread_current](#cattr_thread_current) | Capture current thread identity. |
| [cattr_thread_start](#cattr_thread_start) | Start a created thread. |
| [cattr_thread_wait](#cattr_thread_wait) | Join a started thread. |
| [cattr_thread_equals](#cattr_thread_equals) | Compare thread identities. |
| [cattr_thread_free](#cattr_thread_free) | Release thread state. |

#### Mutex

| Function | Behavior |
| --- | --- |
| [cattr_mutex_create](#cattr_mutex_create) | Establish an unlocked mutex. |
| [cattr_mutex_lock](#cattr_mutex_lock) | Acquire exclusive ownership. |
| [cattr_mutex_unlock](#cattr_mutex_unlock) | Release ownership. |
| [cattr_mutex_free](#cattr_mutex_free) | Release quiescent mutex storage. |

#### Semaphore

| Function | Behavior |
| --- | --- |
| [cattr_semaphore_create](#cattr_semaphore_create) | Establish an unnamed semaphore. |
| [cattr_semaphore_wait](#cattr_semaphore_wait) | Acquire one permit, blocking if necessary. |
| [cattr_semaphore_post](#cattr_semaphore_post) | Add one permit. |
| [cattr_semaphore_free](#cattr_semaphore_free) | Release quiescent semaphore storage. |

#### Monitor

| Function | Behavior |
| --- | --- |
| [cattr_monitor_create](#cattr_monitor_create) | Establish an unlocked monitor. |
| [cattr_monitor_lock](#cattr_monitor_lock) | Acquire exclusive ownership. |
| [cattr_monitor_unlock](#cattr_monitor_unlock) | Release ownership. |
| [cattr_monitor_wait](#cattr_monitor_wait) | Wait for a protected predicate. |
| [cattr_monitor_notify_all](#cattr_monitor_notify_all) | Wake current waiters so they can recheck. |
| [cattr_monitor_free](#cattr_monitor_free) | Release quiescent monitor storage. |

#### Dispatcher

| Function | Behavior |
| --- | --- |
| [cattr_dispatcher_create](#cattr_dispatcher_create) | Establish bounded dispatch storage. |
| [cattr_dispatcher_submit](#cattr_dispatcher_submit) | Execute directly or submit an independent invocation. |
| [cattr_dispatcher_inspect](#cattr_dispatcher_inspect) | Inspect a live rule candidate. |
| [cattr_dispatcher_count](#cattr_dispatcher_count) | Count pending invocations. |
| [cattr_dispatcher_wait](#cattr_dispatcher_wait) | Wait for work availability. |
| [cattr_dispatcher_poll](#cattr_dispatcher_poll) | Select and execute one invocation. |
| [cattr_dispatcher_close](#cattr_dispatcher_close) | Close admission and cancel pending work. |
| [cattr_dispatcher_free](#cattr_dispatcher_free) | Release closed dispatcher resources. |

## Macros

### CATTRLIB_API

Export/import annotation for CATTRLIB's C ABI. On Windows/Cygwin, `CATTRLIB_EXPORTS` selects `__declspec(dllexport)` and `CATTRLIB_USE_DLL` selects `__declspec(dllimport)`; otherwise the macro is empty. The `cattr` library depends on `catrl` and transitively `catmm`. The CMake `cattrlib_static` and `cattrlib_shared` targets propagate corresponding Catalyst dependencies and supply native threading linkage where required.

## Types

### CATTRLIB_POINTERX

Opaque function pointer, not a data pointer. Convert an actual `void (CATMMLIB_POINTERW)` function for entry or submission, or `void (CATMMLIB_POINTERW, CATMMLIB_POINTERW)` for subscription, to this type. CATTRLIB converts it back before invocation. Do not call the converted reference directly.

```c
typedef void (*CATTRLIB_POINTERX)(void);
```

**C++ equivalent:** `catalyst::POINTERX`.

### CATTRLIB_SUBSCRIBER

An executable reference bound to an optional context.

```c
typedef struct CATTRLIB_SUBSCRIBER {
    CATTRLIB_POINTERX operation;
    CATMMLIB_POINTERW context;
} CATTRLIB_SUBSCRIBER;
```

**Fields:**

- `operation`: Borrowed executable reference to a function returning normally.  
- `context`: Borrowed pointer supplied as the first callback argument; may be null.

**C++ equivalent:** `catalyst::SUBSCRIBER`.

### CATTRLIB_EVENT

An ordered collection of subscribers invoked upon an occurrence. Owns its Array, not its subscribers' contexts.

```c
typedef struct CATTRLIB_EVENT {
    CATRLLIB_ARRAY subscribers;
} CATTRLIB_EVENT;
```

**Fields:**

- `subscribers`: Owned Array of Subscriber records. Do not modify its storage directly.

**C++ equivalent:** `catalyst::EVENT`.

### CATTRLIB_PROCESS

A bounded flow of execution which transforms input into output. The current backend captures the native process identity; it does not create, enumerate or terminate processes.

```c
typedef struct CATTRLIB_PROCESS {
    CATMMLIB_POINTERW state;
} CATTRLIB_PROCESS;
```

**Fields:**

- `state`: Owned opaque process identity storage.

**C++ equivalent:** `catalyst::PROCESS`.

### CATTRLIB_THREAD

A path of execution contained within a process. Created threads own native execution resources; captures own only identity storage.

```c
typedef struct CATTRLIB_THREAD {
    CATTRLIB_PROCESS* process;
    CATTRLIB_POINTERX entry;
    CATMMLIB_POINTERW arguments;
    CATMMLIB_POINTERW state;
} CATTRLIB_THREAD;
```

**Fields:**

- `process`: Borrowed Process, kept live through cleanup.  
- `entry`: Executable reference; null for a capture.  
- `arguments`: Borrowed pointer passed to entry; null for a capture.  
- `state`: Owned opaque native and lifecycle state.

**C++ equivalent:** `catalyst::THREAD`.

### CATTRLIB_MUTEX

An exclusive, non-recursive lock for use by threads within one process. Do not copy a live record or access its native state directly.

```c
typedef struct CATTRLIB_MUTEX {
    CATMMLIB_POINTERW state;
} CATTRLIB_MUTEX;
```

**Fields:**

- `state`: Owned native state, or null when empty.

**C++ equivalent:** `catalyst::MUTEX`.

### CATTRLIB_SEMAPHORE

An unnamed process-local permit counter. Do not copy a live record or access its state directly.

```c
typedef struct CATTRLIB_SEMAPHORE {
    CATMMLIB_POINTERW state;
} CATTRLIB_SEMAPHORE;
```

**Fields:**

- `state`: Owned platform state, or null when empty.

**C++ equivalent:** `catalyst::SEMAPHORE`.

### CATTRLIB_MONITOR

An exclusive, non-recursive process-local lock and a condition associated with that lock. A notification does not persist; persist the condition in protected state. Do not copy a live record or change its state directly.

```c
typedef struct CATTRLIB_MONITOR {
    CATMMLIB_POINTERW state;
} CATTRLIB_MONITOR;
```

**Fields:**

- `state`: Owned native state, or null when empty.

**C++ equivalent:** `catalyst::MONITOR`.

### CATTRLIB_DISPATCHER

Selects pending invocations according to a dispatch rule and executes them on one associated thread. Owns a bounded invocation Pool and exactly one allocated pending collection.

```c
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
```

**Fields:**

- `thread`: Borrowed associated Thread, kept live through cleanup.  
- `work`: Owned Set of opaque invocation references for a custom rule; empty and unallocated in FIFO mode.  
- `rule`: Borrowed selection callback, or null for FIFO.  
- `submitted`: Invoked by the submitting thread after each successful admission, before awaiting completion.  
- `executing`: Invoked by the associated thread immediately before the selected callback.  
- `executed`: Invoked by the associated thread after the callback returns, before completion is published.  
- `cancelled`: Invoked once for each pending invocation removed without execution, on the cancelling thread (submission failure or close).  
- `closed`: Invoked by the closing thread once, after close cancels pending work.  
- `state`: Owned opaque monitor, Pool and FIFO bookkeeping.

Direct same-thread submissions bypass these five dispatcher Events; the Events describe queued work and closure. The dispatcher owns five Events. Change subscriptions only while dispatcher operations and callbacks are quiescent; never invoke or free these events separately. Subscribers receive their context and the dispatcher, not a work-item reference.

Handlers run synchronously outside the monitor. They may query the dispatcher but must return normally without waiting on its progress. Concurrent delivery has no cross-thread ordering guarantee; synchronize shared contexts. Close notifications follow cancellation of removed work.

**C++ equivalent:** `catalyst::DISPATCHER`.

## Functions

### Event

#### cattr_event_init

```c
void cattr_event_init(CATTRLIB_EVENT* event);
```

Initialize an empty Event without allocating storage.

**Parameters:**

- `event`: Writable unused Event storage.

**C++ equivalent:** `catalyst::event_init`.

#### cattr_event_subscribe

```c
CATALYST_RESULT cattr_event_subscribe(
    CATTRLIB_EVENT* event,
    CATTRLIB_POINTERX operation,
    CATMMLIB_POINTERW context
);
```

Append a subscriber, expanding capacity geometrically when needed, bounded by the representable allocation extent. Duplicate pairs are permitted. Failure preserves existing subscriptions.

**Parameters:**

- `event`: Initialized Event; no concurrent access.  
- `operation`: Non-null reference to `void (CATMMLIB_POINTERW, CATMMLIB_POINTERW)`; must return normally.  
- `context`: Borrowed pointer, optionally null; keep live through invocation.

**C++ equivalent:** `catalyst::event_subscribe`.

**Context:** `0x11`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x90110100` | `ERROR_BUFFER_OVERFLOW`: No representable spare slot | Reject growth | — |
| `0x82110200` | `ERROR_INVALID_STATE`: Release or pending cleanup failed | Expand Array | — |
| `0x84110200` | `ERROR_ACCESS_DENIED`: Allocation, release or cleanup denied | Expand Array | — |
| `0x86110200` | `ERROR_SYSTEM_NOT_SUPPORTED`: Allocation configuration unsupported | Expand Array | — |
| `0x90110200` | `ERROR_BUFFER_OVERFLOW`: Allocation extent unrepresentable | Expand Array | — |
| `0x91110200` | `ERROR_ALLOCATION_FAILED`: Allocation or resize failed | Expand Array | — |
| `0x82110284` | `ERROR_INVALID_STATE`: Dual cleanup failure | Expand Array | Other failure is `ERROR_ACCESS_DENIED` |
| `0x84110282` | `ERROR_ACCESS_DENIED`: Dual cleanup failure | Expand Array | Other failure is `ERROR_INVALID_STATE` |
| `0x00110300` | `SUCCESS` | Append subscriber | — |

**See Also:** [catrl_array_expand](../catrllib/index.md#catrl_array_expand).

#### cattr_event_unsubscribe

```c
CATALYST_BOOL cattr_event_unsubscribe(
    CATTRLIB_EVENT* event,
    CATTRLIB_POINTERX operation,
    CATMMLIB_POINTERW context
);
```

Remove the last subscriber matching both references, preserving remaining order and capacity.

**Parameters:**

- `event`: Initialized Event; no concurrent access.  
- `operation`: Executable reference to match.  
- `context`: Context pointer to match, optionally null.

**C++ equivalent:** `catalyst::event_unsubscribe`.

**Returns:** `CATALYST_TRUE` if removed; otherwise `CATALYST_FALSE`.

#### cattr_event_invoke

```c
void cattr_event_invoke(CATTRLIB_EVENT* event, CATMMLIB_POINTERW arguments);
```

Execute every subscriber in subscription order on the invoking thread, without allocating or consuming subscriptions. Pass the registered context followed by invocation arguments. Empty invocation is a no-op. All handlers must return normally; no subscription mutation or release may occur during invocation.

**Parameters:**

- `event`: Initialized Event with stable subscriber storage.  
- `arguments`: Borrowed pointer passed unchanged, optionally null if accepted by subscribers.

**C++ equivalent:** `catalyst::event_invoke`.

#### cattr_event_free

```c
CATALYST_RESULT cattr_event_free(CATTRLIB_EVENT* event);
```

Release owned storage, leaving an empty reusable Event. Failure retains ownership for retry.

**Parameters:**

- `event`: Initialized Event with no active users, including already released storage.

**C++ equivalent:** `catalyst::event_free`.

**Context:** `0x12`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x01120100` | `SUCCESS_NOOP`: No allocation | Release Array | — |
| `0x82120100` | `ERROR_INVALID_STATE`: Release or pending cleanup failed | Release Array | — |
| `0x84120100` | `ERROR_ACCESS_DENIED`: Release or cleanup denied | Release Array | — |
| `0x00120100` | `SUCCESS` | Release Array | — |

### Process

#### cattr_process_current

```c
CATALYST_RESULT cattr_process_current(CATTRLIB_PROCESS* process);
```

Capture the current native process into unused storage. The record owns its identity storage, not the native process. Failure leaves state null.

**Parameters:**

- `process`: Writable unused Process storage.

**C++ equivalent:** `catalyst::process_current`.

**Context:** `0x01`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x00010100` | `SUCCESS` | Capture identity | — |
| `0x84010100` | `ERROR_ACCESS_DENIED`: Allocation denied | Allocate identity record | — |
| `0x86010100` | `ERROR_SYSTEM_NOT_SUPPORTED`: Native allocation configuration unsupported | Allocate identity record | — |
| `0x90010100` | `ERROR_BUFFER_OVERFLOW`: Allocation extent unrepresentable | Allocate identity record | — |
| `0x91010100` | `ERROR_ALLOCATION_FAILED`: Allocation failed | Allocate identity record | — |

#### cattr_process_equals

```c
CATALYST_BOOL cattr_process_equals(const CATTRLIB_PROCESS* process1, const CATTRLIB_PROCESS* process2);
```

Determine whether two live Process records identify the same native process.

**Parameters:**

- `process1`: Valid captured Process.  
- `process2`: Valid captured Process.

**C++ equivalent:** `catalyst::process_equals`.

**Returns:** `CATALYST_TRUE` if identities match; otherwise `CATALYST_FALSE`.

#### cattr_process_free

```c
CATALYST_RESULT cattr_process_free(CATTRLIB_PROCESS* process);
```

Release identity storage without terminating the native process. An already released record or failed capture with null state is a no-op. Failure retains ownership for retry.

**Parameters:**

- `process`: Initialized Process with no thread borrowers, including failed capture or released state.

**C++ equivalent:** `catalyst::process_free`.

**Context:** `0x03`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x01030100` | `SUCCESS_NOOP`: No owned state | Keep empty record | — |
| `0x00030200` | `SUCCESS` | Release identity | — |
| `0x82030200` | `ERROR_INVALID_STATE`: Release or pending cleanup failed | Release identity | — |
| `0x84030200` | `ERROR_ACCESS_DENIED`: Release or cleanup denied | Release identity | — |

### Thread

#### cattr_thread_create

```c
CATALYST_RESULT cattr_thread_create(CATTRLIB_THREAD* thread, CATTRLIB_PROCESS* process, CATTRLIB_POINTERX entry, CATMMLIB_POINTERW arguments);
```

Prepare a thread in the current process without starting entry. Failure permits only free.

**Parameters:**

- `thread`: Writable unused Thread storage.  
- `process`: Live Process identifying current native process; borrowed through cleanup.  
- `entry`: Non-null executable reference to `void (CATMMLIB_POINTERW)` returning normally.  
- `arguments`: Borrowed pointer passed unchanged; may be null if accepted by entry.

**C++ equivalent:** `catalyst::thread_create`.

**Context:** `0x04`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x82040100` | `ERROR_INVALID_STATE`: Process does not identify current execution | Validate process | — |
| `0x84040200` | `ERROR_ACCESS_DENIED`: Allocation denied | Allocate thread state | — |
| `0x86040200` | `ERROR_SYSTEM_NOT_SUPPORTED`: Native allocation configuration unsupported | Allocate thread state | — |
| `0x90040200` | `ERROR_BUFFER_OVERFLOW`: Allocation extent unrepresentable | Allocate thread state | — |
| `0x91040200` | `ERROR_ALLOCATION_FAILED`: Allocation failed | Allocate thread state | — |
| `0x00040300` | `SUCCESS` | Establish thread | — |

**See Also:** [cattr_thread_start](#cattr_thread_start), [cattr_thread_free](#cattr_thread_free)

#### cattr_thread_current

```c
CATALYST_RESULT cattr_thread_current(CATTRLIB_THREAD* thread, CATTRLIB_PROCESS* process);
```

Capture the current native thread without starting execution or owning its native lifetime. Entry and arguments are null. Failure permits only free. The captured native identity must remain live through its last use other than free.

**Parameters:**

- `thread`: Writable unused Thread storage.  
- `process`: Live Process identifying current native process; borrowed through cleanup.

**C++ equivalent:** `catalyst::thread_current`.

**Context:** `0x05`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x82050100` | `ERROR_INVALID_STATE`: Process does not identify current execution | Validate process | — |
| `0x84050300` | `ERROR_ACCESS_DENIED`: Allocation denied | Allocate capture state | — |
| `0x86050300` | `ERROR_SYSTEM_NOT_SUPPORTED`: Native allocation configuration unsupported | Allocate capture state | — |
| `0x90050300` | `ERROR_BUFFER_OVERFLOW`: Allocation extent unrepresentable | Allocate capture state | — |
| `0x91050300` | `ERROR_ALLOCATION_FAILED`: Allocation failed | Allocate capture state | — |
| `0x00050400` | `SUCCESS` | Capture identity | — |

#### cattr_thread_start

```c
CATALYST_RESULT cattr_thread_start(CATTRLIB_THREAD* thread);
```

Start an unstarted created Thread. Native identity is published before entry can run; entry may run before this call returns. Failed startup permits free only. Serialize startup against external uses; the entry may use its published Thread.

**Parameters:**

- `thread`: Initialized Thread with valid state.

**C++ equivalent:** `catalyst::thread_start`.

**Context:** `0x06`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x82060100` | `ERROR_INVALID_STATE`: Not created | Validate lifecycle | — |
| `0x82060200` | `ERROR_INVALID_STATE`: Native state or operation failure | Start native thread | — |
| `0x84060200` | `ERROR_ACCESS_DENIED`: Native operation denied | Start native thread | — |
| `0x86060200` | `ERROR_SYSTEM_NOT_SUPPORTED`: Native operation unsupported | Start native thread | — |
| `0x87060200` | `ERROR_TIMEOUT`: Native timeout | Start native thread | — |
| `0x89060200` | `ERROR_INTERRUPTED`: Native operation interrupted | Start native thread | — |
| `0x91060200` | `ERROR_ALLOCATION_FAILED`: Native resources unavailable | Start native thread | — |
| `0x00060300` | `SUCCESS` | Publish execution | — |

#### cattr_thread_wait

```c
CATALYST_RESULT cattr_thread_wait(CATTRLIB_THREAD* thread);
```

Wait indefinitely from another thread until execution completes. Repeat join is a no-op. Native wait failure leaves the started lifecycle unchanged. Serialize joining against external thread and dispatcher operations; the executing entry may continue until joined.

**Parameters:**

- `thread`: Initialized Thread with valid state.

**C++ equivalent:** `catalyst::thread_wait`.

**Context:** `0x07`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x01070100` | `SUCCESS_NOOP`: Already joined | Keep joined state | — |
| `0x82070200` | `ERROR_INVALID_STATE`: Not started or self-join | Validate lifecycle | — |
| `0x82070300` | `ERROR_INVALID_STATE`: Native state or operation failure | Join native thread | — |
| `0x84070300` | `ERROR_ACCESS_DENIED`: Native operation denied | Join native thread | — |
| `0x86070300` | `ERROR_SYSTEM_NOT_SUPPORTED`: Native operation unsupported | Join native thread | — |
| `0x87070300` | `ERROR_TIMEOUT`: Native timeout | Join native thread | — |
| `0x89070300` | `ERROR_INTERRUPTED`: Native operation interrupted | Join native thread | — |
| `0x91070300` | `ERROR_ALLOCATION_FAILED`: Native resources unavailable | Join native thread | — |
| `0x00070400` | `SUCCESS` | Record completion | — |

#### cattr_thread_equals

```c
CATALYST_BOOL cattr_thread_equals(const CATTRLIB_THREAD* thread1, const CATTRLIB_THREAD* thread2);
```

Identical state records compare equal. Otherwise processes must match and both records must be started or captured. Unstarted and joined records compare only to themselves. Distinct captures require live native identities. Comparison of exited but unjoined threads may differ by backend; this is not a portable liveness test.

**Parameters:**

- `thread1`: Initialized Thread with valid state.  
- `thread2`: Initialized Thread with valid state.

**C++ equivalent:** `catalyst::thread_equals`.

**Returns:** `CATALYST_TRUE` for equal identities; otherwise `CATALYST_FALSE`.

#### cattr_thread_free

```c
CATALYST_RESULT cattr_thread_free(CATTRLIB_THREAD* thread);
```

Release a captured, unstarted, joined or failed thread. Started threads must be joined even if entry already ended. Captures are not terminated or joined. Successful release of owned state clears all fields; null state is a no-op. Failure retains remaining resources for retry.

**Parameters:**

- `thread`: Initialized Thread, including failed creation/start or released state, with no active users or borrowing dispatchers.

**C++ equivalent:** `catalyst::thread_free`.

**Context:** `0x09`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x01090100` | `SUCCESS_NOOP`: No owned state | Keep empty record | — |
| `0x82090200` | `ERROR_INVALID_STATE`: Started thread not joined | Validate lifecycle | — |
| `0x82090300` | `ERROR_INVALID_STATE`: Native state or operation failure | Release thread state | — |
| `0x84090300` | `ERROR_ACCESS_DENIED`: Native operation denied | Release thread state | — |
| `0x86090300` | `ERROR_SYSTEM_NOT_SUPPORTED`: Native operation unsupported | Release thread state | — |
| `0x87090300` | `ERROR_TIMEOUT`: Native timeout | Release thread state | — |
| `0x89090300` | `ERROR_INTERRUPTED`: Native operation interrupted | Release thread state | — |
| `0x91090300` | `ERROR_ALLOCATION_FAILED`: Native resources unavailable | Release thread state | — |
| `0x00090500` | `SUCCESS` | Clear ownership | — |

### Mutex

#### cattr_mutex_create

```c
CATALYST_RESULT cattr_mutex_create(CATTRLIB_MUTEX* mutex);
```

Establish a new unlocked mutex. Failure leaves null state unless native initialization and its cleanup both fail, in which case only `cattr_mutex_free` is permitted.

**Parameters:**

- `mutex`: Writable unused record with no owned state.

**C++ equivalent:** `catalyst::mutex_create`.

**Context:** `0x13`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x84130100` | `ERROR_ACCESS_DENIED`: Mach allocation denied (macOS) | Allocate native storage | — |
| `0x86130100` | `ERROR_SYSTEM_NOT_SUPPORTED`: backing page size unavailable or unrepresentable (macOS) | Allocate native storage | — |
| `0x90130100` | `ERROR_BUFFER_OVERFLOW`: backing extent unrepresentable | Allocate native storage | — |
| `0x91130100` | `ERROR_ALLOCATION_FAILED`: backing allocation failed | Allocate native storage | — |
| `0x82130200` | `ERROR_INVALID_STATE`: native initialization rejected its state or attributes (`EINVAL`) | Initialize pthread mutex | — |
| `0x84130200` | `ERROR_ACCESS_DENIED`: native initialization denied (`EPERM`) | Initialize pthread mutex | — |
| `0x91130200` | `ERROR_ALLOCATION_FAILED`: native resources exhausted (`EAGAIN` or `ENOMEM`) | Initialize pthread mutex | — |
| `0x82130300` | `ERROR_INVALID_STATE`: native storage cleanup failed | Release storage after failed initialization | — |
| `0x84130300` | `ERROR_ACCESS_DENIED`: Mach storage cleanup denied (macOS) | Release storage after failed initialization | — |
| `0x00130400` | `SUCCESS` | Establish unlocked native state | — |

#### cattr_mutex_lock

```c
CATALYST_RESULT cattr_mutex_lock(CATTRLIB_MUTEX* mutex);
```

Acquire the mutex, blocking until available. Success makes the calling thread its sole owner. Failure does not acquire ownership.

**Parameters:**

- `mutex`: Live mutex not already owned by the calling thread.

**C++ equivalent:** `catalyst::mutex_lock`.

**Context:** `0x14`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x82140100` | `ERROR_INVALID_STATE`: native acquisition diagnosed invalid state (`EINVAL`) or deadlock (`EDEADLK`) | Acquire pthread mutex | — |
| `0x00140200` | `SUCCESS` | Acquire exclusive ownership | — |

#### cattr_mutex_unlock

```c
CATALYST_RESULT cattr_mutex_unlock(CATTRLIB_MUTEX* mutex);
```

Release ownership so another thread can acquire the mutex. Ownership is not transferred directly to a particular waiter.

**Parameters:**

- `mutex`: Live mutex owned by the calling thread.

**C++ equivalent:** `catalyst::mutex_unlock`.

**Context:** `0x15`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x82150100` | `ERROR_INVALID_STATE`: native release diagnosed invalid state (`EINVAL`) | Release pthread mutex | — |
| `0x84150100` | `ERROR_ACCESS_DENIED`: native release diagnosed that the caller does not own the mutex (`EPERM`) | Release pthread mutex | — |
| `0x00150200` | `SUCCESS` | Release exclusive ownership | — |

#### cattr_mutex_free

```c
CATALYST_RESULT cattr_mutex_free(CATTRLIB_MUTEX* mutex);
```

Release the resources of an unlocked mutex. All users, including blocked acquirers, must have finished. Successful free clears state; a failed release retains remaining resources for another free attempt only.

**Parameters:**

- `mutex`: Unlocked, quiescent mutex; also accepts an empty or cleanup-only record.

**C++ equivalent:** `catalyst::mutex_free`.

**Context:** `0x16`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x01160100` | `SUCCESS_NOOP` | Keep empty record | — |
| `0x82160200` | `ERROR_INVALID_STATE`: native destruction diagnosed invalid or busy state (`EINVAL` or `EBUSY`) | Destroy pthread mutex | — |
| `0x82160300` | `ERROR_INVALID_STATE`: backing release or pending cleanup failed | Free native storage | — |
| `0x84160300` | `ERROR_ACCESS_DENIED`: Mach backing release or pending cleanup denied (macOS) | Free native storage | — |
| `0x00160400` | `SUCCESS` | Clear ownership | — |

On Linux and macOS the mutex uses the same pthread API as CATTRLIB's internal synchronization. On Windows it uses an exclusive SRW lock. Native types are not part of the public ABI. Native diagnostics do not replace caller preconditions: the pthread backend is not required to diagnose misuse, and Windows acquisition and release do not report native errors.

### Semaphore

Linux uses unnamed POSIX semaphores; Windows uses unnamed Win32 semaphores. macOS keeps a Catalyst count under a Core monitor and sleeps on its native condition variable when the count is zero. Callers use the same lifecycle and permit operations on all three.

#### cattr_semaphore_create

```c
CATALYST_RESULT cattr_semaphore_create(CATTRLIB_SEMAPHORE* semaphore, CATALYST_NUINT initial_count);
```

Establish a semaphore with `initial_count` available permits. If creation fails, the record is empty or retains state for `cattr_semaphore_free` only.

**Parameters:**

- `semaphore`: Writable unused record with no owned state.\
- `initial_count`: Number of initial permits. Zero is valid. Limited to the lower of 2,147,483,647 and `CATALYST_NUINT_MAX`. The Linux native limit may be lower.

**C++ equivalent:** `catalyst::semaphore_create`.

**Context:** `0x17`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x81170101` | `ERROR_INVALID_ARGUMENT`: count exceeds the CATTRLIB permit limit | Validate initial permit count | Argument index: `1` (`initial_count`) |
| `0x84170200` | `ERROR_ACCESS_DENIED`: heap allocation was denied on macOS | Allocate platform state | — |
| `0x86170200` | `ERROR_SYSTEM_NOT_SUPPORTED`: native page configuration is unavailable on macOS | Allocate platform state | — |
| `0x90170200` | `ERROR_BUFFER_OVERFLOW`: native storage extent cannot be represented | Allocate platform state | — |
| `0x91170200` | `ERROR_ALLOCATION_FAILED`: heap allocation failed | Allocate platform state | — |
| `0x81170601` | `ERROR_INVALID_ARGUMENT`: count cannot be represented by the native Linux parameter | Validate native count representation | Argument index: `1` (`initial_count`) |
| `0x81170301` | `ERROR_INVALID_ARGUMENT`: count exceeds the Linux native limit | Initialize semaphore | Argument index: `1` (`initial_count`) |
| `0x82170300` | `ERROR_INVALID_STATE`: native state or operation failed | Initialize native semaphore or Core monitor | — |
| `0x84170300` | `ERROR_ACCESS_DENIED`: native operation was denied | Initialize native semaphore or Core monitor | — |
| `0x86170300` | `ERROR_SYSTEM_NOT_SUPPORTED`: native operation is unsupported | Initialize native semaphore or Core monitor | — |
| `0x87170300` | `ERROR_TIMEOUT`: native operation reported timeout | Initialize native semaphore or Core monitor | — |
| `0x89170300` | `ERROR_INTERRUPTED`: native operation was interrupted | Initialize native semaphore or Core monitor | — |
| `0x91170300` | `ERROR_ALLOCATION_FAILED`: native resources were unavailable | Initialize native semaphore or Core monitor | — |
| `0x90170300` | `ERROR_BUFFER_OVERFLOW`: Core monitor allocation extent is unrepresentable | Initialize Core monitor on macOS | — |
| `0x82170400` | `ERROR_INVALID_STATE`: temporary backing storage could not be released | Clean up failed Linux initialization | — |
| `0x00170500` | `SUCCESS` | Establish permit count | — |

#### cattr_semaphore_wait

```c
CATALYST_RESULT cattr_semaphore_wait(CATTRLIB_SEMAPHORE* semaphore);
```

Consume one permit, blocking without a deadline while none is available. A failed call does not consume a permit. The caller can retry an interrupted wait.

**Parameters:**

- `semaphore`: Live semaphore.

**C++ equivalent:** `catalyst::semaphore_wait`.

**Context:** `0x18`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x82180100` | `ERROR_INVALID_STATE`: native state or operation failed | Wait for a permit | — |
| `0x84180100` | `ERROR_ACCESS_DENIED`: native operation was denied | Wait for a permit | — |
| `0x86180100` | `ERROR_SYSTEM_NOT_SUPPORTED`: native operation is unsupported | Wait for a permit | — |
| `0x87180100` | `ERROR_TIMEOUT`: native operation reported timeout | Wait for a permit | — |
| `0x89180100` | `ERROR_INTERRUPTED`: native operation was interrupted | Wait for a permit | — |
| `0x91180100` | `ERROR_ALLOCATION_FAILED`: native resources were unavailable | Wait for a permit | — |
| `0x00180200` | `SUCCESS` | Consume one permit | — |
| `0x82180300` | `ERROR_INVALID_STATE`: unexpected wait outcome | Validate Windows wait outcome | — |

#### cattr_semaphore_post

```c
CATALYST_RESULT cattr_semaphore_post(CATTRLIB_SEMAPHORE* semaphore);
```

Add one permit. A waiting thread may consume it. If the count is at its maximum, fail without changing the count. The caller need not have acquired a permit.

**Parameters:**

- `semaphore`: Live semaphore.

**C++ equivalent:** `catalyst::semaphore_post`.

**Context:** `0x19`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x82190100` | `ERROR_INVALID_STATE`: native state or operation failed | Post to the native semaphore | — |
| `0x84190100` | `ERROR_ACCESS_DENIED`: native operation was denied | Post to the native semaphore | — |
| `0x86190100` | `ERROR_SYSTEM_NOT_SUPPORTED`: native operation is unsupported | Post to the native semaphore | — |
| `0x87190100` | `ERROR_TIMEOUT`: native operation reported timeout | Post to the native semaphore | — |
| `0x89190100` | `ERROR_INTERRUPTED`: native operation was interrupted | Post to the native semaphore | — |
| `0x91190100` | `ERROR_ALLOCATION_FAILED`: native resources were unavailable | Post to the native semaphore | — |
| `0x90190200` | `ERROR_BUFFER_OVERFLOW`: permit count would exceed its maximum | Reject excess permit | — |
| `0x00190300` | `SUCCESS` | Post one permit | — |

#### cattr_semaphore_free

```c
CATALYST_RESULT cattr_semaphore_free(CATTRLIB_SEMAPHORE* semaphore);
```

Release remaining resources at any permit count after all users, including blocked callers, finish. Success clears the record. Failure retains remaining resources for a free retry only.

**Parameters:**

- `semaphore`: Quiescent live, empty or cleanup-only semaphore.

**C++ equivalent:** `catalyst::semaphore_free`.

**Context:** `0x1A`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x011A0100` | `SUCCESS_NOOP` | Keep empty record | — |
| `0x821A0200` | `ERROR_INVALID_STATE`: native state or operation failed | Release native semaphore or Core monitor | — |
| `0x841A0200` | `ERROR_ACCESS_DENIED`: native operation was denied | Release native semaphore or Core monitor | — |
| `0x861A0200` | `ERROR_SYSTEM_NOT_SUPPORTED`: native operation is unsupported | Release native semaphore or Core monitor | — |
| `0x871A0200` | `ERROR_TIMEOUT`: native operation reported timeout | Release native semaphore or Core monitor | — |
| `0x891A0200` | `ERROR_INTERRUPTED`: native operation was interrupted | Release native semaphore or Core monitor | — |
| `0x911A0200` | `ERROR_ALLOCATION_FAILED`: native resources were unavailable | Release native semaphore or Core monitor | — |
| `0x821A0300` | `ERROR_INVALID_STATE`: backing release failed | Release platform state | — |
| `0x841A0300` | `ERROR_ACCESS_DENIED`: backing release was denied on macOS | Release platform state | — |
| `0x001A0400` | `SUCCESS` | Clear owned state | — |

### Monitor

#### cattr_monitor_create

```c
CATALYST_RESULT cattr_monitor_create(CATTRLIB_MONITOR* monitor);
```

Establish a live unlocked monitor. On failure, null state owns nothing; nonnull state permits only free.

**Parameters:**

- `monitor`: Writable unused record.

**C++ equivalent:** `catalyst::monitor_create`.

**Context:** `0x1B`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x841B0100` | `ERROR_ACCESS_DENIED`: Mach allocation denied (macOS) | Allocate native state | — |
| `0x861B0100` | `ERROR_SYSTEM_NOT_SUPPORTED`: backing page size unavailable or unrepresentable (macOS) | Allocate native state | — |
| `0x901B0100` | `ERROR_BUFFER_OVERFLOW`: backing extent unrepresentable | Allocate native state | — |
| `0x911B0100` | `ERROR_ALLOCATION_FAILED`: backing allocation failed | Allocate native state | — |
| `0x911B0200` | Allocation failed | Initialize POSIX mutex | — |
| `0x841B0200` | Access denied | Initialize POSIX mutex | — |
| `0x821B0200` | Invalid state | Initialize POSIX mutex | — |
| `0x911B0300` | Allocation failed | Initialize POSIX condition attributes | — |
| `0x821B0300` | Invalid state | Initialize POSIX condition attributes | — |
| `0x861B0400` | System not supported | Select monotonic condition clock | — |
| `0x821B0400` | Invalid state | Select monotonic condition clock | — |
| `0x911B0500` | Allocation failed | Initialize POSIX condition | — |
| `0x821B0500` | Invalid state | Initialize POSIX condition | — |
| `0x821B0600` | Invalid state | Destroy POSIX condition attributes | — |
| `0x001B0800` | Success | Publish unlocked monitor | — |

#### cattr_monitor_lock

```c
void cattr_monitor_lock(CATTRLIB_MONITOR* monitor);
```

Acquire exclusive ownership, blocking if necessary. Do not attempt recursive acquisition.

**Parameters:**

- `monitor`: Live monitor not already owned by the calling thread.

**C++ equivalent:** `catalyst::monitor_lock`.

#### cattr_monitor_unlock

```c
void cattr_monitor_unlock(CATTRLIB_MONITOR* monitor);
```

Release exclusive ownership.

**Parameters:**

- `monitor`: Live monitor owned by the calling thread.

**C++ equivalent:** `catalyst::monitor_unlock`.

#### cattr_monitor_wait

```c
CATALYST_RESULT cattr_monitor_wait(CATTRLIB_MONITOR* monitor, CATALYST_NUINT timeout, CATALYST_BOOL (*ready)(CATMMLIB_POINTERW), CATMMLIB_POINTERW arguments);
```

Evaluate readiness under exclusive ownership. When false and the timeout is nonzero, release ownership atomically with sleeping, reacquire it on wakeup, and recheck readiness under lock. A finite wait uses one monotonic time budget, starting after the initial check. All supported returns retain ownership.

**Parameters:**

- `monitor`: Live monitor owned by the calling thread.\
- `timeout`: Milliseconds; zero checks without sleeping and `CATALYST_NUINT_MAX` waits indefinitely.\
- `ready`: Predicate that returns normally without reentering the monitor or waiting for its progress.\
- `arguments`: Borrowed context valid until return.

**C++ equivalent:** `catalyst::monitor_wait`.

**Context:** `0x1C`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x001C0100` | Success | Predicate already satisfied | — |
| `0x871C0200` | Timeout | Nonblocking predicate check not satisfied | — |
| `0x821C0300` | Invalid state | Read initial POSIX monotonic clock | — |
| `0x821C0400` | Invalid state | Read current POSIX monotonic clock | — |
| `0x871C0500` | Timeout | POSIX wait budget exhausted | — |
| `0x901C0600` | Buffer overflow | POSIX absolute deadline not representable | — |
| `0x901C0700` | Buffer overflow | POSIX absolute deadline carry not representable | — |
| `0x821C0800` | Invalid state | Native POSIX condition wait failed | — |
| `0x841C0800` | Access denied | Native POSIX condition wait denied | — |
| `0x891C0800` | Interrupted | Native POSIX condition wait interrupted | — |
| `0x001C0900` | Success | Predicate satisfied after a POSIX wakeup | — |
| `0x871C0B00` | Timeout | Windows wait budget exhausted | — |
| `0x821C0C00` | Invalid state | Native Windows condition wait failed | — |
| `0x841C0C00` | Access denied | Native Windows condition wait denied | — |
| `0x861C0C00` | System not supported | Native Windows condition wait unsupported | — |
| `0x891C0C00` | Interrupted | Native Windows condition wait interrupted | — |
| `0x911C0C00` | Allocation failed | Native Windows condition resources unavailable | — |
| `0x001C0D00` | Success | Predicate satisfied after a Windows wakeup | — |

#### cattr_monitor_notify_all

```c
void cattr_monitor_notify_all(CATTRLIB_MONITOR* monitor);
```

Wake current waiters to recheck protected state after the calling thread releases ownership. The notification alone does not make a predicate true or affect later waiters.

**Parameters:**

- `monitor`: Live monitor owned by the calling thread.

**C++ equivalent:** `catalyst::monitor_notify_all`.

#### cattr_monitor_free

```c
CATALYST_RESULT cattr_monitor_free(CATTRLIB_MONITOR* monitor);
```

Release native resources. Failure permits retry only. Success clears the record.

**Parameters:**

- `monitor`: Unlocked, quiescent monitor, or empty/cleanup-only record. There must be no owners, waiters, or future users.

**C++ equivalent:** `catalyst::monitor_free`.

**Context:** `0x1D`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x821D0100` | Invalid state | Destroy POSIX condition | — |
| `0x821D0200` | Invalid state | Destroy POSIX condition attributes | — |
| `0x821D0300` | Invalid state | Destroy POSIX mutex | — |
| `0x821D0400` | `ERROR_INVALID_STATE`: backing release or pending cleanup failed | Free native storage | — |
| `0x841D0400` | `ERROR_ACCESS_DENIED`: Mach backing release or pending cleanup denied (macOS) | Free native storage | — |
| `0x011D0500` | Success without change | Keep empty record | — |
| `0x001D0600` | Success | Clear native ownership | — |

### Dispatcher

#### cattr_dispatcher_create

```c
CATALYST_RESULT cattr_dispatcher_create(CATTRLIB_DISPATCHER* dispatcher, CATTRLIB_THREAD* thread, CATMMLIB_POINTER (*rule)(const CATRLLIB_SET*), CATALYST_NUINT capacity);
```

Establish a dispatcher without starting its thread. The Pool reserves `capacity` records; pending, running and completed-but-not-reclaimed awaited records consume capacity. FIFO allocates only a Queue; custom selection allocates only a Set. Queued submission requires no further allocation; direct submission does not consume a reserved record. Failure permits only free, including partially initialized storage.

A custom rule receives a nonempty Set of opaque invocation references under the monitor on the associated thread. Only the first `cardinality` slots are live; use `size` as byte stride and copy the stored `CATMMLIB_POINTERW` bytes into a pointer variable. Return one member reference, not the address of its storage slot. Inspect candidates with `cattr_dispatcher_inspect`. Do not modify the collection, retain references beyond the rule, reenter or block on the dispatcher.

**Parameters:**

- `dispatcher`: Writable unused Dispatcher storage.  
- `thread`: Live created or captured associated Thread; borrowed until free.  
- `rule`: Selection callback, or null for FIFO.  
- `capacity`: Nonzero maximum outstanding invocation count; internal byte extents must fit allocation limits.

**C++ equivalent:** `catalyst::dispatcher_create`.

**Context:** `0x0A`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x810A0103` | `ERROR_INVALID_ARGUMENT`: Zero capacity | Validate capacity | Argument index 3 (`capacity`) |
| `0x820A0300` | `ERROR_INVALID_STATE`: Release or pending cleanup failed | Reserve invocation Pool | — |
| `0x840A0300` | `ERROR_ACCESS_DENIED`: Release or cleanup denied | Reserve invocation Pool | — |
| `0x860A0300` | `ERROR_SYSTEM_NOT_SUPPORTED`: Native allocation configuration unsupported | Reserve invocation Pool | — |
| `0x900A0300` | `ERROR_BUFFER_OVERFLOW`: Allocation extent unrepresentable | Reserve invocation Pool | — |
| `0x910A0300` | `ERROR_ALLOCATION_FAILED`: Allocation failed | Reserve invocation Pool | — |
| `0x820A0384` | `ERROR_INVALID_STATE`: Dual cleanup failure | Reserve invocation Pool | Other failure is `ERROR_ACCESS_DENIED` |
| `0x840A0382` | `ERROR_ACCESS_DENIED`: Dual cleanup failure | Reserve invocation Pool | Other failure is `ERROR_INVALID_STATE` |
| `0x820A0400` | `ERROR_INVALID_STATE`: Release or pending cleanup failed | Reserve custom-rule Set | — |
| `0x840A0400` | `ERROR_ACCESS_DENIED`: Release or cleanup denied | Reserve custom-rule Set | — |
| `0x860A0400` | `ERROR_SYSTEM_NOT_SUPPORTED`: Native allocation configuration unsupported | Reserve custom-rule Set | — |
| `0x900A0400` | `ERROR_BUFFER_OVERFLOW`: Allocation extent unrepresentable | Reserve custom-rule Set | — |
| `0x910A0400` | `ERROR_ALLOCATION_FAILED`: Allocation failed | Reserve custom-rule Set | — |
| `0x820A0484` | `ERROR_INVALID_STATE`: Dual cleanup failure | Reserve custom-rule Set | Other failure is `ERROR_ACCESS_DENIED` |
| `0x840A0482` | `ERROR_ACCESS_DENIED`: Dual cleanup failure | Reserve custom-rule Set | Other failure is `ERROR_INVALID_STATE` |
| `0x820A0500` | `ERROR_INVALID_STATE`: Release or pending cleanup failed | Reserve FIFO Queue | — |
| `0x840A0500` | `ERROR_ACCESS_DENIED`: Release or cleanup denied | Reserve FIFO Queue | — |
| `0x860A0500` | `ERROR_SYSTEM_NOT_SUPPORTED`: Native allocation configuration unsupported | Reserve FIFO Queue | — |
| `0x900A0500` | `ERROR_BUFFER_OVERFLOW`: Allocation extent unrepresentable | Reserve FIFO Queue | — |
| `0x910A0500` | `ERROR_ALLOCATION_FAILED`: Allocation failed | Reserve FIFO Queue | — |
| `0x820A0584` | `ERROR_INVALID_STATE`: Dual cleanup failure | Reserve FIFO Queue | Other failure is `ERROR_ACCESS_DENIED` |
| `0x840A0582` | `ERROR_ACCESS_DENIED`: Dual cleanup failure | Reserve FIFO Queue | Other failure is `ERROR_INVALID_STATE` |
| `0x820A0600` | `ERROR_INVALID_STATE`: Native state or operation failure | Create monitor | — |
| `0x840A0600` | `ERROR_ACCESS_DENIED`: Native operation denied | Create monitor | — |
| `0x860A0600` | `ERROR_SYSTEM_NOT_SUPPORTED`: Native operation unsupported | Create monitor | — |
| `0x870A0600` | `ERROR_TIMEOUT`: Native timeout | Create monitor | — |
| `0x890A0600` | `ERROR_INTERRUPTED`: Native operation interrupted | Create monitor | — |
| `0x910A0600` | `ERROR_ALLOCATION_FAILED`: Native resources unavailable | Create monitor | — |
| `0x900A0600` | `ERROR_BUFFER_OVERFLOW`: Allocation extent unrepresentable | Create monitor | — |
| `0x000A0700` | `SUCCESS` | Open admission | — |

**See Also:** [CATRLLIB_POOL](../catrllib/index.md#catrllib_pool), [CATRLLIB_QUEUE](../catrllib/index.md#catrllib_queue), [CATRLLIB_SET](../catrllib/index.md#catrllib_set), [cattr_dispatcher_inspect](#cattr_dispatcher_inspect)

#### cattr_dispatcher_submit

```c
CATALYST_RESULT cattr_dispatcher_submit(CATTRLIB_DISPATCHER* dispatcher, CATTRLIB_POINTERX operation, CATMMLIB_POINTERW arguments, CATALYST_BOOL wait, CATALYST_NUINT timeout);
```

On the associated thread, invoke immediately with the monitor released, regardless of `wait`, `timeout`, or available Pool capacity. Direct execution does not enter pending storage, consult the dispatch rule, or raise dispatcher lifecycle events for that invocation. Nested direct execution is permitted. Success means the callback returned normally. A closed dispatcher or invalid associated thread rejects submission before direct execution.

From another thread, submit one independent invocation; identical operation/argument pairs remain separate. Asynchronous success means admission, not execution. Awaited success means normal completion. An awaited invocation still pending when the wait fails is removed; once running, the call waits for normal completion even if the original timeout expires or a native wait fails. Close cancels pending work, not running callbacks, including direct invocations admitted before closure.

Timeout covers admission and the pending interval, excluding monitor acquisition and execution after an awaited callback starts. Synchronous submitted handlers may extend the call; initial admission handlers precede the timed native wait. Executed handlers finish before awaited completion is published. Readiness after reacquiring the monitor wins a race with expiry. Avoid cyclic awaited dependencies. Preserve asynchronously borrowed arguments through execution or cancellation; an awaited or direct return ends the borrow. A native failure after execution starts does not imply that the callback did not execute.

**Parameters:**

- `dispatcher`: Successfully created Dispatcher, not being freed.  
- `operation`: Non-null executable reference to `void (CATMMLIB_POINTERW)` returning normally.  
- `arguments`: Borrowed pointer passed unchanged; may be null if accepted by callback.  
- `wait`: From another thread, `CATALYST_TRUE` awaits completion; `CATALYST_FALSE` returns after admission. Ignored for direct execution.  
- `timeout`: Milliseconds; zero polls, `CATALYST_NUINT_MAX` waits indefinitely. Ignored for direct execution.

**C++ equivalent:** `catalyst::dispatcher_submit`.

**Context:** `0x0B`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x820B0100` | `ERROR_INVALID_STATE`: Dispatcher already closed | Validate admission | — |
| `0x000B0200` | `SUCCESS` | Complete direct execution on associated thread | — |
| `0x820B0300` | `ERROR_INVALID_STATE`: Native state or operation failure | Wait for admission | — |
| `0x840B0300` | `ERROR_ACCESS_DENIED`: Native operation denied | Wait for admission | — |
| `0x860B0300` | `ERROR_SYSTEM_NOT_SUPPORTED`: Native operation unsupported | Wait for admission | — |
| `0x870B0300` | `ERROR_TIMEOUT`: Native timeout | Wait for admission | — |
| `0x890B0300` | `ERROR_INTERRUPTED`: Native operation interrupted | Wait for admission | — |
| `0x910B0300` | `ERROR_ALLOCATION_FAILED`: Native resources unavailable | Wait for admission | — |
| `0x900B0300` | `ERROR_BUFFER_OVERFLOW`: Native deadline extent unrepresentable | Wait for admission | — |
| `0x890B0400` | `ERROR_INTERRUPTED`: Closed before admission | Interrupt admission | — |
| `0x000B0500` | `SUCCESS` | Admit asynchronous work | — |
| `0x820B0600` | `ERROR_INVALID_STATE`: Native state or operation failure | Remove pending invocation | — |
| `0x840B0600` | `ERROR_ACCESS_DENIED`: Native operation denied | Remove pending invocation | — |
| `0x860B0600` | `ERROR_SYSTEM_NOT_SUPPORTED`: Native operation unsupported | Remove pending invocation | — |
| `0x870B0600` | `ERROR_TIMEOUT`: Native timeout | Remove pending invocation | — |
| `0x890B0600` | `ERROR_INTERRUPTED`: Native operation interrupted | Remove pending invocation | — |
| `0x910B0600` | `ERROR_ALLOCATION_FAILED`: Native resources unavailable | Remove pending invocation | — |
| `0x900B0600` | `ERROR_BUFFER_OVERFLOW`: Native deadline extent unrepresentable | Remove pending invocation | — |
| `0x820B0700` | `ERROR_INVALID_STATE`: Native state or operation failure | Finish awaited execution after native failure | — |
| `0x840B0700` | `ERROR_ACCESS_DENIED`: Native operation denied | Finish awaited execution after native failure | — |
| `0x860B0700` | `ERROR_SYSTEM_NOT_SUPPORTED`: Native operation unsupported | Finish awaited execution after native failure | — |
| `0x890B0700` | `ERROR_INTERRUPTED`: Native operation interrupted | Finish awaited execution after native failure | — |
| `0x910B0700` | `ERROR_ALLOCATION_FAILED`: Native resources unavailable | Finish awaited execution after native failure | — |
| `0x890B0800` | `ERROR_INTERRUPTED`: Pending invocation cancelled by close | Observe cancellation | — |
| `0x000B0900` | `SUCCESS` | Complete awaited execution | — |
| `0x820B0A00` | `ERROR_INVALID_STATE`: Thread joined or failed startup | Validate associated thread | — |

**See Also:** [cattr_dispatcher_poll](#cattr_dispatcher_poll), [cattr_dispatcher_close](#cattr_dispatcher_close)

#### cattr_dispatcher_inspect

```c
void cattr_dispatcher_inspect(CATMMLIB_POINTER submission, CATTRLIB_POINTERX* operation, CATMMLIB_POINTERW* arguments);
```

Retrieve the executable reference and borrowed argument pointer of an opaque invocation during a custom rule. The rule already holds the monitor; this operation does not acquire it.

**Parameters:**

- `submission`: Live member reference from the rule's Set, not its storage address.  
- `operation`: Writable output for executable reference.  
- `arguments`: Writable output for borrowed argument pointer; may receive null.

**C++ equivalent:** `catalyst::dispatcher_inspect`.

#### cattr_dispatcher_count

```c
CATALYST_NUINT cattr_dispatcher_count(const CATTRLIB_DISPATCHER* dispatcher);
```

Retrieve a synchronized snapshot of pending membership, excluding running, completed and cancelled invocations. Works in both FIFO and custom modes; the public work Set does not contain FIFO membership.

**Parameters:**

- `dispatcher`: Successfully created Dispatcher, including closed state, not being freed.

**C++ equivalent:** `catalyst::dispatcher_count`.

**Returns:** Number of pending invocations, including zero.

#### cattr_dispatcher_wait

```c
CATALYST_RESULT cattr_dispatcher_wait(CATTRLIB_DISPATCHER* dispatcher, CATALYST_NUINT timeout);
```

Wait until pending work exists or admission closes. Only the associated thread may wait. Success indicates availability, not selection or execution. Readiness after monitor reacquisition wins a race with expiry; monitor acquisition is outside the timeout. Do not wait on work whose availability requires the waiting callback to return.

**Parameters:**

- `dispatcher`: Successfully created Dispatcher, not being freed.  
- `timeout`: Milliseconds; zero polls, `CATALYST_NUINT_MAX` waits indefinitely.

**C++ equivalent:** `catalyst::dispatcher_wait`.

**Context:** `0x0D`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x820D0100` | `ERROR_INVALID_STATE`: Caller not associated thread | Validate execution identity | — |
| `0x820D0200` | `ERROR_INVALID_STATE`: Native state or operation failure | Wait for availability | — |
| `0x840D0200` | `ERROR_ACCESS_DENIED`: Native operation denied | Wait for availability | — |
| `0x860D0200` | `ERROR_SYSTEM_NOT_SUPPORTED`: Native operation unsupported | Wait for availability | — |
| `0x870D0200` | `ERROR_TIMEOUT`: Native timeout | Wait for availability | — |
| `0x890D0200` | `ERROR_INTERRUPTED`: Native operation interrupted | Wait for availability | — |
| `0x910D0200` | `ERROR_ALLOCATION_FAILED`: Native resources unavailable | Wait for availability | — |
| `0x900D0200` | `ERROR_BUFFER_OVERFLOW`: Native deadline extent unrepresentable | Wait for availability | — |
| `0x890D0300` | `ERROR_INTERRUPTED`: Dispatcher closed | Observe closure | — |
| `0x000D0400` | `SUCCESS` | Report availability | — |

#### cattr_dispatcher_poll

```c
CATALYST_RESULT cattr_dispatcher_poll(CATTRLIB_DISPATCHER* dispatcher);
```

On the associated thread, select and remove one pending invocation under the monitor, then invoke with the monitor released. Complete lifecycle bookkeeping under the monitor before returning. Empty open dispatcher is a successful no-op. Invalid rule selection preserves pending work. Recursive polling is invalid; callbacks must return normally.

**Parameters:**

- `dispatcher`: Successfully created Dispatcher, not being freed.

**C++ equivalent:** `catalyst::dispatcher_poll`.

**Context:** `0x0E`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x820E0100` | `ERROR_INVALID_STATE`: Caller not associated thread | Validate execution identity | — |
| `0x890E0200` | `ERROR_INTERRUPTED`: Dispatcher closed | Observe closure | — |
| `0x820E0300` | `ERROR_INVALID_STATE`: Recursive polling | Validate polling state | — |
| `0x010E0400` | `SUCCESS_NOOP`: No pending work | Keep empty collection | — |
| `0x820E0500` | `ERROR_INVALID_STATE`: Rule did not select a member | Validate selected member | — |
| `0x000E0600` | `SUCCESS` | Execute selected invocation | — |

#### cattr_dispatcher_close

```c
CATALYST_RESULT cattr_dispatcher_close(CATTRLIB_DISPATCHER* dispatcher);
```

Close admission, cancel pending work and wake waiters. Running callbacks continue; awaited pending callers observe cancellation and reclaim their records. Repeat close is a no-op. Close does not join the thread or establish quiescence.

**Parameters:**

- `dispatcher`: Successfully created Dispatcher, not being freed.

**C++ equivalent:** `catalyst::dispatcher_close`.

**Context:** `0x0F`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x010F0100` | `SUCCESS_NOOP`: Already closed | Keep closed state | — |
| `0x000F0200` | `SUCCESS` | Close and notify | — |

#### cattr_dispatcher_free

```c
CATALYST_RESULT cattr_dispatcher_free(CATTRLIB_DISPATCHER* dispatcher);
```

Release the active pending collection, Pool, five owned events and monitor. The caller establishes quiescence: close admission, allow all submissions, waits, polls and other accesses to return, then free. Failed creation may be freed directly. Failed cleanup permits only retrying free; previously released components remain released. Successful release of owned state clears thread, rule and state; null state is a no-op.

**Parameters:**

- `dispatcher`: Initialized closed Dispatcher with no active users, or failed creation/cleanup or released state.

**C++ equivalent:** `catalyst::dispatcher_free`.

**Context:** `0x10`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x01100100` | `SUCCESS_NOOP`: No owned state | Keep empty record | — |
| `0x82100200` | `ERROR_INVALID_STATE`: Dispatcher not closed | Validate closure | — |
| `0x82100300` | `ERROR_INVALID_STATE`: Native state or operation failure | Release monitor | — |
| `0x84100300` | `ERROR_ACCESS_DENIED`: Native operation denied | Release monitor | — |
| `0x86100300` | `ERROR_SYSTEM_NOT_SUPPORTED`: Native operation unsupported | Release monitor | — |
| `0x87100300` | `ERROR_TIMEOUT`: Native timeout | Release monitor | — |
| `0x89100300` | `ERROR_INTERRUPTED`: Native operation interrupted | Release monitor | — |
| `0x91100300` | `ERROR_ALLOCATION_FAILED`: Native resources unavailable | Release monitor | — |
| `0x82100400` | `ERROR_INVALID_STATE`: Release or pending cleanup failed | Release custom-rule Set | — |
| `0x84100400` | `ERROR_ACCESS_DENIED`: Release or cleanup denied | Release custom-rule Set | — |
| `0x82100500` | `ERROR_INVALID_STATE`: Release or pending cleanup failed | Release FIFO Queue | — |
| `0x84100500` | `ERROR_ACCESS_DENIED`: Release or cleanup denied | Release FIFO Queue | — |
| `0x82100600` | `ERROR_INVALID_STATE`: Release or pending cleanup failed | Release invocation Pool | — |
| `0x84100600` | `ERROR_ACCESS_DENIED`: Release or cleanup denied | Release invocation Pool | — |
| `0x82100900` | `ERROR_INVALID_STATE`: Release or pending cleanup failed | Release submitted event | — |
| `0x84100900` | `ERROR_ACCESS_DENIED`: Release or cleanup denied | Release submitted event | — |
| `0x82100A00` | `ERROR_INVALID_STATE`: Release or pending cleanup failed | Release executing event | — |
| `0x84100A00` | `ERROR_ACCESS_DENIED`: Release or cleanup denied | Release executing event | — |
| `0x82100B00` | `ERROR_INVALID_STATE`: Release or pending cleanup failed | Release executed event | — |
| `0x84100B00` | `ERROR_ACCESS_DENIED`: Release or cleanup denied | Release executed event | — |
| `0x82100C00` | `ERROR_INVALID_STATE`: Release or pending cleanup failed | Release cancelled event | — |
| `0x84100C00` | `ERROR_ACCESS_DENIED`: Release or cleanup denied | Release cancelled event | — |
| `0x82100D00` | `ERROR_INVALID_STATE`: Release or pending cleanup failed | Release closed event | — |
| `0x84100D00` | `ERROR_ACCESS_DENIED`: Release or cleanup denied | Release closed event | — |
| `0x00100800` | `SUCCESS` | Clear ownership | — |

**See Also:** [cattr_dispatcher_close](#cattr_dispatcher_close), [cattr_thread_wait](#cattr_thread_wait)
