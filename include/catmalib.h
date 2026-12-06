#ifndef CATMALIB_H
#define CATMALIB_H
#include "catalyst.h"
#ifdef __cplusplus
extern "C" {
#endif

#if defined(_WIN32) || defined(__CYGWIN__)
    #if defined(CATMALIB_EXPORTS)
        #define CATMALIB_API __declspec(dllexport)
    #elif defined(CATMALIB_USE_DLL)
        #define CATMALIB_API __declspec(dllimport)
    #else
        #define CATMALIB_API
    #endif
#else
    #define CATMALIB_API
#endif

#if CATALYST_SUPPORTS_DOUBLE

/** Stores a range of ordered values with independent endpoint exclusions. */
typedef struct CATMALIB_RANGE {
    CATALYST_DOUBLE minimum;
    CATALYST_DOUBLE maximum;
    CATALYST_BOOL minimum_exclusive;
    CATALYST_BOOL maximum_exclusive;
} CATMALIB_RANGE;

/** Identifies a componentwise vector operation. */
typedef CATALYST_BYTE CATMALIB_VECTOR_OPERATION;
enum {
    CATMALIB_VECTOR_ADD = 0x00,
    CATMALIB_VECTOR_SUBTRACT = 0x01,
    CATMALIB_VECTOR_MULTIPLY = 0x02,
    CATMALIB_VECTOR_DIVIDE = 0x03
};

/** Describes which comparisons are true of every corresponding component. */
typedef CATALYST_BYTE CATMALIB_VECTOR_RELATIONS;
enum {
    CATMALIB_VECTOR_LESS = 0x01,
    CATMALIB_VECTOR_LESS_OR_EQUAL = 0x02,
    CATMALIB_VECTOR_EQUAL = 0x04,
    CATMALIB_VECTOR_GREATER_OR_EQUAL = 0x08,
    CATMALIB_VECTOR_GREATER = 0x10
};

/** Identifies an angle unit. */
typedef CATALYST_BYTE CATMALIB_ANGLE_UNIT;
enum {
    CATMALIB_ANGLE_RADIANS = 0x00,
    CATMALIB_ANGLE_DEGREES = 0x01,
    CATMALIB_ANGLE_GRADIANS = 0x02
};

/** Construct a range with independent endpoint exclusions. */
CATMALIB_API CATALYST_RESULT catma_range_init(CATALYST_DOUBLE minimum, CATALYST_BOOL minimum_exclusive, CATALYST_DOUBLE maximum, CATALYST_BOOL maximum_exclusive, CATMALIB_RANGE* range);

/** Determine whether a value belongs to a range. */
CATMALIB_API CATALYST_BOOL catma_range_contains(const CATMALIB_RANGE* range, CATALYST_DOUBLE value);

/** Apply a componentwise operation to two vectors. */
CATMALIB_API CATALYST_RESULT catma_vector_combine(CATMALIB_VECTOR_OPERATION operation, CATALYST_BYTE dimension, const CATALYST_DOUBLE* left, const CATALYST_DOUBLE* right, CATALYST_DOUBLE* output);

/** Multiply every component of a vector by a factor. */
CATMALIB_API CATALYST_RESULT catma_vector_scale(CATALYST_BYTE dimension, const CATALYST_DOUBLE* vector, CATALYST_DOUBLE factor, CATALYST_DOUBLE* output);

/** Interpolate or extrapolate corresponding vector components. */
CATMALIB_API CATALYST_RESULT catma_vector_lerp(CATALYST_BYTE dimension, const CATALYST_DOUBLE* left, const CATALYST_DOUBLE* right, CATALYST_DOUBLE position, CATALYST_DOUBLE* output);

/** Calculate the dot product of two vectors. */
CATMALIB_API CATALYST_RESULT catma_vector_dot(CATALYST_BYTE dimension, const CATALYST_DOUBLE* left, const CATALYST_DOUBLE* right, CATALYST_DOUBLE* output);

/** Report the relations that hold componentwise for two vectors. */
CATMALIB_API CATALYST_RESULT catma_vector_compare(CATALYST_BYTE dimension, const CATALYST_DOUBLE* left, const CATALYST_DOUBLE* right, CATMALIB_VECTOR_RELATIONS* output);

/** Convert a finite angle without normalizing its turns. */
CATMALIB_API CATALYST_RESULT catma_angle_convert(CATALYST_DOUBLE value, CATMALIB_ANGLE_UNIT source_unit, CATMALIB_ANGLE_UNIT destination_unit, CATALYST_DOUBLE* output);

/** Calculate the Euclidean distance between two vectors. */
CATMALIB_API CATALYST_RESULT catma_vector_distance(CATALYST_BYTE dimension, const CATALYST_DOUBLE* left, const CATALYST_DOUBLE* right, CATALYST_DOUBLE* output);

/** Normalize a vector while preserving a zero vector as zero. */
CATMALIB_API CATALYST_RESULT catma_vector_normalize(CATALYST_BYTE dimension, const CATALYST_DOUBLE* vector, CATALYST_DOUBLE* output);

/** Normalize a finite angle to zero through one turn, excluding the upper endpoint. */
CATMALIB_API CATALYST_RESULT catma_angle_normalize(CATALYST_DOUBLE value, CATMALIB_ANGLE_UNIT unit, CATALYST_DOUBLE* output);

/** Find the quadrant of a finite angle with each axis starting its quadrant. */
CATMALIB_API CATALYST_RESULT catma_angle_quadrant(CATALYST_DOUBLE value, CATMALIB_ANGLE_UNIT unit, CATALYST_BYTE* output);

/** Find the signed remainder of angles expressed in the same unit. */
CATMALIB_API CATALYST_RESULT catma_angle_remainder(CATALYST_DOUBLE value, CATALYST_DOUBLE divisor, CATALYST_DOUBLE* output);

#endif

#ifdef __cplusplus
}
#endif
#endif /* CATMALIB_H */
