# CATSILIB

Catalyst System Identification Library. Reports the compiled target and the running system's version and distribution.

**C Header:** `catsilib.h`  
**C++ Header:** `catsilib.hpp`  
**Namespace:** `catalyst`  
**Library:** `catsi`  
**Dependencies:** CATALYST, CATTELIB, and CATMMLIB. Windows also uses CATCVLIB and Advapi32, with Kernel32 supplied by normal Windows linkage.

## Usage Notes

Link `Catalyst::catsi_static` or `Catalyst::catsi_shared`. The system type, architecture, and system name describe the compiled target. Version and distribution follow the platform rules documented below.

## Summary

| C API | C++ equivalent | Description |
| --- | --- | --- |
| [`CATSILIB_SYSTEM`](#catsilib_system) | `SYSTEM` | Target operating system family. |
| [`CATSILIB_ARCHITECTURE`](#catsilib_architecture) | `ARCHITECTURE` | Target instruction-set architecture. |
| [`catsi_system_get_type`](#catsi_system_get_type) | `system_get_type` | Target system family. |
| [`catsi_system_get_architecture`](#catsi_system_get_architecture) | `system_get_architecture` | Target instruction-set architecture. |
| [`catsi_system_get_name`](#catsi_system_get_name) | `system_get_name` | Target operating system name. |
| [`catsi_system_get_version`](#catsi_system_get_version) | `system_get_version` | Running version (distribution version on Linux). |
| [`catsi_system_get_distribution`](#catsi_system_get_distribution) | `system_get_distribution` | Distribution name. |

## Types and Constants

### CATSILIB_SYSTEM

Identifies the compiled target's operating system family with a byte value.

```c
typedef CATALYST_BYTE CATSILIB_SYSTEM;
enum {
    CATSILIB_SYSTEM_UNKNOWN     = 0x00,
    CATSILIB_SYSTEM_WINDOWS     = 0x01,
    CATSILIB_SYSTEM_DARWIN      = 0x02,
    CATSILIB_SYSTEM_LINUX       = 0x03,
    CATSILIB_SYSTEM_UNSUPPORTED = 0xFF
};
```

**C++ equivalent:** `catalyst::SYSTEM` and the corresponding `SYSTEM_*` constants.

### CATSILIB_ARCHITECTURE

Identifies the compiled target's instruction-set architecture with a byte value.

```c
typedef CATALYST_BYTE CATSILIB_ARCHITECTURE;
enum {
    CATSILIB_ARCHITECTURE_UNKNOWN     = 0x00,
    CATSILIB_ARCHITECTURE_X86         = 0x01,
    CATSILIB_ARCHITECTURE_X64         = 0x02,
    CATSILIB_ARCHITECTURE_ARM         = 0x03,
    CATSILIB_ARCHITECTURE_ARM64       = 0x04,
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

Returns the target name from build definitions: Linux, Darwin, or Windows NT. No native system query is performed.

```c
CATALYST_RESULT catsi_system_get_name(CATALYST_UTF8W output, CATALYST_NUINT capacity, CATALYST_NUINT* required);
```

**Parameters:**

`output` — Writable UTF-8 buffer or null for a size query.  
`capacity` — Buffer size in bytes, including the terminator; ignored for a size query.  
`required` — Non-null, writable and nonoverlapping size output. Receives the needed size including the terminator on success or insufficient destination capacity, otherwise zero. An undersized buffer is not written.

**Context:** `0x01`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x00010100` | Success | Size query completed. | — |
| `0x00010200` | Success | Copied the terminated value. | — |
| `0x90010300` | Buffer overflow | Destination capacity is too small. | — |
| `0x86010400` | System not supported | Target does not support the query. | — |

**C++ equivalent:** `catalyst::system_get_name`.

### catsi_system_get_version

Returns `VERSION_ID` from the Linux OS release file (not the kernel version), the kernel release from Darwin, or the Windows NT version as major.minor.build.

```c
CATALYST_RESULT catsi_system_get_version(CATALYST_UTF8W output, CATALYST_NUINT capacity, CATALYST_NUINT* required);
```

**Parameters:**

`output` — Writable UTF-8 buffer or null for a size query.  
`capacity` — Buffer size in bytes, including the terminator; ignored for a size query.  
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

### catsi_system_get_distribution

Returns `NAME` from the Linux OS release file, the fixed macOS label on Darwin, or the Windows product name from the registry.

```c
CATALYST_RESULT catsi_system_get_distribution(CATALYST_UTF8W output, CATALYST_NUINT capacity, CATALYST_NUINT* required);
```

**Parameters:**

`output` — Writable UTF-8 buffer or null for a size query.  
`capacity` — Buffer size in bytes, including the terminator; ignored for a size query.  
`required` — Non-null, writable and nonoverlapping size output. Receives the needed size including the terminator on success or insufficient destination capacity, otherwise zero. An undersized buffer is not written. A native storage cleanup failure after copying may leave a valid value in the buffer.

**Context:** `0x03`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x00030100` | Success | Size query completed. | — |
| `0x00030200` | Success | Copied the terminated value. | — |
| `0x90030300` | Buffer overflow | Destination capacity is too small. | — |
| `0x86030400` | System not supported | Target does not support the query. | — |
| `0x88030600` | Not found | The retrieved value is empty. | — |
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
| `0x90031D00` | Buffer overflow | The native file extent cannot grow. | — |
| `0x82031E00` | Invalid state | Grow the temporary Core buffer. | — |
| `0x90031E00` | Buffer overflow | Grow the temporary Core buffer. | — |
| `0x91031E00` | Allocation failed | Grow the temporary Core buffer. | — |
| `0x83032000` | Malformed input | The release file contains an embedded NUL. | — |
| `0x83032100` | Malformed input | The requested assignment is malformed. | — |
| `0x82032200` | Invalid state | Release temporary file storage. | — |
| `0x88034600` | Not found | The registry product name is empty. | — |
| `0x83034800` | Malformed input | Decode the UTF-16 product name. | — |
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
| `0x90035500` | Buffer overflow | Allocate temporary registry storage. | — |
| `0x91035500` | Allocation failed | Allocate temporary registry storage. | — |
| `0x83035600` | Malformed input | Read the product value. | — |
| `0x84035600` | Access denied | Read the product value. | — |
| `0x86035600` | System not supported | Read the product value. | — |
| `0x88035600` | Not found | Read the product value. | — |
| `0x89035600` | Interrupted | Read the product value. | — |
| `0x91035600` | Allocation failed | Read the product value. | — |
| `0xA0035600` | I/O error | Read the product value. | — |
| `0x83035700` | Malformed input | The result type or size changed during the registry read. | — |
| `0x83035800` | Malformed input | Close the product registry key. | — |
| `0x84035800` | Access denied | Close the product registry key. | — |
| `0x86035800` | System not supported | Close the product registry key. | — |
| `0x88035800` | Not found | Close the product registry key. | — |
| `0x89035800` | Interrupted | Close the product registry key. | — |
| `0x91035800` | Allocation failed | Close the product registry key. | — |
| `0xA0035800` | I/O error | Close the product registry key. | — |
| `0x86035000` | System not supported | Locate the loaded Windows NT library. | — |
| `0x86035900` | System not supported | Resolve the Windows NT version provider. | — |
| `0xA0035A00` | I/O error | Query the running Windows NT version. | — |
| `0x83035F00` | Malformed input | The product value contains an embedded NUL. | — |
| `0x82036000` | Invalid state | Release temporary registry storage. | — |

**C++ equivalent:** `catalyst::system_get_distribution`.
