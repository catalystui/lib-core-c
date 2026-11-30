#include "catrllib.internal.hpp"

using namespace catalyst;

/* Contexts originally follow public declaration order; later extensions retain existing context assignments.
 * Set expand/shrink/free: 06/07/08; Map expand/shrink/free: 10/11/12;
 * Array expand/shrink/free: 1B/1C/1D; File get/free: 1F/20; Stream init/next/free: 21/22/23.
 *
 * Reporting sites:
 * Single-buffer expand: 01 no-op, 02 extent overflow, 03 resize failure, 04 success.
 * Single-buffer shrink: 01 no-op, 02 resize failure, 03 success.
 * Single-buffer free: 01 no-op, 02 release failure, 03 success.
 * Map expand: 01 no-op, 02 key overflow, 03 value overflow, 04 key resize failure, 05 value resize failure, 06 success.
 * Map shrink: 01 no-op, 02 key resize failure, 03 value resize failure, 04 success.
 * Map free: 01 key release failure, 02 value release failure, 03 no-op, 04 success.
 * File free: 01 no-op, 02 metadata release failure, 03 data release failure, 04 success.
 * File get: 01 callback result. Stream result sites are assigned with its implementation below.
 * Dependency status/detail are retained except where Stream optimization failures are reported as warnings. Callback context/operation are replaced; Stream producer argument indices are mapped at its boundary.
 */

/* Checked allocation extents, spare insertion slots, and valid direct indices bound count/offset arithmetic without relying on wider promotions. */

/* Single-buffer collections share identical lifecycle contracts. Callers
 * supply valid initialized fields, nonzero element size, and their fixed
 * public method context. No structure casts or changes to public layouts. */
static inline RESULT catrl_grow_storage(POINTERW* data, NUINT extent) {
    return *data == 0 ? catmm_heap_alloc(data, extent) : catmm_heap_realloc(data, extent);
}

static inline NUINT catrl_shrink_capacity(NUINT capacity, NUINT count) {
    NUINT target = (NUINT) (capacity / (NUINT) 2);
    return target < count ? count : target;
}

static inline RESULT catrl_buffer_expand(POINTERW* data, NUINT size, NUINT* current, NUINT capacity, CONTEXT_CODE context) {
    if (capacity <= *current) {
        return RESULT(STATUS_CODE_SUCCESS_NOOP, context, 0x01, 0);
    }
    if (capacity > (NUINT) (CATALYST_NUINT_MAX / size)) {
        return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, context, 0x02, 0);
    }
    RESULT resize = catrl_grow_storage(data, (NUINT) (capacity * size));
    if (!status_code_is_success(resize.status)) {
        return RESULT(resize.status, context, 0x03, resize.detail);
    }
    *current = capacity;
    return RESULT(STATUS_CODE_SUCCESS, context, 0x04, 0);
}

static inline RESULT catrl_buffer_shrink(POINTERW* data, NUINT size, NUINT* current, NUINT count, CONTEXT_CODE context) {
    NUINT capacity = catrl_shrink_capacity(*current, count);
    if (capacity == *current) {
        return RESULT(STATUS_CODE_SUCCESS_NOOP, context, 0x01, 0);
    }
    RESULT resize = catmm_heap_realloc(data, (NUINT) (capacity * size));
    if (!status_code_is_success(resize.status)) {
        return RESULT(resize.status, context, 0x02, resize.detail);
    }
    *current = capacity;
    return RESULT(STATUS_CODE_SUCCESS, context, 0x03, 0);
}

static inline RESULT catrl_buffer_free(POINTERW* data, NUINT* count, NUINT* capacity, CONTEXT_CODE context) {
    if (*data == 0) {
        return RESULT(STATUS_CODE_SUCCESS_NOOP, context, 0x01, 0);
    }
    RESULT release = catmm_heap_free(*data);
    if (!status_code_is_success(release.status)) {
        return RESULT(release.status, context, 0x02, release.detail);
    }
    *data = 0;
    *count = 0;
    *capacity = 0;
    return RESULT(STATUS_CODE_SUCCESS, context, 0x03, 0);
}

/* -------------------------------------------------------------------------------------------------
 * C API :: SET OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

void catrl_set_init(CATRLLIB_SET* set, CATALYST_NUINT size) {
    set->data = 0;
    set->size = size;
    set->cardinality = 0;
    set->capacity = 0;
}

CATALYST_BOOL catrl_set_add(CATRLLIB_SET* set, CATMMLIB_POINTER element) {
    if (catrl_find(set->data, set->cardinality, set->size, element) != set->cardinality) return FALSE;
    catrl_set_append_known(set, element);
    return TRUE;
}

CATALYST_BOOL catrl_set_remove(CATRLLIB_SET* set, CATMMLIB_POINTER element) {
    NUINT index = catrl_find(set->data, set->cardinality, set->size, element);
    if (index == set->cardinality) return FALSE;
    --set->cardinality;
    if (index != set->cardinality) {
        catrl_store((BYTE*) set->data + (NUINT) (index * set->size), (const BYTE*) set->data + (NUINT) (set->cardinality * set->size), set->size);
    }
    return TRUE;
}

CATALYST_BOOL catrl_set_contains(const CATRLLIB_SET* set, CATMMLIB_POINTER element) {
    return catrl_find(set->data, set->cardinality, set->size, element) != set->cardinality ? TRUE : FALSE;
}

void catrl_set_clear(CATRLLIB_SET* set) {
    set->cardinality = 0;
}

CATALYST_RESULT catrl_set_expand(CATRLLIB_SET* set, CATALYST_NUINT capacity) {
    return catrl_buffer_expand(&set->data, set->size, &set->capacity, capacity, 0x06);
}

CATALYST_RESULT catrl_set_shrink(CATRLLIB_SET* set) {
    return catrl_buffer_shrink(&set->data, set->size, &set->capacity, set->cardinality, 0x07);
}

CATALYST_RESULT catrl_set_free(CATRLLIB_SET* set) {
    return catrl_buffer_free(&set->data, &set->cardinality, &set->capacity, 0x08);
}

/* -------------------------------------------------------------------------------------------------
 * C API :: MAP OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

void catrl_map_init(CATRLLIB_MAP* map, CATALYST_NUINT ksize, CATALYST_NUINT vsize) {
    map->keys = 0;
    map->values = 0;
    map->ksize = ksize;
    map->vsize = vsize;
    map->cardinality = 0;
    map->capacity = 0;
}

CATALYST_BOOL catrl_map_add(CATRLLIB_MAP* map, CATMMLIB_POINTER key, CATMMLIB_POINTER value) {
    if (catrl_find(map->keys, map->cardinality, map->ksize, key) != map->cardinality) return FALSE;
    catrl_map_append_known(map, key, value);
    return TRUE;
}

CATALYST_BOOL catrl_map_remove(CATRLLIB_MAP* map, CATMMLIB_POINTER key) {
    NUINT index = catrl_find(map->keys, map->cardinality, map->ksize, key);
    if (index == map->cardinality) return FALSE;
    catrl_map_remove_at(map, index);
    return TRUE;
}

CATALYST_BOOL catrl_map_contains(const CATRLLIB_MAP* map, CATMMLIB_POINTER key) {
    return catrl_find(map->keys, map->cardinality, map->ksize, key) != map->cardinality ? TRUE : FALSE;
}

CATMMLIB_POINTERW catrl_map_get(CATRLLIB_MAP* map, CATMMLIB_POINTER key) {
    NUINT index = catrl_find(map->keys, map->cardinality, map->ksize, key);
    if (index == map->cardinality) return 0;
    return (BYTE*) map->values + (NUINT) (index * map->vsize);
}

CATALYST_BOOL catrl_map_set(CATRLLIB_MAP* map, CATMMLIB_POINTER key, CATMMLIB_POINTER value) {
    NUINT index = catrl_find(map->keys, map->cardinality, map->ksize, key);
    if (index == map->cardinality) return FALSE;
    catrl_store((BYTE*) map->values + (NUINT) (index * map->vsize), value, map->vsize);
    return TRUE;
}

void catrl_map_clear(CATRLLIB_MAP* map) {
    map->cardinality = 0;
}

CATALYST_RESULT catrl_map_expand(CATRLLIB_MAP* map, CATALYST_NUINT capacity) {
    if (capacity <= map->capacity) {
        return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x10, 0x01, 0);
    }
    if (capacity > (NUINT) (CATALYST_NUINT_MAX / map->ksize)) {
        return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x10, 0x02, 0);
    }
    if (capacity > (NUINT) (CATALYST_NUINT_MAX / map->vsize)) {
        return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x10, 0x03, 0);
    }
    RESULT keys = catrl_grow_storage(&map->keys, (NUINT) (capacity * map->ksize));
    if (!status_code_is_success(keys.status)) {
        return RESULT(keys.status, 0x10, 0x04, keys.detail);
    }
    /* Commit the logical capacity only when both buffers can hold it. If the
     * second resize fails, the larger key buffer is still owned by the map.
     */
    RESULT values = catrl_grow_storage(&map->values, (NUINT) (capacity * map->vsize));
    if (!status_code_is_success(values.status)) {
        return RESULT(values.status, 0x10, 0x05, values.detail);
    }
    map->capacity = capacity;
    return RESULT(STATUS_CODE_SUCCESS, 0x10, 0x06, 0);
}

CATALYST_RESULT catrl_map_shrink(CATRLLIB_MAP* map) {
    NUINT capacity = catrl_shrink_capacity(map->capacity, map->cardinality);
    if (capacity == map->capacity) {
        return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x11, 0x01, 0);
    }
    RESULT keys = catmm_heap_realloc(&map->keys, (NUINT) (capacity * map->ksize));
    if (!status_code_is_success(keys.status)) {
        return RESULT(keys.status, 0x11, 0x02, keys.detail);
    }
    /* Publish the smaller safe capacity before the second fallible resize.
     * Both buffers still contain every live pair on either outcome.
     */
    map->capacity = capacity;
    RESULT values = catmm_heap_realloc(&map->values, (NUINT) (capacity * map->vsize));
    if (!status_code_is_success(values.status)) {
        return RESULT(values.status, 0x11, 0x03, values.detail);
    }
    return RESULT(STATUS_CODE_SUCCESS, 0x11, 0x04, 0);
}

CATALYST_RESULT catrl_map_free(CATRLLIB_MAP* map) {
    if (map->keys == 0 && map->values == 0) {
        return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x12, 0x03, 0);
    }
    if (map->keys != 0) {
        RESULT keys = catmm_heap_free(map->keys);
        if (!status_code_is_success(keys.status)) {
            return RESULT(keys.status, 0x12, 0x01, keys.detail);
        }
        map->keys = 0;
        map->cardinality = 0;
        map->capacity = 0;
    }
    if (map->values != 0) {
        RESULT values = catmm_heap_free(map->values);
        if (!status_code_is_success(values.status)) {
            return RESULT(values.status, 0x12, 0x02, values.detail);
        }
        map->values = 0;
    }
    return RESULT(STATUS_CODE_SUCCESS, 0x12, 0x04, 0);
}

/* -------------------------------------------------------------------------------------------------
 * C API :: ARRAY OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

void catrl_array_init(CATRLLIB_ARRAY* array, CATALYST_NUINT size) {
    array->data = 0;
    array->size = size;
    array->length = 0;
    array->capacity = 0;
}

void catrl_array_add(CATRLLIB_ARRAY* array, CATMMLIB_POINTER element) {
    catrl_array_append(array, element, array->size);
}

void catrl_array_insert(CATRLLIB_ARRAY* array, CATALYST_NUINT index, CATMMLIB_POINTER element) {
    /* The shift precedes the input copy; element is outside this Array's storage. */
    BYTE* destination = (BYTE*) array->data + (NUINT) (index * array->size);
    if (index < array->length) {
        catmm_move(destination + array->size, destination, (NUINT) ((array->length - index) * array->size));
    }
    catrl_store(destination, element, array->size);
    ++array->length;
}

void catrl_array_remove(CATRLLIB_ARRAY* array, CATALYST_NUINT index) {
    catrl_array_remove_at(array, index, array->size);
}

CATALYST_BOOL catrl_array_contains(const CATRLLIB_ARRAY* array, CATMMLIB_POINTER element) {
    return catrl_find(array->data, array->length, array->size, element) != array->length ? TRUE : FALSE;
}

CATMMLIB_POINTERW catrl_array_get(CATRLLIB_ARRAY* array, CATALYST_NUINT index) {
    return (BYTE*) array->data + (NUINT) (index * array->size);
}

void catrl_array_set(CATRLLIB_ARRAY* array, CATALYST_NUINT index, CATMMLIB_POINTER element) {
    catrl_store((BYTE*) array->data + (NUINT) (index * array->size), element, array->size);
}

void catrl_array_clear(CATRLLIB_ARRAY* array) {
    array->length = 0;
}

CATALYST_RESULT catrl_array_expand(CATRLLIB_ARRAY* array, CATALYST_NUINT capacity) {
    return catrl_buffer_expand(&array->data, array->size, &array->capacity, capacity, 0x1B);
}

CATALYST_RESULT catrl_array_shrink(CATRLLIB_ARRAY* array) {
    return catrl_buffer_shrink(&array->data, array->size, &array->capacity, array->length, 0x1C);
}

CATALYST_RESULT catrl_array_free(CATRLLIB_ARRAY* array) {
    return catrl_buffer_free(&array->data, &array->length, &array->capacity, 0x1D);
}

/* -------------------------------------------------------------------------------------------------
 * C API :: FILE OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

void catrl_file_init(CATRLLIB_FILE* file, CATRLLIB_ARRAY* metadata, CATRLLIB_ARRAY* data, CATALYST_RESULT (*resolver)(const CATRLLIB_FILE*, CATALYST_NUINT, CATRLLIB_ARRAY*)) {
    file->metadata = *metadata;
    file->data = *data;
    file->resolver = resolver;
    catrl_array_init(metadata, metadata->size);
    catrl_array_init(data, data->size);
}

CATALYST_RESULT catrl_file_get(const CATRLLIB_FILE* file, CATALYST_NUINT index, CATRLLIB_ARRAY* output) {
    RESULT resolution = file->resolver(file, index, output);
    return RESULT(resolution.status, 0x1F, 0x01, resolution.detail);
}

CATALYST_RESULT catrl_file_free(CATRLLIB_FILE* file) {
    if (file->metadata.data == 0 && file->data.data == 0 && file->resolver == 0) {
        return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x20, 0x01, 0);
    }
    RESULT metadata = catrl_array_free(&file->metadata);
    if (!status_code_is_success(metadata.status)) {
        return RESULT(metadata.status, 0x20, 0x02, metadata.detail);
    }
    RESULT data = catrl_array_free(&file->data);
    if (!status_code_is_success(data.status)) {
        return RESULT(data.status, 0x20, 0x03, data.detail);
    }
    file->resolver = 0;
    return RESULT(STATUS_CODE_SUCCESS, 0x20, 0x04, 0);
}

/* -------------------------------------------------------------------------------------------------
 * C API :: STREAM OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/* Bookkeeping follows ssize aligned producer bytes. Copy metadata through aligned locals; trailing alignment and native pointer representations are not assumed. Chunks retain CATMMLIB fundamental alignment. */
typedef struct CATRLLIB_STREAM_CHUNK {
    POINTERW data;
    NUINT capacity;
} CATRLLIB_STREAM_CHUNK;

typedef struct CATRLLIB_STREAM_MEMORY {
    NUINT cursor;
    NUINT lifetime;
} CATRLLIB_STREAM_MEMORY;

/* Copy fixed-size private descriptors through aligned locals. Compiler
 * constant-size byte copies avoid the general transfer dispatch on warm
 * calls; other compilers use the existing CATMMLIB operation. Both
 * regions are valid, non-overlapping extents of Size bytes. */
template<NUINT Size>
static inline void catrl_stream_copy(POINTERW output, POINTER input) {
#if defined(__GNUC__) || defined(__clang__)
    __builtin_memcpy(output, input, Size);
#else
    catmm_copy(output, input, Size);
#endif
}

/* Retained chunks and one scratch slot form a ring. The cursor always
 * identifies the scratch slot; publication advances it to the oldest chunk. */
static inline BYTE* catrl_stream_slot(BYTE* bookkeeping, NUINT index) {
    return bookkeeping + (NUINT) sizeof(CATRLLIB_STREAM_MEMORY) + (NUINT) (index * (NUINT) sizeof(CATRLLIB_STREAM_CHUNK));
}

/* Result operations: init 01 private extent overflow, 02 state extent overflow, 03 slot extent overflow, 04 allocation failure, 05 success; next 01 required growth failure, 02 rejected managed chunk, 03 producer outcome, 04 optional shrink warning (detail = dependency status), 05 fatal shrink failure (status/detail retained); free 01 no-op, 02 slot release failure, 03 spare release failure, 04 state release failure, 05 success. */

/* Requires unused stream storage, nonzero lifetime, and callable next; ssize may be zero. Failure leaves a freed Stream. Producers may access only ssize state bytes and the supplied csize chunk bytes, without changing Stream fields or reentering it. */
CATALYST_RESULT catrl_stream_init(CATRLLIB_STREAM* stream, CATALYST_NUINT ssize, CATALYST_NUINT lifetime, CATALYST_RESULT (*next)(CATRLLIB_STREAM*, CATMMLIB_POINTERW, CATALYST_NUINT)) {
    stream->state = 0;
    stream->ssize = 0;
    stream->next = 0;
    if (sizeof(CATRLLIB_STREAM_CHUNK) > CATALYST_NUINT_MAX || sizeof(CATRLLIB_STREAM_MEMORY) > CATALYST_NUINT_MAX - sizeof(CATRLLIB_STREAM_CHUNK)) {
        return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x21, 0x01, 0);
    }
    NUINT headerSize = (NUINT) (sizeof(CATRLLIB_STREAM_MEMORY) + sizeof(CATRLLIB_STREAM_CHUNK));
    NUINT slotSize = (NUINT) sizeof(CATRLLIB_STREAM_CHUNK);
    if (ssize > (NUINT) (CATALYST_NUINT_MAX - headerSize)) {
        return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x21, 0x02, 0);
    }
    NUINT prefix = (NUINT) (ssize + headerSize);
    if (lifetime > (NUINT) ((NUINT) (CATALYST_NUINT_MAX - prefix) / slotSize)) {
        return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x21, 0x03, 0);
    }
    RESULT allocation = catmm_heap_alloc(&stream->state, (NUINT) (prefix + (NUINT) (lifetime * slotSize)));
    if (!status_code_is_success(allocation.status)) {
        return RESULT(allocation.status, 0x21, 0x04, allocation.detail);
    }
    stream->ssize = ssize;
    stream->next = next;
    CATRLLIB_STREAM_MEMORY memory;
    memory.lifetime = lifetime;
    memory.cursor = 0;
    BYTE* bookkeeping = (BYTE*) stream->state + ssize;
    catrl_stream_copy<(NUINT) sizeof(CATRLLIB_STREAM_MEMORY)>(bookkeeping, &memory);
    /* Zero-filled storage need not represent null pointers. */
    CATRLLIB_STREAM_CHUNK empty = {0, 0};
    for (NUINT index = 0; index <= lifetime; ++index) {
        catrl_stream_copy<(NUINT) sizeof(CATRLLIB_STREAM_CHUNK)>(catrl_stream_slot(bookkeeping, index), &empty);
    }
    return RESULT(STATUS_CODE_SUCCESS, 0x21, 0x05, 0);
}

/* Requires an active Stream and output slot outside its object and allocations. Only producer SUCCESS promises all csize bytes and publishes a chunk; all other producer outcomes preserve output/lifetimes. Producer state is not rolled back. Post-publication shrink diagnostics leave output valid and lifetimes advanced, including fatal diagnostics. */
CATALYST_RESULT catrl_stream_next(CATRLLIB_STREAM* stream, CATALYST_NUINT csize, CATMMLIB_POINTERW* output) {
    CATRLLIB_STREAM_MEMORY memory;
    BYTE* bookkeeping = (BYTE*) stream->state + stream->ssize;
    catrl_stream_copy<(NUINT) sizeof(CATRLLIB_STREAM_MEMORY)>(&memory, bookkeeping);
    NUINT required = csize == 0 ? (NUINT) 1 : csize;
    BYTE* slot = catrl_stream_slot(bookkeeping, memory.cursor);
    CATRLLIB_STREAM_CHUNK chunk;
    catrl_stream_copy<(NUINT) sizeof(CATRLLIB_STREAM_CHUNK)>(&chunk, slot);
    if (chunk.capacity < required) {
        NUINT capacity = chunk.capacity == 0 ? (NUINT) 1 : chunk.capacity;
        while (capacity < required) {
            if (capacity > (NUINT) (CATALYST_NUINT_MAX / (NUINT) 2)) {
                capacity = required;
                break;
            }
            capacity = (NUINT) (capacity * (NUINT) 2);
        }
        RESULT resize = catmm_heap_realloc(&chunk.data, capacity);
        if (!status_code_is_success(resize.status)) {
            return RESULT(resize.status, 0x22, 0x01, resize.detail);
        }
        chunk.capacity = capacity;
        catrl_stream_copy<(NUINT) sizeof(CATRLLIB_STREAM_CHUNK)>(slot, &chunk);
    }
    RESULT production = stream->next(stream, chunk.data, csize);
    if (production.status == STATUS_CODE_SUCCESS) {
        *output = chunk.data;
        memory.cursor = memory.cursor == memory.lifetime ? (NUINT) 0 : (NUINT) (memory.cursor + (NUINT) 1);
        catrl_stream_copy<(NUINT) sizeof(NUINT)>(bookkeeping, &memory.cursor);
        /* Only the expired slot can shrink. The published chunk and all
         * retained descriptors stay in place, including on shrink failure. */
        slot = catrl_stream_slot(bookkeeping, memory.cursor);
        catrl_stream_copy<(NUINT) sizeof(CATRLLIB_STREAM_CHUNK)>(&chunk, slot);
        if (required <= (NUINT) (chunk.capacity / (NUINT) 4)) {
            NUINT smaller = (NUINT) (chunk.capacity / (NUINT) 2);
            RESULT shrink = catmm_heap_realloc(&chunk.data, smaller);
            if (!status_code_is_success(shrink.status)) {
                if (status_code_is_fatal(shrink.status)) {
                    return RESULT(shrink.status, 0x22, 0x05, shrink.detail);
                }
                return RESULT(STATUS_CODE_WARNING, 0x22, 0x04, shrink.status);
            }
            chunk.capacity = smaller;
            catrl_stream_copy<(NUINT) sizeof(CATRLLIB_STREAM_CHUNK)>(slot, &chunk);
        }
    }
    /* Map producer csize to public argument 1; rejecting the managed chunk indicates invalid internal state. */
    if (production.status == STATUS_CODE_ERROR_INVALID_ARGUMENT) {
        if (production.detail == 1) {
            return RESULT(STATUS_CODE_ERROR_INVALID_STATE, 0x22, 0x02, 0);
        }
        if (production.detail == 2) production.detail = 1;
    }
    return RESULT(production.status, 0x22, 0x03, production.detail);
}

/* Requires an initialized, failed-init, or freed Stream. Free ends production; on failure retain the object and retry free only. Release producer-owned references before freeing raw state. Record each released allocation before the next fallible step. */
CATALYST_RESULT catrl_stream_free(CATRLLIB_STREAM* stream) {
    if (stream->state == 0) {
        return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x23, 0x01, 0);
    }
    stream->next = 0;
    CATRLLIB_STREAM_MEMORY memory;
    BYTE* bookkeeping = (BYTE*) stream->state + stream->ssize;
    catrl_stream_copy<(NUINT) sizeof(CATRLLIB_STREAM_MEMORY)>(&memory, bookkeeping);
    for (NUINT index = 0; index <= memory.lifetime; ++index) {
        if (index == memory.cursor) continue;
        BYTE* slot = catrl_stream_slot(bookkeeping, index);
        CATRLLIB_STREAM_CHUNK chunk;
        catrl_stream_copy<(NUINT) sizeof(CATRLLIB_STREAM_CHUNK)>(&chunk, slot);
        if (chunk.data != 0) {
            RESULT release = catmm_heap_free(chunk.data);
            if (!status_code_is_success(release.status)) {
                return RESULT(release.status, 0x23, 0x02, release.detail);
            }
            chunk.data = 0;
            chunk.capacity = 0;
            catrl_stream_copy<(NUINT) sizeof(CATRLLIB_STREAM_CHUNK)>(slot, &chunk);
        }
    }
    BYTE* slot = catrl_stream_slot(bookkeeping, memory.cursor);
    CATRLLIB_STREAM_CHUNK spare;
    catrl_stream_copy<(NUINT) sizeof(CATRLLIB_STREAM_CHUNK)>(&spare, slot);
    if (spare.data != 0) {
        RESULT release = catmm_heap_free(spare.data);
        if (!status_code_is_success(release.status)) {
            return RESULT(release.status, 0x23, 0x03, release.detail);
        }
        spare.data = 0;
        spare.capacity = 0;
        catrl_stream_copy<(NUINT) sizeof(CATRLLIB_STREAM_CHUNK)>(slot, &spare);
    }
    RESULT release = catmm_heap_free(stream->state);
    if (!status_code_is_success(release.status)) {
        return RESULT(release.status, 0x23, 0x04, release.detail);
    }
    stream->state = 0;
    stream->ssize = 0;
    return RESULT(STATUS_CODE_SUCCESS, 0x23, 0x05, 0);
}

/* -------------------------------------------------------------------------------------------------
 * C API :: QUEUE OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/* Queue expand/shrink/free contexts: 29/2A/2B.
 * Stack expand/shrink/free: 31/32/33.
 * Pool expand/shrink/free: 3A/3B/3C.
 * Single-buffer result sites follow the earlier collection conventions.
 * Pool expand: 01 no-op, 02 overflow, 03 bitmap resize, 04 data resize, 05 success.
 * Pool shrink: 01 no-op, 02 data resize, 03 bitmap resize, 04 success.
 * Pool free: 01 no-op, 02 data release, 03 bitmap release, 04 success.
 */

/* Rotate two adjacent nonempty byte ranges using a bounded temporary.
 * Each swap reduces the unsorted extent. Once one range fits in the
 * temporary, move the other range in bulk instead of swapping tiny blocks. */
static void catrl_rotate(BYTE* data, NUINT left, NUINT right) {
    BYTE scratch[32];
    while (left > (NUINT) sizeof(scratch) && right > (NUINT) sizeof(scratch)) {
        NUINT count = left < right ? left : right;
        BYTE* other = data + (left < right ? right : left);
        for (NUINT offset = 0; offset < count;) {
            NUINT size = (NUINT) (count - offset);
            if (size > (NUINT) sizeof(scratch)) size = (NUINT) sizeof(scratch);
            catmm_copy(scratch, data + offset, size);
            catmm_copy(data + offset, other + offset, size);
            catmm_copy(other + offset, scratch, size);
            offset = (NUINT) (offset + size);
        }
        if (left == right) return;
        if (left < right) {
            right = (NUINT) (right - left);
        } else {
            data += right;
            left = (NUINT) (left - right);
        }
    }
    if (left <= right) {
        catmm_copy(scratch, data, left);
        catmm_move(data, data + left, right);
        catmm_copy(data + right, scratch, left);
    } else {
        catmm_copy(scratch, data + left, right);
        catmm_move(data + right, data, left);
        catmm_copy(data, scratch, right);
    }
}

/* Normalize an initialized ring. Extra bytes are available immediately
 * after the old extent on successful expansion, or zero before shrinking.
 * Never move unused slots; preserve logical order without another allocation. */
static void catrl_queue_normalize(CATRLLIB_QUEUE* queue, NUINT extra) {
    if (queue->head == 0) return;
    BYTE* data = (BYTE*) queue->data;
    NUINT offset = (NUINT) (queue->head * queue->size);
    NUINT extent = (NUINT) (queue->capacity * queue->size);
    NUINT live = (NUINT) (queue->length * queue->size);
    NUINT tail = (NUINT) (extent - offset);
    if (live <= tail) {
        catmm_move(data, data + offset, live);
    } else {
        NUINT prefix = (NUINT) (live - tail);
        if (prefix <= extra && (prefix <= tail || tail > extra)) {
            /* Staging the prefix after the old end makes the live range contiguous. */
            catrl_store(data + extent, data, prefix);
            catmm_move(data, data + offset, live);
        } else if (tail <= extra) {
            catmm_copy(data + extent, data + offset, tail);
            catmm_move(data + tail, data, prefix);
            catmm_copy(data, data + extent, tail);
        } else {
            /* Compact the gap, then rotate only the two live ranges. */
            if (prefix != offset) catmm_move(data + prefix, data + offset, tail);
            catrl_rotate(data, prefix, tail);
        }
    }
    queue->head = 0;
}

void catrl_queue_init(CATRLLIB_QUEUE* queue, CATALYST_NUINT size) {
    queue->data = 0;
    queue->size = size;
    queue->length = 0;
    queue->capacity = 0;
    queue->head = 0;
}

void catrl_queue_enqueue(CATRLLIB_QUEUE* queue, CATMMLIB_POINTER element) {
    catrl_queue_push_back(queue, element, queue->size);
}

CATALYST_BOOL catrl_queue_dequeue(CATRLLIB_QUEUE* queue, CATMMLIB_POINTERW output) {
    return catrl_queue_pop_front(queue, output, queue->size);
}

CATMMLIB_POINTERW catrl_queue_peek(CATRLLIB_QUEUE* queue) {
    if (queue->length == 0) return 0;
    return (BYTE*) queue->data + (NUINT) (queue->head * queue->size);
}

void catrl_queue_clear(CATRLLIB_QUEUE* queue) {
    queue->length = 0;
    queue->head = 0;
}

CATALYST_RESULT catrl_queue_expand(CATRLLIB_QUEUE* queue, CATALYST_NUINT capacity) {
    if (capacity <= queue->capacity) {
        return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x29, 0x01, 0);
    }
    if (capacity > (NUINT) (CATALYST_NUINT_MAX / queue->size)) {
        return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x29, 0x02, 0);
    }
    RESULT resize = catrl_grow_storage(&queue->data, (NUINT) (capacity * queue->size));
    if (!status_code_is_success(resize.status)) {
        return RESULT(resize.status, 0x29, 0x03, resize.detail);
    }
    catrl_queue_normalize(queue, (NUINT) ((capacity - queue->capacity) * queue->size));
    queue->capacity = capacity;
    return RESULT(STATUS_CODE_SUCCESS, 0x29, 0x04, 0);
}

CATALYST_RESULT catrl_queue_shrink(CATRLLIB_QUEUE* queue) {
    NUINT capacity = catrl_shrink_capacity(queue->capacity, queue->length);
    if (capacity == queue->capacity) {
        return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x2A, 0x01, 0);
    }
    /* Normalize before truncation; failure preserves logical order, not physical placement. */
    catrl_queue_normalize(queue, 0);
    RESULT resize = catmm_heap_realloc(&queue->data, (NUINT) (capacity * queue->size));
    if (!status_code_is_success(resize.status)) {
        return RESULT(resize.status, 0x2A, 0x02, resize.detail);
    }
    queue->capacity = capacity;
    return RESULT(STATUS_CODE_SUCCESS, 0x2A, 0x03, 0);
}

CATALYST_RESULT catrl_queue_free(CATRLLIB_QUEUE* queue) {
    if (queue->data == 0) {
        return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x2B, 0x01, 0);
    }
    RESULT release = catmm_heap_free(queue->data);
    if (!status_code_is_success(release.status)) {
        return RESULT(release.status, 0x2B, 0x02, release.detail);
    }
    queue->data = 0;
    queue->capacity = 0;
    catrl_queue_clear(queue);
    return RESULT(STATUS_CODE_SUCCESS, 0x2B, 0x03, 0);
}

/* -------------------------------------------------------------------------------------------------
 * C API :: STACK OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

void catrl_stack_init(CATRLLIB_STACK* stack, CATALYST_NUINT size) {
    stack->data = 0;
    stack->size = size;
    stack->length = 0;
    stack->capacity = 0;
}

void catrl_stack_push(CATRLLIB_STACK* stack, CATMMLIB_POINTER element) {
    catrl_store((BYTE*) stack->data + (NUINT) (stack->length * stack->size), element, stack->size);
    ++stack->length;
}

CATALYST_BOOL catrl_stack_pop(CATRLLIB_STACK* stack, CATMMLIB_POINTERW output) {
    if (stack->length == 0) return FALSE;
    --stack->length;
    catrl_store(output, (const BYTE*) stack->data + (NUINT) (stack->length * stack->size), stack->size);
    return TRUE;
}

CATMMLIB_POINTERW catrl_stack_peek(CATRLLIB_STACK* stack) {
    if (stack->length == 0) return 0;
    return (BYTE*) stack->data + (NUINT) ((stack->length - (NUINT) 1) * stack->size);
}

void catrl_stack_clear(CATRLLIB_STACK* stack) {
    stack->length = 0;
}

CATALYST_RESULT catrl_stack_expand(CATRLLIB_STACK* stack, CATALYST_NUINT capacity) {
    return catrl_buffer_expand(&stack->data, stack->size, &stack->capacity, capacity, 0x31);
}

CATALYST_RESULT catrl_stack_shrink(CATRLLIB_STACK* stack) {
    return catrl_buffer_shrink(&stack->data, stack->size, &stack->capacity, stack->length, 0x32);
}

CATALYST_RESULT catrl_stack_free(CATRLLIB_STACK* stack) {
    return catrl_buffer_free(&stack->data, &stack->length, &stack->capacity, 0x33);
}

/* -------------------------------------------------------------------------------------------------
 * C API :: POOL OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/* Round up without overflowing a pointer-width count. */
static NUINT catrl_pool_bitmap_size(NUINT capacity) {
    return (NUINT) (capacity / (NUINT) 8 + (capacity % (NUINT) 8 != 0 ? (NUINT) 1 : (NUINT) 0));
}

/* Bit zero is the lowest index in each byte. Any representable index is valid here. */
static BYTE catrl_pool_mask(NUINT index) {
    return (BYTE) ((BYTE) 1 << (BYTE) (index % (NUINT) 8));
}

void catrl_pool_init(CATRLLIB_POOL* pool, CATALYST_NUINT size) {
    pool->data = 0;
    pool->occupied = 0;
    pool->size = size;
    pool->cardinality = 0;
    pool->capacity = 0;
}

CATALYST_BOOL catrl_pool_acquire(CATRLLIB_POOL* pool, CATALYST_NUINT* index) {
    if (pool->cardinality == pool->capacity) return FALSE;
    BYTE* occupied = (BYTE*) pool->occupied;
    BYTE bits = occupied[0];
    if ((bits & (BYTE) 1) == 0) {
        occupied[0] = (BYTE) (bits | (BYTE) 1);
        ++pool->cardinality;
        *index = 0;
        return TRUE;
    }
    NUINT i = 0;
    /* Only prepare the wider search when the first byte is full. */
    if (bits == CATALYST_BYTE_MAX) {
#if CATALYST_SUPPORTS_64BIT || CATALYST_SUPPORTS_32BIT
    #if CATALYST_SUPPORTS_64BIT
        typedef ULONG CATRL_POOL_WORD;
        const CATRL_POOL_WORD full = CATALYST_ULONG_MAX;
    #else
        typedef UINT CATRL_POOL_WORD;
        const CATRL_POOL_WORD full = CATALYST_UINT_MAX;
    #endif
        const NUINT width = (NUINT) sizeof(CATRL_POOL_WORD);
        const NUINT bytes = catrl_pool_bitmap_size(pool->capacity);
        /* Skip full words, using byte access for unaligned storage and for
         * the final partial word. The all-ones test is endian independent. */
        while ((NUINT) (bytes - i) >= width) {
            CATRL_POOL_WORD word;
    #if defined(__GNUC__) || defined(__clang__)
            __builtin_memcpy(&word, occupied + i, sizeof(word));
    #else
            for (BYTE j = 0; j < (BYTE) sizeof(word); ++j) ((BYTE*) &word)[j] = occupied[i + j];
    #endif
            if (word != full) break;
            i = (NUINT) (i + width);
        }
#endif
        /* A free logical slot exists, so the first zero bit is not padding.
         * The initial full byte was already tested for sub-word pools. */
        if (i == 0) i = (NUINT) 1;
        while (occupied[i] == CATALYST_BYTE_MAX) ++i;
        bits = occupied[i];
    }
    /* Index the first zero bit within a non-full nibble. Setting that
     * bit amounts to carrying one through the low run of occupied bits. */
    static const BYTE firstFree[16] = {0, 1, 0, 2, 0, 1, 0, 3, 0, 1, 0, 2, 0, 1, 0, 4};
    BYTE low = (BYTE) (bits & (BYTE) 0x0F);
    BYTE bit = low == (BYTE) 0x0F ? (BYTE) ((BYTE) 4 + firstFree[bits >> 4]) : firstFree[low];
    occupied[i] = (BYTE) (bits | (BYTE) (bits + (BYTE) 1));
    ++pool->cardinality;
    *index = (NUINT) (i * (NUINT) 8 + (NUINT) bit);
    return TRUE;
}

/* An initialized Pool; arbitrary index. Check the logical extent before
 * reading the bitmap. A free or out-of-range slot is ordinarily absent. */
static inline BOOL catrl_pool_is_occupied(const CATRLLIB_POOL* pool, NUINT index) {
    if (index >= pool->capacity) return FALSE;
    BYTE bits = ((const BYTE*) pool->occupied)[index / (NUINT) 8];
    return (BOOL) ((bits >> (BYTE) (index % (NUINT) 8)) & TRUE);
}

CATALYST_BOOL catrl_pool_contains(const CATRLLIB_POOL* pool, CATALYST_NUINT index) {
    return catrl_pool_is_occupied(pool, index);
}

CATALYST_BOOL catrl_pool_release(CATRLLIB_POOL* pool, CATALYST_NUINT index) {
    if (index >= pool->capacity) return FALSE;
    BYTE* occupied = (BYTE*) pool->occupied + index / (NUINT) 8;
    BYTE mask = catrl_pool_mask(index);
    BYTE bits = *occupied;
    if ((bits & mask) == 0) return FALSE;
    *occupied = (BYTE) (bits & (BYTE) ~mask);
    --pool->cardinality;
    return TRUE;
}

CATMMLIB_POINTERW catrl_pool_get(CATRLLIB_POOL* pool, CATALYST_NUINT index) {
    if (!catrl_pool_is_occupied(pool, index)) return 0;
    return catrl_pool_slot(pool, index);
}

void catrl_pool_clear(CATRLLIB_POOL* pool) {
    if (pool->cardinality != 0) catmm_fill(pool->occupied, 0, catrl_pool_bitmap_size(pool->capacity));
    pool->cardinality = 0;
}

CATALYST_RESULT catrl_pool_expand(CATRLLIB_POOL* pool, CATALYST_NUINT capacity) {
    if (capacity <= pool->capacity) {
        return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x3A, 0x01, 0);
    }
    if (capacity > (NUINT) (CATALYST_NUINT_MAX / pool->size)) {
        return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x3A, 0x02, 0);
    }
    NUINT bytes = catrl_pool_bitmap_size(capacity);
    if (bytes != catrl_pool_bitmap_size(pool->capacity)) {
        RESULT bitmap = catrl_grow_storage(&pool->occupied, bytes);
        if (!status_code_is_success(bitmap.status)) {
            return RESULT(bitmap.status, 0x3A, 0x03, bitmap.detail);
        }
    }
    /* The bitmap may retain extra zero bits on data resize failure. */
    RESULT data = catrl_grow_storage(&pool->data, (NUINT) (capacity * pool->size));
    if (!status_code_is_success(data.status)) {
        return RESULT(data.status, 0x3A, 0x04, data.detail);
    }
    pool->capacity = capacity;
    return RESULT(STATUS_CODE_SUCCESS, 0x3A, 0x05, 0);
}

CATALYST_RESULT catrl_pool_shrink(CATRLLIB_POOL* pool) {
    if (pool->cardinality == pool->capacity || (pool->cardinality != 0 && catrl_pool_is_occupied(pool, (NUINT) (pool->capacity - (NUINT) 1)))) {
        return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x3B, 0x01, 0);
    }
    NUINT capacity = catrl_shrink_capacity(pool->capacity, pool->cardinality);
    /* The last slot is free. Skip empty bytes when seeking the last live slot. */
    NUINT end = (NUINT) (pool->capacity - (NUINT) 1);
    if (pool->cardinality != 0) {
        const BYTE* occupied = (const BYTE*) pool->occupied;
        while (end > capacity) {
            NUINT last = (NUINT) (end - (NUINT) 1);
            NUINT byte = (NUINT) (last / (NUINT) 8);
            if (occupied[byte] == 0) {
                NUINT start = (NUINT) (byte * (NUINT) 8);
                end = start < capacity ? capacity : start;
            } else if ((occupied[byte] & catrl_pool_mask(last)) != 0) {
                capacity = end;
                break;
            } else {
                --end;
            }
        }
    }
    NUINT old_bytes = catrl_pool_bitmap_size(pool->capacity);
    RESULT data = catmm_heap_realloc(&pool->data, (NUINT) (capacity * pool->size));
    if (!status_code_is_success(data.status)) {
        return RESULT(data.status, 0x3B, 0x02, data.detail);
    }
    pool->capacity = capacity;
    NUINT bytes = catrl_pool_bitmap_size(capacity);
    if (bytes != old_bytes) {
        RESULT bitmap = catmm_heap_realloc(&pool->occupied, bytes);
        if (!status_code_is_success(bitmap.status)) {
            return RESULT(bitmap.status, 0x3B, 0x03, bitmap.detail);
        }
    }
    return RESULT(STATUS_CODE_SUCCESS, 0x3B, 0x04, 0);
}

CATALYST_RESULT catrl_pool_free(CATRLLIB_POOL* pool) {
    if (pool->data == 0 && pool->occupied == 0) {
        return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x3C, 0x01, 0);
    }
    if (pool->data != 0) {
        RESULT data = catmm_heap_free(pool->data);
        if (!status_code_is_success(data.status)) {
            return RESULT(data.status, 0x3C, 0x02, data.detail);
        }
        pool->data = 0;
        catrl_pool_clear(pool);
        pool->capacity = 0;
    }
    if (pool->occupied != 0) {
        RESULT bitmap = catmm_heap_free(pool->occupied);
        if (!status_code_is_success(bitmap.status)) {
            return RESULT(bitmap.status, 0x3C, 0x03, bitmap.detail);
        }
        pool->occupied = 0;
    }
    return RESULT(STATUS_CODE_SUCCESS, 0x3C, 0x04, 0);
}

/* -------------------------------------------------------------------------------------------------
 * C API :: REGISTRY OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/* Registry contexts: register 50, deregister 51, clear 55, expand 56, shrink 57, free 58. */
static const NUINT catrl_registry_page_size = (NUINT) 16;

/* Private storage contains native pointer and NUINT representations; transfer through actual scalar objects. */
static inline NUINT catrl_registry_word(POINTER storage, NUINT index) {
    NUINT value;
    catrl_store(&value, (const BYTE*) storage + (NUINT) (index * (NUINT) sizeof(NUINT)), (NUINT) sizeof(NUINT));
    return value;
}

static inline void catrl_registry_write_word(POINTERW storage, NUINT index, NUINT value) {
    catrl_store((BYTE*) storage + (NUINT) (index * (NUINT) sizeof(NUINT)), &value, (NUINT) sizeof(NUINT));
}

static inline POINTERW catrl_registry_page(POINTER pages, NUINT index) {
    POINTERW page;
    catrl_store(&page, (const BYTE*) pages + (NUINT) (index * (NUINT) sizeof(POINTERW)), (NUINT) sizeof(POINTERW));
    return page;
}

static inline void catrl_registry_write_page(POINTERW pages, NUINT index, POINTERW page) {
    catrl_store((BYTE*) pages + (NUINT) (index * (NUINT) sizeof(POINTERW)), &page, (NUINT) sizeof(POINTERW));
}

/* The first page word counts live identities; each remaining word is a dense index plus one, or zero. */
static inline NUINT catrl_registry_offset(NUINT identity) {
    return (NUINT) (identity % catrl_registry_page_size + (NUINT) 1);
}

static inline NUINT catrl_registry_find(const CATRLLIB_REGISTRY* registry, NUINT identity) {
    if (identity >= registry->next) return 0;
    /* Without any removals, every issued identity is its dense index. */
    if (registry->cardinality == registry->next) return (NUINT) (identity + (NUINT) 1);
    NUINT pageIndex = (NUINT) (identity / catrl_registry_page_size);
    if (pageIndex >= registry->pslots) return 0;
    POINTER page = catrl_registry_page(registry->pages, pageIndex);
    if (page == 0) return 0;
    return catrl_registry_word(page, catrl_registry_offset(identity));
}

void catrl_registry_init(CATRLLIB_REGISTRY* registry, CATALYST_NUINT size) {
    registry->data = 0;
    registry->keys = 0;
    registry->pages = 0;
    registry->size = size;
    registry->cardinality = 0;
    registry->slots = 0;
    registry->pslots = 0;
    registry->next = 0;
}

CATALYST_RESULT catrl_registry_register(CATRLLIB_REGISTRY* registry, CATMMLIB_POINTER element, CATALYST_NUINT* identity) {
    const NUINT next = registry->next;
    const NUINT count = registry->cardinality;
    if (next == CATALYST_NUINT_MAX) return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x50, 0x01, 0);
    if (count == registry->slots) return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x50, 0x02, 0);

    NUINT pageIndex = (NUINT) (next / catrl_registry_page_size);
    if (pageIndex >= registry->pslots) {
        NUINT required = (NUINT) (pageIndex + (NUINT) 1);
        NUINT limit = (NUINT) (CATALYST_NUINT_MAX / (NUINT) sizeof(POINTERW));
        if (required > limit) return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x50, 0x03, 0);
        NUINT target = registry->pslots > (NUINT) (limit / (NUINT) 2) ? limit : (NUINT) (registry->pslots * (NUINT) 2);
        if (target < required) target = required;
        RESULT resize = catrl_grow_storage(&registry->pages, (NUINT) (target * (NUINT) sizeof(POINTERW)));
        if (!status_code_is_success(resize.status)) return RESULT(resize.status, 0x50, 0x04, resize.detail);
        for (NUINT i = registry->pslots; i < target; ++i) catrl_registry_write_page(registry->pages, i, 0);
        registry->pslots = target;
    }

    POINTERW page = catrl_registry_page(registry->pages, pageIndex);
    if (page == 0) {
        RESULT allocation = catmm_heap_alloc(&page, (NUINT) ((catrl_registry_page_size + (NUINT) 1) * (NUINT) sizeof(NUINT)));
        if (!status_code_is_success(allocation.status)) return RESULT(allocation.status, 0x50, 0x05, allocation.detail);
        catrl_registry_write_page(registry->pages, pageIndex, page);
    }

    catrl_store((BYTE*) registry->data + (NUINT) (count * registry->size), element, registry->size);
    catrl_registry_write_word(registry->keys, count, next);
    registry->cardinality = (NUINT) (count + (NUINT) 1);
    catrl_registry_write_word(page, catrl_registry_offset(next), (NUINT) (count + (NUINT) 1));
    catrl_registry_write_word(page, 0, (NUINT) (catrl_registry_word(page, 0) + (NUINT) 1));
    *identity = next;
    registry->next = (NUINT) (next + (NUINT) 1);
    return RESULT(STATUS_CODE_SUCCESS, 0x50, 0x06, 0);
}

CATALYST_RESULT catrl_registry_deregister(CATRLLIB_REGISTRY* registry, CATALYST_NUINT identity) {
    NUINT pageIndex = (NUINT) (identity / catrl_registry_page_size);
    if (pageIndex >= registry->pslots) return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x51, 0x01, 0);
    POINTERW page = catrl_registry_page(registry->pages, pageIndex);
    if (page == 0) return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x51, 0x02, 0);
    NUINT offset = catrl_registry_offset(identity);
    NUINT entry = catrl_registry_word(page, offset);
    if (entry == 0) return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x51, 0x03, 0);

    NUINT count = catrl_registry_word(page, 0);
    if (count == (NUINT) 1) {
        RESULT release = catmm_heap_free(page);
        if (!status_code_is_success(release.status)) return RESULT(release.status, 0x51, 0x04, release.detail);
        catrl_registry_write_page(registry->pages, pageIndex, 0);
    } else {
        catrl_registry_write_word(page, offset, 0);
        catrl_registry_write_word(page, 0, (NUINT) (count - (NUINT) 1));
    }

    NUINT index = (NUINT) (entry - (NUINT) 1);
    --registry->cardinality;
    if (index != registry->cardinality) {
        NUINT moved = catrl_registry_word(registry->keys, registry->cardinality);
        POINTERW movedPage = catrl_registry_page(registry->pages, (NUINT) (moved / catrl_registry_page_size));
        catrl_store((BYTE*) registry->data + (NUINT) (index * registry->size), (const BYTE*) registry->data + (NUINT) (registry->cardinality * registry->size), registry->size);
        catrl_registry_write_word(registry->keys, index, moved);
        catrl_registry_write_word(movedPage, catrl_registry_offset(moved), entry);
    }
    return RESULT(STATUS_CODE_SUCCESS, 0x51, 0x05, 0);
}

CATALYST_BOOL catrl_registry_contains(const CATRLLIB_REGISTRY* registry, CATALYST_NUINT identity) {
    return catrl_registry_find(registry, identity) != 0 ? TRUE : FALSE;
}

CATMMLIB_POINTERW catrl_registry_get(CATRLLIB_REGISTRY* registry, CATALYST_NUINT identity) {
    NUINT entry = catrl_registry_find(registry, identity);
    if (entry == 0) return 0;
    return (BYTE*) registry->data + (NUINT) ((entry - (NUINT) 1) * registry->size);
}

CATALYST_BOOL catrl_registry_set(CATRLLIB_REGISTRY* registry, CATALYST_NUINT identity, CATMMLIB_POINTER element) {
    POINTERW destination = catrl_registry_get(registry, identity);
    if (destination == 0) return FALSE;
    catrl_store(destination, element, registry->size);
    return TRUE;
}

CATALYST_RESULT catrl_registry_clear(CATRLLIB_REGISTRY* registry) {
    if (registry->cardinality == 0) return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x55, 0x01, 0);
    /* Before the first removal, each page covers a contiguous dense tail
     * when visited in reverse. Release those pages without clearing words
     * that will be discarded. Otherwise follow the reverse keys as usual. */
    const BOOL sequential = registry->cardinality == registry->next ? TRUE : FALSE;
    while (registry->cardinality != 0) {
        NUINT last = (NUINT) (registry->cardinality - (NUINT) 1);
        NUINT identity = sequential ? last : catrl_registry_word(registry->keys, last);
        NUINT pageIndex = (NUINT) (identity / catrl_registry_page_size);
        POINTERW page = catrl_registry_page(registry->pages, pageIndex);
        NUINT count = catrl_registry_word(page, 0);
        if (sequential || count == (NUINT) 1) {
            RESULT release = catmm_heap_free(page);
            if (!status_code_is_success(release.status)) {
                /* Preserve tail-by-tail progress up to the failed final release. */
                while (count > (NUINT) 1) {
                    catrl_registry_write_word(page, count, 0);
                    --count;
                    --registry->cardinality;
                }
                catrl_registry_write_word(page, 0, count);
                return RESULT(release.status, 0x55, 0x02, release.detail);
            }
            catrl_registry_write_page(registry->pages, pageIndex, 0);
            registry->cardinality = (NUINT) (registry->cardinality - count);
        } else {
            catrl_registry_write_word(page, catrl_registry_offset(identity), 0);
            catrl_registry_write_word(page, 0, (NUINT) (count - (NUINT) 1));
            --registry->cardinality;
        }
    }
    return RESULT(STATUS_CODE_SUCCESS, 0x55, 0x03, 0);
}

CATALYST_RESULT catrl_registry_expand(CATRLLIB_REGISTRY* registry, CATALYST_NUINT slots) {
    if (slots <= registry->slots) return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x56, 0x01, 0);
    if (slots > (NUINT) (CATALYST_NUINT_MAX / registry->size)) return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x56, 0x02, 0);
    if (slots > (NUINT) (CATALYST_NUINT_MAX / (NUINT) sizeof(NUINT))) return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x56, 0x03, 0);

    RESULT keys = catrl_grow_storage(&registry->keys, (NUINT) (slots * (NUINT) sizeof(NUINT)));
    if (!status_code_is_success(keys.status)) return RESULT(keys.status, 0x56, 0x04, keys.detail);
    RESULT data = catrl_grow_storage(&registry->data, (NUINT) (slots * registry->size));
    if (!status_code_is_success(data.status)) return RESULT(data.status, 0x56, 0x05, data.detail);
    registry->slots = slots;
    return RESULT(STATUS_CODE_SUCCESS, 0x56, 0x06, 0);
}

CATALYST_RESULT catrl_registry_shrink(CATRLLIB_REGISTRY* registry) {
    NUINT slots = catrl_shrink_capacity(registry->slots, registry->cardinality);
    NUINT pslots = registry->cardinality == 0 ? (NUINT) 0 : registry->pslots;
    while (pslots != 0 && catrl_registry_page(registry->pages, (NUINT) (pslots - (NUINT) 1)) == 0) --pslots;
    if (slots == registry->slots && pslots == registry->pslots) return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x57, 0x01, 0);

    if (slots != registry->slots) {
        RESULT data = catmm_heap_realloc(&registry->data, (NUINT) (slots * registry->size));
        if (!status_code_is_success(data.status)) return RESULT(data.status, 0x57, 0x02, data.detail);
        registry->slots = slots;
        RESULT keys = catmm_heap_realloc(&registry->keys, (NUINT) (slots * (NUINT) sizeof(NUINT)));
        if (!status_code_is_success(keys.status)) return RESULT(keys.status, 0x57, 0x03, keys.detail);
    }
    if (pslots != registry->pslots) {
        RESULT pages = catmm_heap_realloc(&registry->pages, (NUINT) (pslots * (NUINT) sizeof(POINTERW)));
        if (!status_code_is_success(pages.status)) return RESULT(pages.status, 0x57, 0x04, pages.detail);
        registry->pslots = pslots;
    }
    return RESULT(STATUS_CODE_SUCCESS, 0x57, 0x05, 0);
}

CATALYST_RESULT catrl_registry_free(CATRLLIB_REGISTRY* registry) {
    if (registry->data == 0 && registry->keys == 0 && registry->pages == 0) return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x58, 0x01, 0);
    RESULT clear = catrl_registry_clear(registry);
    if (!status_code_is_success(clear.status)) return RESULT(clear.status, 0x58, 0x02, clear.detail);

    if (registry->pages != 0) {
        RESULT pages = catmm_heap_free(registry->pages);
        if (!status_code_is_success(pages.status)) return RESULT(pages.status, 0x58, 0x03, pages.detail);
        registry->pages = 0;
        registry->pslots = 0;
    }
    if (registry->data != 0) {
        RESULT data = catmm_heap_free(registry->data);
        if (!status_code_is_success(data.status)) return RESULT(data.status, 0x58, 0x04, data.detail);
        registry->data = 0;
        registry->slots = 0;
    }
    if (registry->keys != 0) {
        RESULT keys = catmm_heap_free(registry->keys);
        if (!status_code_is_success(keys.status)) return RESULT(keys.status, 0x58, 0x05, keys.detail);
        registry->keys = 0;
    }
    return RESULT(STATUS_CODE_SUCCESS, 0x58, 0x06, 0);
}

/* -------------------------------------------------------------------------------------------------
 * C API :: HASHED COLLECTIONS
 * ------------------------------------------------------------------------------------------------- */

/* Buckets store dense indices plus one; zero denotes empty. A maximum
 * load of one half guarantees an empty bucket on every probe. Keys and
 * set members remain immutable while present. The private bucket words
 * are transferred through actual NUINT objects, not raw typed aliases.
 *
 * HashSet expand/shrink/free: 42/43/44; HashMap: 4C/4D/4E.
 * Expand sites: 01 no-op, 02 element/key overflow, Map 03 value overflow;
 * remaining sites: bucket overflow, element/key resize, optional value
 * resize, bucket resize, success.
 * Shrink: 01 no-op, 02 element/key resize, optional value resize,
 * bucket resize, success.
 * Free: 01 no-op, 02 element/key release, optional value release,
 * bucket release, success.
 */

/* Nonzero size and readable key bytes. FNV-1a at native Catalyst
 * pointer width, with smaller constants on narrow representations.
 * The narrow products fit signed promotions where applicable. */
static NUINT catrl_hash(POINTER key, NUINT size) {
#if TARGET_SIZEOF_VOID_P == 8 && CATALYST_SUPPORTS_64BIT
    NUINT hash = (NUINT) (((NUINT) 0xCBF29CE4 << 32) | (NUINT) 0x84222325);
    const NUINT prime = (NUINT) (((NUINT) 0x100 << 32) | (NUINT) 0x1B3);
#elif TARGET_SIZEOF_VOID_P == 4 && CATALYST_SUPPORTS_32BIT
    NUINT hash = (NUINT) 0x811C9DC5;
    const NUINT prime = (NUINT) 0x01000193;
#elif TARGET_SIZEOF_VOID_P == 2 && CATALYST_SUPPORTS_16BIT
    NUINT hash = (NUINT) 0x9DC5;
    const NUINT prime = (NUINT) 0x0193;
#else
    NUINT hash = (NUINT) 0xC5;
    const NUINT prime = (NUINT) 0x13;
#endif
    const BYTE* bytes = (const BYTE*) key;
    if (size == (NUINT) 1) return (NUINT) ((NUINT) (hash ^ (NUINT) bytes[0]) * prime);
#if CATALYST_SUPPORTS_32BIT && TARGET_SIZEOF_VOID_P >= 4
    /* Preserve FNV-1a's byte order and modular arithmetic while reducing
     * loop control overhead for common multi-byte keys. */
    while (size >= (NUINT) 4) {
        hash = (NUINT) ((NUINT) (hash ^ (NUINT) bytes[0]) * prime);
        hash = (NUINT) ((NUINT) (hash ^ (NUINT) bytes[1]) * prime);
        hash = (NUINT) ((NUINT) (hash ^ (NUINT) bytes[2]) * prime);
        hash = (NUINT) ((NUINT) (hash ^ (NUINT) bytes[3]) * prime);
        bytes += (NUINT) 4;
        size = (NUINT) (size - (NUINT) 4);
    }
#endif
    while (size != 0) {
        hash = (NUINT) (hash ^ (NUINT) *bytes++);
        hash = (NUINT) (hash * prime);
        --size;
    }
    return hash;
}

/* Each possible byte has its own home when the ring can represent the
 * entire byte domain. Smaller rings and multi-byte keys retain FNV-1a. */
static inline BOOL catrl_hash_direct_byte(NUINT size, NUINT capacity) {
#if TARGET_SIZEOF_VOID_P > 1
    return size == (NUINT) 1 && capacity > (NUINT) CATALYST_BYTE_MAX ? TRUE : FALSE;
#else
    (void) size;
    (void) capacity;
    return FALSE;
#endif
}

/* The caller has established a nonempty bucket ring. */
static inline NUINT catrl_hash_home(POINTER key, NUINT size, NUINT capacity) {
    if (catrl_hash_direct_byte(size, capacity)) return (NUINT) *(const BYTE*) key;
    NUINT hash = catrl_hash(key, size);
    NUINT mask = (NUINT) (capacity - (NUINT) 1);
    return (capacity & mask) == 0 ? (NUINT) (hash & mask) : (NUINT) (hash % capacity);
}

/* Valid bucket storage and index. */
static inline NUINT catrl_hash_bucket(POINTER buckets, NUINT index) {
    NUINT entry;
    catrl_store(&entry, (const BYTE*) buckets + (NUINT) (index * (NUINT) sizeof(NUINT)), (NUINT) sizeof(NUINT));
    return entry;
}

/* Valid writable bucket storage and index; entry is zero or a live
 * dense index plus one. */
static inline void catrl_hash_write(POINTERW buckets, NUINT index, NUINT entry) {
    catrl_store((BYTE*) buckets + (NUINT) (index * (NUINT) sizeof(NUINT)), &entry, (NUINT) sizeof(NUINT));
}

/* Valid bucket index in a nonempty ring. */
static inline NUINT catrl_hash_next(NUINT index, NUINT capacity) {
    ++index;
    return index == capacity ? (NUINT) 0 : index;
}

/* Valid indices in the same nonempty ring. */
static inline NUINT catrl_hash_distance(NUINT from, NUINT to, NUINT capacity) {
    return to >= from ? (NUINT) (to - from) : (NUINT) (capacity - from + to);
}

/* Valid nonempty bucket ring with an empty bucket, dense key storage for
 * each occupied entry, and readable key bytes. Return the matching
 * bucket or first empty bucket, writing its already-read entry. */
static inline NUINT catrl_hash_probe(POINTER buckets, NUINT bcapacity, POINTER data, NUINT size, POINTER key, NUINT* match) {
    NUINT bucket = catrl_hash_home(key, size, bcapacity);
    if (catrl_hash_direct_byte(size, bcapacity)) {
        *match = catrl_hash_bucket(buckets, bucket);
        return bucket;
    }
    for (;;) {
        NUINT entry = catrl_hash_bucket(buckets, bucket);
        if (entry == 0 || catrl_key_equal((const BYTE*) data + (NUINT) ((entry - (NUINT) 1) * size), (const BYTE*) key, size)) {
            *match = entry;
            return bucket;
        }
        bucket = catrl_hash_next(bucket, bcapacity);
    }
}

/* Initialized index and readable key. Return count for absence; an
 * empty collection need not own dense storage or buckets. */
static NUINT catrl_hash_find(POINTER buckets, NUINT bcapacity, POINTER data, NUINT size, NUINT count, POINTER key) {
    if (count == 0) return count;
    NUINT entry;
    catrl_hash_probe(buckets, bcapacity, data, size, key, &entry);
    return entry == 0 ? count : (NUINT) (entry - (NUINT) 1);
}

/* Valid bucket ring, occupied hole and readable live keys. Shift only
 * entries whose probe path crosses the hole. The final empty bucket
 * terminates future unsuccessful searches without tombstones. */
static void catrl_hash_erase(POINTERW buckets, NUINT bcapacity, POINTER data, NUINT size, NUINT hole) {
    NUINT current = catrl_hash_next(hole, bcapacity);
    NUINT entry = catrl_hash_bucket(buckets, current);
    while (entry != 0) {
        const BYTE* key = (const BYTE*) data + (NUINT) ((entry - (NUINT) 1) * size);
        NUINT home = catrl_hash_home(key, size, bcapacity);
        if (catrl_hash_distance(home, hole, bcapacity) < catrl_hash_distance(home, current, bcapacity)) {
            catrl_hash_write(buckets, hole, entry);
            hole = current;
        }
        current = catrl_hash_next(current, bcapacity);
        entry = catrl_hash_bucket(buckets, current);
    }
    catrl_hash_write(buckets, hole, 0);
}

/* Initialized index and writable dense storage. Return the removed
 * dense index or count if absent. Lookup precedes mutation, permitting
 * a search key that identifies a live member. Move the last key into
 * the removed slot and correct its bucket; caller updates the count
 * and any associated values. */
static NUINT catrl_hash_remove(POINTERW buckets, NUINT bcapacity, POINTERW data, NUINT size, NUINT count, POINTER key) {
    if (count == 0) return count;
    NUINT entry;
    NUINT bucket = catrl_hash_probe(buckets, bcapacity, data, size, key, &entry);
    if (entry == 0) return count;
    NUINT index = (NUINT) (entry - (NUINT) 1);
    NUINT last = (NUINT) (count - (NUINT) 1);
    const BOOL direct = catrl_hash_direct_byte(size, bcapacity);
    if (direct) {
        catrl_hash_write(buckets, bucket, 0);
    } else {
        catrl_hash_erase(buckets, bcapacity, data, size, bucket);
    }
    if (index != last) {
        BYTE* source = (BYTE*) data + (NUINT) (last * size);
        /* The old dense index plus one is already known, so locating its
         * bucket requires no key comparison after the deletion repair. */
        NUINT moved = catrl_hash_home(source, size, bcapacity);
        if (!direct) {
            while (catrl_hash_bucket(buckets, moved) != count) moved = catrl_hash_next(moved, bcapacity);
        }
        catrl_hash_write(buckets, moved, entry);
        catrl_store((BYTE*) data + (NUINT) (index * size), source, size);
    }
    return index;
}

/* Initialized index; nonzero count requires live bucket storage. */
static void catrl_hash_clear(POINTERW buckets, NUINT bcapacity, NUINT* count) {
    if (*count != 0) {
        catmm_fill(buckets, 0, (NUINT) (bcapacity * (NUINT) sizeof(NUINT)));
        *count = 0;
    }
}

/* Check the byte extent for exactly two buckets per element without
 * multiplying until the result is representable. */
static inline BOOL catrl_hash_capacity_fits(NUINT capacity) {
    return capacity <= (NUINT) (CATALYST_NUINT_MAX / (NUINT) sizeof(NUINT) / (NUINT) 2) ? TRUE : FALSE;
}

/* Valid new bucket extent and count distinct dense keys. A zero bucket
 * count requires zero live keys. No allocation or reporting here. */
static void catrl_hash_rebuild(POINTERW buckets, NUINT bcapacity, POINTER data, NUINT size, NUINT count) {
    /* Empty indices are already zero, including growth supplied by CATMMLIB. */
    if (count == 0) return;
    catmm_fill(buckets, 0, (NUINT) (bcapacity * (NUINT) sizeof(NUINT)));
    if (catrl_hash_direct_byte(size, bcapacity)) {
        const BYTE* keys = (const BYTE*) data;
        for (NUINT index = 0; index < count; ++index) {
            catrl_hash_write(buckets, keys[index], (NUINT) (index + (NUINT) 1));
        }
        return;
    }
    for (NUINT index = 0; index < count; ++index) {
        const BYTE* key = (const BYTE*) data + (NUINT) (index * size);
        NUINT bucket = catrl_hash_home(key, size, bcapacity);
        while (catrl_hash_bucket(buckets, bucket) != 0) {
            bucket = catrl_hash_next(bucket, bcapacity);
        }
        catrl_hash_write(buckets, bucket, (NUINT) (index + (NUINT) 1));
    }
}

/* -------------------------------------------------------------------------------------------------
 * C API :: HASHSET OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

void catrl_hashset_init(CATRLLIB_HASHSET* set, CATALYST_NUINT size) {
    set->data = 0;
    set->buckets = 0;
    set->size = size;
    set->cardinality = 0;
    set->capacity = 0;
    set->bcapacity = 0;
}

CATALYST_BOOL catrl_hashset_add(CATRLLIB_HASHSET* set, CATMMLIB_POINTER element) {
    NUINT entry;
    NUINT bucket = catrl_hash_probe(set->buckets, set->bcapacity, set->data, set->size, element, &entry);
    if (entry != 0) return FALSE;
    catrl_store((BYTE*) set->data + (NUINT) (set->cardinality * set->size), element, set->size);
    ++set->cardinality;
    catrl_hash_write(set->buckets, bucket, set->cardinality);
    return TRUE;
}

CATALYST_BOOL catrl_hashset_remove(CATRLLIB_HASHSET* set, CATMMLIB_POINTER element) {
    NUINT index = catrl_hash_remove(set->buckets, set->bcapacity, set->data, set->size, set->cardinality, element);
    if (index == set->cardinality) return FALSE;
    --set->cardinality;
    return TRUE;
}

CATALYST_BOOL catrl_hashset_contains(const CATRLLIB_HASHSET* set, CATMMLIB_POINTER element) {
    return catrl_hash_find(set->buckets, set->bcapacity, set->data, set->size, set->cardinality, element) != set->cardinality ? TRUE : FALSE;
}

void catrl_hashset_clear(CATRLLIB_HASHSET* set) {
    catrl_hash_clear(set->buckets, set->bcapacity, &set->cardinality);
}

CATALYST_RESULT catrl_hashset_expand(CATRLLIB_HASHSET* set, CATALYST_NUINT capacity) {
    if (capacity <= set->capacity) {
        return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x42, 0x01, 0);
    }
    if (capacity > (NUINT) (CATALYST_NUINT_MAX / set->size)) {
        return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x42, 0x02, 0);
    }
    if (!catrl_hash_capacity_fits(capacity)) {
        return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x42, 0x03, 0);
    }
    RESULT data = catrl_grow_storage(&set->data, (NUINT) (capacity * set->size));
    if (!status_code_is_success(data.status)) {
        return RESULT(data.status, 0x42, 0x04, data.detail);
    }
    /* A failed later resize retains the old logical capacity and index.
     * Earlier successful resizes may have grown or moved dense storage. */
    NUINT target = (NUINT) (capacity * (NUINT) 2);
    if (target != set->bcapacity) {
        RESULT buckets = catmm_heap_realloc(&set->buckets, (NUINT) (target * (NUINT) sizeof(NUINT)));
        if (!status_code_is_success(buckets.status)) {
            return RESULT(buckets.status, 0x42, 0x05, buckets.detail);
        }
        set->bcapacity = target;
        catrl_hash_rebuild(set->buckets, target, set->data, set->size, set->cardinality);
    }
    set->capacity = capacity;
    return RESULT(STATUS_CODE_SUCCESS, 0x42, 0x06, 0);
}

CATALYST_RESULT catrl_hashset_shrink(CATRLLIB_HASHSET* set) {
    NUINT capacity = catrl_shrink_capacity(set->capacity, set->cardinality);
    if (capacity == set->capacity) {
        return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x43, 0x01, 0);
    }
    RESULT data = catmm_heap_realloc(&set->data, (NUINT) (capacity * set->size));
    if (!status_code_is_success(data.status)) {
        return RESULT(data.status, 0x43, 0x02, data.detail);
    }
    /* Commit the smaller safe capacity before later fallible operations.
     * The old index remains valid if its resize fails. */
    set->capacity = capacity;
    NUINT target = (NUINT) (capacity * (NUINT) 2);
    if (target != set->bcapacity) {
        RESULT buckets = catmm_heap_realloc(&set->buckets, (NUINT) (target * (NUINT) sizeof(NUINT)));
        if (!status_code_is_success(buckets.status)) {
            return RESULT(buckets.status, 0x43, 0x03, buckets.detail);
        }
        set->bcapacity = target;
        catrl_hash_rebuild(set->buckets, target, set->data, set->size, set->cardinality);
    }
    return RESULT(STATUS_CODE_SUCCESS, 0x43, 0x04, 0);
}

CATALYST_RESULT catrl_hashset_free(CATRLLIB_HASHSET* set) {
    if (set->data == 0 && set->buckets == 0) {
        return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x44, 0x01, 0);
    }
    if (set->data != 0) {
        RESULT data = catmm_heap_free(set->data);
        if (!status_code_is_success(data.status)) {
            return RESULT(data.status, 0x44, 0x02, data.detail);
        }
        set->data = 0;
        catrl_hash_clear(set->buckets, set->bcapacity, &set->cardinality);
        set->capacity = 0;
    }
    if (set->buckets != 0) {
        RESULT buckets = catmm_heap_free(set->buckets);
        if (!status_code_is_success(buckets.status)) {
            return RESULT(buckets.status, 0x44, 0x03, buckets.detail);
        }
        set->buckets = 0;
        set->bcapacity = 0;
    }
    return RESULT(STATUS_CODE_SUCCESS, 0x44, 0x04, 0);
}

/* -------------------------------------------------------------------------------------------------
 * C API :: HASHMAP OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

void catrl_hashmap_init(CATRLLIB_HASHMAP* map, CATALYST_NUINT ksize, CATALYST_NUINT vsize) {
    map->keys = 0;
    map->values = 0;
    map->buckets = 0;
    map->ksize = ksize;
    map->vsize = vsize;
    map->cardinality = 0;
    map->capacity = 0;
    map->bcapacity = 0;
}

CATALYST_BOOL catrl_hashmap_add(CATRLLIB_HASHMAP* map, CATMMLIB_POINTER key, CATMMLIB_POINTER value) {
    NUINT entry;
    NUINT bucket = catrl_hash_probe(map->buckets, map->bcapacity, map->keys, map->ksize, key, &entry);
    if (entry != 0) return FALSE;
    catrl_store((BYTE*) map->keys + (NUINT) (map->cardinality * map->ksize), key, map->ksize);
    catrl_store((BYTE*) map->values + (NUINT) (map->cardinality * map->vsize), value, map->vsize);
    ++map->cardinality;
    catrl_hash_write(map->buckets, bucket, map->cardinality);
    return TRUE;
}

CATALYST_BOOL catrl_hashmap_remove(CATRLLIB_HASHMAP* map, CATMMLIB_POINTER key) {
    NUINT index = catrl_hash_remove(map->buckets, map->bcapacity, map->keys, map->ksize, map->cardinality, key);
    if (index == map->cardinality) return FALSE;
    --map->cardinality;
    if (index != map->cardinality) {
        catrl_store((BYTE*) map->values + (NUINT) (index * map->vsize),
            (const BYTE*) map->values + (NUINT) (map->cardinality * map->vsize), map->vsize);
    }
    return TRUE;
}

CATALYST_BOOL catrl_hashmap_contains(const CATRLLIB_HASHMAP* map, CATMMLIB_POINTER key) {
    return catrl_hash_find(map->buckets, map->bcapacity, map->keys, map->ksize, map->cardinality, key) != map->cardinality ? TRUE : FALSE;
}

CATMMLIB_POINTERW catrl_hashmap_get(CATRLLIB_HASHMAP* map, CATMMLIB_POINTER key) {
    NUINT index = catrl_hash_find(map->buckets, map->bcapacity, map->keys, map->ksize, map->cardinality, key);
    if (index == map->cardinality) return 0;
    return (BYTE*) map->values + (NUINT) (index * map->vsize);
}

CATALYST_BOOL catrl_hashmap_set(CATRLLIB_HASHMAP* map, CATMMLIB_POINTER key, CATMMLIB_POINTER value) {
    NUINT index = catrl_hash_find(map->buckets, map->bcapacity, map->keys, map->ksize, map->cardinality, key);
    if (index == map->cardinality) return FALSE;
    catrl_store((BYTE*) map->values + (NUINT) (index * map->vsize), value, map->vsize);
    return TRUE;
}

void catrl_hashmap_clear(CATRLLIB_HASHMAP* map) {
    catrl_hash_clear(map->buckets, map->bcapacity, &map->cardinality);
}

CATALYST_RESULT catrl_hashmap_expand(CATRLLIB_HASHMAP* map, CATALYST_NUINT capacity) {
    if (capacity <= map->capacity) {
        return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x4C, 0x01, 0);
    }
    if (capacity > (NUINT) (CATALYST_NUINT_MAX / map->ksize)) {
        return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x4C, 0x02, 0);
    }
    if (capacity > (NUINT) (CATALYST_NUINT_MAX / map->vsize)) {
        return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x4C, 0x03, 0);
    }
    if (!catrl_hash_capacity_fits(capacity)) {
        return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, 0x4C, 0x04, 0);
    }
    RESULT keys = catrl_grow_storage(&map->keys, (NUINT) (capacity * map->ksize));
    if (!status_code_is_success(keys.status)) {
        return RESULT(keys.status, 0x4C, 0x05, keys.detail);
    }
    RESULT values = catrl_grow_storage(&map->values, (NUINT) (capacity * map->vsize));
    if (!status_code_is_success(values.status)) {
        return RESULT(values.status, 0x4C, 0x06, values.detail);
    }
    /* A failed later resize retains the old logical capacity and index.
     * Earlier successful resizes may have grown or moved dense storage. */
    NUINT target = (NUINT) (capacity * (NUINT) 2);
    if (target != map->bcapacity) {
        RESULT buckets = catmm_heap_realloc(&map->buckets, (NUINT) (target * (NUINT) sizeof(NUINT)));
        if (!status_code_is_success(buckets.status)) {
            return RESULT(buckets.status, 0x4C, 0x07, buckets.detail);
        }
        map->bcapacity = target;
        catrl_hash_rebuild(map->buckets, target, map->keys, map->ksize, map->cardinality);
    }
    map->capacity = capacity;
    return RESULT(STATUS_CODE_SUCCESS, 0x4C, 0x08, 0);
}

CATALYST_RESULT catrl_hashmap_shrink(CATRLLIB_HASHMAP* map) {
    NUINT capacity = catrl_shrink_capacity(map->capacity, map->cardinality);
    if (capacity == map->capacity) {
        return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x4D, 0x01, 0);
    }
    RESULT keys = catmm_heap_realloc(&map->keys, (NUINT) (capacity * map->ksize));
    if (!status_code_is_success(keys.status)) {
        return RESULT(keys.status, 0x4D, 0x02, keys.detail);
    }
    /* Commit the smaller safe capacity before later fallible operations.
     * The old index remains valid if its resize fails. */
    map->capacity = capacity;
    RESULT values = catmm_heap_realloc(&map->values, (NUINT) (capacity * map->vsize));
    if (!status_code_is_success(values.status)) {
        return RESULT(values.status, 0x4D, 0x03, values.detail);
    }
    NUINT target = (NUINT) (capacity * (NUINT) 2);
    if (target != map->bcapacity) {
        RESULT buckets = catmm_heap_realloc(&map->buckets, (NUINT) (target * (NUINT) sizeof(NUINT)));
        if (!status_code_is_success(buckets.status)) {
            return RESULT(buckets.status, 0x4D, 0x04, buckets.detail);
        }
        map->bcapacity = target;
        catrl_hash_rebuild(map->buckets, target, map->keys, map->ksize, map->cardinality);
    }
    return RESULT(STATUS_CODE_SUCCESS, 0x4D, 0x05, 0);
}

CATALYST_RESULT catrl_hashmap_free(CATRLLIB_HASHMAP* map) {
    if (map->keys == 0 && map->values == 0 && map->buckets == 0) {
        return RESULT(STATUS_CODE_SUCCESS_NOOP, 0x4E, 0x01, 0);
    }
    if (map->keys != 0) {
        RESULT keys = catmm_heap_free(map->keys);
        if (!status_code_is_success(keys.status)) {
            return RESULT(keys.status, 0x4E, 0x02, keys.detail);
        }
        map->keys = 0;
        catrl_hash_clear(map->buckets, map->bcapacity, &map->cardinality);
        map->capacity = 0;
    }
    if (map->values != 0) {
        RESULT values = catmm_heap_free(map->values);
        if (!status_code_is_success(values.status)) {
            return RESULT(values.status, 0x4E, 0x03, values.detail);
        }
        map->values = 0;
    }
    if (map->buckets != 0) {
        RESULT buckets = catmm_heap_free(map->buckets);
        if (!status_code_is_success(buckets.status)) {
            return RESULT(buckets.status, 0x4E, 0x04, buckets.detail);
        }
        map->buckets = 0;
        map->bcapacity = 0;
    }
    return RESULT(STATUS_CODE_SUCCESS, 0x4E, 0x05, 0);
}
