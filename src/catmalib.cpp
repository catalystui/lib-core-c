#include "catmalib.hpp"
#include <math.h>

#if !CATALYST_SUPPORTS_DOUBLE
    #error "CATMALIB requires Catalyst binary64 support."
#endif

using namespace catalyst;

static const DOUBLE DOUBLE_MAX_FINITE = (DOUBLE) 1.7976931348623157e308;
static const DOUBLE TWO_PI = (DOUBLE) 6.283185307179586476925286766559;

static BOOL finite_number(DOUBLE value) {
    return value >= -DOUBLE_MAX_FINITE && value <= DOUBLE_MAX_FINITE ? TRUE : FALSE;
}

static BOOL valid_dimension(BYTE dimension) {
    return dimension >= 2 && dimension <= 4 ? TRUE : FALSE;
}

static BOOL finite_components(BYTE dimension, const DOUBLE* vector) {
    for (BYTE i = 0; i < dimension; ++i) {
        if (!finite_number(vector[i])) return FALSE;
    }
    return TRUE;
}

static void store_components(BYTE dimension, const DOUBLE* source, DOUBLE* output) {
    for (BYTE i = 0; i < dimension; ++i) output[i] = source[i];
}

static DOUBLE full_turn(ANGLE_UNIT unit) {
    if (unit == CATMALIB_ANGLE_DEGREES) return (DOUBLE) 360;
    if (unit == CATMALIB_ANGLE_GRADIANS) return (DOUBLE) 400;
    return TWO_PI;
}

static DOUBLE largest_magnitude(BYTE dimension, const DOUBLE* values) {
    DOUBLE scale = (DOUBLE) 0;
    for (BYTE i = 0; i < dimension; ++i) {
        const DOUBLE magnitude = values[i] < (DOUBLE) 0 ? -values[i] : values[i];
        if (magnitude > scale) scale = magnitude;
    }
    return scale;
}

static DOUBLE relative_length(BYTE dimension, const DOUBLE* values, DOUBLE scale) {
    DOUBLE sum = (DOUBLE) 0;
    for (BYTE i = 0; i < dimension; ++i) {
        const DOUBLE scaled = values[i] / scale;
        sum += scaled * scaled;
    }
    return ::sqrt(sum);
}

static DOUBLE normalize_angle(DOUBLE value, DOUBLE turn) {
    DOUBLE remainder = ::fmod(value, turn);
    if (remainder < (DOUBLE) 0) remainder += turn;
    return remainder == (DOUBLE) 0 || remainder >= turn ? (DOUBLE) 0 : remainder;
}

CATALYST_RESULT catma_range_init(CATALYST_DOUBLE minimum, CATALYST_BOOL minimum_exclusive, CATALYST_DOUBLE maximum, CATALYST_BOOL maximum_exclusive, CATMALIB_RANGE* range) {
    if (minimum != minimum) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x01, 0x01, 0);
    if (!(minimum <= maximum) || (minimum == maximum && (minimum_exclusive || maximum_exclusive))) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x01, 0x02, 2);
    range->minimum = minimum;
    range->maximum = maximum;
    range->minimum_exclusive = minimum_exclusive;
    range->maximum_exclusive = maximum_exclusive;
    return RESULT(STATUS_CODE_SUCCESS, 0x01, 0x03, 0);
}

CATALYST_BOOL catma_range_contains(const CATMALIB_RANGE* range, CATALYST_DOUBLE value) {
    const BOOL lower = (range->minimum_exclusive ? value > range->minimum : value >= range->minimum) ? TRUE : FALSE;
    const BOOL upper = (range->maximum_exclusive ? value < range->maximum : value <= range->maximum) ? TRUE : FALSE;
    return lower && upper ? TRUE : FALSE;
}

CATALYST_RESULT catma_vector_combine(CATMALIB_VECTOR_OPERATION operation, CATALYST_BYTE dimension, const CATALYST_DOUBLE* left, const CATALYST_DOUBLE* right, CATALYST_DOUBLE* output) {
    if (operation > CATMALIB_VECTOR_DIVIDE) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x02, 0x01, 0);
    if (!valid_dimension(dimension)) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x02, 0x02, 1);
    if (!finite_components(dimension, left)) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x02, 0x03, 2);
    if (!finite_components(dimension, right)) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x02, 0x04, 3);
    DOUBLE temporary[4];
    for (BYTE i = 0; i < dimension; ++i) {
        switch (operation) {
            case CATMALIB_VECTOR_ADD: temporary[i] = left[i] + right[i]; break;
            case CATMALIB_VECTOR_SUBTRACT: temporary[i] = left[i] - right[i]; break;
            case CATMALIB_VECTOR_MULTIPLY: temporary[i] = left[i] * right[i]; break;
            default:
                if (right[i] == (DOUBLE) 0) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x02, 0x05, 3);
                temporary[i] = left[i] / right[i];
                break;
        }
        if (!finite_number(temporary[i])) return RESULT(STATUS_CODE_ERROR, 0x02, 0x06, i);
    }
    store_components(dimension, temporary, output);
    return RESULT(STATUS_CODE_SUCCESS, 0x02, 0x07, 0);
}

CATALYST_RESULT catma_vector_scale(CATALYST_BYTE dimension, const CATALYST_DOUBLE* vector, CATALYST_DOUBLE factor, CATALYST_DOUBLE* output) {
    if (!valid_dimension(dimension)) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x03, 0x01, 0);
    if (!finite_components(dimension, vector)) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x03, 0x02, 1);
    if (!finite_number(factor)) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x03, 0x03, 2);
    DOUBLE temporary[4];
    for (BYTE i = 0; i < dimension; ++i) {
        temporary[i] = vector[i] * factor;
        if (!finite_number(temporary[i])) return RESULT(STATUS_CODE_ERROR, 0x03, 0x04, i);
    }
    store_components(dimension, temporary, output);
    return RESULT(STATUS_CODE_SUCCESS, 0x03, 0x05, 0);
}

CATALYST_RESULT catma_vector_lerp(CATALYST_BYTE dimension, const CATALYST_DOUBLE* left, const CATALYST_DOUBLE* right, CATALYST_DOUBLE position, CATALYST_DOUBLE* output) {
    if (!valid_dimension(dimension)) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x04, 0x01, 0);
    if (!finite_components(dimension, left)) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x04, 0x02, 1);
    if (!finite_components(dimension, right)) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x04, 0x03, 2);
    if (!finite_number(position)) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x04, 0x04, 3);
    DOUBLE temporary[4];
    for (BYTE i = 0; i < dimension; ++i) {
        if (position == (DOUBLE) 0 || left[i] == right[i]) {
            temporary[i] = left[i];
        } else if (position == (DOUBLE) 1) {
            temporary[i] = right[i];
        } else if ((left[i] < (DOUBLE) 0) != (right[i] < (DOUBLE) 0)) {
            temporary[i] = ((DOUBLE) 1 - position) * left[i] + position * right[i];
        } else {
            temporary[i] = left[i] + (right[i] - left[i]) * position;
        }
        if (!finite_number(temporary[i])) return RESULT(STATUS_CODE_ERROR, 0x04, 0x05, i);
    }
    store_components(dimension, temporary, output);
    return RESULT(STATUS_CODE_SUCCESS, 0x04, 0x06, 0);
}

CATALYST_RESULT catma_vector_dot(CATALYST_BYTE dimension, const CATALYST_DOUBLE* left, const CATALYST_DOUBLE* right, CATALYST_DOUBLE* output) {
    if (!valid_dimension(dimension)) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x05, 0x01, 0);
    if (!finite_components(dimension, left)) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x05, 0x02, 1);
    if (!finite_components(dimension, right)) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x05, 0x03, 2);
    DOUBLE sum = (DOUBLE) 0;
    for (BYTE i = 0; i < dimension; ++i) {
        const DOUBLE product = left[i] * right[i];
        if (!finite_number(product)) return RESULT(STATUS_CODE_ERROR, 0x05, 0x04, i);
        sum += product;
        if (!finite_number(sum)) return RESULT(STATUS_CODE_ERROR, 0x05, 0x05, i);
    }
    *output = sum;
    return RESULT(STATUS_CODE_SUCCESS, 0x05, 0x06, 0);
}

CATALYST_RESULT catma_vector_compare(CATALYST_BYTE dimension, const CATALYST_DOUBLE* left, const CATALYST_DOUBLE* right, CATMALIB_VECTOR_RELATIONS* output) {
    if (!valid_dimension(dimension)) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x06, 0x01, 0);
    if (!finite_components(dimension, left)) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x06, 0x02, 1);
    if (!finite_components(dimension, right)) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x06, 0x03, 2);
    VECTOR_RELATIONS relations = CATMALIB_VECTOR_LESS | CATMALIB_VECTOR_LESS_OR_EQUAL | CATMALIB_VECTOR_EQUAL | CATMALIB_VECTOR_GREATER_OR_EQUAL | CATMALIB_VECTOR_GREATER;
    for (BYTE i = 0; i < dimension; ++i) {
        if (left[i] < right[i]) {
            relations &= CATMALIB_VECTOR_LESS | CATMALIB_VECTOR_LESS_OR_EQUAL;
        } else if (left[i] > right[i]) {
            relations &= CATMALIB_VECTOR_GREATER | CATMALIB_VECTOR_GREATER_OR_EQUAL;
        } else {
            relations &= CATMALIB_VECTOR_LESS_OR_EQUAL | CATMALIB_VECTOR_EQUAL | CATMALIB_VECTOR_GREATER_OR_EQUAL;
        }
    }
    *output = relations;
    return RESULT(STATUS_CODE_SUCCESS, 0x06, 0x04, 0);
}

CATALYST_RESULT catma_angle_convert(CATALYST_DOUBLE value, CATMALIB_ANGLE_UNIT source_unit, CATMALIB_ANGLE_UNIT destination_unit, CATALYST_DOUBLE* output) {
    if (!finite_number(value)) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x07, 0x01, 0);
    if (source_unit > CATMALIB_ANGLE_GRADIANS) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x07, 0x02, 1);
    if (destination_unit > CATMALIB_ANGLE_GRADIANS) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x07, 0x03, 2);
    const DOUBLE result = value * (full_turn(destination_unit) / full_turn(source_unit));
    if (!finite_number(result)) return RESULT(STATUS_CODE_ERROR, 0x07, 0x04, 0);
    *output = result;
    return RESULT(STATUS_CODE_SUCCESS, 0x07, 0x05, 0);
}

CATALYST_RESULT catma_vector_distance(CATALYST_BYTE dimension, const CATALYST_DOUBLE* left, const CATALYST_DOUBLE* right, CATALYST_DOUBLE* output) {
    if (!valid_dimension(dimension)) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x08, 0x01, 0);
    if (!finite_components(dimension, left)) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x08, 0x02, 1);
    if (!finite_components(dimension, right)) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x08, 0x03, 2);
    DOUBLE delta[4];
    for (BYTE i = 0; i < dimension; ++i) {
        delta[i] = right[i] - left[i];
        if (!finite_number(delta[i])) return RESULT(STATUS_CODE_ERROR, 0x08, 0x04, i);
    }
    const DOUBLE scale = largest_magnitude(dimension, delta);
    const DOUBLE distance = scale == (DOUBLE) 0 ? (DOUBLE) 0 : scale * relative_length(dimension, delta, scale);
    if (!finite_number(distance)) return RESULT(STATUS_CODE_ERROR, 0x08, 0x05, 0);
    *output = distance;
    return RESULT(STATUS_CODE_SUCCESS, 0x08, 0x06, 0);
}

CATALYST_RESULT catma_vector_normalize(CATALYST_BYTE dimension, const CATALYST_DOUBLE* vector, CATALYST_DOUBLE* output) {
    if (!valid_dimension(dimension)) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x09, 0x01, 0);
    if (!finite_components(dimension, vector)) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x09, 0x02, 1);
    const DOUBLE scale = largest_magnitude(dimension, vector);
    DOUBLE temporary[4];
    if (scale == (DOUBLE) 0) {
        for (BYTE i = 0; i < dimension; ++i) temporary[i] = (DOUBLE) 0;
    } else {
        const DOUBLE length = relative_length(dimension, vector, scale);
        for (BYTE i = 0; i < dimension; ++i) temporary[i] = (vector[i] / scale) / length;
    }
    store_components(dimension, temporary, output);
    return RESULT(STATUS_CODE_SUCCESS, 0x09, 0x03, 0);
}

CATALYST_RESULT catma_angle_normalize(CATALYST_DOUBLE value, CATMALIB_ANGLE_UNIT unit, CATALYST_DOUBLE* output) {
    if (!finite_number(value)) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x0A, 0x01, 0);
    if (unit > CATMALIB_ANGLE_GRADIANS) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x0A, 0x02, 1);
    *output = normalize_angle(value, full_turn(unit));
    return RESULT(STATUS_CODE_SUCCESS, 0x0A, 0x03, 0);
}

CATALYST_RESULT catma_angle_quadrant(CATALYST_DOUBLE value, CATMALIB_ANGLE_UNIT unit, CATALYST_BYTE* output) {
    if (!finite_number(value)) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x0B, 0x01, 0);
    if (unit > CATMALIB_ANGLE_GRADIANS) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x0B, 0x02, 1);
    const DOUBLE turn = full_turn(unit);
    const DOUBLE positive = normalize_angle(value, turn);
    const DOUBLE quarter = turn / (DOUBLE) 4;
    if (positive < quarter) {
        *output = 1;
    } else if (positive < (DOUBLE) 2 * quarter) {
        *output = 2;
    } else if (positive < (DOUBLE) 3 * quarter) {
        *output = 3;
    } else {
        *output = 4;
    }
    return RESULT(STATUS_CODE_SUCCESS, 0x0B, 0x03, 0);
}

CATALYST_RESULT catma_angle_remainder(CATALYST_DOUBLE value, CATALYST_DOUBLE divisor, CATALYST_DOUBLE* output) {
    if (!finite_number(value)) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x0C, 0x01, 0);
    if (!finite_number(divisor) || divisor == (DOUBLE) 0) return RESULT(STATUS_CODE_ERROR_INVALID_ARGUMENT, 0x0C, 0x02, 1);
    *output = ::fmod(value, divisor);
    return RESULT(STATUS_CODE_SUCCESS, 0x0C, 0x03, 0);
}
