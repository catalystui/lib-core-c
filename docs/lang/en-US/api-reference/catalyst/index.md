# CATALYST

Provides the foundational numeric types, text representations, operation result definitions, and compiled system identification used by CatalystUI Core.

**C Header:** `catalyst.h`  
**C++ Header:** `catalyst.hpp`  
**Namespace:** `catalyst`  
**Library:** Header-only for foundational definitions; `catalyst` for system identification  
**Dependencies (system identification):** CATTELIB, CATMMLIB; Win32 also uses CATCVLIB and Advapi32 (Kernel32 via normal Windows linkage)  
**Specification:** [FDEFSPEC Revision 1](https://catalystui.org/specifications/languages/fdefspec/)

## Contents

- [Usage Notes](#usage-notes)
- [Summary](#summary)
- [Types](#types-1)
- [Constants](#constants-1)
- [Functions](#functions-1)
- [C++ Members](#c-members-1)
- [Target Configuration](#target-configuration)
- [See Also](#see-also)

## Usage Notes

Use `#if CATALYST_SUPPORTS_*` to guard optional representations. `NINT` and `NUINT` retain pointer width.

Status predicates classify levels, including reserved codes, not individual named codes. C uses comparison-expression macros; C++ returns `catalyst::BOOL`.

For system identification, link `Catalyst::catalyst_static` or `Catalyst::catalyst_shared`. Other CATALYST uses can keep linking the header-only `Catalyst::catalyst` target.

For Core-wide requirements, see [Assumptions](../../assumptions/index.md).

## Summary

#### System identification

| C API | C++ equivalent | Description |
| --- | --- | --- |
| [`CATALYST_SYSTEM`](#catalyst_system) | `SYSTEM` | Target operating system family. |
| [`CATALYST_ARCHITECTURE`](#catalyst_architecture) | `ARCHITECTURE` | Target instruction-set architecture. |
| [`cat_system_get_type`](#cat_system_get_type) | `system_get_type` | Target system family. |
| [`cat_system_get_architecture`](#cat_system_get_architecture) | `system_get_architecture` | Target instruction-set architecture. |
| [`cat_system_get_name`](#cat_system_get_name) | `system_get_name` | Target operating system name. |
| [`cat_system_get_version`](#cat_system_get_version) | `system_get_version` | Running version (distribution version on Linux). |
| [`cat_system_get_distribution`](#cat_system_get_distribution) | `system_get_distribution` | Distribution name. |

## Types

### CATALYST_SYSTEM

A `CATALYST_BYTE` identifying the compiled target's system family: `CATALYST_SYSTEM_UNKNOWN` (0), `CATALYST_SYSTEM_WINDOWS` (1), `CATALYST_SYSTEM_DARWIN` (2), `CATALYST_SYSTEM_LINUX` (3), or `CATALYST_SYSTEM_UNSUPPORTED` (255). In C++, use `SYSTEM` and the corresponding `SYSTEM_*` constants.

### CATALYST_ARCHITECTURE

A `CATALYST_BYTE` identifying the compiled target's instruction set: `CATALYST_ARCHITECTURE_UNKNOWN` (0), `CATALYST_ARCHITECTURE_X86` (1), `CATALYST_ARCHITECTURE_X64` (2), `CATALYST_ARCHITECTURE_ARM` (3), `CATALYST_ARCHITECTURE_ARM64` (4), or `CATALYST_ARCHITECTURE_UNSUPPORTED` (255). In C++, use `ARCHITECTURE` and the corresponding `ARCHITECTURE_*` constants.


#### Numerics

| C Type | C++ Type | Description | Availability |
| --- | --- | --- | --- |
| [`CATALYST_BIT`](#catalyst_bit) | `BIT` | Byte representing a bit (0 or 1). | Always |
| [`CATALYST_NIBBLE`](#catalyst_nibble) | `NIBBLE` | Byte representing four bits (0–15). | Always |
| [`CATALYST_BYTE`](#catalyst_byte) | `BYTE` | Unsigned eight-bit integer. | Always |
| [`CATALYST_SBYTE`](#catalyst_sbyte) | `SBYTE` | Signed eight-bit integer. | Always |
| [`CATALYST_SHORT`](#catalyst_short) | `SHORT` | Signed sixteen-bit integer. | 16-bit support |
| [`CATALYST_USHORT`](#catalyst_ushort) | `USHORT` | Unsigned sixteen-bit integer. | 16-bit support |
| [`CATALYST_INT`](#catalyst_int) | `INT` | Signed thirty-two-bit integer. | 32-bit support |
| [`CATALYST_UINT`](#catalyst_uint) | `UINT` | Unsigned thirty-two-bit integer. | 32-bit support |
| [`CATALYST_LONG`](#catalyst_long) | `LONG` | Signed sixty-four-bit integer. | 64-bit support |
| [`CATALYST_ULONG`](#catalyst_ulong) | `ULONG` | Unsigned sixty-four-bit integer. | 64-bit support |
| [`CATALYST_SINGLE`](#catalyst_single) | `SINGLE` | Thirty-two-bit floating-point value. | Single support |
| [`CATALYST_DOUBLE`](#catalyst_double) | `DOUBLE` | Sixty-four-bit floating-point value. | Double support |
| [`CATALYST_BOOL`](#catalyst_bool) | `BOOL` | Byte representing a Boolean value. | Always |
| [`CATALYST_NINT`](#catalyst_nint) | `NINT` | Signed pointer-width integer. | Always |
| [`CATALYST_NUINT`](#catalyst_nuint) | `NUINT` | Unsigned pointer-width integer. | Always |

#### Text Encoding

| C Type | C++ Type | Description |
| --- | --- | --- |
| [`CATALYST_TEXT_ENCODING`](#catalyst_text_encoding) | `TEXT_ENCODING` | Identifies a text encoding. |
| [`CATALYST_CODEPOINT`](#catalyst_codepoint) | `CODEPOINT` | Four-byte Unicode codepoint representation. |
| [`CATALYST_ASCII_CODE_UNIT`](#catalyst_ascii_code_unit) | `ASCII_CODE_UNIT` | One ASCII code unit. |
| [`CATALYST_ASCII`](#catalyst_ascii) | `ASCII` | Read-only ASCII string pointer. |
| [`CATALYST_ASCIIW`](#catalyst_asciiw) | `ASCIIW` | Writable ASCII string pointer. |
| [`CATALYST_CP1252_CODE_UNIT`](#catalyst_cp1252_code_unit) | `CP1252_CODE_UNIT` | One Windows-1252 code unit. |
| [`CATALYST_CP1252`](#catalyst_cp1252) | `CP1252` | Read-only Windows-1252 string pointer. |
| [`CATALYST_CP1252W`](#catalyst_cp1252w) | `CP1252W` | Writable Windows-1252 string pointer. |
| [`CATALYST_UTF8_CODE_UNIT`](#catalyst_utf8_code_unit) | `UTF8_CODE_UNIT` | One UTF-8 code unit. |
| [`CATALYST_UTF8`](#catalyst_utf8) | `UTF8` | Read-only UTF-8 string pointer. |
| [`CATALYST_UTF8W`](#catalyst_utf8w) | `UTF8W` | Writable UTF-8 string pointer. |
| [`CATALYST_UTF16LE_CODE_UNIT`](#catalyst_utf16le_code_unit) | `UTF16LE_CODE_UNIT` | Two-byte UTF-16LE code unit. |
| [`CATALYST_UTF16LE`](#catalyst_utf16le) | `UTF16LE` | Read-only UTF-16LE string pointer. |
| [`CATALYST_UTF16LEW`](#catalyst_utf16lew) | `UTF16LEW` | Writable UTF-16LE string pointer. |

#### Operation Status

| C Type | C++ Type | Description |
| --- | --- | --- |
| [`CATALYST_STATUS_CODE`](#catalyst_status_code) | `STATUS_CODE` | Identifies the outcome of an operation. |
| [`CATALYST_CONTEXT_CODE`](#catalyst_context_code) | `CONTEXT_CODE` | Identifies the context in which an operation was performed. |
| [`CATALYST_OPERATION_CODE`](#catalyst_operation_code) | `OPERATION_CODE` | Identifies a distinct operation within its execution context. |
| [`CATALYST_DETAIL_CODE`](#catalyst_detail_code) | `DETAIL_CODE` | Represents additional information about an operation. |
| [`CATALYST_RESULT`](#catalyst_result) | `RESULT` | Contains the four ordered result bytes. |

### Constants

| Constants | Description |
| --- | --- |
| [Integer limits](#integer-limits) | Minimum and maximum values of numeric types. |
| [Boolean constants](#boolean-constants) | False and true. |
| [Text encoding constants](#text-encoding-constants) | The five encoding identifiers. |
| [Status code constants](#status-code-constants) | The universally defined operation outcomes. |
| [Status level mask](#status-level-mask) | Mask for the two most significant status bits. |
| [Result code constants](#result-code-constants) | Zero-valued C++ context, operation, and detail constants. |
| [Target configuration](#target-configuration) | Type-availability and language-version definitions. |

### Functions

#### Status Code Predicates

| C Macro | C++ Function | Description |
| --- | --- | --- |
| [`CATALYST_STATUS_CODE_IS_SUCCESS`](#catalyst_status_code_is_success) | [`status_code_is_success`](#status_code_is_success) | Tests whether a status belongs to the Success level. |
| [`CATALYST_STATUS_CODE_IS_WARNING`](#catalyst_status_code_is_warning) | [`status_code_is_warning`](#status_code_is_warning) | Tests whether a status belongs to the Warning level. |
| [`CATALYST_STATUS_CODE_IS_ERROR`](#catalyst_status_code_is_error) | [`status_code_is_error`](#status_code_is_error) | Tests whether a status belongs to the Error level. |
| [`CATALYST_STATUS_CODE_IS_FATAL`](#catalyst_status_code_is_fatal) | [`status_code_is_fatal`](#status_code_is_fatal) | Tests whether a status belongs to the Fatal level. |

### C++ Members

#### CODEPOINT members

| Type | Member | Description |
| --- | --- | --- |
| [`CODEPOINT`](#codepoint-members-1) | [Default constructor](#codepoint-default-constructor) | Initializes the default value. |
| [`CODEPOINT`](#codepoint-members-1) | [Field constructor](#codepoint-field-constructor) | Initializes the individual fields. |
| [`CODEPOINT`](#codepoint-members-1) | [Copy constructor](#codepoint-copy-constructor) | Copies the C representation. |
| [`CODEPOINT`](#codepoint-members-1) | [Copy assignment](#codepoint-copy-assignment) | Assigns the C representation. |
| [`CODEPOINT`](#codepoint-members-1) | [Numeric constructor](#codepoint-numeric-constructor) | Initializes from a supported Catalyst unsigned integer. |
| [`CODEPOINT`](#codepoint-members-1) | [Numeric assignment](#codepoint-numeric-assignment) | Assigns from a supported Catalyst unsigned integer. |
| [`CODEPOINT`](#codepoint-members-1) | [Numeric conversion](#codepoint-numeric-conversion) | Converts to a supported Catalyst unsigned integer. |

#### UTF16LE_CODE_UNIT members

| Type | Member | Description |
| --- | --- | --- |
| [`UTF16LE_CODE_UNIT`](#utf16le_code_unit-members-1) | [Default constructor](#utf16le_code_unit-default-constructor) | Initializes the default value. |
| [`UTF16LE_CODE_UNIT`](#utf16le_code_unit-members-1) | [Field constructor](#utf16le_code_unit-field-constructor) | Initializes the individual fields. |
| [`UTF16LE_CODE_UNIT`](#utf16le_code_unit-members-1) | [Copy constructor](#utf16le_code_unit-copy-constructor) | Copies the C representation. |
| [`UTF16LE_CODE_UNIT`](#utf16le_code_unit-members-1) | [Copy assignment](#utf16le_code_unit-copy-assignment) | Assigns the C representation. |
| [`UTF16LE_CODE_UNIT`](#utf16le_code_unit-members-1) | [Numeric constructor](#utf16le_code_unit-numeric-constructor) | Initializes from a supported Catalyst unsigned integer. |
| [`UTF16LE_CODE_UNIT`](#utf16le_code_unit-members-1) | [Numeric assignment](#utf16le_code_unit-numeric-assignment) | Assigns from a supported Catalyst unsigned integer. |
| [`UTF16LE_CODE_UNIT`](#utf16le_code_unit-members-1) | [Numeric conversion](#utf16le_code_unit-numeric-conversion) | Converts to a supported Catalyst unsigned integer. |

#### RESULT members

| Type | Member | Description |
| --- | --- | --- |
| [`RESULT`](#result-members-1) | [Default constructor](#result-default-constructor) | Initializes the default value. |
| [`RESULT`](#result-members-1) | [Field constructor](#result-field-constructor) | Initializes the individual fields. |
| [`RESULT`](#result-members-1) | [Copy constructor](#result-copy-constructor) | Copies the C representation. |
| [`RESULT`](#result-members-1) | [Copy assignment](#result-copy-assignment) | Assigns the C representation. |
| [`RESULT`](#result-members-1) | [Numeric constructor](#result-numeric-constructor) | Initializes from a supported Catalyst unsigned integer. |
| [`RESULT`](#result-members-1) | [Numeric assignment](#result-numeric-assignment) | Assigns from a supported Catalyst unsigned integer. |
| [`RESULT`](#result-members-1) | [Numeric conversion](#result-numeric-conversion) | Converts to a supported Catalyst unsigned integer. |

## Types

### Numerics

Eight-bit byte types are required. Guard optional integer and floating-point types; native-width types follow the configured pointer size. C90 examples show typical matching types; actual typedefs select the first `short`, `int`, or `long` with the required size and range.

#### CATALYST_BIT

Represents a bit with the values 0 and 1. The underlying byte does not enforce this range.

```c
typedef CATALYST_BYTE CATALYST_BIT;
```

**C++ equivalent:** `catalyst::BIT`.

**See Also:** [Integer limits](#integer-limits)

#### CATALYST_NIBBLE

Represents four bits with values from 0 through 15. The underlying byte does not enforce this range.

```c
typedef CATALYST_BYTE CATALYST_NIBBLE;
```

**C++ equivalent:** `catalyst::NIBBLE`.

**See Also:** [Integer limits](#integer-limits)

#### CATALYST_BYTE

Unsigned eight-bit integer.

**C90:**
```c
typedef unsigned char CATALYST_BYTE;
```
**C99+:**
```c
typedef uint8_t CATALYST_BYTE;
```
**C++ equivalent:** `catalyst::BYTE`.

**See Also:** [Integer limits](#integer-limits), [Target configuration](#target-configuration).

#### CATALYST_SBYTE

Signed eight-bit integer.

**C90:**
```c
typedef signed char CATALYST_SBYTE;
```
**C99+:**
```c
typedef int8_t CATALYST_SBYTE;
```
**C++ equivalent:** `catalyst::SBYTE`.

**See Also:** [Integer limits](#integer-limits), [Target configuration](#target-configuration).

#### CATALYST_SHORT

Signed sixteen-bit integer.

<span data-heading-badge="CATALYST_SUPPORTS_16BIT" data-heading-badge-background="#b4232c" data-heading-badge-color="#ffffff" title="Requires CATALYST_SUPPORTS_16BIT to be 1"></span>

**C90:**
```c
#if CATALYST_SUPPORTS_16BIT
typedef signed short CATALYST_SHORT;
#endif
```
**C99+:**
```c
#if CATALYST_SUPPORTS_16BIT
typedef int16_t CATALYST_SHORT;
#endif
```
**C++ equivalent:** `catalyst::SHORT`.

**See Also:** [Integer limits](#integer-limits), [Target configuration](#target-configuration).

#### CATALYST_USHORT

Unsigned sixteen-bit integer.

<span data-heading-badge="CATALYST_SUPPORTS_16BIT" data-heading-badge-background="#b4232c" data-heading-badge-color="#ffffff" title="Requires CATALYST_SUPPORTS_16BIT to be 1"></span>

**C90:**
```c
#if CATALYST_SUPPORTS_16BIT
typedef unsigned short CATALYST_USHORT;
#endif
```
**C99+:**
```c
#if CATALYST_SUPPORTS_16BIT
typedef uint16_t CATALYST_USHORT;
#endif
```
**C++ equivalent:** `catalyst::USHORT`.

**See Also:** [Integer limits](#integer-limits), [Target configuration](#target-configuration).

#### CATALYST_INT

Signed thirty-two-bit integer.

<span data-heading-badge="CATALYST_SUPPORTS_32BIT" data-heading-badge-background="#b4232c" data-heading-badge-color="#ffffff" title="Requires CATALYST_SUPPORTS_32BIT to be 1"></span>

**C90:**
```c
#if CATALYST_SUPPORTS_32BIT
typedef signed int CATALYST_INT;
#endif
```
**C99+:**
```c
#if CATALYST_SUPPORTS_32BIT
typedef int32_t CATALYST_INT;
#endif
```
**C++ equivalent:** `catalyst::INT`.

**See Also:** [Integer limits](#integer-limits), [Target configuration](#target-configuration).

#### CATALYST_UINT

Unsigned thirty-two-bit integer.

<span data-heading-badge="CATALYST_SUPPORTS_32BIT" data-heading-badge-background="#b4232c" data-heading-badge-color="#ffffff" title="Requires CATALYST_SUPPORTS_32BIT to be 1"></span>

**C90:**
```c
#if CATALYST_SUPPORTS_32BIT
typedef unsigned int CATALYST_UINT;
#endif
```
**C99+:**
```c
#if CATALYST_SUPPORTS_32BIT
typedef uint32_t CATALYST_UINT;
#endif
```
**C++ equivalent:** `catalyst::UINT`.

**See Also:** [Integer limits](#integer-limits), [Target configuration](#target-configuration).

#### CATALYST_LONG

Signed sixty-four-bit integer.

<span data-heading-badge="CATALYST_SUPPORTS_64BIT" data-heading-badge-background="#b4232c" data-heading-badge-color="#ffffff" title="Requires CATALYST_SUPPORTS_64BIT to be 1"></span>

**C90:**
```c
#if CATALYST_SUPPORTS_64BIT
typedef signed long CATALYST_LONG;
#endif
```
**C99+:**
```c
#if CATALYST_SUPPORTS_64BIT
typedef int64_t CATALYST_LONG;
#endif
```
**C++ equivalent:** `catalyst::LONG`.

**See Also:** [Integer limits](#integer-limits), [Target configuration](#target-configuration).

#### CATALYST_ULONG

Unsigned sixty-four-bit integer.

<span data-heading-badge="CATALYST_SUPPORTS_64BIT" data-heading-badge-background="#b4232c" data-heading-badge-color="#ffffff" title="Requires CATALYST_SUPPORTS_64BIT to be 1"></span>

**C90:**
```c
#if CATALYST_SUPPORTS_64BIT
typedef unsigned long CATALYST_ULONG;
#endif
```
**C99+:**
```c
#if CATALYST_SUPPORTS_64BIT
typedef uint64_t CATALYST_ULONG;
#endif
```
**C++ equivalent:** `catalyst::ULONG`.

**See Also:** [Integer limits](#integer-limits), [Target configuration](#target-configuration).

#### CATALYST_SINGLE

IEEE 754 binary32. The build establishes IEC 559 support with the matching C++ toolchain, and the C header checks binary radix, 24-bit precision, exponent limits −125 through 128, and four-byte storage.

<span data-heading-badge="CATALYST_SUPPORTS_SINGLE" data-heading-badge-background="#b4232c" data-heading-badge-color="#ffffff" title="Requires CATALYST_SUPPORTS_SINGLE to be 1"></span>

```c
#if CATALYST_SUPPORTS_SINGLE
typedef float CATALYST_SINGLE;
#endif
```

**C++ equivalent:** `catalyst::SINGLE`.

#### CATALYST_DOUBLE

IEEE 754 binary64. The build establishes IEC 559 support with the matching C++ toolchain, and the C header checks binary radix, 53-bit precision, exponent limits −1021 through 1024, and eight-byte storage.

<span data-heading-badge="CATALYST_SUPPORTS_DOUBLE" data-heading-badge-background="#b4232c" data-heading-badge-color="#ffffff" title="Requires CATALYST_SUPPORTS_DOUBLE to be 1"></span>

```c
#if CATALYST_SUPPORTS_DOUBLE
typedef double CATALYST_DOUBLE;
#endif
```

**C++ equivalent:** `catalyst::DOUBLE`.

#### CATALYST_BOOL

Represents a Boolean value. `CATALYST_FALSE` is 0 and `CATALYST_TRUE` is 1. The underlying byte does not enforce these two values.

```c
typedef CATALYST_BYTE CATALYST_BOOL;
```

**C++ equivalent:** `catalyst::BOOL`.

**See Also:** [Boolean constants](#boolean-constants)

#### CATALYST_NINT

A signed integer matching the configured pointer width. Its underlying type is selected as follows:

| Pointer Size (bytes) | Underlying Type |
| --- | --- |
| 1 | `CATALYST_SBYTE` |
| 2 | `CATALYST_SHORT` |
| 4 | `CATALYST_INT` |
| 8 | `CATALYST_LONG` |

Compilation fails when the configured pointer size is unsupported or its corresponding integer type is unavailable. No pointer-conversion contract is defined.

**C++ equivalent:** `catalyst::NINT`.

**See Also:** [Integer limits](#integer-limits), [Target configuration](#target-configuration).

#### CATALYST_NUINT

An unsigned integer matching the configured pointer width. Its underlying type is selected as follows:

| Pointer Size (bytes) | Underlying Type |
| --- | --- |
| 1 | `CATALYST_BYTE` |
| 2 | `CATALYST_USHORT` |
| 4 | `CATALYST_UINT` |
| 8 | `CATALYST_ULONG` |

Compilation fails when the configured pointer size is unsupported or its corresponding integer type is unavailable. No pointer-conversion contract is defined.

**C++ equivalent:** `catalyst::NUINT`.

**See Also:** [Integer limits](#integer-limits), [Target configuration](#target-configuration).

### Text Encoding

String pointer types do not carry length, capacity, or ownership information or guarantee null termination or valid encoding. Buffer capacity and termination requirements are specified by the consuming operation. The `W` suffix denotes writable access, not a wide-character representation. A null-terminated string ends with a zero code unit, not necessarily a zero byte.

#### CATALYST_TEXT_ENCODING

Identifies the encoding of text data. The defined values are listed under [Text encoding constants](#text-encoding-constants).

```c
typedef CATALYST_BYTE CATALYST_TEXT_ENCODING;
```

**C++ equivalent:** `catalyst::TEXT_ENCODING`.

#### CATALYST_CODEPOINT

Four-byte representation: native `CATALYST_UINT` when `CATALYST_SUPPORTS_32BIT` is true, otherwise four most-significant-byte-first bytes. The logical value is independent of native byte order; layout and alignment may differ. Do not serialize object storage or mix binaries using different representations.

Codepoints range from U+0000 to U+10FFFF; scalar values exclude U+D800–U+DFFF. The type does not validate these ranges.

```c
typedef struct CATALYST_CODEPOINT {
#if CATALYST_SUPPORTS_32BIT
    CATALYST_UINT value;
#else
    CATALYST_BYTE byte0;
    CATALYST_BYTE byte1;
    CATALYST_BYTE byte2;
    CATALYST_BYTE byte3;
#endif
} CATALYST_CODEPOINT;
```

**Fields:**

`value` — The unsigned 32-bit value, when supported. Otherwise the following fields apply:  
`byte0` — Bits 31–24 (most significant byte).  
`byte1` — Bits 23–16.  
`byte2` — Bits 15–8.  
`byte3` — Bits 7–0 (least significant byte).

**C++ equivalent:** `catalyst::CODEPOINT` publicly derives from this structure. See [CODEPOINT members](#codepoint-members-1).

#### CATALYST_ASCII_CODE_UNIT

Represents a seven-bit ASCII code unit in a byte. Valid ASCII values are 0x00–0x7F; the byte type itself does not enforce this range.

```c
typedef CATALYST_BYTE CATALYST_ASCII_CODE_UNIT;
```

**C++ equivalent:** `catalyst::ASCII_CODE_UNIT`.

#### CATALYST_ASCII

Pointer to read-only ASCII code units.

```c
typedef const CATALYST_ASCII_CODE_UNIT* CATALYST_ASCII;
```

**C++ equivalent:** `catalyst::ASCII`.

#### CATALYST_ASCIIW

Pointer to writable ASCII code units.

```c
typedef CATALYST_ASCII_CODE_UNIT* CATALYST_ASCIIW;
```

**C++ equivalent:** `catalyst::ASCIIW`.

#### CATALYST_CP1252_CODE_UNIT

Represents one Windows-1252 code unit as a byte. The type does not distinguish assigned from unassigned encoding values.

```c
typedef CATALYST_BYTE CATALYST_CP1252_CODE_UNIT;
```

**C++ equivalent:** `catalyst::CP1252_CODE_UNIT`.

#### CATALYST_CP1252

Pointer to read-only Windows-1252 code units.

```c
typedef const CATALYST_CP1252_CODE_UNIT* CATALYST_CP1252;
```

**C++ equivalent:** `catalyst::CP1252`.

#### CATALYST_CP1252W

Pointer to writable Windows-1252 code units.

```c
typedef CATALYST_CP1252_CODE_UNIT* CATALYST_CP1252W;
```

**C++ equivalent:** `catalyst::CP1252W`.

#### CATALYST_UTF8_CODE_UNIT

Represents one UTF-8 code unit as a byte. A Unicode scalar may occupy one to four code units; an individual unit is not necessarily a complete scalar.

```c
typedef CATALYST_BYTE CATALYST_UTF8_CODE_UNIT;
```

**C++ equivalent:** `catalyst::UTF8_CODE_UNIT`.

#### CATALYST_UTF8

Pointer to read-only UTF-8 code units.

```c
typedef const CATALYST_UTF8_CODE_UNIT* CATALYST_UTF8;
```

**C++ equivalent:** `catalyst::UTF8`.

#### CATALYST_UTF8W

Pointer to writable UTF-8 code units.

```c
typedef CATALYST_UTF8_CODE_UNIT* CATALYST_UTF8W;
```

**C++ equivalent:** `catalyst::UTF8W`.

#### CATALYST_UTF16LE_CODE_UNIT

Represents one sixteen-bit UTF-16 code unit value. A supplementary Unicode scalar requires a pair of code units. Native storage is selected by `CATALYST_SUPPORTS_16BIT`, independently of system byte order. External UTF-16LE serialization always emits the low byte followed by the high byte; native object storage is not a serialized byte sequence. Buffers must satisfy the alignment of the selected type.

```c
typedef struct CATALYST_UTF16LE_CODE_UNIT {
#if CATALYST_SUPPORTS_16BIT
    CATALYST_USHORT value;
#else
    CATALYST_BYTE lsb;
    CATALYST_BYTE msb;
#endif
} CATALYST_UTF16LE_CODE_UNIT;
```

**Fields:**

`value` — Native unsigned code-unit value when 16-bit support is available.  
`lsb` — Least significant byte, stored first on the fallback path.  
`msb` — Most significant byte, stored second on the fallback path.

**C++ equivalent:** `catalyst::UTF16LE_CODE_UNIT` aliases this same structure, with constructors and optional numeric conversions enabled under `__cplusplus`. C and C++ arrays share the same element type. See [UTF16LE_CODE_UNIT members](#utf16le_code_unit-members-1).

#### CATALYST_UTF16LE

Pointer to read-only UTF-16LE code units.

```c
typedef const CATALYST_UTF16LE_CODE_UNIT* CATALYST_UTF16LE;
```

**C++ equivalent:** `catalyst::UTF16LE`.

#### CATALYST_UTF16LEW

Pointer to writable UTF-16LE code units.

```c
typedef CATALYST_UTF16LE_CODE_UNIT* CATALYST_UTF16LEW;
```

**C++ equivalent:** `catalyst::UTF16LEW`.

### Operation Status

#### CATALYST_STATUS_CODE

Represents the outcome of a completed operation. Its meaning is independent of the context, operation, and detail values. The status code definitions and severity ranges are listed under [Status code constants](#status-code-constants) and [Status level mask](#status-level-mask).

```c
typedef CATALYST_BYTE CATALYST_STATUS_CODE;
```

**C++ equivalent:** `catalyst::STATUS_CODE`.

#### CATALYST_CONTEXT_CODE

Identifies the context in which an operation was performed. Its meaning is unique within the associated implementation’s scope. Within Core, a context normally identifies a method within its module. Core reporting methods use their assigned context ID on every outcome, including successful results.

```c
typedef CATALYST_BYTE CATALYST_CONTEXT_CODE;
```

**C++ equivalent:** `catalyst::CONTEXT_CODE`.

#### CATALYST_OPERATION_CODE

Identifies a distinct operation within an execution context. Within a Core method, each distinct result-reporting site has its own operation code, including successful sites. Meanings are local to that context; consult the reporting method’s reference. Undefined values are unknown.

```c
typedef CATALYST_BYTE CATALYST_OPERATION_CODE;
```

**C++ equivalent:** `catalyst::OPERATION_CODE`.

#### CATALYST_DETAIL_CODE

Represents additional information about a completed operation. Its meaning is specific to the associated operation unless a status or context definition takes precedence (status first, then context). It may be a symbolic value or actual operation data. Zero may be a meaningful value, or indicate no additional detail; undefined values are unknown.

```c
typedef CATALYST_BYTE CATALYST_DETAIL_CODE;
```

**C++ equivalent:** `catalyst::DETAIL_CODE`.

#### CATALYST_RESULT

Represents a result as four ordered byte fields.

```c
typedef struct CATALYST_RESULT {
    CATALYST_STATUS_CODE status;
    CATALYST_CONTEXT_CODE context;
    CATALYST_OPERATION_CODE operation;
    CATALYST_DETAIL_CODE detail;
} CATALYST_RESULT;
```

**Fields:**

`status` ([`CATALYST_STATUS_CODE`](#catalyst_status_code)) — Outcome of the operation.  
`context` ([`CATALYST_CONTEXT_CODE`](#catalyst_context_code)) — Execution context.  
`operation` ([`CATALYST_OPERATION_CODE`](#catalyst_operation_code)) — Distinct operation within that context.  
`detail` ([`CATALYST_DETAIL_CODE`](#catalyst_detail_code)) — Additional information, when defined.

Results use `0xSSCCOODD` significance order: status, context, operation, detail. When `CATALYST_SUPPORTS_32BIT` is 1, this is also their logical `UINT` representation, independent of host byte order. Scalar conversion and operations preserve the four-field C representation.

A C aggregate has no automatic default initialization unless initialized by its declaration or storage duration.

**C++ equivalent:** `catalyst::RESULT` publicly derives from this structure. See [RESULT members](#result-members-1).

## Constants

### Integer limits

The limit macros remain available in C++; optional bounds require the corresponding integer type.

| Minimum Constant | Value | Maximum Constant | Value | Requires |
| --- | --- | --- | --- | --- |
| `CATALYST_BIT_MIN` | 0 | `CATALYST_BIT_MAX` | 1 | — |
| `CATALYST_NIBBLE_MIN` | 0 | `CATALYST_NIBBLE_MAX` | 15 | — |
| `CATALYST_BYTE_MIN` | 0 | `CATALYST_BYTE_MAX` | 255 | — |
| `CATALYST_SBYTE_MIN` | −128 | `CATALYST_SBYTE_MAX` | 127 | — |
| `CATALYST_SHORT_MIN` | −32,768 | `CATALYST_SHORT_MAX` | 32,767 | `CATALYST_SUPPORTS_16BIT` is 1 |
| `CATALYST_USHORT_MIN` | 0 | `CATALYST_USHORT_MAX` | 65,535 | `CATALYST_SUPPORTS_16BIT` is 1 |
| `CATALYST_INT_MIN` | −2,147,483,648 | `CATALYST_INT_MAX` | 2,147,483,647 | `CATALYST_SUPPORTS_32BIT` is 1 |
| `CATALYST_UINT_MIN` | 0 | `CATALYST_UINT_MAX` | 4,294,967,295 | `CATALYST_SUPPORTS_32BIT` is 1 |
| `CATALYST_LONG_MIN` | −9,223,372,036,854,775,808 | `CATALYST_LONG_MAX` | 9,223,372,036,854,775,807 | `CATALYST_SUPPORTS_64BIT` is 1 |
| `CATALYST_ULONG_MIN` | 0 | `CATALYST_ULONG_MAX` | 18,446,744,073,709,551,615 | `CATALYST_SUPPORTS_64BIT` is 1 |
| `CATALYST_NINT_MIN` | Selected signed minimum | `CATALYST_NINT_MAX` | Selected signed maximum | — |
| `CATALYST_NUINT_MIN` | 0 | `CATALYST_NUINT_MAX` | Selected unsigned maximum | — |

Signed minima and maxima are exact for every supported width. C90 uses the limits of the verified native type; C99+ uses exact-width types. Native-width limits alias the selected Catalyst type’s limits. No floating-point limit macros are provided by CATALYST.

### Boolean constants

| C Constant | C++ Constant | Value | Description |
| --- | --- | --- | --- |
| `CATALYST_FALSE` | `FALSE` | `0` | False. |
| `CATALYST_TRUE` | `TRUE` | `1` | True. |

### Text encoding constants

| C Constant | C++ Constant | Value | Description |
| --- | --- | --- | --- |
| `CATALYST_TEXT_ENCODING_UNKNOWN` | `TEXT_ENCODING_UNKNOWN` | `0x00` | Unknown or unspecified encoding. |
| `CATALYST_TEXT_ENCODING_ASCII` | `TEXT_ENCODING_ASCII` | `0x01` | ASCII. |
| `CATALYST_TEXT_ENCODING_CP1252` | `TEXT_ENCODING_CP1252` | `0x02` | Windows-1252. |
| `CATALYST_TEXT_ENCODING_UTF8` | `TEXT_ENCODING_UTF8` | `0x03` | UTF-8. |
| `CATALYST_TEXT_ENCODING_UTF16LE` | `TEXT_ENCODING_UTF16LE` | `0x04` | UTF-16 little-endian. |

### Status code constants

The following values are defined by FDEFSPEC and exposed by CATALYST. All unlisted status values are reserved and their meanings are undefined. An em dash in the status-defined detail column does not prohibit an implementation from defining detail at the context or operation level.

C constants use the prefix `CATALYST_STATUS_CODE_`; corresponding C++ constants use `catalyst::STATUS_CODE_`.

#### Success

| C Constant | Value | Description | Status-defined Detail |
| --- | --- | --- | --- |
| `CATALYST_STATUS_CODE_SUCCESS` | `0x00` | Operation completed successfully. | — |
| `CATALYST_STATUS_CODE_SUCCESS_NOOP` | `0x01` | Operation completed successfully without performing an action. | — |

#### Warning

| C Constant | Value | Description | Status-defined Detail |
| --- | --- | --- | --- |
| `CATALYST_STATUS_CODE_WARNING` | `0x40` | Operation completed, but the result may be unexpected or undesirable. | — |
| `CATALYST_STATUS_CODE_WARNING_PARTIAL` | `0x41` | Operation completed with incomplete or substituted output. | — |
| `CATALYST_STATUS_CODE_WARNING_DEPRECATED` | `0x42` | Operation used deprecated behavior that may no longer work in the future. | — |

#### Error

| C Constant | Value | Description | Status-defined Detail |
| --- | --- | --- | --- |
| `CATALYST_STATUS_CODE_ERROR` | `0x80` | Operation failed due to a recoverable error. | — |
| `CATALYST_STATUS_CODE_ERROR_INVALID_ARGUMENT` | `0x81` | An argument was invalid or out of range. | Zero-based index in the complete function signature, from left to right. |
| `CATALYST_STATUS_CODE_ERROR_INVALID_STATE` | `0x82` | The system is inconsistent, corrupted, or otherwise invalid. | — |
| `CATALYST_STATUS_CODE_ERROR_MALFORMED_INPUT` | `0x83` | Required input was malformed or contained invalid data. | — |
| `CATALYST_STATUS_CODE_ERROR_ACCESS_DENIED` | `0x84` | A required resource denied access. | — |
| `CATALYST_STATUS_CODE_ERROR_NOT_IMPLEMENTED` | `0x85` | The requested feature or behavior is not implemented. | — |
| `CATALYST_STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED` | `0x86` | The target system or configuration does not support the requested feature. | — |
| `CATALYST_STATUS_CODE_ERROR_TIMEOUT` | `0x87` | A required timeout occurred before completion. | — |
| `CATALYST_STATUS_CODE_ERROR_NOT_FOUND` | `0x88` | A required resource does not exist. | — |
| `CATALYST_STATUS_CODE_ERROR_INTERRUPTED` | `0x89` | An external event interrupted the operation. | — |
| `CATALYST_STATUS_CODE_ERROR_DEPENDENCY_FAILURE` | `0x8A` | A required dependency failed. | The dependency’s status code value. |
| `CATALYST_STATUS_CODE_ERROR_BUFFER_OVERFLOW` | `0x90` | Required data exceeds the available buffer or representable extent. | — |
| `CATALYST_STATUS_CODE_ERROR_ALLOCATION_FAILED` | `0x91` | A memory allocation request was unsuccessful. | — |
| `CATALYST_STATUS_CODE_ERROR_IO_ERROR` | `0xA0` | An input/output error occurred. | — |

#### Fatal

| C Constant | Value | Description | Status-defined Detail |
| --- | --- | --- | --- |
| `CATALYST_STATUS_CODE_FATAL` | `0xC0` | Operation failed due to an unrecoverable error. | — |
| `CATALYST_STATUS_CODE_FATAL_INVARIANT_VIOLATION` | `0xC1` | A fundamental correctness requirement was violated, indicating a critical logic error or data corruption. | — |

For `ERROR_DEPENDENCY_FAILURE`, the operation code identifies the reporting operation, which may also identify the failing dependency. The detail byte is the dependency’s status, not a context or operation code.

### Status level mask

```c
#define CATALYST_STATUS_CODE_LEVEL_MASK ((CATALYST_STATUS_CODE) 0xC0)
```

Selects the two most significant bits of a status code. Every byte belongs to exactly one status level, even if the particular code is reserved.

| Level | Inclusive Range | Masked Value |
| --- | --- | --- |
| Success | `0x00`–`0x3F` | `0x00` |
| Warning | `0x40`–`0x7F` | `0x40` |
| Error | `0x80`–`0xBF` | `0x80` |
| Fatal | `0xC0`–`0xFF` | `0xC0` |

**C++ equivalent:** `catalyst::STATUS_CODE_LEVEL_MASK`.

### Result code constants

These C++ constants have no corresponding named C constants.

| C++ Constant | Type | Value | Description |
| --- | --- | --- | --- |
| `CONTEXT_CODE_NONE` | `CONTEXT_CODE` | `0x00` | No context supplied. |
| `OPERATION_CODE_NONE` | `OPERATION_CODE` | `0x00` | Default operation value; consult the reporting method for any defined meaning. |
| `DETAIL_CODE_NONE` | `DETAIL_CODE` | `0x00` | Default detail value; zero may have a defined meaning for a particular result. |

## Functions

### cat_system_get_type

Returns the operating system family from the existing target platform definitions. It does not query the host.

```c
CATALYST_SYSTEM cat_system_get_type(void);
```

**Returns:** The configured system family, or `CATALYST_SYSTEM_UNSUPPORTED` if not recognized.

### cat_system_get_architecture

Returns the architecture from the compiler target macros. It does not probe the host CPU, so under emulation this describes the binary, not the host architecture.

```c
CATALYST_ARCHITECTURE cat_system_get_architecture(void);
```

**Returns:** The compiled instruction set, or `CATALYST_ARCHITECTURE_UNSUPPORTED` if not recognized.

### cat_system_get_name

Returns the target name from build definitions: Linux, Darwin, or Windows NT. No native system query is performed.

```c
CATALYST_RESULT cat_system_get_name(CATALYST_UTF8W output, CATALYST_NUINT capacity, CATALYST_NUINT* required);
```

**Parameters:**
- `output`: Writable UTF-8 buffer or null for a size query.
- `capacity`: Buffer size in bytes, including the terminator; ignored for a size query.
- `required`: Non-null, writable and nonoverlapping size output. Receives the needed size including the terminator on success or insufficient destination capacity, otherwise zero. An undersized buffer is not written. A native storage cleanup failure after copying may leave a valid value in the buffer.

**Context:** `0x01`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x00010100` | Success | Size query completed. | — |
| `0x00010200` | Success | Copied the terminated value. | — |
| `0x90010300` | Buffer overflow | Destination capacity is too small. | — |
| `0x86010400` | System not supported | Target does not support the query. | — |

### cat_system_get_version

Returns `VERSION_ID` from the Linux OS release file (not the kernel version), the kernel release from Darwin, or the Windows NT version as major.minor.build.

```c
CATALYST_RESULT cat_system_get_version(CATALYST_UTF8W output, CATALYST_NUINT capacity, CATALYST_NUINT* required);
```

**Parameters:**
- `output`: Writable UTF-8 buffer or null for a size query.
- `capacity`: Buffer size in bytes, including the terminator; ignored for a size query.
- `required`: Non-null, writable and nonoverlapping size output. Receives the needed size including the terminator on success or insufficient destination capacity, otherwise zero. An undersized buffer is not written. A native storage cleanup failure after copying may leave a valid value in the buffer.

**Context:** `0x02`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x00020100` | Success | Size query completed. | — |
| `0x00020200` | Success | Copied the terminated value. | — |
| `0x90020300` | Buffer overflow | Destination capacity is too small. | — |
| `0x86020400` | System not supported | Target does not support the query. | — |
| `0x88020600` | Not found | The retrieved value is empty. | — |
| `0x83020ADD` | Malformed input | The retrieved value is not valid UTF-8. | Detail from the dependency. |
| `0x84021000` | Access denied | Open the OS release file (using the fallback only if the first path is absent). | — |
| `0x86021000` | System not supported | Open the OS release file (using the fallback only if the first path is absent). | — |
| `0x88021000` | Not found | Open the OS release file (using the fallback only if the first path is absent). | — |
| `0x89021000` | Interrupted | Open the OS release file (using the fallback only if the first path is absent). | — |
| `0x91021000` | Allocation failed | Open the OS release file (using the fallback only if the first path is absent). | — |
| `0xA0021000` | I/O error | Open the OS release file (using the fallback only if the first path is absent). | — |
| `0x84021100` | Access denied | Read the OS release file. | — |
| `0x86021100` | System not supported | Read the OS release file. | — |
| `0x88021100` | Not found | Read the OS release file. | — |
| `0x89021100` | Interrupted | Read the OS release file. | — |
| `0x91021100` | Allocation failed | Read the OS release file. | — |
| `0xA0021100` | I/O error | Read the OS release file. | — |
| `0x84021200` | Access denied | Close the OS release file. | — |
| `0x86021200` | System not supported | Close the OS release file. | — |
| `0x88021200` | Not found | Close the OS release file. | — |
| `0x89021200` | Interrupted | Close the OS release file. | — |
| `0x91021200` | Allocation failed | Close the OS release file. | — |
| `0xA0021200` | I/O error | Close the OS release file. | — |
| `0x88021300` | Not found | The requested field is absent. | — |
| `0x90021D00` | Buffer overflow | The native file extent cannot grow. | — |
| `0xSS021EDD` | Applicable Core failure | Grow the temporary Core buffer. | Detail from the dependency. |
| `0x83022000` | Malformed input | The release file contains an embedded NUL. | — |
| `0x83022100` | Malformed input | The requested assignment is malformed. | — |
| `0xSS0222DD` | Applicable Core failure | Release temporary file storage. | Detail from the dependency. |
| `0x84021900` | Access denied | Read the running Darwin release. | — |
| `0x86021900` | System not supported | Read the running Darwin release. | — |
| `0x88021900` | Not found | Read the running Darwin release. | — |
| `0x89021900` | Interrupted | Read the running Darwin release. | — |
| `0x91021900` | Allocation failed | Read the running Darwin release. | — |
| `0xA0021900` | I/O error | Read the running Darwin release. | — |
| `0x86025000` | System not supported | Resolve or call the running Windows NT version provider. | — |
| `0xA0025000` | I/O error | Resolve or call the running Windows NT version provider. | — |
| `0xC1027700` | Fatal invariant violation | Format a numeric Windows version component. | — |

### cat_system_get_distribution

Returns `NAME` from the Linux OS release file, the fixed macOS label on Darwin, or the Windows product name from the registry.

```c
CATALYST_RESULT cat_system_get_distribution(CATALYST_UTF8W output, CATALYST_NUINT capacity, CATALYST_NUINT* required);
```

**Parameters:**
- `output`: Writable UTF-8 buffer or null for a size query.
- `capacity`: Buffer size in bytes, including the terminator; ignored for a size query.
- `required`: Non-null, writable and nonoverlapping size output. Receives the needed size including the terminator on success or insufficient destination capacity, otherwise zero. An undersized buffer is not written. A native storage cleanup failure after copying may leave a valid value in the buffer.

**Context:** `0x03`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x00030100` | Success | Size query completed. | — |
| `0x00030200` | Success | Copied the terminated value. | — |
| `0x90030300` | Buffer overflow | Destination capacity is too small. | — |
| `0x86030400` | System not supported | Target does not support the query. | — |
| `0x88030600` | Not found | The retrieved value is empty. | — |
| `0x83030ADD` | Malformed input | The retrieved value is not valid UTF-8. | Detail from the dependency. |
| `0x84031000` | Access denied | Open the OS release file (using the fallback only if the first path is absent). | — |
| `0x86031000` | System not supported | Open the OS release file (using the fallback only if the first path is absent). | — |
| `0x88031000` | Not found | Open the OS release file (using the fallback only if the first path is absent). | — |
| `0x89031000` | Interrupted | Open the OS release file (using the fallback only if the first path is absent). | — |
| `0x91031000` | Allocation failed | Open the OS release file (using the fallback only if the first path is absent). | — |
| `0xA0031000` | I/O error | Open the OS release file (using the fallback only if the first path is absent). | — |
| `0x84031100` | Access denied | Read the OS release file. | — |
| `0x86031100` | System not supported | Read the OS release file. | — |
| `0x88031100` | Not found | Read the OS release file. | — |
| `0x89031100` | Interrupted | Read the OS release file. | — |
| `0x91031100` | Allocation failed | Read the OS release file. | — |
| `0xA0031100` | I/O error | Read the OS release file. | — |
| `0x84031200` | Access denied | Close the OS release file. | — |
| `0x86031200` | System not supported | Close the OS release file. | — |
| `0x88031200` | Not found | Close the OS release file. | — |
| `0x89031200` | Interrupted | Close the OS release file. | — |
| `0x91031200` | Allocation failed | Close the OS release file. | — |
| `0xA0031200` | I/O error | Close the OS release file. | — |
| `0x88031300` | Not found | The requested field is absent. | — |
| `0x90031D00` | Buffer overflow | The native file extent cannot grow. | — |
| `0xSS031EDD` | Applicable Core failure | Grow the temporary Core buffer. | Detail from the dependency. |
| `0x83032000` | Malformed input | The release file contains an embedded NUL. | — |
| `0x83032100` | Malformed input | The requested assignment is malformed. | — |
| `0xSS0322DD` | Applicable Core failure | Release temporary file storage. | Detail from the dependency. |
| `0x88034600` | Not found | The registry product name is empty. | — |
| `0x830348DD` | Malformed input | Decode the UTF-16 product name. | Detail from the dependency. |
| `0xC1034A00` | Fatal invariant violation | A validated scalar could not be encoded. | — |
| `0x90034B00` | Buffer overflow | The UTF-8 extent is unrepresentable. | — |
| `0x83035100` | Malformed input | Open the Windows product registry key. | — |
| `0x84035100` | Access denied | Open the Windows product registry key. | — |
| `0x86035100` | System not supported | Open the Windows product registry key. | — |
| `0x88035100` | Not found | Open the Windows product registry key. | — |
| `0x89035100` | Interrupted | Open the Windows product registry key. | — |
| `0x91035100` | Allocation failed | Open the Windows product registry key. | — |
| `0xA0035100` | I/O error | Open the Windows product registry key. | — |
| `0x83035200` | Malformed input | Query the product value size. | — |
| `0x84035200` | Access denied | Query the product value size. | — |
| `0x86035200` | System not supported | Query the product value size. | — |
| `0x88035200` | Not found | Query the product value size. | — |
| `0x89035200` | Interrupted | Query the product value size. | — |
| `0x91035200` | Allocation failed | Query the product value size. | — |
| `0xA0035200` | I/O error | Query the product value size. | — |
| `0x83035300` | Malformed input | The registry value does not have a valid text type or extent. | — |
| `0x90035400` | Buffer overflow | The native registry buffer size cannot be represented. | — |
| `0xSS0355DD` | Applicable Core failure | Allocate temporary registry storage. | Detail from the dependency. |
| `0x83035600` | Malformed input | Read the product value or close its key. | — |
| `0x84035600` | Access denied | Read the product value or close its key. | — |
| `0x86035600` | System not supported | Read the product value or close its key. | — |
| `0x88035600` | Not found | Read the product value or close its key. | — |
| `0x89035600` | Interrupted | Read the product value or close its key. | — |
| `0x91035600` | Allocation failed | Read the product value or close its key. | — |
| `0xA0035600` | I/O error | Read the product value or close its key. | — |
| `0x83035700` | Malformed input | The result type or size changed during the registry read. | — |
| `0x83035F00` | Malformed input | The product value contains an embedded NUL. | — |
| `0xSS0360DD` | Applicable Core failure | Release temporary registry storage. | Detail from the dependency. |


### Status Code Predicates

#### CATALYST_STATUS_CODE_IS_SUCCESS

```c
#define CATALYST_STATUS_CODE_IS_SUCCESS(status) \
    ((((CATALYST_STATUS_CODE) (status)) & CATALYST_STATUS_CODE_LEVEL_MASK) == CATALYST_STATUS_CODE_SUCCESS)
```

Tests whether the given status belongs to the Success level.

**Parameters:**

`status` — Status code to classify.

**Returns:**

A true comparison expression for values 0x00–0x3F, inclusive; otherwise false. This includes reserved values within the range.

**See Also:** [`status_code_is_success`](#status_code_is_success), [Status level mask](#status-level-mask).

#### status_code_is_success

```cpp
inline BOOL status_code_is_success(STATUS_CODE status);
```

Tests whether the given status belongs to the Success level.

**Parameters:**

`status` — Status code to classify.

**Returns:**

`TRUE` for values 0x00–0x3F, inclusive; otherwise `FALSE`.

**See Also:** [`CATALYST_STATUS_CODE_IS_SUCCESS`](#catalyst_status_code_is_success).

#### CATALYST_STATUS_CODE_IS_WARNING

```c
#define CATALYST_STATUS_CODE_IS_WARNING(status) \
    ((((CATALYST_STATUS_CODE) (status)) & CATALYST_STATUS_CODE_LEVEL_MASK) == CATALYST_STATUS_CODE_WARNING)
```

Tests whether the given status belongs to the Warning level.

**Parameters:**

`status` — Status code to classify.

**Returns:**

A true comparison expression for values 0x40–0x7F, inclusive; otherwise false. This includes reserved values within the range.

**See Also:** [`status_code_is_warning`](#status_code_is_warning), [Status level mask](#status-level-mask).

#### status_code_is_warning

```cpp
inline BOOL status_code_is_warning(STATUS_CODE status);
```

Tests whether the given status belongs to the Warning level.

**Parameters:**

`status` — Status code to classify.

**Returns:**

`TRUE` for values 0x40–0x7F, inclusive; otherwise `FALSE`.

**See Also:** [`CATALYST_STATUS_CODE_IS_WARNING`](#catalyst_status_code_is_warning).

#### CATALYST_STATUS_CODE_IS_ERROR

```c
#define CATALYST_STATUS_CODE_IS_ERROR(status) \
    ((((CATALYST_STATUS_CODE) (status)) & CATALYST_STATUS_CODE_LEVEL_MASK) == CATALYST_STATUS_CODE_ERROR)
```

Tests whether the given status belongs to the Error level.

**Parameters:**

`status` — Status code to classify.

**Returns:**

A true comparison expression for values 0x80–0xBF, inclusive; otherwise false. This includes reserved values within the range.

**See Also:** [`status_code_is_error`](#status_code_is_error), [Status level mask](#status-level-mask).

#### status_code_is_error

```cpp
inline BOOL status_code_is_error(STATUS_CODE status);
```

Tests whether the given status belongs to the Error level.

**Parameters:**

`status` — Status code to classify.

**Returns:**

`TRUE` for values 0x80–0xBF, inclusive; otherwise `FALSE`.

**See Also:** [`CATALYST_STATUS_CODE_IS_ERROR`](#catalyst_status_code_is_error).

#### CATALYST_STATUS_CODE_IS_FATAL

```c
#define CATALYST_STATUS_CODE_IS_FATAL(status) \
    ((((CATALYST_STATUS_CODE) (status)) & CATALYST_STATUS_CODE_LEVEL_MASK) == CATALYST_STATUS_CODE_FATAL)
```

Tests whether the given status belongs to the Fatal level.

**Parameters:**

`status` — Status code to classify.

**Returns:**

A true comparison expression for values 0xC0–0xFF, inclusive; otherwise false. This includes reserved values within the range.

**See Also:** [`status_code_is_fatal`](#status_code_is_fatal), [Status level mask](#status-level-mask).

#### status_code_is_fatal

```cpp
inline BOOL status_code_is_fatal(STATUS_CODE status);
```

Tests whether the given status belongs to the Fatal level.

**Parameters:**

`status` — Status code to classify.

**Returns:**

`TRUE` for values 0xC0–0xFF, inclusive; otherwise `FALSE`.

**See Also:** [`CATALYST_STATUS_CODE_IS_FATAL`](#catalyst_status_code_is_fatal).

## C++ Members

Constructors and assignments do not validate codepoint, code-unit, or result semantics. Guarded Catalyst scalar conversions permit efficient numeric operations without requiring optional representations for byte-based interfaces.

### CODEPOINT members

**Base type:** [`CATALYST_CODEPOINT`](#catalyst_codepoint).

#### CODEPOINT default constructor

```cpp
CODEPOINT();
```

Initializes the numeric value to zero (U+0000).

#### CODEPOINT field constructor

```cpp
CODEPOINT(BYTE byte0, BYTE byte1, BYTE byte2, BYTE byte3);
```

Initializes the numeric value from four bytes in decreasing significance, regardless of storage representation.

**Parameters:**

`byte0` — Most significant byte (bits 31–24).  
`byte1` — Bits 23–16.  
`byte2` — Bits 15–8.  
`byte3` — Least significant byte (bits 7–0).

#### CODEPOINT copy constructor

```cpp
CODEPOINT(const ::CATALYST_CODEPOINT& codepoint);
```

Copies all fields from the C representation.

**Parameters:**

`codepoint` — Value to copy.

#### CODEPOINT copy assignment

```cpp
CODEPOINT& operator=(const ::CATALYST_CODEPOINT& codepoint);
```

Copies all fields from the C representation into this object.

**Parameters:**

`codepoint` — Value to assign.

**Returns:**

A reference to this object.

#### CODEPOINT numeric constructor

```cpp
explicit CODEPOINT(UINT value);
```

Initializes the stored unsigned integer directly.

<span data-heading-badge="CATALYST_SUPPORTS_32BIT" data-heading-badge-background="#b4232c" data-heading-badge-color="#ffffff" title="Requires CATALYST_SUPPORTS_32BIT to be 1"></span>

**Parameters:**

`value` — Numeric representation to initialize from.

#### CODEPOINT numeric assignment

```cpp
CODEPOINT& operator=(UINT value);
```

Assigns the stored unsigned integer directly.

<span data-heading-badge="CATALYST_SUPPORTS_32BIT" data-heading-badge-background="#b4232c" data-heading-badge-color="#ffffff" title="Requires CATALYST_SUPPORTS_32BIT to be 1"></span>

**Parameters:**

`value` — Numeric representation to assign.

**Returns:**

A reference to this object.

#### CODEPOINT numeric conversion

```cpp
operator UINT() const;
```

Returns the stored unsigned integer directly.

<span data-heading-badge="CATALYST_SUPPORTS_32BIT" data-heading-badge-background="#b4232c" data-heading-badge-color="#ffffff" title="Requires CATALYST_SUPPORTS_32BIT to be 1"></span>

**Returns:**

The stored numeric codepoint value.

### UTF16LE_CODE_UNIT members

**C type:** [`CATALYST_UTF16LE_CODE_UNIT`](#catalyst_utf16le_code_unit).

#### UTF16LE_CODE_UNIT default constructor

```cpp
UTF16LE_CODE_UNIT();
```

Initializes the code-unit value to zero.

#### UTF16LE_CODE_UNIT field constructor

```cpp
UTF16LE_CODE_UNIT(BYTE msb, BYTE lsb);
```

Initializes the code-unit value from its high and low bytes, in that argument order. Native storage uses their combined numeric value; fallback storage uses low byte, then high byte.

**Parameters:**

`msb` — Most significant byte of the code unit.  
`lsb` — Least significant byte of the code unit.

#### UTF16LE_CODE_UNIT copy constructor

```cpp
UTF16LE_CODE_UNIT(const ::CATALYST_UTF16LE_CODE_UNIT& codeunit);
```

Copies all fields using the implicitly defined copy constructor.

**Parameters:**

`codeunit` — Value to copy.

#### UTF16LE_CODE_UNIT copy assignment

```cpp
UTF16LE_CODE_UNIT& operator=(const ::CATALYST_UTF16LE_CODE_UNIT& codeunit);
```

Copies all fields into this object using the implicitly defined copy assignment operator.

**Parameters:**

`codeunit` — Value to assign.

**Returns:**

A reference to this object.

#### UTF16LE_CODE_UNIT numeric constructor

```cpp
explicit UTF16LE_CODE_UNIT(USHORT value);
```

Initializes the native code-unit value from the unsigned integer.

<span data-heading-badge="CATALYST_SUPPORTS_16BIT" data-heading-badge-background="#b4232c" data-heading-badge-color="#ffffff" title="Requires CATALYST_SUPPORTS_16BIT to be 1"></span>

**Parameters:**

`value` — Numeric representation to initialize from.

#### UTF16LE_CODE_UNIT numeric assignment

```cpp
UTF16LE_CODE_UNIT& operator=(USHORT value);
```

Assigns the native code-unit value from the unsigned integer.

<span data-heading-badge="CATALYST_SUPPORTS_16BIT" data-heading-badge-background="#b4232c" data-heading-badge-color="#ffffff" title="Requires CATALYST_SUPPORTS_16BIT to be 1"></span>

**Parameters:**

`value` — Numeric representation to assign.

**Returns:**

A reference to this object.

#### UTF16LE_CODE_UNIT numeric conversion

```cpp
operator USHORT() const;
```

Returns the native code-unit value.

<span data-heading-badge="CATALYST_SUPPORTS_16BIT" data-heading-badge-background="#b4232c" data-heading-badge-color="#ffffff" title="Requires CATALYST_SUPPORTS_16BIT to be 1"></span>

**Returns:**

The stored unsigned code-unit value.

### RESULT members

**Base type:** [`CATALYST_RESULT`](#catalyst_result).

#### RESULT default constructor

```cpp
RESULT();
```

Initializes the default value. `status` is `STATUS_CODE_SUCCESS`; the other three fields are zero.

#### RESULT field constructor

```cpp
RESULT(STATUS_CODE status, CONTEXT_CODE context, OPERATION_CODE operation, DETAIL_CODE detail);
```

Initializes each field with its corresponding argument.

**Parameters:**

`status` — Status code.  
`context` — Context code.  
`operation` — Operation code.  
`detail` — Detail code.

#### RESULT copy constructor

```cpp
RESULT(const ::CATALYST_RESULT& result);
```

Copies all fields from the C representation.

**Parameters:**

`result` — Value to copy.

#### RESULT copy assignment

```cpp
RESULT& operator=(const ::CATALYST_RESULT& result);
```

Copies all fields from the C representation into this object.

**Parameters:**

`result` — Value to assign.

**Returns:**

A reference to this object.

#### RESULT numeric constructor

```cpp
explicit RESULT(UINT value);
```

Initializes the fields from the unsigned integer. The integer is interpreted in `0xSSCCOODD` significance order, independent of host byte order.

<span data-heading-badge="CATALYST_SUPPORTS_32BIT" data-heading-badge-background="#b4232c" data-heading-badge-color="#ffffff" title="Requires CATALYST_SUPPORTS_32BIT to be 1"></span>

**Parameters:**

`value` — Numeric representation to initialize from.

#### RESULT numeric assignment

```cpp
RESULT& operator=(UINT value);
```

Assigns the native code-unit value from the unsigned integer.

<span data-heading-badge="CATALYST_SUPPORTS_32BIT" data-heading-badge-background="#b4232c" data-heading-badge-color="#ffffff" title="Requires CATALYST_SUPPORTS_32BIT to be 1"></span>

**Parameters:**

`value` — Numeric representation to assign.

**Returns:**

A reference to this object.

#### RESULT numeric conversion

```cpp
operator UINT() const;
```

Converts the stored fields to `UINT` in logical significance order, independently of host byte order. The returned value may be used directly in scalar comparisons and bitwise operations.

<span data-heading-badge="CATALYST_SUPPORTS_32BIT" data-heading-badge-background="#b4232c" data-heading-badge-color="#ffffff" title="Requires CATALYST_SUPPORTS_32BIT to be 1"></span>

**Returns:**

The integer in `0xSSCCOODD` significance order.

## Target Configuration

The public C header includes `cmakecfg.h`, generated by build-cmake. The configured C standard selects the numeric header; the same selection applies in C++. Target probes establish native type sizes and IEC 559 support without executing target code.

### Configuration definitions

| Definition | Meaning |
| --- | --- |
| `TARGET_STDC_VERSION` | Selects `catalyst.c99.h` if defined and at least `199901L`; otherwise selects `catalyst.c90.h`. |
| `TARGET_SIZEOF_VOID_P` | Required pointer size in bytes: 1, 2, 4, or 8. |
| `TARGET_SIZEOF_SHORT`, `TARGET_SIZEOF_INT`, `TARGET_SIZEOF_LONG` | Native integer storage sizes in bytes, or 0 if unavailable. |
| `TARGET_SIZEOF_FLOAT`, `TARGET_SIZEOF_DOUBLE` | Native floating-point storage sizes in bytes, or 0 if unavailable. |
| `TARGET_IEC559_SINGLE`, `TARGET_IEC559_DOUBLE` | 1 if the matching toolchain establishes IEC 559 format support, otherwise 0. |
| `CATALYST_CONSTEXPR` | Defined only in C++; expands to `constexpr` for C++11 or later, otherwise empty. |

### Availability definitions

| Macro | Meaning when 1 |
| --- | --- |
| `CATALYST_SUPPORTS_16BIT` | Sixteen-bit signed and unsigned integer types are available. |
| `CATALYST_SUPPORTS_32BIT` | Thirty-two-bit signed and unsigned integer types are available. |
| `CATALYST_SUPPORTS_64BIT` | Sixty-four-bit signed and unsigned integer types are available. |
| `CATALYST_SUPPORTS_SINGLE` | The required single-precision floating-point format is available. |
| `CATALYST_SUPPORTS_DOUBLE` | The required double-precision floating-point format is available. |

Each availability definition is 0 when its corresponding representation is unavailable. Byte types are required rather than optional.

### Numeric headers

| Header | Description |
| --- | --- |
| `catalyst.c90.h` | Requires eight-bit bytes and exact signed ranges. Tests the configured size and limits of `short`, `int`, and `long` for each optional width (16, 32, 64). |
| `catalyst.c99.h` | Uses `<stdint.h>` exact-width types when the corresponding range macros are available. Requires the eight-bit pair. |

These headers are selected through `catalyst.h`; they are not separate modules. Compile-time checks enforce pointer width and the specified sizes and layouts of Codepoint, UTF-16LE code units, and Result. Implementation-check typedefs are not application data types. Floating-point support is optional and unavailable if the build cannot establish the required format.

## See Also

- [CATTELIB text encoding operations](../cattelib/index.md)
- [CATMMLIB memory operations](../catmmlib/index.md)
- [C header source](https://github.com/catalystui/lib-core-c/blob/main/include/catalyst.h)
- [C++ header source](https://github.com/catalystui/lib-core-c/blob/main/include/catalyst.hpp)
- [C90 numeric header](https://github.com/catalystui/lib-core-c/blob/main/include/catalyst.c90.h)
- [C99 numeric header](https://github.com/catalystui/lib-core-c/blob/main/include/catalyst.c99.h)
