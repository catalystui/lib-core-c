# CATSILIB

Catalyst System Identification Library. Reports the compiled target and the running system's product name, version, release label, and edition.

**C Header:** `catsilib.h`\
**C++ Header:** `catsilib.hpp`\
**Namespace:** `catalyst`\
**Library:** `catsi`\
**Dependencies:** CATALYST, CATTELIB, and CATMMLIB. Windows also uses CATCVLIB and Advapi32, with Kernel32 supplied by normal Windows linkage.

## Usage Notes

Link `Catalyst::catsi_static` or `Catalyst::catsi_shared`. The system type and architecture describe the compiled target. The text queries follow the platform rules documented below.

## Summary

| C API | C++ equivalent | Description |
| --- | --- | --- |
| [`CATSILIB_SYSTEM`](#catsilib_system) | `SYSTEM` | Target operating system family. |
| [`CATSILIB_ARCHITECTURE`](#catsilib_architecture) | `ARCHITECTURE` | Target instruction-set architecture. |
| [`catsi_system_get_type`](#catsi_system_get_type) | `system_get_type` | Target system family. |
| [`catsi_system_get_architecture`](#catsi_system_get_architecture) | `system_get_architecture` | Target instruction-set architecture. |
| [`catsi_system_get_name`](#catsi_system_get_name) | `system_get_name` | System product name. |
| [`catsi_system_get_version`](#catsi_system_get_version) | `system_get_version` | Running version (distribution version on Linux). |
| [`catsi_system_get_release`](#catsi_system_get_release) | `system_get_release` | Running system release label. |
| [`catsi_system_get_edition`](#catsi_system_get_edition) | `system_get_edition` | Installed edition or flavor. |

## Types and Constants

### CATSILIB_SYSTEM

Identifies the compiled target's operating system family with a byte value.

```c
typedef CATALYST_BYTE CATSILIB_SYSTEM;
enum {
    CATSILIB_SYSTEM_UNKNOWN     = 0x00,
    CATSILIB_SYSTEM_DOS         = 0x01,
    CATSILIB_SYSTEM_WINDOWS     = 0x02,
    CATSILIB_SYSTEM_DARWIN      = 0x03,
    CATSILIB_SYSTEM_LINUX       = 0x04,
    CATSILIB_SYSTEM_UNSUPPORTED = 0xFF
};
```

**C++ equivalent:** `catalyst::SYSTEM` and the corresponding `SYSTEM_*` constants.

### CATSILIB_ARCHITECTURE

Identifies the compiled target's instruction-set architecture with a byte value. `I86` identifies 16-bit x86, `X86` identifies 32-bit x86, and `X64` identifies 64-bit x86. `ARM` and `ARM64` identify 32- and 64-bit Arm targets.

```c
typedef CATALYST_BYTE CATSILIB_ARCHITECTURE;
enum {
    CATSILIB_ARCHITECTURE_UNKNOWN     = 0x00,
    CATSILIB_ARCHITECTURE_I86         = 0x01,
    CATSILIB_ARCHITECTURE_X86         = 0x02,
    CATSILIB_ARCHITECTURE_X64         = 0x03,
    CATSILIB_ARCHITECTURE_ARM         = 0x04,
    CATSILIB_ARCHITECTURE_ARM64       = 0x05,
    CATSILIB_ARCHITECTURE_UNSUPPORTED = 0xFF
};
```

**C++ equivalent:** `catalyst::ARCHITECTURE` and the corresponding `ARCHITECTURE_*` constants.

## Functions

### catsi_system_get_type

Returns the operating system family from the existing target platform definitions. It does not query the host.

```c
CATSILIB_SYSTEM catsi_system_get_type(void);
```

**Returns:** The configured system family, or `CATSILIB_SYSTEM_UNSUPPORTED` if not recognized.

**C++ equivalent:** `catalyst::system_get_type`.

### catsi_system_get_architecture

Returns the architecture from the compiler target macros. It does not probe the host CPU, so under emulation this describes the binary, not the host architecture.

```c
CATSILIB_ARCHITECTURE catsi_system_get_architecture(void);
```

**Returns:** The compiled instruction set, or `CATSILIB_ARCHITECTURE_UNSUPPORTED` if not recognized.

**C++ equivalent:** `catalyst::system_get_architecture`.

### catsi_system_get_name

Returns `NAME` from Linux `os-release`, `macOS` on Darwin, or the Windows product generation, such as `Windows 11`. Windows corrects a stale Windows 10 product name on Windows 11. It reads the registry product name and separates recognized generations from their editions. A nonempty Windows product name without a recognized generation is returned as stored.

```c
CATALYST_RESULT catsi_system_get_name(CATALYST_UTF8W output, CATALYST_NUINT capacity, CATALYST_NUINT* required);
```

**Parameters:**

`output` — Writable UTF-8 buffer or null for a size query.\
`capacity` — Buffer size in bytes, including the terminator; ignored for a size query.\
`required` — Non-null, writable and nonoverlapping size output. Receives the needed size including the terminator on success or insufficient destination capacity, otherwise zero. An undersized buffer is not written. A temporary storage cleanup failure after copying may leave a valid value in the buffer.

**Context:** `0x01`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x00010100` | Success | Size query completed. | — |
| `0x00010200` | Success | Copied the terminated value. | — |
| `0x90010300` | Buffer overflow | Destination capacity is too small. | — |
| `0x86010400` | System not supported | Target does not support the query. | — |
| `0x88010600` | Not found | The retrieved value is empty. | — |
| `0x83010A00` | Malformed input | Decode the retrieved UTF-8 value. | — |
| `0x83010A01` | Malformed input | Decode a truncated UTF-8 sequence. | NUL at continuation index 1. |
| `0x83010A02` | Malformed input | Decode a truncated UTF-8 sequence. | NUL at continuation index 2. |
| `0x83010A03` | Malformed input | Decode a truncated UTF-8 sequence. | NUL at continuation index 3. |
| `0x84011000` | Access denied | Open the primary OS release file. | — |
| `0x86011000` | System not supported | Open the primary OS release file. | — |
| `0x89011000` | Interrupted | Open the primary OS release file. | — |
| `0x91011000` | Allocation failed | Open the primary OS release file. | — |
| `0xA0011000` | I/O error | Open the primary OS release file. | — |
| `0x84011400` | Access denied | Open the fallback OS release file. | — |
| `0x86011400` | System not supported | Open the fallback OS release file. | — |
| `0x89011400` | Interrupted | Open the fallback OS release file. | — |
| `0x91011400` | Allocation failed | Open the fallback OS release file. | — |
| `0x88011400` | Not found | Open the fallback OS release file. | — |
| `0xA0011400` | I/O error | Open the fallback OS release file. | — |
| `0x84011100` | Access denied | Read the OS release file. | — |
| `0x86011100` | System not supported | Read the OS release file. | — |
| `0x88011100` | Not found | Read the OS release file. | — |
| `0x89011100` | Interrupted | Read the OS release file. | — |
| `0x91011100` | Allocation failed | Read the OS release file. | — |
| `0xA0011100` | I/O error | Read the OS release file. | — |
| `0x84011200` | Access denied | Close the OS release file. | — |
| `0x86011200` | System not supported | Close the OS release file. | — |
| `0x88011200` | Not found | Close the OS release file. | — |
| `0x89011200` | Interrupted | Close the OS release file. | — |
| `0x91011200` | Allocation failed | Close the OS release file. | — |
| `0xA0011200` | I/O error | Close the OS release file. | — |
| `0x88011300` | Not found | The requested field is absent. | — |
| `0x90011D00` | Buffer overflow | The native file extent cannot grow. | — |
| `0x82011E00` | Invalid state | Grow the temporary Core buffer. | — |
| `0x90011E00` | Buffer overflow | Grow the temporary Core buffer. | — |
| `0x91011E00` | Allocation failed | Grow the temporary Core buffer. | — |
| `0x83012000` | Malformed input | The release file contains an embedded NUL. | — |
| `0x83012100` | Malformed input | The requested assignment is malformed. | — |
| `0x82012200` | Invalid state | Release temporary file storage. | — |
| `0x88014600` | Not found | The registry product name is empty. | — |
| `0x83014800` | Malformed input | Decode the UTF-16 product name. | — |
| `0xC1014A00` | Fatal invariant violation | A validated scalar could not be encoded. | — |
| `0x90014B00` | Buffer overflow | The UTF-8 extent is unrepresentable. | — |
| `0x83015100` | Malformed input | Open the Windows product registry key. | — |
| `0x84015100` | Access denied | Open the Windows product registry key. | — |
| `0x86015100` | System not supported | Open the Windows product registry key. | — |
| `0x88015100` | Not found | Open the Windows product registry key. | — |
| `0x89015100` | Interrupted | Open the Windows product registry key. | — |
| `0x91015100` | Allocation failed | Open the Windows product registry key. | — |
| `0xA0015100` | I/O error | Open the Windows product registry key. | — |
| `0x83015200` | Malformed input | Query the product value size. | — |
| `0x84015200` | Access denied | Query the product value size. | — |
| `0x86015200` | System not supported | Query the product value size. | — |
| `0x88015200` | Not found | Query the product value size. | — |
| `0x89015200` | Interrupted | Query the product value size. | — |
| `0x91015200` | Allocation failed | Query the product value size. | — |
| `0xA0015200` | I/O error | Query the product value size. | — |
| `0x83015300` | Malformed input | The registry value does not have a valid text type or extent. | — |
| `0x90015400` | Buffer overflow | The native registry buffer size cannot be represented. | — |
| `0x90015500` | Buffer overflow | Allocate temporary registry storage. | — |
| `0x91015500` | Allocation failed | Allocate temporary registry storage. | — |
| `0x83015600` | Malformed input | Read the product value. | — |
| `0x84015600` | Access denied | Read the product value. | — |
| `0x86015600` | System not supported | Read the product value. | — |
| `0x88015600` | Not found | Read the product value. | — |
| `0x89015600` | Interrupted | Read the product value. | — |
| `0x91015600` | Allocation failed | Read the product value. | — |
| `0xA0015600` | I/O error | Read the product value. | — |
| `0x83015700` | Malformed input | The result type or size changed during the registry read. | — |
| `0x83015800` | Malformed input | Close the product registry key. | — |
| `0x84015800` | Access denied | Close the product registry key. | — |
| `0x86015800` | System not supported | Close the product registry key. | — |
| `0x88015800` | Not found | Close the product registry key. | — |
| `0x89015800` | Interrupted | Close the product registry key. | — |
| `0x91015800` | Allocation failed | Close the product registry key. | — |
| `0xA0015800` | I/O error | Close the product registry key. | — |
| `0x86015000` | System not supported | Locate the loaded Windows NT library. | — |
| `0x86015900` | System not supported | Resolve the Windows NT version provider. | — |
| `0xA0015A00` | I/O error | Query the running Windows NT version. | — |
| `0x83015F00` | Malformed input | The product value contains an embedded NUL. | — |
| `0x82016000` | Invalid state | Release temporary registry storage. | — |

**C++ equivalent:** `catalyst::system_get_name`.

### catsi_system_get_version

Returns `VERSION_ID` from the Linux OS release file (not the kernel version), the kernel release from Darwin, or the Windows NT version as major.minor.build.

```c
CATALYST_RESULT catsi_system_get_version(CATALYST_UTF8W output, CATALYST_NUINT capacity, CATALYST_NUINT* required);
```

**Parameters:**

`output` — Writable UTF-8 buffer or null for a size query.\
`capacity` — Buffer size in bytes, including the terminator; ignored for a size query.\
`required` — Non-null, writable and nonoverlapping size output. Receives the needed size including the terminator on success or insufficient destination capacity, otherwise zero. An undersized buffer is not written. A Linux temporary storage cleanup failure after copying may leave a valid value in the buffer.

**Context:** `0x02`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x00020100` | Success | Size query completed. | — |
| `0x00020200` | Success | Copied the terminated value. | — |
| `0x90020300` | Buffer overflow | Destination capacity is too small. | — |
| `0x86020400` | System not supported | Target does not support the query. | — |
| `0x88020600` | Not found | The retrieved value is empty. | — |
| `0x83020A00` | Malformed input | Decode the retrieved UTF-8 value. | — |
| `0x83020A01` | Malformed input | Decode a truncated UTF-8 sequence. | NUL at continuation index 1. |
| `0x83020A02` | Malformed input | Decode a truncated UTF-8 sequence. | NUL at continuation index 2. |
| `0x83020A03` | Malformed input | Decode a truncated UTF-8 sequence. | NUL at continuation index 3. |
| `0x84021000` | Access denied | Open the primary OS release file. | — |
| `0x86021000` | System not supported | Open the primary OS release file. | — |
| `0x89021000` | Interrupted | Open the primary OS release file. | — |
| `0x91021000` | Allocation failed | Open the primary OS release file. | — |
| `0xA0021000` | I/O error | Open the primary OS release file. | — |
| `0x84021400` | Access denied | Open the fallback OS release file. | — |
| `0x86021400` | System not supported | Open the fallback OS release file. | — |
| `0x89021400` | Interrupted | Open the fallback OS release file. | — |
| `0x91021400` | Allocation failed | Open the fallback OS release file. | — |
| `0x88021400` | Not found | Open the fallback OS release file. | — |
| `0xA0021400` | I/O error | Open the fallback OS release file. | — |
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
| `0x82021E00` | Invalid state | Grow the temporary Core buffer. | — |
| `0x90021E00` | Buffer overflow | Grow the temporary Core buffer. | — |
| `0x91021E00` | Allocation failed | Grow the temporary Core buffer. | — |
| `0x83022000` | Malformed input | The release file contains an embedded NUL. | — |
| `0x83022100` | Malformed input | The requested assignment is malformed. | — |
| `0x82022200` | Invalid state | Release temporary file storage. | — |
| `0x84021900` | Access denied | Read the running Darwin release. | — |
| `0x86021900` | System not supported | Read the running Darwin release. | — |
| `0x88021900` | Not found | Read the running Darwin release. | — |
| `0x89021900` | Interrupted | Read the running Darwin release. | — |
| `0x91021900` | Allocation failed | Read the running Darwin release. | — |
| `0xA0021900` | I/O error | Read the running Darwin release. | — |
| `0x86025000` | System not supported | Locate the loaded Windows NT library. | — |
| `0x86025900` | System not supported | Resolve the Windows NT version provider. | — |
| `0xA0025A00` | I/O error | Query the running Windows NT version. | — |
| `0xC1027700` | Fatal invariant violation | Format a numeric Windows version component. | — |

**C++ equivalent:** `catalyst::system_get_version`.

### catsi_system_get_release

Returns the release label supplied by the operating system or associated with the running macOS release.

- **Linux:** Reads `VERSION_CODENAME` from `os-release` and returns it as supplied, for example `noble`.
- **macOS:** Looks up the named release associated with the running Darwin kernel, for example `Golden Gate` for Darwin 27.
- **Windows:** Reads `DisplayVersion` from the registry, for example `24H2`. If that value is absent, it reads the legacy `ReleaseId`.

An absent release label or an unmapped Darwin release reports `NOT_FOUND`. An explicitly empty Linux or Windows release label returns `SUCCESS_EMPTY`.

For the named macOS releases, see [Find out which macOS your Mac is using](https://support.apple.com/en-us/109033).

```c
CATALYST_RESULT catsi_system_get_release(CATALYST_UTF8W output, CATALYST_NUINT capacity, CATALYST_NUINT* required);
```

**Parameters:**

`output` — Writable UTF-8 buffer or null for a size query.\
`capacity` — Buffer size in bytes, including the terminator; ignored for a size query.\
`required` — Non-null, writable and nonoverlapping size output. Receives the needed size including the terminator on success or insufficient destination capacity, otherwise zero. An intentionally empty value requires one byte for the NUL terminator. An undersized buffer is not written. A native storage cleanup failure after copying may leave a valid value in the buffer.

**Context:** `0x03`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x00030100` | Success | Size query completed. | — |
| `0x00030200` | Success | Copied the terminated value. | — |
| `0x02030100` | Success empty | Size query completed for an empty value. | — |
| `0x02030200` | Success empty | Wrote the NUL terminator for an empty value. | — |
| `0x90030300` | Buffer overflow | Destination capacity is too small. | — |
| `0x86030400` | System not supported | Target does not support the query. | — |
| `0x83030A00` | Malformed input | Decode the retrieved UTF-8 value. | — |
| `0x83030A01` | Malformed input | Decode a truncated UTF-8 sequence. | NUL at continuation index 1. |
| `0x83030A02` | Malformed input | Decode a truncated UTF-8 sequence. | NUL at continuation index 2. |
| `0x83030A03` | Malformed input | Decode a truncated UTF-8 sequence. | NUL at continuation index 3. |
| `0x84031000` | Access denied | Open the primary OS release file. | — |
| `0x86031000` | System not supported | Open the primary OS release file. | — |
| `0x89031000` | Interrupted | Open the primary OS release file. | — |
| `0x91031000` | Allocation failed | Open the primary OS release file. | — |
| `0xA0031000` | I/O error | Open the primary OS release file. | — |
| `0x84031400` | Access denied | Open the fallback OS release file. | — |
| `0x86031400` | System not supported | Open the fallback OS release file. | — |
| `0x89031400` | Interrupted | Open the fallback OS release file. | — |
| `0x91031400` | Allocation failed | Open the fallback OS release file. | — |
| `0x88031400` | Not found | Open the fallback OS release file. | — |
| `0xA0031400` | I/O error | Open the fallback OS release file. | — |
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
| `0x84031900` | Access denied | Read the running Darwin release. | — |
| `0x86031900` | System not supported | Read the running Darwin release. | — |
| `0x88031900` | Not found | Read the running Darwin release. | — |
| `0x89031900` | Interrupted | Read the running Darwin release. | — |
| `0x91031900` | Allocation failed | Read the running Darwin release. | — |
| `0xA0031900` | I/O error | Read the running Darwin release. | — |
| `0x88031A00` | Not found | The Darwin kernel release has no known macOS release name. | — |
| `0x90031D00` | Buffer overflow | The native file extent cannot grow. | — |
| `0x82031E00` | Invalid state | Grow the temporary Core buffer. | — |
| `0x90031E00` | Buffer overflow | Grow the temporary Core buffer. | — |
| `0x91031E00` | Allocation failed | Grow the temporary Core buffer. | — |
| `0x83032000` | Malformed input | The release file contains an embedded NUL. | — |
| `0x83032100` | Malformed input | The requested assignment is malformed. | — |
| `0x82032200` | Invalid state | Release temporary file storage. | — |
| `0x83034800` | Malformed input | Decode the UTF-16 release label. | — |
| `0xC1034A00` | Fatal invariant violation | A validated scalar could not be encoded. | — |
| `0x90034B00` | Buffer overflow | The UTF-8 extent is unrepresentable. | — |
| `0x83035100` | Malformed input | Open the Windows version registry key. | — |
| `0x84035100` | Access denied | Open the Windows version registry key. | — |
| `0x86035100` | System not supported | Open the Windows version registry key. | — |
| `0x88035100` | Not found | Open the Windows version registry key. | — |
| `0x89035100` | Interrupted | Open the Windows version registry key. | — |
| `0x91035100` | Allocation failed | Open the Windows version registry key. | — |
| `0xA0035100` | I/O error | Open the Windows version registry key. | — |
| `0x83035200` | Malformed input | Query the display version value size. | — |
| `0x84035200` | Access denied | Query the display version value size. | — |
| `0x86035200` | System not supported | Query the display version value size. | — |
| `0x88035200` | Not found | Query the display version value size. | — |
| `0x89035200` | Interrupted | Query the display version value size. | — |
| `0x91035200` | Allocation failed | Query the display version value size. | — |
| `0xA0035200` | I/O error | Query the display version value size. | — |
| `0x83035300` | Malformed input | The registry value does not have a valid text type or extent. | — |
| `0x90035400` | Buffer overflow | The native registry buffer size cannot be represented. | — |
| `0x90035500` | Buffer overflow | Allocate temporary registry storage. | — |
| `0x91035500` | Allocation failed | Allocate temporary registry storage. | — |
| `0x83035600` | Malformed input | Read the selected release label. | — |
| `0x84035600` | Access denied | Read the selected release label. | — |
| `0x86035600` | System not supported | Read the selected release label. | — |
| `0x88035600` | Not found | Read the selected release label. | — |
| `0x89035600` | Interrupted | Read the selected release label. | — |
| `0x91035600` | Allocation failed | Read the selected release label. | — |
| `0xA0035600` | I/O error | Read the selected release label. | — |
| `0x83035700` | Malformed input | The result type or size changed during the registry read. | — |
| `0x83035800` | Malformed input | Close the Windows version registry key. | — |
| `0x84035800` | Access denied | Close the Windows version registry key. | — |
| `0x86035800` | System not supported | Close the Windows version registry key. | — |
| `0x88035800` | Not found | Close the Windows version registry key. | — |
| `0x89035800` | Interrupted | Close the Windows version registry key. | — |
| `0x91035800` | Allocation failed | Close the Windows version registry key. | — |
| `0xA0035800` | I/O error | Close the Windows version registry key. | — |
| `0x83035F00` | Malformed input | The release label contains an embedded NUL. | — |
| `0x82036000` | Invalid state | Release temporary registry storage. | — |
| `0x83036200` | Malformed input | Query the legacy release value size. | — |
| `0x84036200` | Access denied | Query the legacy release value size. | — |
| `0x86036200` | System not supported | Query the legacy release value size. | — |
| `0x88036200` | Not found | Query the legacy release value size. | — |
| `0x89036200` | Interrupted | Query the legacy release value size. | — |
| `0x91036200` | Allocation failed | Query the legacy release value size. | — |
| `0xA0036200` | I/O error | Query the legacy release value size. | — |

**C++ equivalent:** `catalyst::system_get_release`.

### catsi_system_get_edition

Returns `VARIANT` from Linux `os-release`, or the edition suffix of a recognized Windows registry product name. For example, `Windows 11 Pro` yields `Pro`, and `Windows 11 Pro N` yields `Pro N`. A missing Linux variant or an unrecognized Windows product name reports `NOT_FOUND`. An explicitly empty Linux variant or a recognized Windows product name with no edition suffix returns `SUCCESS_EMPTY`. macOS reports `SYSTEM_NOT_SUPPORTED`.

```c
CATALYST_RESULT catsi_system_get_edition(CATALYST_UTF8W output, CATALYST_NUINT capacity, CATALYST_NUINT* required);
```

**Parameters:**

`output` — Writable UTF-8 buffer or null for a size query.\
`capacity` — Buffer size in bytes, including the terminator; ignored for a size query.\
`required` — Non-null, writable and nonoverlapping size output. Receives the needed size including the terminator on success or insufficient destination capacity, otherwise zero. An intentionally empty value requires one byte for the NUL terminator. An undersized buffer is not written. A native storage cleanup failure after copying may leave a valid value in the buffer.

**Context:** `0x04`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x00040100` | Success | Size query completed. | — |
| `0x00040200` | Success | Copied the terminated value. | — |
| `0x02040100` | Success empty | Size query completed for an empty value. | — |
| `0x02040200` | Success empty | Wrote the NUL terminator for an empty value. | — |
| `0x90040300` | Buffer overflow | Destination capacity is too small. | — |
| `0x86040400` | System not supported | The target does not expose an edition through CATSILIB, including macOS. | — |
| `0x83040A00` | Malformed input | Decode the retrieved UTF-8 value. | — |
| `0x83040A01` | Malformed input | Decode a truncated UTF-8 sequence. | NUL at continuation index 1. |
| `0x83040A02` | Malformed input | Decode a truncated UTF-8 sequence. | NUL at continuation index 2. |
| `0x83040A03` | Malformed input | Decode a truncated UTF-8 sequence. | NUL at continuation index 3. |
| `0x84041000` | Access denied | Open the primary OS release file. | — |
| `0x86041000` | System not supported | Open the primary OS release file. | — |
| `0x89041000` | Interrupted | Open the primary OS release file. | — |
| `0x91041000` | Allocation failed | Open the primary OS release file. | — |
| `0xA0041000` | I/O error | Open the primary OS release file. | — |
| `0x84041400` | Access denied | Open the fallback OS release file. | — |
| `0x86041400` | System not supported | Open the fallback OS release file. | — |
| `0x89041400` | Interrupted | Open the fallback OS release file. | — |
| `0x91041400` | Allocation failed | Open the fallback OS release file. | — |
| `0x88041400` | Not found | Open the fallback OS release file. | — |
| `0xA0041400` | I/O error | Open the fallback OS release file. | — |
| `0x84041100` | Access denied | Read the OS release file. | — |
| `0x86041100` | System not supported | Read the OS release file. | — |
| `0x88041100` | Not found | Read the OS release file. | — |
| `0x89041100` | Interrupted | Read the OS release file. | — |
| `0x91041100` | Allocation failed | Read the OS release file. | — |
| `0xA0041100` | I/O error | Read the OS release file. | — |
| `0x84041200` | Access denied | Close the OS release file. | — |
| `0x86041200` | System not supported | Close the OS release file. | — |
| `0x88041200` | Not found | Close the OS release file. | — |
| `0x89041200` | Interrupted | Close the OS release file. | — |
| `0x91041200` | Allocation failed | Close the OS release file. | — |
| `0xA0041200` | I/O error | Close the OS release file. | — |
| `0x88041300` | Not found | The requested field is absent. | — |
| `0x90041D00` | Buffer overflow | The native file extent cannot grow. | — |
| `0x82041E00` | Invalid state | Grow the temporary Core buffer. | — |
| `0x90041E00` | Buffer overflow | Grow the temporary Core buffer. | — |
| `0x91041E00` | Allocation failed | Grow the temporary Core buffer. | — |
| `0x83042000` | Malformed input | The release file contains an embedded NUL. | — |
| `0x83042100` | Malformed input | The requested assignment is malformed. | — |
| `0x82042200` | Invalid state | Release temporary file storage. | — |
| `0x83044800` | Malformed input | Decode the UTF-16 edition label. | — |
| `0xC1044A00` | Fatal invariant violation | A validated scalar could not be encoded. | — |
| `0x90044B00` | Buffer overflow | The UTF-8 extent is unrepresentable. | — |
| `0x83045100` | Malformed input | Open the Windows version registry key. | — |
| `0x84045100` | Access denied | Open the Windows version registry key. | — |
| `0x86045100` | System not supported | Open the Windows version registry key. | — |
| `0x88045100` | Not found | Open the Windows version registry key. | — |
| `0x89045100` | Interrupted | Open the Windows version registry key. | — |
| `0x91045100` | Allocation failed | Open the Windows version registry key. | — |
| `0xA0045100` | I/O error | Open the Windows version registry key. | — |
| `0x83045200` | Malformed input | Query the product name value size. | — |
| `0x84045200` | Access denied | Query the product name value size. | — |
| `0x86045200` | System not supported | Query the product name value size. | — |
| `0x88045200` | Not found | Query the product name value size. | — |
| `0x89045200` | Interrupted | Query the product name value size. | — |
| `0x91045200` | Allocation failed | Query the product name value size. | — |
| `0xA0045200` | I/O error | Query the product name value size. | — |
| `0x83045300` | Malformed input | The registry value does not have a valid text type or extent. | — |
| `0x90045400` | Buffer overflow | The native registry buffer size cannot be represented. | — |
| `0x90045500` | Buffer overflow | Allocate temporary registry storage. | — |
| `0x91045500` | Allocation failed | Allocate temporary registry storage. | — |
| `0x83045600` | Malformed input | Read the registry product name. | — |
| `0x84045600` | Access denied | Read the registry product name. | — |
| `0x86045600` | System not supported | Read the registry product name. | — |
| `0x88045600` | Not found | Read the registry product name. | — |
| `0x89045600` | Interrupted | Read the registry product name. | — |
| `0x91045600` | Allocation failed | Read the registry product name. | — |
| `0xA0045600` | I/O error | Read the registry product name. | — |
| `0x83045700` | Malformed input | The result type or size changed during the registry read. | — |
| `0x83045800` | Malformed input | Close the Windows version registry key. | — |
| `0x84045800` | Access denied | Close the Windows version registry key. | — |
| `0x86045800` | System not supported | Close the Windows version registry key. | — |
| `0x88045800` | Not found | Close the Windows version registry key. | — |
| `0x89045800` | Interrupted | Close the Windows version registry key. | — |
| `0x91045800` | Allocation failed | Close the Windows version registry key. | — |
| `0xA0045800` | I/O error | Close the Windows version registry key. | — |
| `0x83045F00` | Malformed input | The edition label contains an embedded NUL. | — |
| `0x82046000` | Invalid state | Release temporary registry storage. | — |
| `0x88046100` | Not found | The Windows product generation is unrecognized. | — |

**C++ equivalent:** `catalyst::system_get_edition`.
