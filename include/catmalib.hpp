#ifndef CATMALIB_HPP
#define CATMALIB_HPP
#include "catalyst.hpp"
#include "catmalib.h"

namespace catalyst {

#if CATALYST_SUPPORTS_DOUBLE
typedef ::CATMALIB_RANGE NUMBER_RANGE;
typedef ::CATMALIB_VECTOR_OPERATION VECTOR_OPERATION;
typedef ::CATMALIB_VECTOR_RELATIONS VECTOR_RELATIONS;
typedef ::CATMALIB_ANGLE_UNIT ANGLE_UNIT;

static const VECTOR_OPERATION VECTOR_ADD = ::CATMALIB_VECTOR_ADD;
static const VECTOR_OPERATION VECTOR_SUBTRACT = ::CATMALIB_VECTOR_SUBTRACT;
static const VECTOR_OPERATION VECTOR_MULTIPLY = ::CATMALIB_VECTOR_MULTIPLY;
static const VECTOR_OPERATION VECTOR_DIVIDE = ::CATMALIB_VECTOR_DIVIDE;
static const VECTOR_RELATIONS VECTOR_LESS = ::CATMALIB_VECTOR_LESS;
static const VECTOR_RELATIONS VECTOR_LESS_OR_EQUAL = ::CATMALIB_VECTOR_LESS_OR_EQUAL;
static const VECTOR_RELATIONS VECTOR_EQUAL = ::CATMALIB_VECTOR_EQUAL;
static const VECTOR_RELATIONS VECTOR_GREATER_OR_EQUAL = ::CATMALIB_VECTOR_GREATER_OR_EQUAL;
static const VECTOR_RELATIONS VECTOR_GREATER = ::CATMALIB_VECTOR_GREATER;
static const ANGLE_UNIT ANGLE_RADIANS = ::CATMALIB_ANGLE_RADIANS;
static const ANGLE_UNIT ANGLE_DEGREES = ::CATMALIB_ANGLE_DEGREES;
static const ANGLE_UNIT ANGLE_GRADIANS = ::CATMALIB_ANGLE_GRADIANS;

/** Construct a range with independent endpoint exclusions. */
inline RESULT range_init(DOUBLE minimum, BOOL minimum_exclusive, DOUBLE maximum, BOOL maximum_exclusive, NUMBER_RANGE* range) {
    return ::catma_range_init(minimum, minimum_exclusive, maximum, maximum_exclusive, range);
}

/** Determine whether a value belongs to a range. */
inline BOOL range_contains(const NUMBER_RANGE* range, DOUBLE value) {
    return ::catma_range_contains(range, value);
}

/** Apply a componentwise operation to two vectors. */
inline RESULT vector_combine(VECTOR_OPERATION operation, BYTE dimension, const DOUBLE* left, const DOUBLE* right, DOUBLE* output) {
    return ::catma_vector_combine(operation, dimension, left, right, output);
}

/** Multiply every component of a vector by a factor. */
inline RESULT vector_scale(BYTE dimension, const DOUBLE* vector, DOUBLE factor, DOUBLE* output) {
    return ::catma_vector_scale(dimension, vector, factor, output);
}

/** Interpolate or extrapolate corresponding vector components. */
inline RESULT vector_lerp(BYTE dimension, const DOUBLE* left, const DOUBLE* right, DOUBLE position, DOUBLE* output) {
    return ::catma_vector_lerp(dimension, left, right, position, output);
}

/** Calculate the dot product of two vectors. */
inline RESULT vector_dot(BYTE dimension, const DOUBLE* left, const DOUBLE* right, DOUBLE* output) {
    return ::catma_vector_dot(dimension, left, right, output);
}

/** Report the relations that hold componentwise for two vectors. */
inline RESULT vector_compare(BYTE dimension, const DOUBLE* left, const DOUBLE* right, VECTOR_RELATIONS* output) {
    return ::catma_vector_compare(dimension, left, right, output);
}

/** Convert a finite angle without normalizing its turns. */
inline RESULT angle_convert(DOUBLE value, ANGLE_UNIT source_unit, ANGLE_UNIT destination_unit, DOUBLE* output) {
    return ::catma_angle_convert(value, source_unit, destination_unit, output);
}

/** Calculate the Euclidean distance between two vectors. */
inline RESULT vector_distance(BYTE dimension, const DOUBLE* left, const DOUBLE* right, DOUBLE* output) {
    return ::catma_vector_distance(dimension, left, right, output);
}

/** Normalize a vector while preserving a zero vector as zero. */
inline RESULT vector_normalize(BYTE dimension, const DOUBLE* vector, DOUBLE* output) {
    return ::catma_vector_normalize(dimension, vector, output);
}

/** Normalize a finite angle to zero through one turn, excluding the upper endpoint. */
inline RESULT angle_normalize(DOUBLE value, ANGLE_UNIT unit, DOUBLE* output) {
    return ::catma_angle_normalize(value, unit, output);
}

/** Find the quadrant of a finite angle with each axis starting its quadrant. */
inline RESULT angle_quadrant(DOUBLE value, ANGLE_UNIT unit, BYTE* output) {
    return ::catma_angle_quadrant(value, unit, output);
}

/** Find the signed remainder of angles expressed in the same unit. */
inline RESULT angle_remainder(DOUBLE value, DOUBLE divisor, DOUBLE* output) {
    return ::catma_angle_remainder(value, divisor, output);
}

#endif
}
#endif /* CATMALIB_HPP */
