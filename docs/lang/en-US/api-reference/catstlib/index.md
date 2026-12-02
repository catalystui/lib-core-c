# CATSTLIB

Provides explicitly owned, mutable UTF-8 strings with managed collection storage and exact comparison.

**C Header:** `catstlib.h`  
**C++ Header:** `catstlib.hpp`  
**Namespace:** `catalyst`  
**Library:** `catst`  
**Dependencies:** [CATALYST](../catalyst/index.md), [CATTELIB](../cattelib/index.md), [CATMMLIB](../catmmlib/index.md), [CATRLLIB](../catrllib/index.md)

## Contents

- [Usage Notes](#usage-notes)
- [Summary](#summary)
- [Macros](#macros-1)
- [Types](#types-1)
- [Functions](#functions-1)

## Usage Notes

Strings own an opaque descriptor and allocate a managed Array of UTF-8 bytes for positive reservation or nonempty text; initially empty strings borrow a static terminator. Growth reserves the exact required extent; heap metadata may limit payload size.

Strings store valid Unicode scalars as NUL-terminated UTF-8 ([FDEFSPEC](https://catalystui.org/specifications/languages/fdefspec/)). U+0000 terminates text; leading U+FEFF is content. No normalization, case folding, locale rules, or grapheme segmentation occurs.

Size and capacity count bytes excluding termination; length and indices count scalars. Size, capacity, and emptiness are O(1); scalar length/indexing scan text, optionally using wider words. Mutations within reserved capacity avoid allocation.

Use live handles, readable terminated inputs, valid scalar ranges/indices, non-overlapping mutation inputs, writable outputs, and external synchronization. Borrowed data is read-only; reacquire after mutation, resize, or free attempts and never release separately.

Failed mutations preserve text and capacity. The caller owns the descriptor until successful free; partial cleanup may leave it empty but live.

For Core-wide requirements, see [Assumptions](../../assumptions/index.md).

## Summary

### Macros

| Macro | Description |
| --- | --- |
| [CATSTLIB_API](#catstlib_api) | Public C ABI decoration. |

### Types

| Type | Description |
| --- | --- |
| [CATSTLIB_STRING](#catstlib_string) | Opaque owned UTF-8 string. |

### Functions

#### Allocation

| Function | Description |
| --- | --- |
| [catst_string_alloc](#catst_string_alloc) | Allocate only the descriptor, leaving backing storage unallocated. |
| [catst_string_free](#catst_string_free) | Release backing storage and then the descriptor, clearing the caller's pointer on success. |
| [catst_string_expand](#catst_string_expand) | Increase payload capacity to exactly the requested number of bytes if larger. |
| [catst_string_shrink](#catst_string_shrink) | Release backing storage if empty. |

#### Access

| Function | Description |
| --- | --- |
| [catst_string_data](#catst_string_data) | Borrow a read-only terminated UTF-8 view, using a static terminator when unallocated. |
| [catst_string_size](#catst_string_size) | Return the payload byte count. |
| [catst_string_length](#catst_string_length) | Count all Unicode scalars, including a leading U+FEFF. |
| [catst_string_capacity](#catst_string_capacity) | Return the total payload capacity. |
| [catst_string_empty](#catst_string_empty) | Determine whether the string contains any text. |
| [catst_string_get](#catst_string_get) | Decode the scalar at a valid index in the already validated string. |

#### Mutation

| Function | Description |
| --- | --- |
| [catst_string_assign](#catst_string_assign) | Validate and replace text. |
| [catst_string_append](#catst_string_append) | Validate and append text. |
| [catst_string_append_codepoint](#catst_string_append_codepoint) | Encode and append one nonzero scalar. |
| [catst_string_insert](#catst_string_insert) | Validate and insert text at a scalar boundary. |
| [catst_string_remove](#catst_string_remove) | Remove a complete scalar range without allocating or reducing capacity. |
| [catst_string_set](#catst_string_set) | Encode and replace one scalar. |
| [catst_string_clear](#catst_string_clear) | Empty the string without allocating or releasing backing storage. |

#### Comparison and Search

| Function | Description |
| --- | --- |
| [catst_string_compare](#catst_string_compare) | Compare unsigned UTF-8 bytes in lexicographic order, equivalent to scalar order for valid UTF-8. |
| [catst_string_equals](#catst_string_equals) | Test exact scalar sequence equality. |
| [catst_string_contains](#catst_string_contains) | Search for an exact contiguous sequence. |
| [catst_string_find](#catst_string_find) | Find the first exact contiguous sequence. |
| [catst_string_starts_with](#catst_string_starts_with) | Test an exact prefix. |
| [catst_string_ends_with](#catst_string_ends_with) | Test an exact suffix. |

## Macros

### CATSTLIB_API

Public C ABI decoration; Windows shared builds select export or import decoration.

## Types

### CATSTLIB_STRING

An opaque, mutable UTF-8 string whose backing storage is not part of the public ABI.

```c
typedef struct CATSTLIB_STRING CATSTLIB_STRING;
```

**C++ equivalent:** `catalyst::STRING`.

## Functions

### Allocation

#### catst_string_alloc

```c
CATALYST_RESULT catst_string_alloc(CATSTLIB_STRING** string);
```

Allocate only the descriptor, leaving backing storage unallocated.

**Parameters:**

- `string`: Writable output slot with no live owned string; receives null on failure.

**C++ equivalent:** `catalyst::string_alloc`.

**Context:** `0x01`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x84010100` | `ERROR_ACCESS_DENIED` | Allocate descriptor failed | — |
| `0x86010100` | `ERROR_SYSTEM_NOT_SUPPORTED` | Allocate descriptor failed | — |
| `0x90010100` | `ERROR_BUFFER_OVERFLOW` | Allocate descriptor failed | — |
| `0x91010100` | `ERROR_ALLOCATION_FAILED` | Allocate descriptor failed | — |
| `0x00010200` | `SUCCESS` | Publish descriptor | — |

#### catst_string_free

```c
CATALYST_RESULT catst_string_free(CATSTLIB_STRING** string);
```

Release backing storage and then the descriptor, clearing the caller's pointer on success. Failure releasing backing storage preserves the string; failure releasing the descriptor leaves an empty, live string for retry.

**Parameters:**

- `string`: Writable slot outside both allocations containing a live string or null.

**C++ equivalent:** `catalyst::string_free`.

**Context:** `0x02`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x01020100` | `SUCCESS_NOOP` | No descriptor | — |
| `0x82020200` | `ERROR_INVALID_STATE` | Release backing failed | — |
| `0x84020200` | `ERROR_ACCESS_DENIED` | Release backing failed | — |
| `0x82020300` | `ERROR_INVALID_STATE` | Release descriptor failed | — |
| `0x84020300` | `ERROR_ACCESS_DENIED` | Release descriptor failed | — |
| `0x00020400` | `SUCCESS` | Clear caller pointer | — |

#### catst_string_expand

```c
CATALYST_RESULT catst_string_expand(CATSTLIB_STRING* string, CATALYST_NUINT capacity);
```

Increase payload capacity to exactly the requested number of bytes if larger; otherwise no-op. Failure preserves capacity and text.

**Parameters:**

- `string`: Live initialized string.  
- `capacity`: Requested payload bytes excluding termination.

**C++ equivalent:** `catalyst::string_expand`.

**Context:** `0x03`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x01030100` | `SUCCESS_NOOP` | Keep capacity | — |
| `0x00030100` | `SUCCESS` | Reserve capacity | — |
| `0x82030100` | `ERROR_INVALID_STATE` | Reservation failed | — |
| `0x84030100` | `ERROR_ACCESS_DENIED` | Reservation failed | — |
| `0x86030100` | `ERROR_SYSTEM_NOT_SUPPORTED` | Reservation failed | — |
| `0x90030100` | `ERROR_BUFFER_OVERFLOW` | Reservation failed | — |
| `0x91030100` | `ERROR_ALLOCATION_FAILED` | Reservation failed | — |
| `0x82030184` | `ERROR_INVALID_STATE` | Reservation failed | Other cleanup failure: `ERROR_ACCESS_DENIED` |
| `0x84030182` | `ERROR_ACCESS_DENIED` | Reservation failed | Other cleanup failure: `ERROR_INVALID_STATE` |

#### catst_string_shrink

```c
CATALYST_RESULT catst_string_shrink(CATSTLIB_STRING* string);
```

Release backing storage if empty; otherwise shrink the Array to max(length, capacity / 2), rounded down, counting its terminator. Failure preserves text and capacity.

**Parameters:**

- `string`: Live initialized string.

**C++ equivalent:** `catalyst::string_shrink`.

**Context:** `0x04`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x01040100` | `SUCCESS_NOOP` | No backing storage | — |
| `0x00040100` | `SUCCESS` | Release empty backing | — |
| `0x82040100` | `ERROR_INVALID_STATE` | Release empty backing failed | — |
| `0x84040100` | `ERROR_ACCESS_DENIED` | Release empty backing failed | — |
| `0x01040200` | `SUCCESS_NOOP` | Keep capacity | — |
| `0x00040200` | `SUCCESS` | Shrink backing | — |
| `0x82040200` | `ERROR_INVALID_STATE` | Shrink failed | — |
| `0x84040200` | `ERROR_ACCESS_DENIED` | Shrink failed | — |
| `0x86040200` | `ERROR_SYSTEM_NOT_SUPPORTED` | Shrink failed | — |
| `0x90040200` | `ERROR_BUFFER_OVERFLOW` | Shrink failed | — |
| `0x91040200` | `ERROR_ALLOCATION_FAILED` | Shrink failed | — |
| `0x82040284` | `ERROR_INVALID_STATE` | Shrink failed | Other cleanup failure: `ERROR_ACCESS_DENIED` |
| `0x84040282` | `ERROR_ACCESS_DENIED` | Shrink failed | Other cleanup failure: `ERROR_INVALID_STATE` |

### Access

#### catst_string_data

```c
CATALYST_UTF8 catst_string_data(const CATSTLIB_STRING* string);
```

Borrow a read-only terminated UTF-8 view, using a static terminator when unallocated.

**Parameters:**

- `string`: Live initialized string, borrowed for the call.

**C++ equivalent:** `catalyst::string_data`.

**Returns:** Non-null borrowed UTF-8 pointer; reacquire after mutation, resize or free attempts.

#### catst_string_size

```c
CATALYST_NUINT catst_string_size(const CATSTLIB_STRING* string);
```

Return the payload byte count.

**Parameters:**

- `string`: Live initialized string, borrowed for the call.

**C++ equivalent:** `catalyst::string_size`.

**Returns:** Number of UTF-8 code units excluding termination.

#### catst_string_length

```c
CATALYST_NUINT catst_string_length(const CATSTLIB_STRING* string);
```

Count all Unicode scalars, including a leading U+FEFF.

**Parameters:**

- `string`: Live initialized string, borrowed for the call.

**C++ equivalent:** `catalyst::string_length`.

**Returns:** Scalar count, not grapheme count.

#### catst_string_capacity

```c
CATALYST_NUINT catst_string_capacity(const CATSTLIB_STRING* string);
```

Return the total payload capacity.

**Parameters:**

- `string`: Live initialized string, borrowed for the call.

**C++ equivalent:** `catalyst::string_capacity`.

**Returns:** Capacity in bytes excluding termination; zero when unallocated.

#### catst_string_empty

```c
CATALYST_BOOL catst_string_empty(const CATSTLIB_STRING* string);
```

Determine whether the string contains any text.

**Parameters:**

- `string`: Live initialized string, borrowed for the call.

**C++ equivalent:** `catalyst::string_empty`.

**Returns:** `CATALYST_TRUE` if empty, otherwise `CATALYST_FALSE`.

#### catst_string_get

```c
CATALYST_CODEPOINT catst_string_get(const CATSTLIB_STRING* string, CATALYST_NUINT index);
```

Decode the scalar at a valid index in the already validated string.

**Parameters:**

- `string`: Live initialized string, borrowed for the call.  
- `index`: Zero-based scalar index identifying an existing scalar.

**C++ equivalent:** `catalyst::string_get`.

**Returns:** The Unicode codepoint.

### Mutation

#### catst_string_assign

```c
CATALYST_RESULT catst_string_assign(CATSTLIB_STRING* string, CATALYST_UTF8 text);
```

Validate and replace text; empty input clears without releasing storage. Failure preserves text and capacity.

**Parameters:**

- `string`: Live initialized string.  
- `text`: Readable NUL-terminated UTF-8 outside the destination descriptor and allocation.

**C++ equivalent:** `catalyst::string_assign`.

**Context:** `0x0A`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x900A0100` | `ERROR_BUFFER_OVERFLOW` | Reject unrepresentable terminated extent | — |
| `0x830A0100` | `ERROR_MALFORMED_INPUT` | Reject malformed UTF-8 | Decoder detail zero |
| `0x830A0101` | `ERROR_MALFORMED_INPUT` | Reject malformed UTF-8 | Truncated sequence at byte 1 |
| `0x830A0102` | `ERROR_MALFORMED_INPUT` | Reject malformed UTF-8 | Truncated sequence at byte 2 |
| `0x830A0103` | `ERROR_MALFORMED_INPUT` | Reject malformed UTF-8 | Truncated sequence at byte 3 |
| `0x000A0200` | `SUCCESS` | Commit replacement | — |
| `0x010A0200` | `SUCCESS_NOOP` | Keep unchanged empty range | — |
| `0x820A0200` | `ERROR_INVALID_STATE` | Replacement extent or reservation failed | — |
| `0x840A0200` | `ERROR_ACCESS_DENIED` | Replacement extent or reservation failed | — |
| `0x860A0200` | `ERROR_SYSTEM_NOT_SUPPORTED` | Replacement extent or reservation failed | — |
| `0x900A0200` | `ERROR_BUFFER_OVERFLOW` | Replacement extent or reservation failed | — |
| `0x910A0200` | `ERROR_ALLOCATION_FAILED` | Replacement extent or reservation failed | — |
| `0x820A0284` | `ERROR_INVALID_STATE` | Replacement extent or reservation failed | Other cleanup failure: `ERROR_ACCESS_DENIED` |
| `0x840A0282` | `ERROR_ACCESS_DENIED` | Replacement extent or reservation failed | Other cleanup failure: `ERROR_INVALID_STATE` |

#### catst_string_append

```c
CATALYST_RESULT catst_string_append(CATSTLIB_STRING* string, CATALYST_UTF8 text);
```

Validate and append text; empty input is a no-op. Failure preserves text and capacity.

**Parameters:**

- `string`: Live initialized string.  
- `text`: Readable NUL-terminated UTF-8 outside the destination descriptor and allocation.

**C++ equivalent:** `catalyst::string_append`.

**Context:** `0x0B`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x900B0100` | `ERROR_BUFFER_OVERFLOW` | Reject unrepresentable terminated extent | — |
| `0x830B0100` | `ERROR_MALFORMED_INPUT` | Reject malformed UTF-8 | Decoder detail zero |
| `0x830B0101` | `ERROR_MALFORMED_INPUT` | Reject malformed UTF-8 | Truncated sequence at byte 1 |
| `0x830B0102` | `ERROR_MALFORMED_INPUT` | Reject malformed UTF-8 | Truncated sequence at byte 2 |
| `0x830B0103` | `ERROR_MALFORMED_INPUT` | Reject malformed UTF-8 | Truncated sequence at byte 3 |
| `0x000B0200` | `SUCCESS` | Commit replacement | — |
| `0x010B0200` | `SUCCESS_NOOP` | Keep unchanged empty range | — |
| `0x820B0200` | `ERROR_INVALID_STATE` | Replacement extent or reservation failed | — |
| `0x840B0200` | `ERROR_ACCESS_DENIED` | Replacement extent or reservation failed | — |
| `0x860B0200` | `ERROR_SYSTEM_NOT_SUPPORTED` | Replacement extent or reservation failed | — |
| `0x900B0200` | `ERROR_BUFFER_OVERFLOW` | Replacement extent or reservation failed | — |
| `0x910B0200` | `ERROR_ALLOCATION_FAILED` | Replacement extent or reservation failed | — |
| `0x820B0284` | `ERROR_INVALID_STATE` | Replacement extent or reservation failed | Other cleanup failure: `ERROR_ACCESS_DENIED` |
| `0x840B0282` | `ERROR_ACCESS_DENIED` | Replacement extent or reservation failed | Other cleanup failure: `ERROR_INVALID_STATE` |

#### catst_string_append_codepoint

```c
CATALYST_RESULT catst_string_append_codepoint(CATSTLIB_STRING* string, CATALYST_CODEPOINT codepoint);
```

Encode and append one nonzero scalar. Failure preserves text and capacity.

**Parameters:**

- `string`: Live initialized string.  
- `codepoint`: Unicode scalar value other than U+0000.

**C++ equivalent:** `catalyst::string_append_codepoint`.

**Context:** `0x0C`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x810C0101` | `ERROR_INVALID_ARGUMENT` | Reject invalid scalar | Index of codepoint argument |
| `0x810C0201` | `ERROR_INVALID_ARGUMENT` | Reject U+0000 | Index of codepoint argument |
| `0x000C0300` | `SUCCESS` | Commit replacement | — |
| `0x820C0300` | `ERROR_INVALID_STATE` | Replacement extent or reservation failed | — |
| `0x840C0300` | `ERROR_ACCESS_DENIED` | Replacement extent or reservation failed | — |
| `0x860C0300` | `ERROR_SYSTEM_NOT_SUPPORTED` | Replacement extent or reservation failed | — |
| `0x900C0300` | `ERROR_BUFFER_OVERFLOW` | Replacement extent or reservation failed | — |
| `0x910C0300` | `ERROR_ALLOCATION_FAILED` | Replacement extent or reservation failed | — |
| `0x820C0384` | `ERROR_INVALID_STATE` | Replacement extent or reservation failed | Other cleanup failure: `ERROR_ACCESS_DENIED` |
| `0x840C0382` | `ERROR_ACCESS_DENIED` | Replacement extent or reservation failed | Other cleanup failure: `ERROR_INVALID_STATE` |

#### catst_string_insert

```c
CATALYST_RESULT catst_string_insert(CATSTLIB_STRING* string, CATALYST_NUINT index, CATALYST_UTF8 text);
```

Validate and insert text at a scalar boundary; empty input is a no-op. Failure preserves text and capacity.

**Parameters:**

- `string`: Live initialized string.  
- `index`: Zero-based scalar index, including the end of the string.  
- `text`: Readable NUL-terminated UTF-8 outside the destination descriptor and allocation.

**C++ equivalent:** `catalyst::string_insert`.

**Context:** `0x0D`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x900D0100` | `ERROR_BUFFER_OVERFLOW` | Reject unrepresentable terminated extent | — |
| `0x830D0100` | `ERROR_MALFORMED_INPUT` | Reject malformed UTF-8 | Decoder detail zero |
| `0x830D0101` | `ERROR_MALFORMED_INPUT` | Reject malformed UTF-8 | Truncated sequence at byte 1 |
| `0x830D0102` | `ERROR_MALFORMED_INPUT` | Reject malformed UTF-8 | Truncated sequence at byte 2 |
| `0x830D0103` | `ERROR_MALFORMED_INPUT` | Reject malformed UTF-8 | Truncated sequence at byte 3 |
| `0x000D0200` | `SUCCESS` | Commit replacement | — |
| `0x010D0200` | `SUCCESS_NOOP` | Keep unchanged empty range | — |
| `0x820D0200` | `ERROR_INVALID_STATE` | Replacement extent or reservation failed | — |
| `0x840D0200` | `ERROR_ACCESS_DENIED` | Replacement extent or reservation failed | — |
| `0x860D0200` | `ERROR_SYSTEM_NOT_SUPPORTED` | Replacement extent or reservation failed | — |
| `0x900D0200` | `ERROR_BUFFER_OVERFLOW` | Replacement extent or reservation failed | — |
| `0x910D0200` | `ERROR_ALLOCATION_FAILED` | Replacement extent or reservation failed | — |
| `0x820D0284` | `ERROR_INVALID_STATE` | Replacement extent or reservation failed | Other cleanup failure: `ERROR_ACCESS_DENIED` |
| `0x840D0282` | `ERROR_ACCESS_DENIED` | Replacement extent or reservation failed | Other cleanup failure: `ERROR_INVALID_STATE` |

#### catst_string_remove

```c
void catst_string_remove(CATSTLIB_STRING* string, CATALYST_NUINT index, CATALYST_NUINT length);
```

Remove a complete scalar range without allocating or reducing capacity. Zero length is a no-op.

**Parameters:**

- `string`: Live initialized string.  
- `index`: Zero-based scalar index, including the end of the string.  
- `length`: Number of scalars; the entire range must be within the string.

**C++ equivalent:** `catalyst::string_remove`.

#### catst_string_set

```c
CATALYST_RESULT catst_string_set(CATSTLIB_STRING* string, CATALYST_NUINT index, CATALYST_CODEPOINT codepoint);
```

Encode and replace one scalar; byte length may change. Failure preserves text and capacity.

**Parameters:**

- `string`: Live initialized string.  
- `index`: Zero-based scalar index identifying an existing scalar.  
- `codepoint`: Unicode scalar value other than U+0000.

**C++ equivalent:** `catalyst::string_set`.

**Context:** `0x10`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x81100102` | `ERROR_INVALID_ARGUMENT` | Reject invalid scalar | Index of codepoint argument |
| `0x81100202` | `ERROR_INVALID_ARGUMENT` | Reject U+0000 | Index of codepoint argument |
| `0x00100300` | `SUCCESS` | Commit replacement | — |
| `0x82100300` | `ERROR_INVALID_STATE` | Replacement extent or reservation failed | — |
| `0x84100300` | `ERROR_ACCESS_DENIED` | Replacement extent or reservation failed | — |
| `0x86100300` | `ERROR_SYSTEM_NOT_SUPPORTED` | Replacement extent or reservation failed | — |
| `0x90100300` | `ERROR_BUFFER_OVERFLOW` | Replacement extent or reservation failed | — |
| `0x91100300` | `ERROR_ALLOCATION_FAILED` | Replacement extent or reservation failed | — |
| `0x82100384` | `ERROR_INVALID_STATE` | Replacement extent or reservation failed | Other cleanup failure: `ERROR_ACCESS_DENIED` |
| `0x84100382` | `ERROR_ACCESS_DENIED` | Replacement extent or reservation failed | Other cleanup failure: `ERROR_INVALID_STATE` |

#### catst_string_clear

```c
void catst_string_clear(CATSTLIB_STRING* string);
```

Empty the string without allocating or releasing backing storage.

**Parameters:**

- `string`: Live initialized string.

**C++ equivalent:** `catalyst::string_clear`.

### Comparison and Search

#### catst_string_compare

```c
CATALYST_SBYTE catst_string_compare(const CATSTLIB_STRING* string1, const CATSTLIB_STRING* string2);
```

Compare unsigned UTF-8 bytes in lexicographic order, equivalent to scalar order for valid UTF-8.

**Parameters:**

- `string1`: Live initialized string, borrowed for the call.  
- `string2`: Live initialized string; may be the same object.

**C++ equivalent:** `catalyst::string_compare`.

**Returns:** `-1`, `0`, or `1` for less than, equal to, or greater than the second string.

#### catst_string_equals

```c
CATALYST_BOOL catst_string_equals(const CATSTLIB_STRING* string1, const CATSTLIB_STRING* string2);
```

Test exact scalar sequence equality.

**Parameters:**

- `string1`: Live initialized string, borrowed for the call.  
- `string2`: Live initialized string; may be the same object.

**C++ equivalent:** `catalyst::string_equals`.

**Returns:** `CATALYST_TRUE` on equality, otherwise `CATALYST_FALSE`.

#### catst_string_contains

```c
CATALYST_BOOL catst_string_contains(const CATSTLIB_STRING* string, const CATSTLIB_STRING* text);
```

Search for an exact contiguous sequence; an empty sequence is always present.

**Parameters:**

- `string`: Live initialized string, borrowed for the call.  
- `text`: Live initialized string; may be the same object.

**C++ equivalent:** `catalyst::string_contains`.

**Returns:** `CATALYST_TRUE` if present, otherwise `CATALYST_FALSE`.

#### catst_string_find

```c
CATALYST_BOOL catst_string_find(const CATSTLIB_STRING* string, const CATSTLIB_STRING* text, CATALYST_NUINT* index);
```

Find the first exact contiguous sequence; an empty sequence matches at index zero.

**Parameters:**

- `string`: Live initialized string, borrowed for the call.  
- `text`: Live initialized string; may be the same object.  
- `index`: Writable scalar-index output slot outside both strings and their allocations; unchanged if absent.

**C++ equivalent:** `catalyst::string_find`.

**Returns:** `CATALYST_TRUE` on a match (writes index), otherwise `CATALYST_FALSE`.

#### catst_string_starts_with

```c
CATALYST_BOOL catst_string_starts_with(const CATSTLIB_STRING* string, const CATSTLIB_STRING* text);
```

Test an exact prefix; an empty prefix always matches.

**Parameters:**

- `string`: Live initialized string, borrowed for the call.  
- `text`: Live initialized string; may be the same object.

**C++ equivalent:** `catalyst::string_starts_with`.

**Returns:** `CATALYST_TRUE` on a match, otherwise `CATALYST_FALSE`.

#### catst_string_ends_with

```c
CATALYST_BOOL catst_string_ends_with(const CATSTLIB_STRING* string, const CATSTLIB_STRING* text);
```

Test an exact suffix; an empty suffix always matches.

**Parameters:**

- `string`: Live initialized string, borrowed for the call.  
- `text`: Live initialized string; may be the same object.

**C++ equivalent:** `catalyst::string_ends_with`.

**Returns:** `CATALYST_TRUE` on a match, otherwise `CATALYST_FALSE`.
