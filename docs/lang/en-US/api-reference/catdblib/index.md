# CATDBLIB API Reference

**Header (C):** `catdblib.h`\
**Header (C++):** `catdblib.hpp`\
**Namespace (C++):** `catalyst`\
**Library:** `catdb`\
**Dependencies:** [CATALYST](../catalyst/index.md)

## Usage Notes

Use a separate trace for each operation chain. Append the [Result bytes](https://catalystui.org/specifications/languages/fdefspec/) in the order you observe them. Frame order is insertion order, not inferred stack order. A trace neither changes the input Results nor captures native call stacks. It performs no allocation, I/O, or synchronization. The caller must synchronize access to a shared trace and keep its frame storage alive and separate from the trace object.

The frame array is an array of the actual C type `CATALYST_RESULT` in both languages. Do not use a C++ `RESULT` array as frame storage. Read frames from oldest to newest using [`catdb_trace_get`](#catdb_trace_get) with indices from zero through `count - 1` when `count` is nonzero. Initialize or reinitialize the trace with [`catdb_trace_init`](#catdb_trace_init) and do not change its fields or frames directly.

## Summary

- **Macros:** [`CATDBLIB_API`](#catdblib_api)
- **Types:** [`CATDBLIB_TRACE`](#catdblib_trace)
- **Functions:** [`catdb_trace_init`](#catdb_trace_init), [`catdb_trace_append`](#catdb_trace_append), [`catdb_trace_get`](#catdb_trace_get)

## Macros

### CATDBLIB_API

Declares the shared-library export or import on Win32. The build sets `CATDBLIB_EXPORTS` for its DLL and exposes `CATDBLIB_USE_DLL` to DLL consumers. Do not set either definition for static linkage.

## Types

### CATDBLIB_TRACE

A bounded ring buffer retaining the most recent operation Results.

```c
typedef struct CATDBLIB_TRACE {
    CATALYST_RESULT* frames;
    CATALYST_NUINT capacity;
    CATALYST_NUINT count;
    CATALYST_NUINT dropped;
    CATALYST_NUINT start;
} CATDBLIB_TRACE;
```

**Fields:**
- `frames`: caller-owned ring storage. Its physical order may differ from insertion order.
- `capacity`: number of writable Result slots, at least one.
- `count`: number of stored Results.
- `dropped`: number of evicted Results, saturating at `CATALYST_NUINT_MAX`. At the maximum it means at least that many Results were evicted.
- `start`: physical slot of the oldest frame when the trace is nonempty.

**C++:** `TRACE`.

## Functions

### catdb_trace_init

```c
void catdb_trace_init(CATDBLIB_TRACE* trace, CATALYST_RESULT* frames, CATALYST_NUINT capacity);
```

Initialize an empty trace. This may replace an existing binding. The function does not touch the supplied frame array; old array data is not part of the new trace.

**Parameters:**\
`trace`: Writable trace object, separate from the frame array.\
`frames`: Non-null writable array of at least `capacity` Results.\
`capacity`: Number of writable Result slots, at least one.

**C++:** `trace_init`.

### catdb_trace_append

```c
CATALYST_RESULT catdb_trace_append(CATDBLIB_TRACE* trace, CATALYST_RESULT frame);
```

Copy all four bytes of `frame` into the trace. When the trace is full, replace the oldest frame and increment the dropped count unless it has saturated. The new frame is stored in either case. The return value reports the append operation, not the input Result.

**Parameters:**\
`trace`: Writable trace initialized by [`catdb_trace_init`](#catdb_trace_init) whose frame storage remains valid.\
`frame`: Operation Result to record.

**Context:** `0x01`\
**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x41010100` | `WARNING_PARTIAL` | Frame stored and oldest frame evicted | — |
| `0x00010200` | `SUCCESS` | Frame stored without eviction | — |

**C++:** `trace_append`.

### catdb_trace_get

```c
CATALYST_RESULT catdb_trace_get(const CATDBLIB_TRACE* trace, CATALYST_NUINT index);
```

Read the recorded frame at the logical index, oldest first.

**Parameters:**\
`trace`: Readable trace initialized by [`catdb_trace_init`](#catdb_trace_init) whose frame storage remains valid.\
`index`: Zero-based logical index less than `trace->count`.

**Returns:** The recorded `CATALYST_RESULT` with all four bytes unchanged, as data rather than a diagnostic report.

**C++:** `trace_get`.
