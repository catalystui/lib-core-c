# CATMALIB

**Headers:** `catmalib.h`, `catmalib.hpp`  
**C++ namespace:** `catalyst`  
**Library:** `catma`  
**Dependencies:** `<math.h>` `sqrt` and `fmod`; system math linkage on Unix where separate.

## Usage Notes

CATMALIB is an optional mathematical utility library, not a foundational numeric definition. Enable `CATALYST_CORE_BUILD_MATH` and link `Catalyst::catma_static` or `Catalyst::catma_shared`. The declarations require `CATALYST_SUPPORTS_DOUBLE`. This module accepts ordinary nontrapping binary64 arithmetic. Component inputs and scalar operands are finite unless otherwise specified. Vector pointers name arrays of at least the stated dimension. Writable outputs must be valid. A writable vector array may alias either input; output elements beyond its dimension are not written. Rounding and underflow follow the target's ordinary binary64 arithmetic. Reporting follows [FDEFSPEC](https://catalystui.org/specifications/languages/fdefspec/); any reporting failure leaves the corresponding output unchanged.

## Summary

### Types

- [`CATMALIB_RANGE`](#catmalib_range)
- [`CATMALIB_VECTOR_OPERATION`](#catmalib_vector_operation)
- [`CATMALIB_VECTOR_RELATIONS`](#catmalib_vector_relations)
- [`CATMALIB_ANGLE_UNIT`](#catmalib_angle_unit)

### Functions

- [`catma_range_init`](#catma_range_init)
- [`catma_range_contains`](#catma_range_contains)
- [`catma_vector_combine`](#catma_vector_combine)
- [`catma_vector_scale`](#catma_vector_scale)
- [`catma_vector_lerp`](#catma_vector_lerp)
- [`catma_vector_dot`](#catma_vector_dot)
- [`catma_vector_compare`](#catma_vector_compare)
- [`catma_angle_convert`](#catma_angle_convert)
- [`catma_vector_distance`](#catma_vector_distance)
- [`catma_vector_normalize`](#catma_vector_normalize)
- [`catma_angle_normalize`](#catma_angle_normalize)
- [`catma_angle_quadrant`](#catma_angle_quadrant)
- [`catma_angle_remainder`](#catma_angle_remainder)

## Types

### CATMALIB_RANGE

Stores a range of ordered values with independent endpoint exclusions.

```c
typedef struct CATMALIB_RANGE {
    CATALYST_DOUBLE minimum;
    CATALYST_DOUBLE maximum;
    CATALYST_BOOL minimum_exclusive;
    CATALYST_BOOL maximum_exclusive;
} CATMALIB_RANGE;
```

**Fields:** `minimum` and `maximum` are ordered endpoints; each `*_exclusive` flag excludes just that endpoint.  
**C++ equivalent:** `catalyst::NUMBER_RANGE`

### CATMALIB_VECTOR_OPERATION

Identifies a componentwise vector operation.

```c
typedef CATALYST_BYTE CATMALIB_VECTOR_OPERATION;
enum {
    CATMALIB_VECTOR_ADD = 0x00,
    CATMALIB_VECTOR_SUBTRACT = 0x01,
    CATMALIB_VECTOR_MULTIPLY = 0x02,
    CATMALIB_VECTOR_DIVIDE = 0x03
};
```

**C++ equivalent:** `catalyst::VECTOR_OPERATION`

### CATMALIB_VECTOR_RELATIONS

Describes which comparisons are true of every corresponding component.

```c
typedef CATALYST_BYTE CATMALIB_VECTOR_RELATIONS;
enum {
    CATMALIB_VECTOR_LESS = 0x01,
    CATMALIB_VECTOR_LESS_OR_EQUAL = 0x02,
    CATMALIB_VECTOR_EQUAL = 0x04,
    CATMALIB_VECTOR_GREATER_OR_EQUAL = 0x08,
    CATMALIB_VECTOR_GREATER = 0x10
};
```

**C++ equivalent:** `catalyst::VECTOR_RELATIONS`

### CATMALIB_ANGLE_UNIT

Identifies an angle unit.

```c
typedef CATALYST_BYTE CATMALIB_ANGLE_UNIT;
enum {
    CATMALIB_ANGLE_RADIANS = 0x00,
    CATMALIB_ANGLE_DEGREES = 0x01,
    CATMALIB_ANGLE_GRADIANS = 0x02
};
```

**C++ equivalent:** `catalyst::ANGLE_UNIT`

## Functions

### catma_range_init

```c
CATALYST_RESULT catma_range_init(CATALYST_DOUBLE minimum, CATALYST_BOOL minimum_exclusive, CATALYST_DOUBLE maximum, CATALYST_BOOL maximum_exclusive, CATMALIB_RANGE* range);
```

Equal endpoints are allowed only when both are included. Either bound may be infinite.

**Parameters:**  
`minimum`: Lower bound; NaN is invalid.  
`minimum_exclusive`: Whether the lower bound is excluded.  
`maximum`: Upper bound; NaN and inverted or empty-exclusive bounds are invalid.  
`maximum_exclusive`: Whether the upper bound is excluded.  
`range`: Writable range object; unchanged on failure.

**Context:** `0x01`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x81010100` | Invalid argument | `0x01`, Argument failed its documented validation. | `0x00`, `minimum` |
| `0x81010202` | Invalid argument | `0x02`, Argument failed its documented validation. | `0x02`, `maximum` |
| `0x00010300` | Success | `0x03`, Output stored. | — |

### catma_range_contains

```c
CATALYST_BOOL catma_range_contains(const CATMALIB_RANGE* range, CATALYST_DOUBLE value);
```

Tests each endpoint independently.

**Parameters:**  
`range`: Readable initialized range.  
`value`: Candidate value; NaN is outside every range.

**Returns:** `CATALYST_TRUE` when the value lies within the endpoints, otherwise `CATALYST_FALSE`.

### catma_vector_combine

```c
CATALYST_RESULT catma_vector_combine(CATMALIB_VECTOR_OPERATION operation, CATALYST_BYTE dimension, const CATALYST_DOUBLE* left, const CATALYST_DOUBLE* right, CATALYST_DOUBLE* output);
```

Each output coordinate uses the corresponding pair. A zero divisor is an invalid right operand.

**Parameters:**  
`operation`: Known CATMALIB_VECTOR_OPERATION value.  
`dimension`: Number of components: exactly 2, 3, or 4.  
`left`: Readable array of finite components.  
`right`: Readable array of finite components.  
`output`: Writable result storage; unchanged on failure.

**Context:** `0x02`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x81020100` | Invalid argument | `0x01`, Argument failed its documented validation. | `0x00`, `operation` |
| `0x81020201` | Invalid argument | `0x02`, Argument failed its documented validation. | `0x01`, `dimension` |
| `0x81020302` | Invalid argument | `0x03`, Argument failed its documented validation. | `0x02`, `left` |
| `0x81020403` | Invalid argument | `0x04`, Argument failed its documented validation. | `0x03`, `right` |
| `0x81020503` | Invalid argument | `0x05`, Argument failed its documented validation. | `0x03`, `right` |
| `0x800206NN` | Unrepresentable calculation | `0x06`, An intermediate or output is not finite. | Zero-based component index (`0x00` through dimension minus one). |
| `0x00020700` | Success | `0x07`, Output stored. | — |

### catma_vector_scale

```c
CATALYST_RESULT catma_vector_scale(CATALYST_BYTE dimension, const CATALYST_DOUBLE* vector, CATALYST_DOUBLE factor, CATALYST_DOUBLE* output);
```

A factor of zero produces a zero vector.

**Parameters:**  
`dimension`: Number of components: exactly 2, 3, or 4.  
`vector`: Readable array of finite components.  
`factor`: Finite multiplier.  
`output`: Writable result storage; unchanged on failure.

**Context:** `0x03`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x81030100` | Invalid argument | `0x01`, Argument failed its documented validation. | `0x00`, `dimension` |
| `0x81030201` | Invalid argument | `0x02`, Argument failed its documented validation. | `0x01`, `vector` |
| `0x81030302` | Invalid argument | `0x03`, Argument failed its documented validation. | `0x02`, `factor` |
| `0x800304NN` | Unrepresentable calculation | `0x04`, An intermediate or output is not finite. | Zero-based component index (`0x00` through dimension minus one). |
| `0x00030500` | Success | `0x05`, Output stored. | — |

### catma_vector_lerp

```c
CATALYST_RESULT catma_vector_lerp(CATALYST_BYTE dimension, const CATALYST_DOUBLE* left, const CATALYST_DOUBLE* right, CATALYST_DOUBLE position, CATALYST_DOUBLE* output);
```

Uses the left endpoint at position zero and the right endpoint at one. Positions outside that interval extrapolate.

**Parameters:**  
`dimension`: Number of components: exactly 2, 3, or 4.  
`left`: Readable array of finite components.  
`right`: Readable array of finite components.  
`position`: Finite interpolation position; not clamped.  
`output`: Writable result storage; unchanged on failure.

**Context:** `0x04`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x81040100` | Invalid argument | `0x01`, Argument failed its documented validation. | `0x00`, `dimension` |
| `0x81040201` | Invalid argument | `0x02`, Argument failed its documented validation. | `0x01`, `left` |
| `0x81040302` | Invalid argument | `0x03`, Argument failed its documented validation. | `0x02`, `right` |
| `0x81040403` | Invalid argument | `0x04`, Argument failed its documented validation. | `0x03`, `position` |
| `0x800405NN` | Unrepresentable calculation | `0x05`, An intermediate or output is not finite. | Zero-based component index (`0x00` through dimension minus one). |
| `0x00040600` | Success | `0x06`, Output stored. | — |

### catma_vector_dot

```c
CATALYST_RESULT catma_vector_dot(CATALYST_BYTE dimension, const CATALYST_DOUBLE* left, const CATALYST_DOUBLE* right, CATALYST_DOUBLE* output);
```

Forms products and adds them in component order. A non-finite intermediate fails, even if a wider accumulation might cancel it.

**Parameters:**  
`dimension`: Number of components: exactly 2, 3, or 4.  
`left`: Readable array of finite components.  
`right`: Readable array of finite components.  
`output`: Writable result storage; unchanged on failure.

**Context:** `0x05`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x81050100` | Invalid argument | `0x01`, Argument failed its documented validation. | `0x00`, `dimension` |
| `0x81050201` | Invalid argument | `0x02`, Argument failed its documented validation. | `0x01`, `left` |
| `0x81050302` | Invalid argument | `0x03`, Argument failed its documented validation. | `0x02`, `right` |
| `0x800504NN` | Unrepresentable calculation | `0x04`, An intermediate or output is not finite. | Zero-based component index (`0x00` through dimension minus one). |
| `0x800505NN` | Unrepresentable calculation | `0x05`, An intermediate or output is not finite. | Zero-based component index (`0x00` through dimension minus one). |
| `0x00050600` | Success | `0x06`, Output stored. | — |

### catma_vector_compare

```c
CATALYST_RESULT catma_vector_compare(CATALYST_BYTE dimension, const CATALYST_DOUBLE* left, const CATALYST_DOUBLE* right, CATMALIB_VECTOR_RELATIONS* output);
```

For equal vectors, less-or-equal, equal, and greater-or-equal are all true. Mixed ascending and descending components may leave no relation set.

**Parameters:**  
`dimension`: Number of components: exactly 2, 3, or 4.  
`left`: Readable array of finite components.  
`right`: Readable array of finite components.  
`output`: Writable result storage; unchanged on failure.

**Context:** `0x06`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x81060100` | Invalid argument | `0x01`, Argument failed its documented validation. | `0x00`, `dimension` |
| `0x81060201` | Invalid argument | `0x02`, Argument failed its documented validation. | `0x01`, `left` |
| `0x81060302` | Invalid argument | `0x03`, Argument failed its documented validation. | `0x02`, `right` |
| `0x00060400` | Success | `0x04`, Output stored. | — |

### catma_angle_convert

```c
CATALYST_RESULT catma_angle_convert(CATALYST_DOUBLE value, CATMALIB_ANGLE_UNIT source_unit, CATMALIB_ANGLE_UNIT destination_unit, CATALYST_DOUBLE* output);
```

One turn is 2π radians, 360 degrees, or 400 gradians. Conversion does not wrap the result. Gradians convert to degrees with the correct factor of 0.9.

**Parameters:**  
`value`: Finite value in the source unit.  
`source_unit`: Known source unit.  
`destination_unit`: Known destination unit.  
`output`: Writable result storage; unchanged on failure.

**Context:** `0x07`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x81070100` | Invalid argument | `0x01`, Argument failed its documented validation. | `0x00`, `value` |
| `0x81070201` | Invalid argument | `0x02`, Argument failed its documented validation. | `0x01`, `source_unit` |
| `0x81070302` | Invalid argument | `0x03`, Argument failed its documented validation. | `0x02`, `destination_unit` |
| `0x80070400` | Unrepresentable calculation | `0x04`, An intermediate or output is not finite. | — |
| `0x00070500` | Success | `0x05`, Output stored. | — |

### catma_vector_distance

```c
CATALYST_RESULT catma_vector_distance(CATALYST_BYTE dimension, const CATALYST_DOUBLE* left, const CATALYST_DOUBLE* right, CATALYST_DOUBLE* output);
```

Measures the length of the displacement using the greatest component magnitude as a scale. A displacement or length outside binary64 fails.

**Parameters:**  
`dimension`: Number of components: exactly 2, 3, or 4.  
`left`: Readable array of finite components.  
`right`: Readable array of finite components.  
`output`: Writable result storage; unchanged on failure.

**Context:** `0x08`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x81080100` | Invalid argument | `0x01`, Argument failed its documented validation. | `0x00`, `dimension` |
| `0x81080201` | Invalid argument | `0x02`, Argument failed its documented validation. | `0x01`, `left` |
| `0x81080302` | Invalid argument | `0x03`, Argument failed its documented validation. | `0x02`, `right` |
| `0x800804NN` | Unrepresentable calculation | `0x04`, An intermediate or output is not finite. | Zero-based component index (`0x00` through dimension minus one). |
| `0x80080500` | Unrepresentable calculation | `0x05`, An intermediate or output is not finite. | — |
| `0x00080600` | Success | `0x06`, Output stored. | — |

### catma_vector_normalize

```c
CATALYST_RESULT catma_vector_normalize(CATALYST_BYTE dimension, const CATALYST_DOUBLE* vector, CATALYST_DOUBLE* output);
```

Scales before taking the length to avoid squaring very large or small input components. A zero vector produces zero components.

**Parameters:**  
`dimension`: Number of components: exactly 2, 3, or 4.  
`vector`: Readable array of finite components.  
`output`: Writable result storage; unchanged on failure.

**Context:** `0x09`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x81090100` | Invalid argument | `0x01`, Argument failed its documented validation. | `0x00`, `dimension` |
| `0x81090201` | Invalid argument | `0x02`, Argument failed its documented validation. | `0x01`, `vector` |
| `0x00090300` | Success | `0x03`, Output stored. | — |

### catma_angle_normalize

```c
CATALYST_RESULT catma_angle_normalize(CATALYST_DOUBLE value, CATMALIB_ANGLE_UNIT unit, CATALYST_DOUBLE* output);
```

Produces the interval from zero inclusive to one turn exclusive in the requested unit. Exact turns produce positive zero.

**Parameters:**  
`value`: Finite value in the given unit.  
`unit`: Unit of both the input and output.  
`output`: Writable result storage; unchanged on failure.

**Context:** `0x0A`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x810A0100` | Invalid argument | `0x01`, Argument failed its documented validation. | `0x00`, `value` |
| `0x810A0201` | Invalid argument | `0x02`, Argument failed its documented validation. | `0x01`, `unit` |
| `0x000A0300` | Success | `0x03`, Output stored. | — |

### catma_angle_quadrant

```c
CATALYST_RESULT catma_angle_quadrant(CATALYST_DOUBLE value, CATMALIB_ANGLE_UNIT unit, CATALYST_BYTE* output);
```

The positive initial axis begins quadrant 1; successive exact quarter turns begin quadrants 2, 3, and 4.

**Parameters:**  
`value`: Finite value in the given unit.  
`unit`: Unit of the input.  
`output`: Writable quadrant (1 through 4); unchanged on failure.

**Context:** `0x0B`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x810B0100` | Invalid argument | `0x01`, Argument failed its documented validation. | `0x00`, `value` |
| `0x810B0201` | Invalid argument | `0x02`, Argument failed its documented validation. | `0x01`, `unit` |
| `0x000B0300` | Success | `0x03`, Output stored. | — |

### catma_angle_remainder

```c
CATALYST_RESULT catma_angle_remainder(CATALYST_DOUBLE value, CATALYST_DOUBLE divisor, CATALYST_DOUBLE* output);
```

Uses the sign of the dividend and does not normalize into a turn.

**Parameters:**  
`value`: Finite dividend.  
`divisor`: Finite, nonzero divisor in the same units as the dividend.  
`output`: Writable result storage; unchanged on failure.

**Context:** `0x0C`

**Results:**

| Result | Status | Operation | Detail |
| --- | --- | --- | --- |
| `0x810C0100` | Invalid argument | `0x01`, Argument failed its documented validation. | `0x00`, `value` |
| `0x810C0201` | Invalid argument | `0x02`, Argument failed its documented validation. | `0x01`, `divisor` |
| `0x000C0300` | Success | `0x03`, Output stored. | — |
