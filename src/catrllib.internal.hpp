#ifndef CATRLLIB_INTERNAL_HPP
#define CATRLLIB_INTERNAL_HPP
#include "catmmlib.hpp"
#include "catrllib.h"

namespace catalyst {

#if CATALYST_SUPPORTS_64BIT && TARGET_SIZEOF_VOID_P >= 2 && (defined(__GNUC__) || defined(__clang__)) && \
    ((defined(__aarch64__) && defined(__ARM_NEON)) || defined(__SSE2__)) && \
    defined(__BYTE_ORDER__) && defined(__ORDER_LITTLE_ENDIAN__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__ && \
    defined(__SIZEOF_LONG_LONG__) && __SIZEOF_LONG_LONG__ == 8
/* Compiler-native byte lanes are an optional acceleration, not an ABI type.
 * Each full vector is read within the live extent; masks retain memory order. */
typedef BYTE CATRL_BYTE_VECTOR __attribute__((vector_size(16)));

static inline NUINT catrl_find_vector(const BYTE* current, CATRL_BYTE_VECTOR pattern) {
    CATRL_BYTE_VECTOR data;
    __builtin_memcpy(&data, current, sizeof(data));
    CATRL_BYTE_VECTOR matches = (CATRL_BYTE_VECTOR) (data == pattern);
    ULONG low, high;
    __builtin_memcpy(&low, &matches, sizeof(low));
    __builtin_memcpy(&high, (const BYTE*) &matches + sizeof(low), sizeof(high));
    if (low != 0) return (NUINT) ((NUINT) __builtin_ctzll(low) / (NUINT) 8);
    if (high != 0) return (NUINT) ((NUINT) 8 + (NUINT) __builtin_ctzll(high) / (NUINT) 8);
    return (NUINT) 16;
}
#endif

/* A byte key search requires no key-width dispatch. The first byte is
 * checked directly; no word load reads beyond the established extent. */
static inline NUINT catrl_find_byte(const BYTE* current, NUINT count, BYTE first) {
    if (count == 0) return 0;
    if (current[0] == first) return 0;
    if (count <= (NUINT) 4) {
        if (count >= (NUINT) 2 && current[1] == first) return (NUINT) 1;
        if (count >= (NUINT) 3 && current[2] == first) return (NUINT) 2;
        if (count == (NUINT) 4 && current[3] == first) return (NUINT) 3;
        return count;
    }
    NUINT index = 0;
#if CATALYST_SUPPORTS_64BIT && TARGET_SIZEOF_VOID_P >= 2 && (defined(__GNUC__) || defined(__clang__)) && \
    ((defined(__aarch64__) && defined(__ARM_NEON)) || defined(__SSE2__)) && \
    defined(__BYTE_ORDER__) && defined(__ORDER_LITTLE_ENDIAN__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__ && \
    defined(__SIZEOF_LONG_LONG__) && __SIZEOF_LONG_LONG__ == 8
    if (count >= (NUINT) 16) {
        const CATRL_BYTE_VECTOR pattern = { first, first, first, first, first, first, first, first,
            first, first, first, first, first, first, first, first };
        const NUINT last = (NUINT) (count - (NUINT) 16);
        while (index < last) {
            NUINT found = catrl_find_vector(current + index, pattern);
            if (found != (NUINT) 16) return (NUINT) (index + found);
            if ((NUINT) (last - index) <= (NUINT) 16) break;
            index = (NUINT) (index + (NUINT) 16);
        }
        /* The final vector may overlap an already searched region, but
         * never reads beyond count or changes the first-match result. */
        NUINT found = catrl_find_vector(current + last, pattern);
        return found == (NUINT) 16 ? count : (NUINT) (last + found);
    }
#endif
#if CATALYST_SUPPORTS_64BIT || CATALYST_SUPPORTS_32BIT
    #if CATALYST_SUPPORTS_64BIT
    typedef ULONG CATRL_SEARCH_WORD;
    const CATRL_SEARCH_WORD ones = (CATRL_SEARCH_WORD) (CATALYST_ULONG_MAX / (ULONG) CATALYST_BYTE_MAX);
    #else
    typedef UINT CATRL_SEARCH_WORD;
    const CATRL_SEARCH_WORD ones = (CATRL_SEARCH_WORD) (CATALYST_UINT_MAX / (UINT) CATALYST_BYTE_MAX);
    #endif
    if (count >= (NUINT) sizeof(CATRL_SEARCH_WORD)) {
        const CATRL_SEARCH_WORD high = (CATRL_SEARCH_WORD) (ones << 7);
        const CATRL_SEARCH_WORD pattern = (CATRL_SEARCH_WORD) (ones * (CATRL_SEARCH_WORD) first);
        const NUINT width = (NUINT) sizeof(CATRL_SEARCH_WORD);
        const NUINT group = (NUINT) (width * (NUINT) 4);
        /* Four independent word tests share one branch in the miss path.
         * All loads are within the checked extent and need no alignment. */
        while ((NUINT) (count - index) >= group) {
            CATRL_SEARCH_WORD a, b, c, d;
    #if defined(__GNUC__) || defined(__clang__)
            __builtin_memcpy(&a, current, sizeof(a));
            __builtin_memcpy(&b, current + width, sizeof(b));
            __builtin_memcpy(&c, current + (NUINT) (width * (NUINT) 2), sizeof(c));
            __builtin_memcpy(&d, current + (NUINT) (width * (NUINT) 3), sizeof(d));
    #else
            for (BYTE i = 0; i < (BYTE) sizeof(a); ++i) {
                ((BYTE*) &a)[i] = current[i];
                ((BYTE*) &b)[i] = current[width + i];
                ((BYTE*) &c)[i] = current[(NUINT) (width * (NUINT) 2) + i];
                ((BYTE*) &d)[i] = current[(NUINT) (width * (NUINT) 3) + i];
            }
    #endif
            a ^= pattern; b ^= pattern; c ^= pattern; d ^= pattern;
            a = (CATRL_SEARCH_WORD) ((a - ones) & ~a & high);
            b = (CATRL_SEARCH_WORD) ((b - ones) & ~b & high);
            c = (CATRL_SEARCH_WORD) ((c - ones) & ~c & high);
            d = (CATRL_SEARCH_WORD) ((d - ones) & ~d & high);
            if ((a | b | c | d) != 0) {
                NUINT offset = 0;
                CATRL_SEARCH_WORD matches = a;
                if (matches == 0) {
                    offset = width; matches = b;
                    if (matches == 0) {
                        offset = (NUINT) (width * (NUINT) 2); matches = c;
                        if (matches == 0) {
                            offset = (NUINT) (width * (NUINT) 3); matches = d;
                        }
                    }
                }
                /* Borrow propagation cannot mark a byte before the first
                 * true match in little-endian memory order. */
    #if (defined(__GNUC__) || defined(__clang__)) && defined(__BYTE_ORDER__) && defined(__ORDER_LITTLE_ENDIAN__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
        #if CATALYST_SUPPORTS_64BIT && defined(__SIZEOF_LONG_LONG__) && __SIZEOF_LONG_LONG__ == 8
                return (NUINT) (index + offset + (NUINT) ((NUINT) __builtin_ctzll(matches) / (NUINT) 8));
        #elif !CATALYST_SUPPORTS_64BIT && CATALYST_SUPPORTS_32BIT && defined(__SIZEOF_INT__) && __SIZEOF_INT__ == 4
                return (NUINT) (index + offset + (NUINT) ((NUINT) __builtin_ctz(matches) / (NUINT) 8));
        #endif
    #endif
                for (NUINT i = 0; i < width; ++i) {
                    if (current[offset + i] == first) return (NUINT) (index + offset + i);
                }
            }
            current += group;
            index = (NUINT) (index + group);
        }
        /* Medium-sized collections and the tail of larger collections use
         * one word per test rather than four scalar byte comparisons. */
        while ((NUINT) (count - index) >= width) {
            CATRL_SEARCH_WORD word;
    #if defined(__GNUC__) || defined(__clang__)
            __builtin_memcpy(&word, current, sizeof(word));
    #else
            for (BYTE i = 0; i < (BYTE) sizeof(word); ++i) ((BYTE*) &word)[i] = current[i];
    #endif
            word ^= pattern;
            const CATRL_SEARCH_WORD matches = (CATRL_SEARCH_WORD) ((word - ones) & ~word & high);
            if (matches != 0) {
    #if (defined(__GNUC__) || defined(__clang__)) && defined(__BYTE_ORDER__) && defined(__ORDER_LITTLE_ENDIAN__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
        #if CATALYST_SUPPORTS_64BIT && defined(__SIZEOF_LONG_LONG__) && __SIZEOF_LONG_LONG__ == 8
                return (NUINT) (index + (NUINT) ((NUINT) __builtin_ctzll(matches) / (NUINT) 8));
        #elif !CATALYST_SUPPORTS_64BIT && CATALYST_SUPPORTS_32BIT && defined(__SIZEOF_INT__) && __SIZEOF_INT__ == 4
                return (NUINT) (index + (NUINT) ((NUINT) __builtin_ctz(matches) / (NUINT) 8));
        #endif
    #endif
                for (NUINT i = 0; i < width; ++i)
                    if (current[i] == first) return (NUINT) (index + i);
            }
            current += width;
            index = (NUINT) (index + width);
        }
    }
#endif
    while ((NUINT) (count - index) >= (NUINT) 4) {
        if (current[0] == first) return index;
        if (current[1] == first) return (NUINT) (index + (NUINT) 1);
        if (current[2] == first) return (NUINT) (index + (NUINT) 2);
        if (current[3] == first) return (NUINT) (index + (NUINT) 3);
        current += 4;
        index = (NUINT) (index + (NUINT) 4);
    }
    while (index < count) {
        if (*current++ == first) return index;
        ++index;
    }
    return count;
}

#if TARGET_SIZEOF_VOID_P > 1 && (defined(__GNUC__) || defined(__clang__))
/* Compare complete fixed-width elements through aligned Catalyst words.
 * Byte copies preserve unaligned access and either native byte order. */
template<typename WORD, BYTE Count>
static inline BOOL catrl_match_words(const BYTE* candidate, const WORD* key) {
    WORD value[Count];
    __builtin_memcpy(value, candidate, sizeof(value));
    for (BYTE i = 0; i < Count; ++i) {
        if (value[i] != key[i]) return FALSE;
    }
    return TRUE;
}

template<typename WORD, BYTE Count>
static inline BOOL catrl_equal_words(const BYTE* candidate, const BYTE* target) {
    WORD key[Count];
    __builtin_memcpy(key, target, sizeof(key));
    return catrl_match_words<WORD, Count>(candidate, key);
}

template<typename WORD, BYTE Count>
static inline NUINT catrl_find_words(const BYTE* current, NUINT count, const BYTE* target) {
    WORD key[Count];
    __builtin_memcpy(key, target, sizeof(key));
    const NUINT width = (NUINT) sizeof(key);
    for (NUINT index = 0; index < count; ++index) {
        if (catrl_match_words<WORD, Count>(current, key)) return index;
        current += width;
    }
    return count;
}
#endif

/* The arbitrary-width path retains the cheap first-byte rejection. */
static inline BOOL catrl_key_equal(const BYTE* candidate, const BYTE* target, NUINT size) {
    if (size == (NUINT) 1) return candidate[0] == target[0] ? TRUE : FALSE;
#if TARGET_SIZEOF_VOID_P > 1 && (defined(__GNUC__) || defined(__clang__))
    #if CATALYST_SUPPORTS_64BIT && TARGET_SIZEOF_VOID_P >= 8
    if (size == (NUINT) 8) return catrl_equal_words<ULONG, 1>(candidate, target);
    if (size == (NUINT) 16) return catrl_equal_words<ULONG, 2>(candidate, target);
    #elif CATALYST_SUPPORTS_32BIT && TARGET_SIZEOF_VOID_P >= 4
    if (size == (NUINT) 8) return catrl_equal_words<UINT, 2>(candidate, target);
    if (size == (NUINT) 16) return catrl_equal_words<UINT, 4>(candidate, target);
    #endif
    #if CATALYST_SUPPORTS_32BIT && TARGET_SIZEOF_VOID_P >= 4
    if (size == (NUINT) 4) return catrl_equal_words<UINT, 1>(candidate, target);
    #elif CATALYST_SUPPORTS_16BIT
    if (size == (NUINT) 4) return catrl_equal_words<USHORT, 2>(candidate, target);
    #endif
    #if CATALYST_SUPPORTS_16BIT
    if (size == (NUINT) 2) return catrl_equal_words<USHORT, 1>(candidate, target);
    #endif
#endif
    return candidate[0] == target[0] && catmm_equals(candidate + 1, target + 1, (NUINT) (size - (NUINT) 1)) ? TRUE : FALSE;
}

/* Nonzero size, count * size readable data bytes when count is nonzero, and size readable element bytes. Return count for absence; extents were checked when capacity was established. */
static inline NUINT catrl_find(POINTER data, NUINT count, NUINT size, POINTER element) {
    if (count == 0) return 0;
    const BYTE* current = (const BYTE*) data;
    const BYTE* target = (const BYTE*) element;
    const BYTE first = target[0];
    NUINT index = 0;
    if (size == (NUINT) 1) return catrl_find_byte(current, count, first);
#if TARGET_SIZEOF_VOID_P > 1 && (defined(__GNUC__) || defined(__clang__))
    /* Pointer-width elements can be compared as one exact-width Catalyst
     * word. Fixed-size byte copies preserve unaligned access and byte equality
     * on either endian; no pointer casts or wider representation are needed. */
    if (size == (NUINT) sizeof(NUINT)) {
        NUINT key;
        __builtin_memcpy(&key, target, sizeof(key));
        const NUINT width = (NUINT) sizeof(NUINT);
        while ((NUINT) (count - index) >= (NUINT) 4) {
            NUINT a, b, c, d;
            __builtin_memcpy(&a, current, sizeof(a));
            __builtin_memcpy(&b, current + width, sizeof(b));
            __builtin_memcpy(&c, current + (NUINT) (width * (NUINT) 2), sizeof(c));
            __builtin_memcpy(&d, current + (NUINT) (width * (NUINT) 3), sizeof(d));
            if (a == key) return index;
            if (b == key) return (NUINT) (index + (NUINT) 1);
            if (c == key) return (NUINT) (index + (NUINT) 2);
            if (d == key) return (NUINT) (index + (NUINT) 3);
            current += (NUINT) (width * (NUINT) 4);
            index = (NUINT) (index + (NUINT) 4);
        }
        while (index < count) {
            NUINT candidate;
            __builtin_memcpy(&candidate, current, sizeof(candidate));
            if (candidate == key) return index;
            current += width;
            ++index;
        }
        return count;
    }
    #if CATALYST_SUPPORTS_64BIT && TARGET_SIZEOF_VOID_P >= 8
    if (size == (NUINT) 16) return catrl_find_words<ULONG, 2>(current, count, target);
    #elif CATALYST_SUPPORTS_32BIT && TARGET_SIZEOF_VOID_P >= 4
    if (size == (NUINT) 8) return catrl_find_words<UINT, 2>(current, count, target);
    if (size == (NUINT) 16) return catrl_find_words<UINT, 4>(current, count, target);
    #endif
    #if CATALYST_SUPPORTS_32BIT && TARGET_SIZEOF_VOID_P >= 4
    if (size == (NUINT) 4) return catrl_find_words<UINT, 1>(current, count, target);
    #elif CATALYST_SUPPORTS_16BIT
    if (size == (NUINT) 4) return catrl_find_words<USHORT, 2>(current, count, target);
    #endif
    #if CATALYST_SUPPORTS_16BIT
    if (size == (NUINT) 2) return catrl_find_words<USHORT, 1>(current, count, target);
    #endif
#endif
    while (index < count) {
        if (current[0] == first && catmm_equals(current + 1, target + 1, (NUINT) (size - (NUINT) 1))) return index;
        current += size;
        ++index;
    }
    return count;
}

/* Store one small element without a general-purpose transfer call. All input
 * and output bytes obey the same non-overlap contract as catmm_copy. */
static inline void catrl_store(POINTERW destination, POINTER source, NUINT size) {
    BYTE* output = (BYTE*) destination;
    const BYTE* input = (const BYTE*) source;
    if (size == (NUINT) 1) {
        output[0] = input[0];
    } else if (size == (NUINT) 2) {
        output[0] = input[0];
        output[1] = input[1];
    } else if (size == (NUINT) 4) {
#if defined(__GNUC__) || defined(__clang__)
        __builtin_memcpy(output, input, 4);
#else
        for (BYTE i = 0; i < (BYTE) 4; ++i) output[i] = input[i];
#endif
#if defined(__GNUC__) || defined(__clang__)
    } else if (size == (NUINT) 8) {
        __builtin_memcpy(output, input, 8);
    } else if (size == (NUINT) 16) {
        __builtin_memcpy(output, input, 16);
#else
    } else if (size == (NUINT) 8) {
        for (BYTE i = 0; i < (BYTE) 8; ++i) output[i] = input[i];
#endif
    } else {
        catmm_copy(destination, source, size);
    }
}

/* An absent element, readable external source and one reserved slot. */
static inline void catrl_set_append_known(CATRLLIB_SET* set, POINTER element) {
    catrl_store((BYTE*) set->data + (NUINT) (set->cardinality * set->size), element, set->size);
    ++set->cardinality;
}

/* The caller has established that index is an occupied slot. */
static inline POINTERW catrl_pool_slot(const CATRLLIB_POOL* pool, NUINT index) {
    return (BYTE*) pool->data + (NUINT) (index * pool->size);
}

/* Append to a reserved Array slot using its established element size. */
static inline void catrl_array_append(CATRLLIB_ARRAY* array, POINTER element, NUINT size) {
    catrl_store((BYTE*) array->data + (NUINT) (array->length * size), element, size);
    ++array->length;
}

/* Remove a live Array element using its established element size. */
static inline void catrl_array_remove_at(CATRLLIB_ARRAY* array, NUINT index, NUINT size) {
    --array->length;
    if (index < array->length) {
        BYTE* destination = (BYTE*) array->data + (NUINT) (index * size);
        catmm_move(destination, destination + size, (NUINT) ((array->length - index) * size));
    }
}

/* Append to a reserved Queue slot using its established element size. */
static inline void catrl_queue_push_back(CATRLLIB_QUEUE* queue, POINTER element, NUINT size) {
    NUINT remaining = (NUINT) (queue->capacity - queue->head);
    NUINT tail = queue->length < remaining
        ? (NUINT) (queue->head + queue->length)
        : (NUINT) (queue->length - remaining);
    catrl_store((BYTE*) queue->data + (NUINT) (tail * size), element, size);
    ++queue->length;
}

/* Remove the first Queue element, if present, using its established element size. */
static inline BOOL catrl_queue_pop_front(CATRLLIB_QUEUE* queue, POINTERW output, NUINT size) {
    if (queue->length == 0) return FALSE;
    catrl_store(output, (const BYTE*) queue->data + (NUINT) (queue->head * size), size);
    --queue->length;
    ++queue->head;
    if (queue->length == 0 || queue->head == queue->capacity) queue->head = 0;
    return TRUE;
}

/* Distinct key, readable external key/value and one reserved slot. */
static inline void catrl_map_append_known(CATRLLIB_MAP* map, POINTER key, POINTER value) {
    catrl_store((BYTE*) map->keys + (NUINT) (map->cardinality * map->ksize), key, map->ksize);
    catrl_store((BYTE*) map->values + (NUINT) (map->cardinality * map->vsize), value, map->vsize);
    ++map->cardinality;
}

/* Remove a resolved live slot. No search and no allocation. */
static inline void catrl_map_remove_at(CATRLLIB_MAP* map, NUINT index) {
    --map->cardinality;
    if (index != map->cardinality) {
        catrl_store((BYTE*) map->keys + (NUINT) (index * map->ksize), (const BYTE*) map->keys + (NUINT) (map->cardinality * map->ksize), map->ksize);
        catrl_store((BYTE*) map->values + (NUINT) (index * map->vsize), (const BYTE*) map->values + (NUINT) (map->cardinality * map->vsize), map->vsize);
    }
}

} /* namespace catalyst */
#endif /* CATRLLIB_INTERNAL_HPP */
