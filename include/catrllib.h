#ifndef CATRLLIB_H
#define CATRLLIB_H
#include "catalyst.h"
#include "catmmlib.h"
#ifdef __cplusplus
extern "C" {
#endif

/* Export API */
#if defined(_WIN32) || defined(__CYGWIN__)
    #if defined(CATRLLIB_EXPORTS)
        #define CATRLLIB_API __declspec(dllexport)
    #elif defined(CATRLLIB_USE_DLL)
        #define CATRLLIB_API __declspec(dllimport)
    #else
        #define CATRLLIB_API
    #endif
#else
    #define CATRLLIB_API
#endif

/* -------------------------------------------------------------------------------------------------
 * C API :: COLLECTION STRUCTURES
 * ------------------------------------------------------------------------------------------------- */

/** A finite, unordered collection of distinct, fixed-size elements stored contiguously. */
typedef struct CATRLLIB_SET {
    CATMMLIB_POINTERW data;
    CATALYST_NUINT size;
    CATALYST_NUINT cardinality;
    CATALYST_NUINT capacity;
} CATRLLIB_SET;

/** A finite collection of distinct, fixed-size keys, each associated with a fixed-size value, stored contiguously. */
typedef struct CATRLLIB_MAP {
    CATMMLIB_POINTERW keys;
    CATMMLIB_POINTERW values;
    CATALYST_NUINT ksize;
    CATALYST_NUINT vsize;
    CATALYST_NUINT cardinality;
    CATALYST_NUINT capacity;
} CATRLLIB_MAP;

/** A finite, indexed collection of fixed-size elements stored contiguously. */
typedef struct CATRLLIB_ARRAY {
    CATMMLIB_POINTERW data;
    CATALYST_NUINT size;
    CATALYST_NUINT length;
    CATALYST_NUINT capacity;
} CATRLLIB_ARRAY;

/** A collection of data interpreted through metadata and a resolver function. */
typedef struct CATRLLIB_FILE CATRLLIB_FILE;
struct CATRLLIB_FILE {
    CATRLLIB_ARRAY metadata;
    CATRLLIB_ARRAY data;
    CATALYST_RESULT (*resolver)(
        const CATRLLIB_FILE* file,
        CATALYST_NUINT index,
        CATRLLIB_ARRAY* output
    );
};

/** Stream representation with managed producer state and chunk storage. */
typedef struct CATRLLIB_STREAM CATRLLIB_STREAM;
struct CATRLLIB_STREAM {
    CATMMLIB_POINTERW state;
    CATALYST_NUINT ssize;
    CATALYST_RESULT (*next)(
        CATRLLIB_STREAM* stream,
        CATMMLIB_POINTERW chunk,
        CATALYST_NUINT csize
    );
};

/* -------------------------------------------------------------------------------------------------
 * C API :: COLLECTION EXTENSIONS
 * ------------------------------------------------------------------------------------------------- */

/** A finite, ordered collection of fixed-size elements stored contiguously and retrieved in first-in, first-out (FIFO) order. */
typedef struct CATRLLIB_QUEUE {
    CATMMLIB_POINTERW data;
    CATALYST_NUINT size;
    CATALYST_NUINT length;
    CATALYST_NUINT capacity;
    CATALYST_NUINT head;
} CATRLLIB_QUEUE;

/** A finite, ordered collection of fixed-size elements stored contiguously and retrieved in last-in, first-out (LIFO) order. */
typedef struct CATRLLIB_STACK {
    CATMMLIB_POINTERW data;
    CATALYST_NUINT size;
    CATALYST_NUINT length;
    CATALYST_NUINT capacity;
} CATRLLIB_STACK;

/** A finite collection of fixed-size, reusable element slots stored contiguously, each of which may be independently acquired or released. */
typedef struct CATRLLIB_POOL {
    CATMMLIB_POINTERW data;
    CATMMLIB_POINTERW occupied;
    CATALYST_NUINT size;
    CATALYST_NUINT cardinality;
    CATALYST_NUINT capacity;
} CATRLLIB_POOL;

/** A finite collection of fixed-size elements associated with uniquely assigned numeric identities. */
typedef struct CATRLLIB_REGISTRY {
    CATMMLIB_POINTERW data;
    CATMMLIB_POINTERW keys;
    CATMMLIB_POINTERW pages;
    CATALYST_NUINT size;
    CATALYST_NUINT cardinality;
    CATALYST_NUINT slots;
    CATALYST_NUINT pslots;
    CATALYST_NUINT next;
} CATRLLIB_REGISTRY;

/* -------------------------------------------------------------------------------------------------
 * C API :: HASHED COLLECTIONS
 * ------------------------------------------------------------------------------------------------- */

/** A finite, unordered collection of distinct, fixed-size elements stored contiguously and indexed by hash. */
typedef struct CATRLLIB_HASHSET {
    CATMMLIB_POINTERW data;
    CATMMLIB_POINTERW buckets;
    CATALYST_NUINT size;
    CATALYST_NUINT cardinality;
    CATALYST_NUINT capacity;
    CATALYST_NUINT bcapacity;
} CATRLLIB_HASHSET;

/** A finite collection of distinct, fixed-size keys, each associated with a fixed-size value, stored contiguously and indexed by hash. */
typedef struct CATRLLIB_HASHMAP {
    CATMMLIB_POINTERW keys;
    CATMMLIB_POINTERW values;
    CATMMLIB_POINTERW buckets;
    CATALYST_NUINT ksize;
    CATALYST_NUINT vsize;
    CATALYST_NUINT cardinality;
    CATALYST_NUINT capacity;
    CATALYST_NUINT bcapacity;
} CATRLLIB_HASHMAP;

/* -------------------------------------------------------------------------------------------------
 * C API :: SET OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/** Initialize an empty set with elements of the specified size in bytes. */
CATRLLIB_API void catrl_set_init(CATRLLIB_SET* set, CATALYST_NUINT size);

/** Add an element to the set if it is not already present. Requires sufficient capacity. */
CATRLLIB_API CATALYST_BOOL catrl_set_add(CATRLLIB_SET* set, CATMMLIB_POINTER element);

/** Remove an element from the set if present. */
CATRLLIB_API CATALYST_BOOL catrl_set_remove(CATRLLIB_SET* set, CATMMLIB_POINTER element);

/** Determine whether an element belongs to the set. */
CATRLLIB_API CATALYST_BOOL catrl_set_contains(const CATRLLIB_SET* set, CATMMLIB_POINTER element);

/** Remove all elements from the set without changing its capacity. */
CATRLLIB_API void catrl_set_clear(CATRLLIB_SET* set);

/** Increase the set's capacity to accommodate the specified number of elements. */
CATRLLIB_API CATALYST_RESULT catrl_set_expand(CATRLLIB_SET* set, CATALYST_NUINT capacity);

/** Reduce the set's capacity to accommodate its existing elements. */
CATRLLIB_API CATALYST_RESULT catrl_set_shrink(CATRLLIB_SET* set);

/** Release the resources owned by the set. */
CATRLLIB_API CATALYST_RESULT catrl_set_free(CATRLLIB_SET* set);

/* -------------------------------------------------------------------------------------------------
 * C API :: MAP OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/** Initialize an empty map with keys and values of the specified sizes in bytes. */
CATRLLIB_API void catrl_map_init(CATRLLIB_MAP* map, CATALYST_NUINT ksize, CATALYST_NUINT vsize);

/** Add a key-value association if the key is not already present. Requires sufficient capacity. */
CATRLLIB_API CATALYST_BOOL catrl_map_add(CATRLLIB_MAP* map, CATMMLIB_POINTER key, CATMMLIB_POINTER value);

/** Remove a key and its associated value if present. */
CATRLLIB_API CATALYST_BOOL catrl_map_remove(CATRLLIB_MAP* map, CATMMLIB_POINTER key);

/** Determine whether a key belongs to the map. */
CATRLLIB_API CATALYST_BOOL catrl_map_contains(const CATRLLIB_MAP* map, CATMMLIB_POINTER key);

/** Borrow the writable value associated with a readable key, or null if absent. Requires an initialized Map. Reacquire after removal, clear, resize or free attempts; do not release independently. */
CATRLLIB_API CATMMLIB_POINTERW catrl_map_get(CATRLLIB_MAP* map, CATMMLIB_POINTER key);

/** Update the value associated with an existing key if present. */
CATRLLIB_API CATALYST_BOOL catrl_map_set(CATRLLIB_MAP* map, CATMMLIB_POINTER key, CATMMLIB_POINTER value);

/** Remove all associations from the map without changing its capacity. */
CATRLLIB_API void catrl_map_clear(CATRLLIB_MAP* map);

/** Increase the map's capacity to accommodate the specified number of associations. */
CATRLLIB_API CATALYST_RESULT catrl_map_expand(CATRLLIB_MAP* map, CATALYST_NUINT capacity);

/** Reduce the map's capacity to accommodate its existing associations. */
CATRLLIB_API CATALYST_RESULT catrl_map_shrink(CATRLLIB_MAP* map);

/** Release the resources owned by the map. */
CATRLLIB_API CATALYST_RESULT catrl_map_free(CATRLLIB_MAP* map);

/* -------------------------------------------------------------------------------------------------
 * C API :: ARRAY OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/** Initialize an empty array with elements of the specified size in bytes. */
CATRLLIB_API void catrl_array_init(CATRLLIB_ARRAY* array, CATALYST_NUINT size);

/** Append an element to the array. Requires sufficient capacity. */
CATRLLIB_API void catrl_array_add(CATRLLIB_ARRAY* array, CATMMLIB_POINTER element);

/** Insert an element at the specified index. Requires sufficient capacity. */
CATRLLIB_API void catrl_array_insert(CATRLLIB_ARRAY* array, CATALYST_NUINT index, CATMMLIB_POINTER element);

/** Remove the element at the specified index. */
CATRLLIB_API void catrl_array_remove(CATRLLIB_ARRAY* array, CATALYST_NUINT index);

/** Determine whether an element belongs to the array. */
CATRLLIB_API CATALYST_BOOL catrl_array_contains(const CATRLLIB_ARRAY* array, CATMMLIB_POINTER element);

/** Borrow the writable element at a valid index of an initialized Array. Reacquire after insertion, removal, clear, resize or free attempts; do not release independently. */
CATRLLIB_API CATMMLIB_POINTERW catrl_array_get(CATRLLIB_ARRAY* array, CATALYST_NUINT index);

/** Replace the element at the specified index. */
CATRLLIB_API void catrl_array_set(CATRLLIB_ARRAY* array, CATALYST_NUINT index, CATMMLIB_POINTER element);

/** Remove all elements from the array without changing its capacity. */
CATRLLIB_API void catrl_array_clear(CATRLLIB_ARRAY* array);

/** Increase the array's capacity to accommodate the specified number of elements. */
CATRLLIB_API CATALYST_RESULT catrl_array_expand(CATRLLIB_ARRAY* array, CATALYST_NUINT capacity);

/** Reduce the array's capacity to accommodate its existing elements. */
CATRLLIB_API CATALYST_RESULT catrl_array_shrink(CATRLLIB_ARRAY* array);

/** Release the resources owned by the array. */
CATRLLIB_API CATALYST_RESULT catrl_array_free(CATRLLIB_ARRAY* array);

/* -------------------------------------------------------------------------------------------------
 * C API :: FILE OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/* Initialize a file with metadata, data, and a resolver. */
CATRLLIB_API void catrl_file_init(CATRLLIB_FILE* file, CATRLLIB_ARRAY* metadata, CATRLLIB_ARRAY* data, CATALYST_RESULT (*resolver)(const CATRLLIB_FILE*, CATALYST_NUINT, CATRLLIB_ARRAY*));

/* Resolve the data associated with a file index. */
CATRLLIB_API CATALYST_RESULT catrl_file_get(const CATRLLIB_FILE* file, CATALYST_NUINT index, CATRLLIB_ARRAY* output);

/* Release resources owned by the file. */
CATRLLIB_API CATALYST_RESULT catrl_file_free(CATRLLIB_FILE* file);

/* -------------------------------------------------------------------------------------------------
 * C API :: STREAM OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/** Initialize a stream with ssize bytes of state and a nonzero chunk lifetime. */
CATRLLIB_API CATALYST_RESULT catrl_stream_init(CATRLLIB_STREAM* stream, CATALYST_NUINT ssize, CATALYST_NUINT lifetime, CATALYST_RESULT (*next)(CATRLLIB_STREAM*, CATMMLIB_POINTERW, CATALYST_NUINT));

/** Produce csize bytes into managed storage, retaining the lifetime most recent chunks. */
CATRLLIB_API CATALYST_RESULT catrl_stream_next(CATRLLIB_STREAM* stream, CATALYST_NUINT csize, CATMMLIB_POINTERW* output);

/** Release all managed state and chunk allocations. */
CATRLLIB_API CATALYST_RESULT catrl_stream_free(CATRLLIB_STREAM* stream);

/* -------------------------------------------------------------------------------------------------
 * C API :: QUEUE OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/** Initialize unused Queue storage without allocation; size is nonzero bytes per element. */
CATRLLIB_API void catrl_queue_init(CATRLLIB_QUEUE* queue, CATALYST_NUINT size);

/** Copy size readable bytes from outside the initialized Queue and its allocation; requires length < capacity. */
CATRLLIB_API void catrl_queue_enqueue(CATRLLIB_QUEUE* queue, CATMMLIB_POINTER element);

/** Remove the oldest element and copy size bytes to valid non-overlapping output outside the Queue; return FALSE without changing output if empty. */
CATRLLIB_API CATALYST_BOOL catrl_queue_dequeue(CATRLLIB_QUEUE* queue, CATMMLIB_POINTERW output);

/** Borrow the oldest writable element, or null if empty; reacquire after mutation or resize/free attempts. Do not free independently. */
CATRLLIB_API CATMMLIB_POINTERW catrl_queue_peek(CATRLLIB_QUEUE* queue);

/** Clear an initialized Queue and reset head without changing capacity. */
CATRLLIB_API void catrl_queue_clear(CATRLLIB_QUEUE* queue);

/** Expand an initialized Queue to the requested larger capacity, preserving order; smaller/equal requests are no-ops. Failure preserves the Queue. */
CATRLLIB_API CATALYST_RESULT catrl_queue_expand(CATRLLIB_QUEUE* queue, CATALYST_NUINT capacity);

/** Halve capacity (at least length), preserving order. Failure retains capacity and elements but may normalize head and move elements. */
CATRLLIB_API CATALYST_RESULT catrl_queue_shrink(CATRLLIB_QUEUE* queue);

/** Release an initialized Queue, retaining element size for reuse. Failure retains ownership; unallocated storage is a no-op. */
CATRLLIB_API CATALYST_RESULT catrl_queue_free(CATRLLIB_QUEUE* queue);


/* -------------------------------------------------------------------------------------------------
 * C API :: STACK OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/** Initialize unused Stack storage without allocation; size is nonzero bytes per element. */
CATRLLIB_API void catrl_stack_init(CATRLLIB_STACK* stack, CATALYST_NUINT size);

/** Copy size readable bytes from outside the initialized Stack and its allocation; requires length < capacity. */
CATRLLIB_API void catrl_stack_push(CATRLLIB_STACK* stack, CATMMLIB_POINTER element);

/** Remove the top element and copy size bytes to valid non-overlapping output outside the Stack; return FALSE without changing output if empty. */
CATRLLIB_API CATALYST_BOOL catrl_stack_pop(CATRLLIB_STACK* stack, CATMMLIB_POINTERW output);

/** Borrow the writable top element, or null if empty; reacquire after mutation or resize/free attempts. Do not free independently. */
CATRLLIB_API CATMMLIB_POINTERW catrl_stack_peek(CATRLLIB_STACK* stack);

/** Clear an initialized Stack without releasing storage or changing capacity. */
CATRLLIB_API void catrl_stack_clear(CATRLLIB_STACK* stack);

/** Expand an initialized Stack to the requested larger capacity; smaller/equal requests are no-ops. Failure leaves it unchanged. */
CATRLLIB_API CATALYST_RESULT catrl_stack_expand(CATRLLIB_STACK* stack, CATALYST_NUINT capacity);

/** Halve capacity (at least length), preserving elements and order. Failure leaves the Stack unchanged. */
CATRLLIB_API CATALYST_RESULT catrl_stack_shrink(CATRLLIB_STACK* stack);

/** Release an initialized Stack, retaining element size for reuse. Failure retains ownership; unallocated storage is a no-op. */
CATRLLIB_API CATALYST_RESULT catrl_stack_free(CATRLLIB_STACK* stack);

/* -------------------------------------------------------------------------------------------------
 * C API :: POOL OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/** Initialize unused Pool storage without allocation; size is nonzero bytes per slot. */
CATRLLIB_API void catrl_pool_init(CATRLLIB_POOL* pool, CATALYST_NUINT size);

/** Acquire the lowest available index without allocation; initialize its slot before reading. Output must be writable and outside Pool storage; FALSE leaves it unchanged. */
CATRLLIB_API CATALYST_BOOL catrl_pool_acquire(CATRLLIB_POOL* pool, CATALYST_NUINT* index);

/** Release an occupied index without erasing bytes or moving other slots; return FALSE for absent or out-of-range indices. */
CATRLLIB_API CATALYST_BOOL catrl_pool_release(CATRLLIB_POOL* pool, CATALYST_NUINT index);

/** Return TRUE for an occupied index; FALSE for absent or out-of-range indices. */
CATRLLIB_API CATALYST_BOOL catrl_pool_contains(const CATRLLIB_POOL* pool, CATALYST_NUINT index);

/** Borrow the writable occupied slot or null if unavailable. Reacquire after release, clear, resize/free attempts; do not free independently. */
CATRLLIB_API CATMMLIB_POINTERW catrl_pool_get(CATRLLIB_POOL* pool, CATALYST_NUINT index);

/** Release all occupied slots without erasing data bytes or changing capacity. */
CATRLLIB_API void catrl_pool_clear(CATRLLIB_POOL* pool);

/** Expand an initialized Pool to the requested larger capacity, preserving indices and contents; failure may retain extra zero bitmap storage. */
CATRLLIB_API CATALYST_RESULT catrl_pool_expand(CATRLLIB_POOL* pool, CATALYST_NUINT capacity);

/** Halve capacity without truncating occupied indices. A bitmap resize failure may retain the smaller logical capacity and extra bitmap storage. */
CATRLLIB_API CATALYST_RESULT catrl_pool_shrink(CATRLLIB_POOL* pool);

/** Release data then bitmap, retaining slot size for reuse. Failure retains unreleased ownership for retry; no allocations is a no-op. */
CATRLLIB_API CATALYST_RESULT catrl_pool_free(CATRLLIB_POOL* pool);

/* -------------------------------------------------------------------------------------------------
 * C API :: REGISTRY OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/** Initialize unused Registry storage without allocation. */
CATRLLIB_API void catrl_registry_init(CATRLLIB_REGISTRY* registry, CATALYST_NUINT size);

/** Copy an element into reserved storage and assign a new numeric identity. */
CATRLLIB_API CATALYST_RESULT catrl_registry_register(CATRLLIB_REGISTRY* registry, CATMMLIB_POINTER element, CATALYST_NUINT* identity);

/** Remove a registered identity and release its lookup page when empty. */
CATRLLIB_API CATALYST_RESULT catrl_registry_deregister(CATRLLIB_REGISTRY* registry, CATALYST_NUINT identity);

/** Determine whether an identity is registered. */
CATRLLIB_API CATALYST_BOOL catrl_registry_contains(const CATRLLIB_REGISTRY* registry, CATALYST_NUINT identity);

/** Borrow the writable element associated with an identity or null if absent. */
CATRLLIB_API CATMMLIB_POINTERW catrl_registry_get(CATRLLIB_REGISTRY* registry, CATALYST_NUINT identity);

/** Replace the element associated with an existing identity. */
CATRLLIB_API CATALYST_BOOL catrl_registry_set(CATRLLIB_REGISTRY* registry, CATALYST_NUINT identity, CATMMLIB_POINTER element);

/** Remove registered elements and release their lookup pages without reusing identities. */
CATRLLIB_API CATALYST_RESULT catrl_registry_clear(CATRLLIB_REGISTRY* registry);

/** Increase the number of reserved element slots. */
CATRLLIB_API CATALYST_RESULT catrl_registry_expand(CATRLLIB_REGISTRY* registry, CATALYST_NUINT slots);

/** Reduce unused element and page-directory storage without invalidating live identities. */
CATRLLIB_API CATALYST_RESULT catrl_registry_shrink(CATRLLIB_REGISTRY* registry);

/** Release owned Registry storage while retaining the element size and identity sequence. */
CATRLLIB_API CATALYST_RESULT catrl_registry_free(CATRLLIB_REGISTRY* registry);

/* -------------------------------------------------------------------------------------------------
 * C API :: HASHSET OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/** Initialize unused HashSet storage without allocation; size is nonzero bytes per element. */
CATRLLIB_API void catrl_hashset_init(CATRLLIB_HASHSET* set, CATALYST_NUINT size);

/** Copy size readable bytes from outside the initialized HashSet and its allocations; return TRUE on insertion, FALSE on duplicate. Requires spare capacity for a new element. */
CATRLLIB_API CATALYST_BOOL catrl_hashset_add(CATRLLIB_HASHSET* set, CATMMLIB_POINTER element);

/** Remove a member matching size readable bytes; return FALSE if absent. May relocate the last member; retains capacity. */
CATRLLIB_API CATALYST_BOOL catrl_hashset_remove(CATRLLIB_HASHSET* set, CATMMLIB_POINTER element);

/** Test membership using size readable bytes and byte equality in an initialized HashSet. */
CATRLLIB_API CATALYST_BOOL catrl_hashset_contains(const CATRLLIB_HASHSET* set, CATMMLIB_POINTER element);

/** Remove all members without releasing storage or changing capacity. */
CATRLLIB_API void catrl_hashset_clear(CATRLLIB_HASHSET* set);

/** Expand to the requested larger element capacity and rebuild the bucket index; smaller/equal requests are no-ops. */
CATRLLIB_API CATALYST_RESULT catrl_hashset_expand(CATRLLIB_HASHSET* set, CATALYST_NUINT capacity);

/** Reduce capacity without discarding members; rebuild the bucket index as needed. */
CATRLLIB_API CATALYST_RESULT catrl_hashset_shrink(CATRLLIB_HASHSET* set);

/** Release owned element and bucket storage, retaining element size for reuse; retain unreleased ownership on failure. */
CATRLLIB_API CATALYST_RESULT catrl_hashset_free(CATRLLIB_HASHSET* set);

/* -------------------------------------------------------------------------------------------------
 * C API :: HASHMAP OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/** Initialize unused HashMap storage without allocation; ksize and vsize are nonzero bytes per key and value. */
CATRLLIB_API void catrl_hashmap_init(CATRLLIB_HASHMAP* map, CATALYST_NUINT ksize, CATALYST_NUINT vsize);

/** Copy readable key and value bytes from outside the initialized HashMap and its allocations; return FALSE on duplicate without replacing its value. Requires spare capacity for a new key. */
CATRLLIB_API CATALYST_BOOL catrl_hashmap_add(CATRLLIB_HASHMAP* map, CATMMLIB_POINTER key, CATMMLIB_POINTER value);

/** Remove the association matching ksize readable key bytes; return FALSE if absent. May relocate the last association; retains capacity. */
CATRLLIB_API CATALYST_BOOL catrl_hashmap_remove(CATRLLIB_HASHMAP* map, CATMMLIB_POINTER key);

/** Test membership using ksize readable key bytes and byte equality in an initialized HashMap. */
CATRLLIB_API CATALYST_BOOL catrl_hashmap_contains(const CATRLLIB_HASHMAP* map, CATMMLIB_POINTER key);

/** Borrow the writable value associated with a readable key, or null if absent. Reacquire after removal, clear, resize or free attempts; do not release independently. */
CATRLLIB_API CATMMLIB_POINTERW catrl_hashmap_get(CATRLLIB_HASHMAP* map, CATMMLIB_POINTER key);

/** Update an existing key's value from vsize readable bytes outside the HashMap and its allocations; return FALSE if absent. */
CATRLLIB_API CATALYST_BOOL catrl_hashmap_set(CATRLLIB_HASHMAP* map, CATMMLIB_POINTER key, CATMMLIB_POINTER value);

/** Remove all associations without releasing storage or changing capacity. */
CATRLLIB_API void catrl_hashmap_clear(CATRLLIB_HASHMAP* map);

/** Expand to the requested larger association capacity and rebuild the bucket index; smaller/equal requests are no-ops. */
CATRLLIB_API CATALYST_RESULT catrl_hashmap_expand(CATRLLIB_HASHMAP* map, CATALYST_NUINT capacity);

/** Reduce capacity without discarding associations; rebuild the bucket index as needed. */
CATRLLIB_API CATALYST_RESULT catrl_hashmap_shrink(CATRLLIB_HASHMAP* map);

/** Release owned key, value and bucket storage, retaining key and value sizes for reuse; retain unreleased ownership on failure. */
CATRLLIB_API CATALYST_RESULT catrl_hashmap_free(CATRLLIB_HASHMAP* map);

#ifdef __cplusplus
} /* extern C */
#endif
#endif /* CATRLLIB_H */
