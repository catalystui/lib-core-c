# CATCVLIB

Provides deterministic conversions between Catalyst numeric values, byte sequences, and invariant UTF-8 representations.

**C Header:** `catcvlib.h`  
**C++ Header:** `catcvlib.hpp`  
**Namespace:** `catalyst`  
**Library:** `catcv`  
**Dependencies:** [CATALYST](../catalyst/index.md), [CATMMLIB](../catmmlib/index.md) (floating-point representation copying)  
**Specification:** [FDEFSPEC Revision 1](https://catalystui.org/specifications/languages/fdefspec/)

## Contents

- [Usage Notes](#usage-notes)
- [Macro Summary](#macro-summary)
- [Type Summary](#type-summary)
- [Constant Summary](#constant-summary)
- [Function Summary](#function-summary)
- [Macro Details](#macro-details)
- [Type Details](#type-details)
- [Constant Details](#constant-details)
- [Function Details](#function-details)

## Usage Notes

Readable UTF-8 inputs must be valid, non-null, and accessible through their zero terminator. The grammar uses explicit UTF-8 code units; no leading BOM, whitespace, grouping separators, or locale-specific symbols are accepted. Inputs, output buffers, and output arguments must not overlap. Writable pointers must be valid even when capacity is zero. Text capacities count code units including termination; binary capacities count bytes. On failure, output values, output buffers, and produced counts remain unchanged. No heap allocation occurs.

Integer parsing accepts an optional leading sign (negative only for signed types) followed by at least one radix digit. Hexadecimal letters are case-insensitive. When the prefix flag is set, the corresponding prefix (0b, 0o, or 0x, either case) is required after the sign; otherwise a prefix is not accepted. Decimal cannot use the prefix flag. Uppercase and positive-sign options do not constrain parsing. Integer conversions require general notation and reject trailing-zero formatting. Formatting uses signed magnitude and a minimum digit count excluding signs and prefixes; zero precision requests no padding.

BIT uses 0 and 1; BOOL uses lowercase true and false. Hexadecimal byte formatting uses uppercase and decoding accepts either case. Base64 uses the standard alphabet, required padding, and canonical unused bits; whitespace and nonalphabet symbols are rejected. Empty binary input or text yields an empty output.

Real parsing accepts a signed or unsigned decimal significand with at least one digit, an optional radix point, and an optional signed decimal exponent. Infinity and NaN are accepted case-insensitively with an optional sign. Finite values round to the nearest IEEE 754 value with midpoint ties to even, including subnormals. A finite input rounding to infinity or a nonzero input rounding to zero fails with ERROR; explicit infinity and zero are valid. NaN conversion uses a canonical quiet representation and does not preserve payloads. Signed zero is preserved.

Real formatting supports decimal radix only and rejects radix prefixes and reserved notation. General precision zero selects the shortest round-trip significand and the shorter of fixed or scientific notation (fixed on a tie). Positive general precision limits significant digits; fixed precision limits fractional digits; scientific precision limits digits after the normalized significand's radix point. Finite rounding is nearest with midpoint ties to even. The trailing-zero flag pads to the requested precision; otherwise redundant fractional zero digits are omitted. Scientific exponents omit an explicit positive sign. Special values use Infinity and NaN (or uppercase with the uppercase flag).

Real conversions use Catalyst integer arithmetic, with bounded fast paths and exact fallbacks selected by available representations. Wider targets use grouped decimal arithmetic for formatting and multiword binary rational arithmetic for parsing; narrower targets retain byte-based exact decimal arithmetic. The decimal workspace is bounded to 114 digits for SINGLE and 770 for DOUBLE. A byte-permutation layout check avoids assuming native IEEE 754 byte order; unrecognized layouts report ERROR_SYSTEM_NOT_SUPPORTED. DOUBLE conversions require an addressable workspace exceeding one-byte pointer capacity and report ERROR_SYSTEM_NOT_SUPPORTED on that configuration even if the numeric representation is available.

For Core-wide requirements, see [Assumptions](../../assumptions/index.md).

## Macro Summary

| Macro | Description |
| --- | --- |
| [`CATCVLIB_API`](#catcvlib_api) | Export/import annotation. |

## Type Summary

| Type | Description |
| --- | --- |
| [`CATCVLIB_FORMAT`](#catcvlib_format) | One-byte numerical formatting representation. |

## Constant Summary

| Constant | Value | Description |
| --- | --- | --- |
| [`CATCVLIB_FORMAT_DEFAULT`](#catcvlib_format_default) | `0x00` | Default decimal, general notation without additional options. |
| [`CATCVLIB_FORMAT_DECIMAL`](#catcvlib_format_decimal) | `0x00` | Radix 10. |
| [`CATCVLIB_FORMAT_BINARY`](#catcvlib_format_binary) | `0x01` | Radix 2. |
| [`CATCVLIB_FORMAT_OCTAL`](#catcvlib_format_octal) | `0x02` | Radix 8. |
| [`CATCVLIB_FORMAT_HEXADECIMAL`](#catcvlib_format_hexadecimal) | `0x03` | Radix 16. |
| [`CATCVLIB_FORMAT_GENERAL`](#catcvlib_format_general) | `0x00` | General notation. |
| [`CATCVLIB_FORMAT_FIXED`](#catcvlib_format_fixed) | `0x04` | Fixed decimal notation. |
| [`CATCVLIB_FORMAT_SCIENTIFIC`](#catcvlib_format_scientific) | `0x08` | Normalized decimal scientific notation. |
| [`CATCVLIB_FORMAT_UPPERCASE`](#catcvlib_format_uppercase) | `0x10` | Uppercase hexadecimal digits, radix prefixes, exponents, or special values. |
| [`CATCVLIB_FORMAT_POSITIVE_SIGN`](#catcvlib_format_positive_sign) | `0x20` | Emit a positive sign for nonnegative values. |
| [`CATCVLIB_FORMAT_RADIX_PREFIX`](#catcvlib_format_radix_prefix) | `0x40` | Emit or require a binary, octal, or hexadecimal prefix. |
| [`CATCVLIB_FORMAT_TRAILING_ZEROS`](#catcvlib_format_trailing_zeros) | `0x80` | Retain fractional or significant zero padding. |
| [`CATCVLIB_FORMAT_RADIX_MASK`](#catcvlib_format_radix_mask) | `0x03` | Select the two radix bits. |
| [`CATCVLIB_FORMAT_NOTATION_MASK`](#catcvlib_format_notation_mask) | `0x0C` | Select the two notation bits. |
| [`CATCVLIB_FORMAT_OPTIONS_MASK`](#catcvlib_format_options_mask) | `0xF0` | Select the four independent option bits. |

## Function Summary

### Logical values

| Function | Description |
| --- | --- |
| [`catcv_utf8_to_bit`](#catcv_utf8_to_bit) | Convert a terminated UTF-8 representation to a bit. |
| [`catcv_bit_to_utf8`](#catcv_bit_to_utf8) | Convert a bit to a terminated UTF-8 representation. |
| [`catcv_utf8_to_bool`](#catcv_utf8_to_bool) | Convert a terminated UTF-8 representation to a boolean. |
| [`catcv_bool_to_utf8`](#catcv_bool_to_utf8) | Convert a boolean to a terminated UTF-8 representation. |

### Integers

| Function | Description |
| --- | --- |
| [`catcv_utf8_to_nibble`](#catcv_utf8_to_nibble) | Convert a terminated UTF-8 representation to a nibble using the specified format. |
| [`catcv_nibble_to_utf8`](#catcv_nibble_to_utf8) | Convert a nibble to a terminated UTF-8 representation using the specified format and minimum digit count. |
| [`catcv_utf8_to_byte`](#catcv_utf8_to_byte) | Convert a terminated UTF-8 representation to a byte using the specified format. |
| [`catcv_byte_to_utf8`](#catcv_byte_to_utf8) | Convert a byte to a terminated UTF-8 representation using the specified format and minimum digit count. |
| [`catcv_utf8_to_sbyte`](#catcv_utf8_to_sbyte) | Convert a terminated UTF-8 representation to a signed byte using the specified format. |
| [`catcv_sbyte_to_utf8`](#catcv_sbyte_to_utf8) | Convert a signed byte to a terminated UTF-8 representation using the specified format and minimum digit count. |
| [`catcv_utf8_to_short`](#catcv_utf8_to_short) | Convert a terminated UTF-8 representation to a short using the specified format. |
| [`catcv_short_to_utf8`](#catcv_short_to_utf8) | Convert a short to a terminated UTF-8 representation using the specified format and minimum digit count. |
| [`catcv_utf8_to_ushort`](#catcv_utf8_to_ushort) | Convert a terminated UTF-8 representation to an unsigned short using the specified format. |
| [`catcv_ushort_to_utf8`](#catcv_ushort_to_utf8) | Convert an unsigned short to a terminated UTF-8 representation using the specified format and minimum digit count. |
| [`catcv_utf8_to_int`](#catcv_utf8_to_int) | Convert a terminated UTF-8 representation to an integer using the specified format. |
| [`catcv_int_to_utf8`](#catcv_int_to_utf8) | Convert an integer to a terminated UTF-8 representation using the specified format and minimum digit count. |
| [`catcv_utf8_to_uint`](#catcv_utf8_to_uint) | Convert a terminated UTF-8 representation to an unsigned integer using the specified format. |
| [`catcv_uint_to_utf8`](#catcv_uint_to_utf8) | Convert an unsigned integer to a terminated UTF-8 representation using the specified format and minimum digit count. |
| [`catcv_utf8_to_long`](#catcv_utf8_to_long) | Convert a terminated UTF-8 representation to a long using the specified format. |
| [`catcv_long_to_utf8`](#catcv_long_to_utf8) | Convert a long to a terminated UTF-8 representation using the specified format and minimum digit count. |
| [`catcv_utf8_to_ulong`](#catcv_utf8_to_ulong) | Convert a terminated UTF-8 representation to an unsigned long using the specified format. |
| [`catcv_ulong_to_utf8`](#catcv_ulong_to_utf8) | Convert an unsigned long to a terminated UTF-8 representation using the specified format and minimum digit count. |
| [`catcv_utf8_to_nint`](#catcv_utf8_to_nint) | Convert a terminated UTF-8 representation to a native-width signed integer using the specified format. |
| [`catcv_nint_to_utf8`](#catcv_nint_to_utf8) | Convert a native-width signed integer to a terminated UTF-8 representation using the specified format and minimum digit count. |
| [`catcv_utf8_to_nuint`](#catcv_utf8_to_nuint) | Convert a terminated UTF-8 representation to a native-width unsigned integer using the specified format. |
| [`catcv_nuint_to_utf8`](#catcv_nuint_to_utf8) | Convert a native-width unsigned integer to a terminated UTF-8 representation using the specified format and minimum digit count. |

### Real numbers

| Function | Description |
| --- | --- |
| [`catcv_utf8_to_single`](#catcv_utf8_to_single) | Convert a terminated UTF-8 decimal representation to a single. |
| [`catcv_single_to_utf8`](#catcv_single_to_utf8) | Convert a single to a terminated UTF-8 representation using the specified format and precision. |
| [`catcv_utf8_to_double`](#catcv_utf8_to_double) | Convert a terminated UTF-8 decimal representation to a double. |
| [`catcv_double_to_utf8`](#catcv_double_to_utf8) | Convert a double to a terminated UTF-8 representation using the specified format and precision. |

### Hexadecimal

| Function | Description |
| --- | --- |
| [`catcv_bytes_to_hex`](#catcv_bytes_to_hex) | Convert a byte sequence to a terminated UTF-8 hexadecimal representation. |
| [`catcv_hex_to_bytes`](#catcv_hex_to_bytes) | Convert a terminated UTF-8 hexadecimal representation to a byte sequence. |

### Base64

| Function | Description |
| --- | --- |
| [`catcv_bytes_to_base64`](#catcv_bytes_to_base64) | Convert a byte sequence to a terminated UTF-8 Base64 representation. |
| [`catcv_base64_to_bytes`](#catcv_base64_to_bytes) | Convert a terminated UTF-8 Base64 representation to a byte sequence. |

## Macro Details

### CATCVLIB_API

On Windows/Cygwin, expands to `__declspec(dllexport)` with `CATCVLIB_EXPORTS`, or `__declspec(dllimport)` with `CATCVLIB_USE_DLL`. Otherwise empty.

## Type Details

### CATCVLIB_FORMAT

Defines the formatting of a numerical representation. Bits 0–1 identify the radix, bits 2–3 identify the notation (0x0C is reserved), and bits 4–7 are independent options.

```c
typedef CATALYST_BYTE CATCVLIB_FORMAT;
```

**C++ equivalent:** `catalyst::FORMAT`.

## Constant Details

### CATCVLIB_FORMAT_DEFAULT

Default decimal, general notation without additional options.

**Value:** `0x00`  
**C++ equivalent:** `catalyst::FORMAT_DEFAULT`.

### CATCVLIB_FORMAT_DECIMAL

Radix 10.

**Value:** `0x00`  
**C++ equivalent:** `catalyst::FORMAT_DECIMAL`.

### CATCVLIB_FORMAT_BINARY

Radix 2.

**Value:** `0x01`  
**C++ equivalent:** `catalyst::FORMAT_BINARY`.

### CATCVLIB_FORMAT_OCTAL

Radix 8.

**Value:** `0x02`  
**C++ equivalent:** `catalyst::FORMAT_OCTAL`.

### CATCVLIB_FORMAT_HEXADECIMAL

Radix 16.

**Value:** `0x03`  
**C++ equivalent:** `catalyst::FORMAT_HEXADECIMAL`.

### CATCVLIB_FORMAT_GENERAL

General notation.

**Value:** `0x00`  
**C++ equivalent:** `catalyst::FORMAT_GENERAL`.

### CATCVLIB_FORMAT_FIXED

Fixed decimal notation.

**Value:** `0x04`  
**C++ equivalent:** `catalyst::FORMAT_FIXED`.

### CATCVLIB_FORMAT_SCIENTIFIC

Normalized decimal scientific notation.

**Value:** `0x08`  
**C++ equivalent:** `catalyst::FORMAT_SCIENTIFIC`.

### CATCVLIB_FORMAT_UPPERCASE

Uppercase hexadecimal digits, radix prefixes, exponents, or special values.

**Value:** `0x10`  
**C++ equivalent:** `catalyst::FORMAT_UPPERCASE`.

### CATCVLIB_FORMAT_POSITIVE_SIGN

Emit a positive sign for nonnegative values.

**Value:** `0x20`  
**C++ equivalent:** `catalyst::FORMAT_POSITIVE_SIGN`.

### CATCVLIB_FORMAT_RADIX_PREFIX

Emit or require a binary, octal, or hexadecimal prefix.

**Value:** `0x40`  
**C++ equivalent:** `catalyst::FORMAT_RADIX_PREFIX`.

### CATCVLIB_FORMAT_TRAILING_ZEROS

Retain fractional or significant zero padding.

**Value:** `0x80`  
**C++ equivalent:** `catalyst::FORMAT_TRAILING_ZEROS`.

### CATCVLIB_FORMAT_RADIX_MASK

Select the two radix bits.

**Value:** `0x03`  
**C++ equivalent:** `catalyst::FORMAT_RADIX_MASK`.

### CATCVLIB_FORMAT_NOTATION_MASK

Select the two notation bits.

**Value:** `0x0C`  
**C++ equivalent:** `catalyst::FORMAT_NOTATION_MASK`.

### CATCVLIB_FORMAT_OPTIONS_MASK

Select the four independent option bits.

**Value:** `0xF0`  
**C++ equivalent:** `catalyst::FORMAT_OPTIONS_MASK`.

## Function Details

### Logical values

#### catcv_utf8_to_bit

Convert a terminated UTF-8 representation to a bit.

```c
CATALYST_RESULT catcv_utf8_to_bit(CATALYST_UTF8 utf8, CATALYST_BIT* value);
```

**Parameters:**

`utf8` — Valid non-null readable zero-terminated UTF-8 input.  
`value` — Valid writable destination for the converted value.

**C++ equivalent:** `catalyst::utf8_to_bit`.

**Context:** `0x01`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x83010100` | `ERROR_MALFORMED_INPUT` | Reject non-bit code unit | — |
| `0x83010200` | `ERROR_MALFORMED_INPUT` | Reject trailing code units | — |
| `0x00010300` | `SUCCESS` | Decode representation | — |

#### catcv_bit_to_utf8

Convert a bit to a terminated UTF-8 representation.

```c
CATALYST_RESULT catcv_bit_to_utf8(CATALYST_BIT value, CATALYST_UTF8W utf8w, CATALYST_NUINT capacity);
```

**Parameters:**

`value` — Catalyst numeric value to format.  
`utf8w` — Valid non-null writable UTF-8 output buffer.  
`capacity` — Number of writable UTF-8 code units, including termination.

**C++ equivalent:** `catalyst::bit_to_utf8`.

**Context:** `0x02`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x81020100` | `ERROR_INVALID_ARGUMENT` | Reject numeric value | Argument 0 (value) |
| `0x90020200` | `ERROR_BUFFER_OVERFLOW` | Output capacity insufficient | — |
| `0x00020300` | `SUCCESS` | Encode representation | — |

#### catcv_utf8_to_bool

Convert a terminated UTF-8 representation to a boolean.

```c
CATALYST_RESULT catcv_utf8_to_bool(CATALYST_UTF8 utf8, CATALYST_BOOL* value);
```

**Parameters:**

`utf8` — Valid non-null readable zero-terminated UTF-8 input.  
`value` — Valid writable destination for the converted value.

**C++ equivalent:** `catalyst::utf8_to_bool`.

**Context:** `0x19`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x00190100` | `SUCCESS` | Recognize true | — |
| `0x00190200` | `SUCCESS` | Recognize false | — |
| `0x83190300` | `ERROR_MALFORMED_INPUT` | Reject malformed representation | — |

#### catcv_bool_to_utf8

Convert a boolean to a terminated UTF-8 representation.

```c
CATALYST_RESULT catcv_bool_to_utf8(CATALYST_BOOL value, CATALYST_UTF8W utf8w, CATALYST_NUINT capacity);
```

**Parameters:**

`value` — Catalyst numeric value to format.  
`utf8w` — Valid non-null writable UTF-8 output buffer.  
`capacity` — Number of writable UTF-8 code units, including termination.

**C++ equivalent:** `catalyst::bool_to_utf8`.

**Context:** `0x1A`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x811A0100` | `ERROR_INVALID_ARGUMENT` | Reject numeric value | Argument 0 (value) |
| `0x901A0200` | `ERROR_BUFFER_OVERFLOW` | True output does not fit | — |
| `0x001A0300` | `SUCCESS` | Emit true | — |
| `0x901A0400` | `ERROR_BUFFER_OVERFLOW` | False output does not fit | — |
| `0x001A0500` | `SUCCESS` | Emit false | — |

### Integers

#### catcv_utf8_to_nibble

Convert a terminated UTF-8 representation to a nibble using the specified format.

```c
CATALYST_RESULT catcv_utf8_to_nibble(CATALYST_UTF8 utf8, CATCVLIB_FORMAT format, CATALYST_NIBBLE* value);
```

**Parameters:**

`utf8` — Valid non-null readable zero-terminated UTF-8 input.  
`format` — Radix, notation, and options; applicability is described in Usage Notes.  
`value` — Valid writable destination for the converted value.

**C++ equivalent:** `catalyst::utf8_to_nibble`.

**Context:** `0x03`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x81030101` | `ERROR_INVALID_ARGUMENT` | Reject format | Argument 1 (format) |
| `0x83030200` | `ERROR_MALFORMED_INPUT` | Reject malformed representation | — |
| `0x80030300` | `ERROR` | Magnitude exceeds the representable range | — |
| `0x00030400` | `SUCCESS` | Decode representation | — |

#### catcv_nibble_to_utf8

Convert a nibble to a terminated UTF-8 representation using the specified format and minimum digit count.

```c
CATALYST_RESULT catcv_nibble_to_utf8(CATALYST_NIBBLE value, CATCVLIB_FORMAT format, CATALYST_NUINT precision, CATALYST_UTF8W utf8w, CATALYST_NUINT capacity);
```

**Parameters:**

`value` — Catalyst numeric value to format.  
`format` — Radix, notation, and options; applicability is described in Usage Notes.  
`precision` — Minimum digit count, excluding sign and prefix.  
`utf8w` — Valid non-null writable UTF-8 output buffer.  
`capacity` — Number of writable UTF-8 code units, including termination.

**C++ equivalent:** `catalyst::nibble_to_utf8`.

**Context:** `0x04`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x81040400` | `ERROR_INVALID_ARGUMENT` | Reject numeric value | Argument 0 (value) |
| `0x81040101` | `ERROR_INVALID_ARGUMENT` | Reject format | Argument 1 (format) |
| `0x90040200` | `ERROR_BUFFER_OVERFLOW` | Output capacity insufficient | — |
| `0x00040300` | `SUCCESS` | Encode representation | — |

#### catcv_utf8_to_byte

Convert a terminated UTF-8 representation to a byte using the specified format.

```c
CATALYST_RESULT catcv_utf8_to_byte(CATALYST_UTF8 utf8, CATCVLIB_FORMAT format, CATALYST_BYTE* value);
```

**Parameters:**

`utf8` — Valid non-null readable zero-terminated UTF-8 input.  
`format` — Radix, notation, and options; applicability is described in Usage Notes.  
`value` — Valid writable destination for the converted value.

**C++ equivalent:** `catalyst::utf8_to_byte`.

**Context:** `0x05`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x81050101` | `ERROR_INVALID_ARGUMENT` | Reject format | Argument 1 (format) |
| `0x83050200` | `ERROR_MALFORMED_INPUT` | Reject malformed representation | — |
| `0x80050300` | `ERROR` | Magnitude exceeds the representable range | — |
| `0x00050400` | `SUCCESS` | Decode representation | — |

#### catcv_byte_to_utf8

Convert a byte to a terminated UTF-8 representation using the specified format and minimum digit count.

```c
CATALYST_RESULT catcv_byte_to_utf8(CATALYST_BYTE value, CATCVLIB_FORMAT format, CATALYST_NUINT precision, CATALYST_UTF8W utf8w, CATALYST_NUINT capacity);
```

**Parameters:**

`value` — Catalyst numeric value to format.  
`format` — Radix, notation, and options; applicability is described in Usage Notes.  
`precision` — Minimum digit count, excluding sign and prefix.  
`utf8w` — Valid non-null writable UTF-8 output buffer.  
`capacity` — Number of writable UTF-8 code units, including termination.

**C++ equivalent:** `catalyst::byte_to_utf8`.

**Context:** `0x06`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x81060101` | `ERROR_INVALID_ARGUMENT` | Reject format | Argument 1 (format) |
| `0x90060200` | `ERROR_BUFFER_OVERFLOW` | Output capacity insufficient | — |
| `0x00060300` | `SUCCESS` | Encode representation | — |

#### catcv_utf8_to_sbyte

Convert a terminated UTF-8 representation to a signed byte using the specified format.

```c
CATALYST_RESULT catcv_utf8_to_sbyte(CATALYST_UTF8 utf8, CATCVLIB_FORMAT format, CATALYST_SBYTE* value);
```

**Parameters:**

`utf8` — Valid non-null readable zero-terminated UTF-8 input.  
`format` — Radix, notation, and options; applicability is described in Usage Notes.  
`value` — Valid writable destination for the converted value.

**C++ equivalent:** `catalyst::utf8_to_sbyte`.

**Context:** `0x07`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x81070101` | `ERROR_INVALID_ARGUMENT` | Reject format | Argument 1 (format) |
| `0x83070200` | `ERROR_MALFORMED_INPUT` | Reject malformed representation | — |
| `0x80070300` | `ERROR` | Magnitude exceeds the representable range | — |
| `0x00070400` | `SUCCESS` | Decode representation | — |

#### catcv_sbyte_to_utf8

Convert a signed byte to a terminated UTF-8 representation using the specified format and minimum digit count.

```c
CATALYST_RESULT catcv_sbyte_to_utf8(CATALYST_SBYTE value, CATCVLIB_FORMAT format, CATALYST_NUINT precision, CATALYST_UTF8W utf8w, CATALYST_NUINT capacity);
```

**Parameters:**

`value` — Catalyst numeric value to format.  
`format` — Radix, notation, and options; applicability is described in Usage Notes.  
`precision` — Minimum digit count, excluding sign and prefix.  
`utf8w` — Valid non-null writable UTF-8 output buffer.  
`capacity` — Number of writable UTF-8 code units, including termination.

**C++ equivalent:** `catalyst::sbyte_to_utf8`.

**Context:** `0x08`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x81080101` | `ERROR_INVALID_ARGUMENT` | Reject format | Argument 1 (format) |
| `0x90080200` | `ERROR_BUFFER_OVERFLOW` | Output capacity insufficient | — |
| `0x00080300` | `SUCCESS` | Encode representation | — |

#### catcv_utf8_to_short

Convert a terminated UTF-8 representation to a short using the specified format.
<span data-heading-badge="CATALYST_SUPPORTS_16BIT" data-heading-badge-background="#b4232c" data-heading-badge-color="#ffffff" title="Requires CATALYST_SUPPORTS_16BIT to be 1"></span>

```c
CATALYST_RESULT catcv_utf8_to_short(CATALYST_UTF8 utf8, CATCVLIB_FORMAT format, CATALYST_SHORT* value);
```

**Parameters:**

`utf8` — Valid non-null readable zero-terminated UTF-8 input.  
`format` — Radix, notation, and options; applicability is described in Usage Notes.  
`value` — Valid writable destination for the converted value.

**C++ equivalent:** `catalyst::utf8_to_short`.

**Context:** `0x09`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x81090101` | `ERROR_INVALID_ARGUMENT` | Reject format | Argument 1 (format) |
| `0x83090200` | `ERROR_MALFORMED_INPUT` | Reject malformed representation | — |
| `0x80090300` | `ERROR` | Magnitude exceeds the representable range | — |
| `0x00090400` | `SUCCESS` | Decode representation | — |

#### catcv_short_to_utf8

Convert a short to a terminated UTF-8 representation using the specified format and minimum digit count.
<span data-heading-badge="CATALYST_SUPPORTS_16BIT" data-heading-badge-background="#b4232c" data-heading-badge-color="#ffffff" title="Requires CATALYST_SUPPORTS_16BIT to be 1"></span>

```c
CATALYST_RESULT catcv_short_to_utf8(CATALYST_SHORT value, CATCVLIB_FORMAT format, CATALYST_NUINT precision, CATALYST_UTF8W utf8w, CATALYST_NUINT capacity);
```

**Parameters:**

`value` — Catalyst numeric value to format.  
`format` — Radix, notation, and options; applicability is described in Usage Notes.  
`precision` — Minimum digit count, excluding sign and prefix.  
`utf8w` — Valid non-null writable UTF-8 output buffer.  
`capacity` — Number of writable UTF-8 code units, including termination.

**C++ equivalent:** `catalyst::short_to_utf8`.

**Context:** `0x0A`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x810A0101` | `ERROR_INVALID_ARGUMENT` | Reject format | Argument 1 (format) |
| `0x900A0200` | `ERROR_BUFFER_OVERFLOW` | Output capacity insufficient | — |
| `0x000A0300` | `SUCCESS` | Encode representation | — |

#### catcv_utf8_to_ushort

Convert a terminated UTF-8 representation to an unsigned short using the specified format.
<span data-heading-badge="CATALYST_SUPPORTS_16BIT" data-heading-badge-background="#b4232c" data-heading-badge-color="#ffffff" title="Requires CATALYST_SUPPORTS_16BIT to be 1"></span>

```c
CATALYST_RESULT catcv_utf8_to_ushort(CATALYST_UTF8 utf8, CATCVLIB_FORMAT format, CATALYST_USHORT* value);
```

**Parameters:**

`utf8` — Valid non-null readable zero-terminated UTF-8 input.  
`format` — Radix, notation, and options; applicability is described in Usage Notes.  
`value` — Valid writable destination for the converted value.

**C++ equivalent:** `catalyst::utf8_to_ushort`.

**Context:** `0x0B`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x810B0101` | `ERROR_INVALID_ARGUMENT` | Reject format | Argument 1 (format) |
| `0x830B0200` | `ERROR_MALFORMED_INPUT` | Reject malformed representation | — |
| `0x800B0300` | `ERROR` | Magnitude exceeds the representable range | — |
| `0x000B0400` | `SUCCESS` | Decode representation | — |

#### catcv_ushort_to_utf8

Convert an unsigned short to a terminated UTF-8 representation using the specified format and minimum digit count.
<span data-heading-badge="CATALYST_SUPPORTS_16BIT" data-heading-badge-background="#b4232c" data-heading-badge-color="#ffffff" title="Requires CATALYST_SUPPORTS_16BIT to be 1"></span>

```c
CATALYST_RESULT catcv_ushort_to_utf8(CATALYST_USHORT value, CATCVLIB_FORMAT format, CATALYST_NUINT precision, CATALYST_UTF8W utf8w, CATALYST_NUINT capacity);
```

**Parameters:**

`value` — Catalyst numeric value to format.  
`format` — Radix, notation, and options; applicability is described in Usage Notes.  
`precision` — Minimum digit count, excluding sign and prefix.  
`utf8w` — Valid non-null writable UTF-8 output buffer.  
`capacity` — Number of writable UTF-8 code units, including termination.

**C++ equivalent:** `catalyst::ushort_to_utf8`.

**Context:** `0x0C`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x810C0101` | `ERROR_INVALID_ARGUMENT` | Reject format | Argument 1 (format) |
| `0x900C0200` | `ERROR_BUFFER_OVERFLOW` | Output capacity insufficient | — |
| `0x000C0300` | `SUCCESS` | Encode representation | — |

#### catcv_utf8_to_int

Convert a terminated UTF-8 representation to an integer using the specified format.
<span data-heading-badge="CATALYST_SUPPORTS_32BIT" data-heading-badge-background="#b4232c" data-heading-badge-color="#ffffff" title="Requires CATALYST_SUPPORTS_32BIT to be 1"></span>

```c
CATALYST_RESULT catcv_utf8_to_int(CATALYST_UTF8 utf8, CATCVLIB_FORMAT format, CATALYST_INT* value);
```

**Parameters:**

`utf8` — Valid non-null readable zero-terminated UTF-8 input.  
`format` — Radix, notation, and options; applicability is described in Usage Notes.  
`value` — Valid writable destination for the converted value.

**C++ equivalent:** `catalyst::utf8_to_int`.

**Context:** `0x0D`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x810D0101` | `ERROR_INVALID_ARGUMENT` | Reject format | Argument 1 (format) |
| `0x830D0200` | `ERROR_MALFORMED_INPUT` | Reject malformed representation | — |
| `0x800D0300` | `ERROR` | Magnitude exceeds the representable range | — |
| `0x000D0400` | `SUCCESS` | Decode representation | — |

#### catcv_int_to_utf8

Convert an integer to a terminated UTF-8 representation using the specified format and minimum digit count.
<span data-heading-badge="CATALYST_SUPPORTS_32BIT" data-heading-badge-background="#b4232c" data-heading-badge-color="#ffffff" title="Requires CATALYST_SUPPORTS_32BIT to be 1"></span>

```c
CATALYST_RESULT catcv_int_to_utf8(CATALYST_INT value, CATCVLIB_FORMAT format, CATALYST_NUINT precision, CATALYST_UTF8W utf8w, CATALYST_NUINT capacity);
```

**Parameters:**

`value` — Catalyst numeric value to format.  
`format` — Radix, notation, and options; applicability is described in Usage Notes.  
`precision` — Minimum digit count, excluding sign and prefix.  
`utf8w` — Valid non-null writable UTF-8 output buffer.  
`capacity` — Number of writable UTF-8 code units, including termination.

**C++ equivalent:** `catalyst::int_to_utf8`.

**Context:** `0x0E`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x810E0101` | `ERROR_INVALID_ARGUMENT` | Reject format | Argument 1 (format) |
| `0x900E0200` | `ERROR_BUFFER_OVERFLOW` | Output capacity insufficient | — |
| `0x000E0300` | `SUCCESS` | Encode representation | — |

#### catcv_utf8_to_uint

Convert a terminated UTF-8 representation to an unsigned integer using the specified format.
<span data-heading-badge="CATALYST_SUPPORTS_32BIT" data-heading-badge-background="#b4232c" data-heading-badge-color="#ffffff" title="Requires CATALYST_SUPPORTS_32BIT to be 1"></span>

```c
CATALYST_RESULT catcv_utf8_to_uint(CATALYST_UTF8 utf8, CATCVLIB_FORMAT format, CATALYST_UINT* value);
```

**Parameters:**

`utf8` — Valid non-null readable zero-terminated UTF-8 input.  
`format` — Radix, notation, and options; applicability is described in Usage Notes.  
`value` — Valid writable destination for the converted value.

**C++ equivalent:** `catalyst::utf8_to_uint`.

**Context:** `0x0F`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x810F0101` | `ERROR_INVALID_ARGUMENT` | Reject format | Argument 1 (format) |
| `0x830F0200` | `ERROR_MALFORMED_INPUT` | Reject malformed representation | — |
| `0x800F0300` | `ERROR` | Magnitude exceeds the representable range | — |
| `0x000F0400` | `SUCCESS` | Decode representation | — |

#### catcv_uint_to_utf8

Convert an unsigned integer to a terminated UTF-8 representation using the specified format and minimum digit count.
<span data-heading-badge="CATALYST_SUPPORTS_32BIT" data-heading-badge-background="#b4232c" data-heading-badge-color="#ffffff" title="Requires CATALYST_SUPPORTS_32BIT to be 1"></span>

```c
CATALYST_RESULT catcv_uint_to_utf8(CATALYST_UINT value, CATCVLIB_FORMAT format, CATALYST_NUINT precision, CATALYST_UTF8W utf8w, CATALYST_NUINT capacity);
```

**Parameters:**

`value` — Catalyst numeric value to format.  
`format` — Radix, notation, and options; applicability is described in Usage Notes.  
`precision` — Minimum digit count, excluding sign and prefix.  
`utf8w` — Valid non-null writable UTF-8 output buffer.  
`capacity` — Number of writable UTF-8 code units, including termination.

**C++ equivalent:** `catalyst::uint_to_utf8`.

**Context:** `0x10`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x81100101` | `ERROR_INVALID_ARGUMENT` | Reject format | Argument 1 (format) |
| `0x90100200` | `ERROR_BUFFER_OVERFLOW` | Output capacity insufficient | — |
| `0x00100300` | `SUCCESS` | Encode representation | — |

#### catcv_utf8_to_long

Convert a terminated UTF-8 representation to a long using the specified format.
<span data-heading-badge="CATALYST_SUPPORTS_64BIT" data-heading-badge-background="#b4232c" data-heading-badge-color="#ffffff" title="Requires CATALYST_SUPPORTS_64BIT to be 1"></span>

```c
CATALYST_RESULT catcv_utf8_to_long(CATALYST_UTF8 utf8, CATCVLIB_FORMAT format, CATALYST_LONG* value);
```

**Parameters:**

`utf8` — Valid non-null readable zero-terminated UTF-8 input.  
`format` — Radix, notation, and options; applicability is described in Usage Notes.  
`value` — Valid writable destination for the converted value.

**C++ equivalent:** `catalyst::utf8_to_long`.

**Context:** `0x11`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x81110101` | `ERROR_INVALID_ARGUMENT` | Reject format | Argument 1 (format) |
| `0x83110200` | `ERROR_MALFORMED_INPUT` | Reject malformed representation | — |
| `0x80110300` | `ERROR` | Magnitude exceeds the representable range | — |
| `0x00110400` | `SUCCESS` | Decode representation | — |

#### catcv_long_to_utf8

Convert a long to a terminated UTF-8 representation using the specified format and minimum digit count.
<span data-heading-badge="CATALYST_SUPPORTS_64BIT" data-heading-badge-background="#b4232c" data-heading-badge-color="#ffffff" title="Requires CATALYST_SUPPORTS_64BIT to be 1"></span>

```c
CATALYST_RESULT catcv_long_to_utf8(CATALYST_LONG value, CATCVLIB_FORMAT format, CATALYST_NUINT precision, CATALYST_UTF8W utf8w, CATALYST_NUINT capacity);
```

**Parameters:**

`value` — Catalyst numeric value to format.  
`format` — Radix, notation, and options; applicability is described in Usage Notes.  
`precision` — Minimum digit count, excluding sign and prefix.  
`utf8w` — Valid non-null writable UTF-8 output buffer.  
`capacity` — Number of writable UTF-8 code units, including termination.

**C++ equivalent:** `catalyst::long_to_utf8`.

**Context:** `0x12`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x81120101` | `ERROR_INVALID_ARGUMENT` | Reject format | Argument 1 (format) |
| `0x90120200` | `ERROR_BUFFER_OVERFLOW` | Output capacity insufficient | — |
| `0x00120300` | `SUCCESS` | Encode representation | — |

#### catcv_utf8_to_ulong

Convert a terminated UTF-8 representation to an unsigned long using the specified format.
<span data-heading-badge="CATALYST_SUPPORTS_64BIT" data-heading-badge-background="#b4232c" data-heading-badge-color="#ffffff" title="Requires CATALYST_SUPPORTS_64BIT to be 1"></span>

```c
CATALYST_RESULT catcv_utf8_to_ulong(CATALYST_UTF8 utf8, CATCVLIB_FORMAT format, CATALYST_ULONG* value);
```

**Parameters:**

`utf8` — Valid non-null readable zero-terminated UTF-8 input.  
`format` — Radix, notation, and options; applicability is described in Usage Notes.  
`value` — Valid writable destination for the converted value.

**C++ equivalent:** `catalyst::utf8_to_ulong`.

**Context:** `0x13`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x81130101` | `ERROR_INVALID_ARGUMENT` | Reject format | Argument 1 (format) |
| `0x83130200` | `ERROR_MALFORMED_INPUT` | Reject malformed representation | — |
| `0x80130300` | `ERROR` | Magnitude exceeds the representable range | — |
| `0x00130400` | `SUCCESS` | Decode representation | — |

#### catcv_ulong_to_utf8

Convert an unsigned long to a terminated UTF-8 representation using the specified format and minimum digit count.
<span data-heading-badge="CATALYST_SUPPORTS_64BIT" data-heading-badge-background="#b4232c" data-heading-badge-color="#ffffff" title="Requires CATALYST_SUPPORTS_64BIT to be 1"></span>

```c
CATALYST_RESULT catcv_ulong_to_utf8(CATALYST_ULONG value, CATCVLIB_FORMAT format, CATALYST_NUINT precision, CATALYST_UTF8W utf8w, CATALYST_NUINT capacity);
```

**Parameters:**

`value` — Catalyst numeric value to format.  
`format` — Radix, notation, and options; applicability is described in Usage Notes.  
`precision` — Minimum digit count, excluding sign and prefix.  
`utf8w` — Valid non-null writable UTF-8 output buffer.  
`capacity` — Number of writable UTF-8 code units, including termination.

**C++ equivalent:** `catalyst::ulong_to_utf8`.

**Context:** `0x14`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x81140101` | `ERROR_INVALID_ARGUMENT` | Reject format | Argument 1 (format) |
| `0x90140200` | `ERROR_BUFFER_OVERFLOW` | Output capacity insufficient | — |
| `0x00140300` | `SUCCESS` | Encode representation | — |

#### catcv_utf8_to_nint

Convert a terminated UTF-8 representation to a native-width signed integer using the specified format.

```c
CATALYST_RESULT catcv_utf8_to_nint(CATALYST_UTF8 utf8, CATCVLIB_FORMAT format, CATALYST_NINT* value);
```

**Parameters:**

`utf8` — Valid non-null readable zero-terminated UTF-8 input.  
`format` — Radix, notation, and options; applicability is described in Usage Notes.  
`value` — Valid writable destination for the converted value.

**C++ equivalent:** `catalyst::utf8_to_nint`.

**Context:** `0x1B`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x811B0101` | `ERROR_INVALID_ARGUMENT` | Reject format | Argument 1 (format) |
| `0x831B0200` | `ERROR_MALFORMED_INPUT` | Reject malformed representation | — |
| `0x801B0300` | `ERROR` | Magnitude exceeds the representable range | — |
| `0x001B0400` | `SUCCESS` | Decode representation | — |

#### catcv_nint_to_utf8

Convert a native-width signed integer to a terminated UTF-8 representation using the specified format and minimum digit count.

```c
CATALYST_RESULT catcv_nint_to_utf8(CATALYST_NINT value, CATCVLIB_FORMAT format, CATALYST_NUINT precision, CATALYST_UTF8W utf8w, CATALYST_NUINT capacity);
```

**Parameters:**

`value` — Catalyst numeric value to format.  
`format` — Radix, notation, and options; applicability is described in Usage Notes.  
`precision` — Minimum digit count, excluding sign and prefix.  
`utf8w` — Valid non-null writable UTF-8 output buffer.  
`capacity` — Number of writable UTF-8 code units, including termination.

**C++ equivalent:** `catalyst::nint_to_utf8`.

**Context:** `0x1C`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x811C0101` | `ERROR_INVALID_ARGUMENT` | Reject format | Argument 1 (format) |
| `0x901C0200` | `ERROR_BUFFER_OVERFLOW` | Output capacity insufficient | — |
| `0x001C0300` | `SUCCESS` | Encode representation | — |

#### catcv_utf8_to_nuint

Convert a terminated UTF-8 representation to a native-width unsigned integer using the specified format.

```c
CATALYST_RESULT catcv_utf8_to_nuint(CATALYST_UTF8 utf8, CATCVLIB_FORMAT format, CATALYST_NUINT* value);
```

**Parameters:**

`utf8` — Valid non-null readable zero-terminated UTF-8 input.  
`format` — Radix, notation, and options; applicability is described in Usage Notes.  
`value` — Valid writable destination for the converted value.

**C++ equivalent:** `catalyst::utf8_to_nuint`.

**Context:** `0x1D`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x811D0101` | `ERROR_INVALID_ARGUMENT` | Reject format | Argument 1 (format) |
| `0x831D0200` | `ERROR_MALFORMED_INPUT` | Reject malformed representation | — |
| `0x801D0300` | `ERROR` | Magnitude exceeds the representable range | — |
| `0x001D0400` | `SUCCESS` | Decode representation | — |

#### catcv_nuint_to_utf8

Convert a native-width unsigned integer to a terminated UTF-8 representation using the specified format and minimum digit count.

```c
CATALYST_RESULT catcv_nuint_to_utf8(CATALYST_NUINT value, CATCVLIB_FORMAT format, CATALYST_NUINT precision, CATALYST_UTF8W utf8w, CATALYST_NUINT capacity);
```

**Parameters:**

`value` — Catalyst numeric value to format.  
`format` — Radix, notation, and options; applicability is described in Usage Notes.  
`precision` — Minimum digit count, excluding sign and prefix.  
`utf8w` — Valid non-null writable UTF-8 output buffer.  
`capacity` — Number of writable UTF-8 code units, including termination.

**C++ equivalent:** `catalyst::nuint_to_utf8`.

**Context:** `0x1E`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x811E0101` | `ERROR_INVALID_ARGUMENT` | Reject format | Argument 1 (format) |
| `0x901E0200` | `ERROR_BUFFER_OVERFLOW` | Output capacity insufficient | — |
| `0x001E0300` | `SUCCESS` | Encode representation | — |

### Real numbers

#### catcv_utf8_to_single

Convert a terminated UTF-8 decimal representation to a single.
<span data-heading-badge="CATALYST_SUPPORTS_SINGLE" data-heading-badge-background="#b4232c" data-heading-badge-color="#ffffff" title="Requires CATALYST_SUPPORTS_SINGLE to be 1"></span>

```c
CATALYST_RESULT catcv_utf8_to_single(CATALYST_UTF8 utf8, CATALYST_SINGLE* value);
```

**Parameters:**

`utf8` — Valid non-null readable zero-terminated UTF-8 input.  
`value` — Valid writable destination for the converted value.

**C++ equivalent:** `catalyst::utf8_to_single`.

**Context:** `0x15`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x86150100` | `ERROR_SYSTEM_NOT_SUPPORTED` | Native IEEE 754 byte layout unrecognized | — |
| `0x83150200` | `ERROR_MALFORMED_INPUT` | Reject malformed representation | — |
| `0x80150300` | `ERROR` | Finite input rounds outside the nonzero representable range | — |
| `0x00150400` | `SUCCESS` | Decode representation | — |

#### catcv_single_to_utf8

Convert a single to a terminated UTF-8 representation using the specified format and precision.
<span data-heading-badge="CATALYST_SUPPORTS_SINGLE" data-heading-badge-background="#b4232c" data-heading-badge-color="#ffffff" title="Requires CATALYST_SUPPORTS_SINGLE to be 1"></span>

```c
CATALYST_RESULT catcv_single_to_utf8(CATALYST_SINGLE value, CATCVLIB_FORMAT format, CATALYST_NUINT precision, CATALYST_UTF8W utf8w, CATALYST_NUINT capacity);
```

**Parameters:**

`value` — Catalyst numeric value to format.  
`format` — Radix, notation, and options; applicability is described in Usage Notes.  
`precision` — Maximum significant or fractional digit count according to notation.  
`utf8w` — Valid non-null writable UTF-8 output buffer.  
`capacity` — Number of writable UTF-8 code units, including termination.

**C++ equivalent:** `catalyst::single_to_utf8`.

**Context:** `0x16`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x86160100` | `ERROR_SYSTEM_NOT_SUPPORTED` | Native IEEE 754 byte layout unrecognized | — |
| `0x81160201` | `ERROR_INVALID_ARGUMENT` | Reject format | Argument 1 (format) |
| `0x90160300` | `ERROR_BUFFER_OVERFLOW` | Output capacity insufficient | — |
| `0x00160400` | `SUCCESS` | Encode representation | — |

#### catcv_utf8_to_double

Convert a terminated UTF-8 decimal representation to a double.
<span data-heading-badge="CATALYST_SUPPORTS_DOUBLE" data-heading-badge-background="#b4232c" data-heading-badge-color="#ffffff" title="Requires CATALYST_SUPPORTS_DOUBLE to be 1"></span>

```c
CATALYST_RESULT catcv_utf8_to_double(CATALYST_UTF8 utf8, CATALYST_DOUBLE* value);
```

**Parameters:**

`utf8` — Valid non-null readable zero-terminated UTF-8 input.  
`value` — Valid writable destination for the converted value.

**C++ equivalent:** `catalyst::utf8_to_double`.

**Context:** `0x17`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x86170100` | `ERROR_SYSTEM_NOT_SUPPORTED` | Native IEEE 754 byte layout unrecognized | — |
| `0x83170200` | `ERROR_MALFORMED_INPUT` | Reject malformed representation | — |
| `0x80170300` | `ERROR` | Finite input rounds outside the nonzero representable range | — |
| `0x00170400` | `SUCCESS` | Decode representation | — |
| `0x86170500` | `ERROR_SYSTEM_NOT_SUPPORTED` | Addressable workspace unavailable | — |

#### catcv_double_to_utf8

Convert a double to a terminated UTF-8 representation using the specified format and precision.
<span data-heading-badge="CATALYST_SUPPORTS_DOUBLE" data-heading-badge-background="#b4232c" data-heading-badge-color="#ffffff" title="Requires CATALYST_SUPPORTS_DOUBLE to be 1"></span>

```c
CATALYST_RESULT catcv_double_to_utf8(CATALYST_DOUBLE value, CATCVLIB_FORMAT format, CATALYST_NUINT precision, CATALYST_UTF8W utf8w, CATALYST_NUINT capacity);
```

**Parameters:**

`value` — Catalyst numeric value to format.  
`format` — Radix, notation, and options; applicability is described in Usage Notes.  
`precision` — Maximum significant or fractional digit count according to notation.  
`utf8w` — Valid non-null writable UTF-8 output buffer.  
`capacity` — Number of writable UTF-8 code units, including termination.

**C++ equivalent:** `catalyst::double_to_utf8`.

**Context:** `0x18`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x86180100` | `ERROR_SYSTEM_NOT_SUPPORTED` | Native IEEE 754 byte layout unrecognized | — |
| `0x81180201` | `ERROR_INVALID_ARGUMENT` | Reject format | Argument 1 (format) |
| `0x90180300` | `ERROR_BUFFER_OVERFLOW` | Output capacity insufficient | — |
| `0x00180400` | `SUCCESS` | Encode representation | — |
| `0x86180500` | `ERROR_SYSTEM_NOT_SUPPORTED` | Addressable workspace unavailable | — |

### Hexadecimal

#### catcv_bytes_to_hex

Convert a byte sequence to a terminated UTF-8 hexadecimal representation.

```c
CATALYST_RESULT catcv_bytes_to_hex(const CATALYST_BYTE* bytes, CATALYST_NUINT length, CATALYST_UTF8W utf8w, CATALYST_NUINT capacity);
```

**Parameters:**

`bytes` — Valid non-null readable input containing length bytes.  
`length` — Number of input bytes.  
`utf8w` — Valid non-null writable UTF-8 output buffer.  
`capacity` — Number of writable UTF-8 code units, including termination.

**C++ equivalent:** `catalyst::bytes_to_hex`.

**Context:** `0x1F`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x901F0100` | `ERROR_BUFFER_OVERFLOW` | Output capacity insufficient | — |
| `0x001F0200` | `SUCCESS` | Encode representation | — |

#### catcv_hex_to_bytes

Convert a terminated UTF-8 hexadecimal representation to a byte sequence.

```c
CATALYST_RESULT catcv_hex_to_bytes(CATALYST_UTF8 utf8, CATALYST_BYTE* bytes, CATALYST_NUINT capacity, CATALYST_NUINT* produced);
```

**Parameters:**

`utf8` — Valid non-null readable zero-terminated UTF-8 input.  
`bytes` — Valid non-null writable byte buffer.  
`capacity` — Number of writable bytes.  
`produced` — Valid writable destination for the number of decoded bytes.

**C++ equivalent:** `catalyst::hex_to_bytes`.

**Context:** `0x20`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x83200100` | `ERROR_MALFORMED_INPUT` | Reject high hexadecimal digit | — |
| `0x83200200` | `ERROR_MALFORMED_INPUT` | Reject missing or invalid low hexadecimal digit | — |
| `0x90200300` | `ERROR_BUFFER_OVERFLOW` | Output capacity insufficient | — |
| `0x00200400` | `SUCCESS` | Decode representation | — |

### Base64

#### catcv_bytes_to_base64

Convert a byte sequence to a terminated UTF-8 Base64 representation.

```c
CATALYST_RESULT catcv_bytes_to_base64(const CATALYST_BYTE* bytes, CATALYST_NUINT length, CATALYST_UTF8W utf8w, CATALYST_NUINT capacity);
```

**Parameters:**

`bytes` — Valid non-null readable input containing length bytes.  
`length` — Number of input bytes.  
`utf8w` — Valid non-null writable UTF-8 output buffer.  
`capacity` — Number of writable UTF-8 code units, including termination.

**C++ equivalent:** `catalyst::bytes_to_base64`.

**Context:** `0x21`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x90210100` | `ERROR_BUFFER_OVERFLOW` | Output capacity insufficient | — |
| `0x00210200` | `SUCCESS` | Encode representation | — |

#### catcv_base64_to_bytes

Convert a terminated UTF-8 Base64 representation to a byte sequence.

```c
CATALYST_RESULT catcv_base64_to_bytes(CATALYST_UTF8 utf8, CATALYST_BYTE* bytes, CATALYST_NUINT capacity, CATALYST_NUINT* produced);
```

**Parameters:**

`utf8` — Valid non-null readable zero-terminated UTF-8 input.  
`bytes` — Valid non-null writable byte buffer.  
`capacity` — Number of writable bytes.  
`produced` — Valid writable destination for the number of decoded bytes.

**C++ equivalent:** `catalyst::base64_to_bytes`.

**Context:** `0x22`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x83220100` | `ERROR_MALFORMED_INPUT` | Reject invalid Base64 group or padding | — |
| `0x90220200` | `ERROR_BUFFER_OVERFLOW` | Output capacity insufficient | — |
| `0x00220300` | `SUCCESS` | Decode representation | — |
