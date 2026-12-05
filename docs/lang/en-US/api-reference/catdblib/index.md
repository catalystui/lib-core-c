# CATDBLIB API Reference

**Header (C):** `catdblib.h`\
**Header (C++):** `catdblib.hpp`\
**Namespace (C++):** `catalyst`\
**Library:** `catdb`\
**Dependencies:** [CATALYST](../catalyst/index.md)

## Usage Notes

Use a separate trace for each operation chain. Append the [Result bytes](https://catalystui.org/specifications/languages/fdefspec/) in the order you observe them. Frame order is insertion order, not inferred stack order. A trace neither changes the input Results nor captures native call stacks. It performs no allocation, I/O, or synchronization. The caller must synchronize access to a shared trace and keep its frame storage alive and separate from the trace object.

The frame array is an array of the actual C type `CATALYST_RESULT` in both languages. Do not use a C++ `RESULT` array as frame storage. Read the trace fields directly; initialize or reinitialize the trace with [`catdb_trace_init`](#catdb_trace_init) and do not change its fields or frames directly.

## Summary

- **Macros:** [`CATDBLIB_API`](#catdblib_api)
- **Types:** [`CATDBLIB_TRACE_FIRST_MASK`](#catdblib_trace_first_mask), [`CATDBLIB_TRACE`](#catdblib_trace)
- **Constants:** [First-severity flags](#first-severity-flags)
- **Functions:** [`catdb_trace_init`](#catdb_trace_init), [`catdb_trace_append`](#catdb_trace_append)

## Macros

### CATDBLIB_API

Declares the shared-library export or import on Win32. The build sets `CATDBLIB_EXPORTS` for its DLL and exposes `CATDBLIB_USE_DLL` to DLL consumers. Do not set either definition for static linkage.

## Types

### CATDBLIB_TRACE_FIRST_MASK

A bitmask indicating which first-severity fields contain an observed Result.

```c
typedef CATALYST_BYTE CATDBLIB_TRACE_FIRST_MASK;
```

**C++:** `TRACE_FIRST_MASK`.

### CATDBLIB_TRACE

A bounded sequence of operation Results with additional storage for the first Result of each diagnostic severity.

```c
typedef struct CATDBLIB_TRACE {
    CATALYST_RESULT* frames;
    CATALYST_NUINT capacity;
    CATALYST_NUINT count;
    CATALYST_NUINT dropped;
    CATDBLIB_TRACE_FIRST_MASK first_mask;
    CATALYST_RESULT first_warning;
    CATALYST_RESULT first_error;
    CATALYST_RESULT first_fatal;
} CATDBLIB_TRACE;
```

**Fields:**
- `frames`: caller-owned storage; only the first `count` entries belong to the current trace.
- `capacity`: number of Results the storage can hold.
- `count`: number of stored Results.
- `dropped`: number of Results omitted from the array, saturating at `CATALYST_NUINT_MAX`. At the maximum it means at least that many Results were omitted.
- `first_mask`: flags for the first-severity fields that have been set. A zero mask means no warning, error, or fatal Result has been observed.
- `first_warning`, `first_error`, `first_fatal`: first observed Result for the respective severity, even if no frame slot was available. Consult `first_mask` before using a field.

**C++:** `TRACE`.

## Constants

### First-severity flags

| C Name | Value | C++ Name |
| --- | --- | --- |
| `CATDBLIB_TRACE_FIRST_WARNING` | `0x01` | `TRACE_FIRST_WARNING` |
| `CATDBLIB_TRACE_FIRST_ERROR` | `0x02` | `TRACE_FIRST_ERROR` |
| `CATDBLIB_TRACE_FIRST_FATAL` | `0x04` | `TRACE_FIRST_FATAL` |

## Functions

### catdb_trace_init

```c
void catdb_trace_init(CATDBLIB_TRACE* trace, CATALYST_RESULT* frames, CATALYST_NUINT capacity);
```

Initialize an empty trace. This may replace an existing binding. The function does not touch the supplied frame array; old array data is not part of the new trace.

**Parameters:**\
`trace`: Writable trace object, separate from the frame array.\
`frames`: Writable array of at least `capacity` Results, or null if `capacity` is zero.\
`capacity`: Number of writable Result slots. Zero permits first-severity capture without storing ordered frames.

**C++:** `trace_init`.

### catdb_trace_append

```c
CATALYST_RESULT catdb_trace_append(CATDBLIB_TRACE* trace, CATALYST_RESULT frame);
```

Copy all four bytes of `frame` to the next available slot. If the array is full, keep its existing frames and increment the saturated dropped count. In either case, record the input as the first Result of its severity if it is a warning, error, or fatal and that severity has not previously been recorded. The return value reports the append operation, not the input Result.

**Parameters:**\
`trace`: Writable trace initialized by [`catdb_trace_init`](#catdb_trace_init) whose frame storage remains valid.\
`frame`: Operation Result to record.

**Context:** `0x01`\
**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x41010100` | `WARNING_PARTIAL` | Frame omitted because no slot was available | — |
| `0x00010200` | `SUCCESS` | Frame stored | — |

**C++:** `trace_append`.
