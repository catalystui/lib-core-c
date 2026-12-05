#include "catmmlib.internal.hpp"

using namespace catalyst;

/* -------------------------------------------------------------------------------------------------
 * MANAGED HEAP
 * ------------------------------------------------------------------------------------------------- */

#if CATMMLIB_MANAGED_HEAP
/* Payload size classes share slabs with bounded backing extents.
 * Slots hold an aligned private header followed by the native extent
 * (including the shared Core prefix).
 * Only partially occupied slabs enter the available list; one empty slab per
 * class is retained separately. Full slabs remain reachable from their slots.
 * Virgin slots are carved lazily.
 */
    #if TARGET_SIZEOF_ADDRESS >= 4
static const NUINT catmm_slab_max = (NUINT) 524288;
static const NUINT catmm_payload_max = (NUINT) 131072;
    #else
static const NUINT catmm_slab_max = (NUINT) 32768;
static const NUINT catmm_payload_max = (NUINT) 16384;
    #endif
static const BYTE catmm_class_count = (BYTE) 16;

/* Store metadata as bytes in native storage, just like allocation headers.
 * Raw addresses identify metadata; only local objects are accessed as structs.
 */
struct CATMMLIB_HEAP_SLOT_HEADER {
    BYTE* owner;
    BYTE* next;
    struct CATMMLIB_HEAP_CLASS* pool;
};

union CATMMLIB_HEAP_SLOT {
    CATMMLIB_HEAP_SLOT_HEADER header;
    CATMMLIB_NATIVE_PREFIX alignment;
};

struct CATMMLIB_HEAP_SLAB {
    BYTE* previous;
    BYTE* next;
    BYTE* available;
    BYTE* next_unused;
    NUINT unused;
    NUINT live;
    NUINT extent;
};

union CATMMLIB_HEAP_SLAB_PREFIX {
    CATMMLIB_HEAP_SLAB slab;
    CATMMLIB_HEAP_SLOT alignment;
};

struct CATMMLIB_HEAP_CLASS {
    BYTE* partial;
    BYTE* empty;
    BYTE lock;
};

typedef char CATMMLIB_slab_layout_fits[
    (sizeof(CATMMLIB_HEAP_SLAB_PREFIX) + sizeof(CATMMLIB_HEAP_SLOT) +
        sizeof(CATMMLIB_NATIVE_PREFIX) * 2 <= 4096 &&
        sizeof(CATMMLIB_HEAP_SLOT) % sizeof(CATMMLIB_NATIVE_PREFIX) == 0) ? 1 : -1];

static CATMMLIB_HEAP_CLASS catmm_classes[catmm_class_count];

/* Pad the slab prefix to the same extent granularity as the native prefix.
 * This also preserves 16-byte native heap alignment on Windows x64. */
static const NUINT catmm_slab_prefix = (NUINT) (((sizeof(CATMMLIB_HEAP_SLAB_PREFIX) + sizeof(CATMMLIB_NATIVE_PREFIX) - 1) /
    sizeof(CATMMLIB_NATIVE_PREFIX)) * sizeof(CATMMLIB_NATIVE_PREFIX));

/* Classify the payload without calculating slab geometry on reuse or release. */
static BYTE catmm_heap_class(NUINT payload, NUINT* capacity) {
    if (payload > catmm_payload_max) {
        *capacity = 0;
        return catmm_class_count;
    }
    if (payload <= (NUINT) 8) {
        *capacity = (NUINT) 8;
        return 0;
    }
    /* The class is the bit length of (payload - 1) / 8. The payload
     * cutoff guarantees a representable shift and capacity. */
    NUINT remaining = (NUINT) ((payload - (NUINT) 1) >> 3);
    static const BYTE nibble_bits[16] = { 0, 1, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4 };
    BYTE index = 0;
    if (remaining >= (NUINT) 256) {
        remaining = (NUINT) (remaining >> 8);
        index = 8;
    }
    if (remaining >= (NUINT) 16) {
        remaining = (NUINT) (remaining >> 4);
        index = (BYTE) (index + (BYTE) 4);
    }
    index = (BYTE) (index + nibble_bits[remaining]);
    *capacity = (NUINT) ((NUINT) 8 << index);
    return index;
}

/* Caller holds the lock; slab is not in the partial list. The caller writes
 * the updated local header back to its storage. */
static void catmm_heap_link(CATMMLIB_HEAP_CLASS* pool, BYTE* address, CATMMLIB_HEAP_SLAB* slab) {
    slab->previous = 0;
    slab->next = pool->partial;
    if (pool->partial != 0) {
        CATMMLIB_HEAP_SLAB next;
        catmm_copy(&next, pool->partial, (NUINT) sizeof(next));
        next.previous = address;
        catmm_copy(pool->partial, &next, (NUINT) sizeof(next));
    }
    pool->partial = address;
}

/* Caller holds the lock; neighbors describe a member of the partial list.
 * Only neighbors are accessed, so this also works after successful unmapping.
 */
static void catmm_heap_unlink(CATMMLIB_HEAP_CLASS* pool, BYTE* previous, BYTE* next) {
    if (previous != 0) {
        CATMMLIB_HEAP_SLAB header;
        catmm_copy(&header, previous, (NUINT) sizeof(header));
        header.next = next;
        catmm_copy(previous, &header, (NUINT) sizeof(header));
    } else {
        pool->partial = next;
    }
    if (next != 0) {
        CATMMLIB_HEAP_SLAB header;
        catmm_copy(&header, next, (NUINT) sizeof(header));
        header.previous = previous;
        catmm_copy(next, &header, (NUINT) sizeof(header));
    }
}

/* Only idle cached slabs are released at library teardown. This is best-effort:
 * there is no public operation or caller to receive a teardown failure.
 * Normal release failures are reported synchronously by heap release.
 */
    #if defined(_MSC_VER)
namespace {
struct CATMMLIB_HEAP_LIFETIME {
    ~CATMMLIB_HEAP_LIFETIME();
};
static CATMMLIB_HEAP_LIFETIME catmm_heap_lifetime;
CATMMLIB_HEAP_LIFETIME::~CATMMLIB_HEAP_LIFETIME() {
    #else
static void __attribute__((destructor)) catmm_heap_dispose() {
    #endif
    /* Library teardown requires quiescent callers; never wait on a thread
     * that the operating system may already have terminated. */
    for (BYTE index = 0; index < catmm_class_count; ++index) {
        CATMMLIB_HEAP_CLASS* pool = &catmm_classes[index];
        if (pool->empty != 0) {
            CATMMLIB_HEAP_SLAB slab;
            catmm_copy(&slab, pool->empty, (NUINT) sizeof(slab));
            if (status_code_is_success(catmm_platform_free(pool->empty, slab.extent).status)) {
                pool->empty = 0;
            }
        }
    }
}
    #if defined(_MSC_VER)
} /* anonymous namespace */
    #endif
#endif /* CATMMLIB_MANAGED_HEAP */

/* overwrite bytes at the beginning of the payload will be filled by the
 * caller before the replacement can become public; ordinary allocations use zero. */
static RESULT catmm_heap_extent_alloc(CATMMLIB_POINTERW* memory, NUINT size, NUINT* backing_size, NUINT overwrite) {
    *memory = 0;
    CATMMLIB_POINTERW base = 0;
    RESULT allocation(STATUS_CODE_SUCCESS, 0x04, 0x02, 0);
#if CATMMLIB_MANAGED_HEAP
    const NUINT prefix = (NUINT) sizeof(CATMMLIB_NATIVE_PREFIX);
    NUINT capacity;
    BYTE index = catmm_heap_class((NUINT) (size - prefix), &capacity);
    if (index != catmm_class_count) {
        CATMMLIB_HEAP_CLASS* pool = &catmm_classes[index];
        catmm_platform_lock(&pool->lock);
        BYTE* address = pool->partial;
        BOOL wasPartial = address != 0 ? TRUE : FALSE;
        CATMMLIB_HEAP_SLAB slab;
        if (address == 0) {
            address = pool->empty;
            if (address != 0) pool->empty = 0;
        }
        if (address != 0) {
            catmm_copy(&slab, address, (NUINT) sizeof(slab));
        } else {
            NUINT slotCapacity = (NUINT) (((capacity + prefix + prefix - (NUINT) 1) / prefix) * prefix);
            NUINT stride = (NUINT) (slotCapacity + (NUINT) sizeof(CATMMLIB_HEAP_SLOT));
            NUINT slots = (NUINT) ((catmm_slab_max - catmm_slab_prefix) / stride);
            NUINT limit = (NUINT) 64;
    #if TARGET_SIZEOF_ADDRESS >= 4
            /* Small payloads dominate composite creation. Retain one larger
             * slab rather than repeatedly map/unmap many small slabs.
             * Keep both the existing extent bound and the narrow-target policy. */
            if (capacity <= (NUINT) 32) limit = (NUINT) 1024;
            /* Cache one large allocation without reserving multiple large slots. */
            if (capacity == catmm_payload_max) limit = (NUINT) 1;
    #endif
            if (slots > limit) slots = limit;
            NUINT extent = (NUINT) (catmm_slab_prefix + stride * slots);
            if (extent < (NUINT) 4096) extent = (NUINT) 4096;
            allocation = catmm_platform_alloc(&base, extent);
            if (status_code_is_success(allocation.status)) {
                address = (BYTE*) base;
                slab.previous = 0;
                slab.next = 0;
                slab.available = 0;
                slab.next_unused = address + catmm_slab_prefix;
                slab.unused = (NUINT) ((extent - catmm_slab_prefix) /
                    stride);
                slab.live = 0;
                slab.extent = extent;
            }
        }
        BOOL reused = FALSE;
        if (address != 0) {
            BYTE* slot = slab.available;
            CATMMLIB_HEAP_SLOT_HEADER slotHeader;
            if (slot != 0) {
                catmm_copy(&slotHeader, slot, (NUINT) sizeof(slotHeader));
                slab.available = slotHeader.next;
                reused = TRUE;
            } else {
                slot = slab.next_unused;
                slotHeader.owner = address;
                slotHeader.next = 0;
                slotHeader.pool = pool;
                catmm_copy(slot, &slotHeader, (NUINT) sizeof(slotHeader));
                NUINT slotCapacity = (NUINT) (((capacity + prefix + prefix - (NUINT) 1) / prefix) * prefix);
                slab.next_unused += (NUINT) (sizeof(CATMMLIB_HEAP_SLOT) + slotCapacity);
                --slab.unused;
            }
            ++slab.live;
            if (slab.available == 0 && slab.unused == 0) {
                if (wasPartial) catmm_heap_unlink(pool, slab.previous, slab.next);
            } else if (!wasPartial) {
                catmm_heap_link(pool, address, &slab);
            }
            catmm_copy(address, &slab, (NUINT) sizeof(slab));
            base = slot + sizeof(CATMMLIB_HEAP_SLOT);
            *backing_size = capacity;
        }
        catmm_platform_unlock(&pool->lock);
        /* The live slot now belongs exclusively to this allocation. Clear
         * reused storage outside the lock, before publishing the pointer.
         */
        NUINT payload = (NUINT) (size - prefix);
        if (reused && overwrite < payload) {
            catmm_fill((BYTE*) base + prefix + overwrite, (BYTE) 0, (NUINT) (payload - overwrite));
        }
    } else
#endif
    {
        (void) overwrite;
        allocation = catmm_platform_alloc(&base, size);
    }
    if (!status_code_is_success(allocation.status)) {
        return RESULT(allocation.status, 0x04, 0x01, allocation.detail);
    }
    *memory = base;
    return RESULT(STATUS_CODE_SUCCESS, 0x04, 0x02, 0);
}

static RESULT catmm_heap_extent_free(CATMMLIB_POINTERW memory, CATALYST_NUINT size) {
    RESULT release(STATUS_CODE_SUCCESS, 0x06, 0x02, 0);
#if CATMMLIB_MANAGED_HEAP
    const NUINT prefix = (NUINT) sizeof(CATMMLIB_NATIVE_PREFIX);
    if ((NUINT) (size - prefix) <= catmm_payload_max) {
        BYTE* slot = (BYTE*) memory - sizeof(CATMMLIB_HEAP_SLOT);
        CATMMLIB_HEAP_SLOT_HEADER slotHeader;
        catmm_copy(&slotHeader, slot, (NUINT) sizeof(slotHeader));
        /* The caller exclusively owns this slot. Its class and slab were
         * fixed when carved; lock the class before reading the shared slab. */
        CATMMLIB_HEAP_CLASS* pool = slotHeader.pool;
        catmm_platform_lock(&pool->lock);
        BYTE* address = slotHeader.owner;
        CATMMLIB_HEAP_SLAB slab;
        catmm_copy(&slab, address, (NUINT) sizeof(slab));
        BOOL wasPartial = slab.available != 0 || slab.unused != 0 ? TRUE : FALSE;
        if (slab.live == (NUINT) 1 && pool->empty != 0) {
            /* Reclaim a surplus empty slab. Do not modify the live allocation
             * or its list membership until native release succeeds.
             */
            release = catmm_platform_free(address, slab.extent);
            if (status_code_is_success(release.status) && wasPartial) {
                catmm_heap_unlink(pool, slab.previous, slab.next);
            }
        } else {
            slotHeader.next = slab.available;
            catmm_copy(slot, &slotHeader, (NUINT) sizeof(slotHeader));
            slab.available = slot;
            --slab.live;
            if (slab.live == 0) {
                if (wasPartial) catmm_heap_unlink(pool, slab.previous, slab.next);
                pool->empty = address;
            } else if (!wasPartial) {
                catmm_heap_link(pool, address, &slab);
            }
            catmm_copy(address, &slab, (NUINT) sizeof(slab));
        }
        catmm_platform_unlock(&pool->lock);
    } else
#endif
    {
        release = catmm_platform_free(memory, size);
    }
    if (!status_code_is_success(release.status)) {
        return RESULT(release.status, 0x06, 0x01, release.detail);
    }
    return RESULT(STATUS_CODE_SUCCESS, 0x06, 0x02, 0);
}

/* -------------------------------------------------------------------------------------------------
 * MEMORY ALLOCATION & MANAGEMENT
 * ------------------------------------------------------------------------------------------------- */

/* Contexts: native alloc/realloc/free 01/02/03; heap alloc/realloc/free 04/05/06. Every reporting site has a distinct
 * operation within its context. Native backend sites reserve 01/02 (and alloc
 * 06/07 for page-rounding overflow/unsupported page size). Shared resize 0A
 * reports cleanup failure (or a fatal original-release failure); detail is the
 * other failure's status when different, zero otherwise.
 * Shared operations are assigned below.
 */

/* overwrite is at most size and nonzero only for private resize replacements. */
static RESULT catmm_allocate(CATMMLIB_POINTERW* memory, NUINT size, BOOL managed, NUINT overwrite) {
    const CONTEXT_CODE context = managed ? (CONTEXT_CODE) 0x04 : (CONTEXT_CODE) 0x01;
    *memory = 0;
    const NUINT prefix = (NUINT) sizeof(CATMMLIB_NATIVE_PREFIX);
    if (size > (NUINT) (CATALYST_NUINT_MAX - prefix)) {
        return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, context, 0x03, 0);
    }
    CATMMLIB_POINTERW base = 0;
    NUINT backingSize = size;
    RESULT allocation = managed
        ? catmm_heap_extent_alloc(&base, (NUINT) (prefix + size), &backingSize, overwrite)
        : catmm_platform_alloc(&base, (NUINT) (prefix + size));
    if (!status_code_is_success(allocation.status)) {
        return RESULT(allocation.status, context, 0x04, allocation.detail);
    }
    CATMMLIB_MEMORY_HEADER header;
    header.requested_size = size;
    header.backing_size = backingSize;
    header.pending = 0;
    catmm_copy(base, &header, (NUINT) sizeof(header));
    BYTE* payload = (BYTE*) base + prefix;
    *memory = payload;
    return RESULT(STATUS_CODE_SUCCESS, context, 0x05, 0);
}

static RESULT catmm_release(CATMMLIB_POINTERW memory, BOOL managed) {
    const CONTEXT_CODE context = managed ? (CONTEXT_CODE) 0x06 : (CONTEXT_CODE) 0x03;
    const NUINT prefix = (NUINT) sizeof(CATMMLIB_NATIVE_PREFIX);
    CATMMLIB_POINTERW base = (BYTE*) memory - prefix;
    CATMMLIB_MEMORY_HEADER header;
    catmm_copy(&header, base, (NUINT) sizeof(header));
    if ((managed || !TARGET_PLATFORM_WIN32) && header.pending != 0) {
        CATMMLIB_MEMORY_HEADER pendingHeader;
        catmm_copy(&pendingHeader, header.pending, (NUINT) sizeof(pendingHeader));
        NUINT pendingSize = (NUINT) (prefix + pendingHeader.backing_size);
        RESULT cleanup = managed ? catmm_heap_extent_free(header.pending, pendingSize)
            : catmm_platform_free(header.pending, pendingSize);
        if (!status_code_is_success(cleanup.status)) {
            return RESULT(cleanup.status, context, 0x05, cleanup.detail);
        }
        header.pending = 0;
        catmm_copy(base, &header, (NUINT) sizeof(header));
    }
    NUINT extent = (NUINT) (prefix + header.backing_size);
    RESULT release = managed ? catmm_heap_extent_free(base, extent) : catmm_platform_free(base, extent);
    if (!status_code_is_success(release.status)) {
        return RESULT(release.status, context, 0x03, release.detail);
    }
    return RESULT(STATUS_CODE_SUCCESS, context, 0x04, 0);
}

static RESULT catmm_resize(CATMMLIB_POINTERW* memory, NUINT new_size, BOOL managed) {
    const CONTEXT_CODE context = managed ? (CONTEXT_CODE) 0x05 : (CONTEXT_CODE) 0x02;
    if (*memory == 0) {
        RESULT allocation = catmm_allocate(memory, new_size, managed, 0);
        return RESULT(allocation.status, context, 0x03, allocation.detail);
    }
    if (new_size == 0) {
        RESULT release = catmm_release(*memory, managed);
        if (status_code_is_success(release.status)) {
            *memory = 0;
        }
        return RESULT(release.status, context, 0x04, release.detail);
    }
    const NUINT prefix = (NUINT) sizeof(CATMMLIB_NATIVE_PREFIX);
    if (new_size > (NUINT) (CATALYST_NUINT_MAX - prefix)) {
        return RESULT(STATUS_CODE_ERROR_BUFFER_OVERFLOW, context, 0x05, 0);
    }
    CATMMLIB_POINTERW base = (BYTE*) *memory - prefix;
    CATMMLIB_MEMORY_HEADER header;
    catmm_copy(&header, base, (NUINT) sizeof(header));
#if TARGET_PLATFORM_WIN32
    if (!managed) {
        if (new_size != header.requested_size) {
            RESULT resize = catmm_platform_realloc(&base, (NUINT) (prefix + new_size));
            if (!status_code_is_success(resize.status)) {
                return RESULT(resize.status, context, 0x06, resize.detail);
            }
            header.requested_size = new_size;
            header.backing_size = new_size;
            catmm_copy(base, &header, (NUINT) sizeof(header));
            *memory = (BYTE*) base + prefix;
        }
    } else
#endif
    {
        if (header.pending != 0) {
            CATMMLIB_MEMORY_HEADER pendingHeader;
            catmm_copy(&pendingHeader, header.pending, (NUINT) sizeof(pendingHeader));
            NUINT pendingSize = (NUINT) (prefix + pendingHeader.backing_size);
            RESULT cleanup = managed ? catmm_heap_extent_free(header.pending, pendingSize)
                : catmm_platform_free(header.pending, pendingSize);
            if (!status_code_is_success(cleanup.status)) {
                return RESULT(cleanup.status, context, 0x08, cleanup.detail);
            }
            header.pending = 0;
            catmm_copy(base, &header, (NUINT) sizeof(header));
        }
        if (new_size != header.requested_size) {
            NUINT oldExtent = (NUINT) (prefix + header.backing_size);
            NUINT newExtent = (NUINT) (prefix + new_size);
            BOOL matches = managed && new_size <= header.backing_size &&
                (new_size >= header.backing_size / (NUINT) 2 || header.backing_size <= (NUINT) 8) ? TRUE : FALSE;
#if TARGET_PLATFORM_DARWIN
            if (!managed) matches = catmm_platform_extent_matches(oldExtent, newExtent);
#endif
            if (matches) {
                /* Shrink retains the native storage; clear bytes re-exposed by a
                 * later growth, since they may contain the caller's old data.
                 */
                NUINT dirtyEnd = new_size < header.backing_size ? new_size : header.backing_size;
                if (dirtyEnd > header.requested_size) {
                    catmm_fill((BYTE*) *memory + header.requested_size, (BYTE) 0, (NUINT) (dirtyEnd - header.requested_size));
                }
                if (new_size <= header.backing_size) {
                    catmm_copy(base, &new_size, (NUINT) sizeof(new_size));
                } else {
                    /* Previously unexposed bytes in the last native page are zero. */
                    header.requested_size = new_size;
                    header.backing_size = new_size;
                    catmm_copy(base, &header, (NUINT) sizeof(header));
                }
#if TARGET_PLATFORM_DARWIN
            } else if (!managed && new_size < header.requested_size) {
                NUINT retainedExtent;
                RESULT shrink = catmm_platform_shrink(base, oldExtent, newExtent, &retainedExtent);
                if (!status_code_is_success(shrink.status)) {
                    return RESULT(shrink.status, context, 0x06, shrink.detail);
                }
                header.requested_size = new_size;
                header.backing_size = (NUINT) (retainedExtent - prefix);
                catmm_copy(base, &header, (NUINT) sizeof(header));
            } else if (!managed && catmm_platform_try_grow(base, oldExtent, newExtent)) {
                /* Only bytes exposed before an earlier shrink can be dirty. */
                if (header.backing_size > header.requested_size) {
                    catmm_fill((BYTE*) *memory + header.requested_size, (BYTE) 0, (NUINT) (header.backing_size - header.requested_size));
                }
                header.requested_size = new_size;
                header.backing_size = new_size;
                catmm_copy(base, &header, (NUINT) sizeof(header));
#endif
            } else {
                CATMMLIB_POINTERW replacement = 0;
                NUINT retained = header.requested_size < new_size ? header.requested_size : new_size;
                RESULT allocation = catmm_allocate(&replacement, new_size, managed, retained);
                if (!status_code_is_success(allocation.status)) {
                    return RESULT(allocation.status, context, 0x09, allocation.detail);
                }
                catmm_copy(replacement, *memory, retained);
                RESULT release = managed ? catmm_heap_extent_free(base, oldExtent)
                    : catmm_platform_free(base, oldExtent);
                if (!status_code_is_success(release.status)) {
                    CATMMLIB_POINTERW replacementBase = (BYTE*) replacement - prefix;
                    NUINT replacementSize = (NUINT) (prefix + new_size);
                    RESULT cleanup = managed ? catmm_heap_extent_free(replacementBase, replacementSize)
                        : catmm_platform_free(replacementBase, replacementSize);
                    if (!status_code_is_success(cleanup.status)) {
                        /* Retain ownership without touching the original payload. No
                         * further mapping is created until this cleanup has succeeded.
                         */
                        header.pending = replacementBase;
                        catmm_copy(base, &header, (NUINT) sizeof(header));
                        STATUS_CODE failureStatus = status_code_is_fatal(release.status) ? release.status : cleanup.status;
                        DETAIL_CODE failureDetail = release.status == cleanup.status ? (DETAIL_CODE) 0
                            : (failureStatus == release.status ? cleanup.status : release.status);
                        return RESULT(failureStatus, context, 0x0A, failureDetail);
                    }
                    return RESULT(release.status, context, 0x0B, release.detail);
                }
                *memory = replacement;
            }
        }
    }
    return RESULT(STATUS_CODE_SUCCESS, context, 0x07, 0);
}

CATALYST_RESULT catmm_alloc(CATMMLIB_POINTERW* memory, NUINT size) {
    return catmm_allocate(memory, size, FALSE, 0);
}

CATALYST_RESULT catmm_realloc(CATMMLIB_POINTERW* memory, NUINT new_size) {
    return catmm_resize(memory, new_size, FALSE);
}

CATALYST_RESULT catmm_free(CATMMLIB_POINTERW memory) {
    return catmm_release(memory, FALSE);
}

CATALYST_RESULT catmm_heap_alloc(CATMMLIB_POINTERW* memory, NUINT size) {
    return catmm_allocate(memory, size, TRUE, 0);
}

CATALYST_RESULT catmm_heap_realloc(CATMMLIB_POINTERW* memory, NUINT new_size) {
    return catmm_resize(memory, new_size, TRUE);
}

CATALYST_RESULT catmm_heap_free(CATMMLIB_POINTERW memory) {
    return catmm_release(memory, TRUE);
}

/* -------------------------------------------------------------------------------------------------
 * MEMORY OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

/* Fixed-size block copies permit byte alignment and preserve the byte-only
 * implementation on compilers without these transfers. */
#if defined(__GNUC__) || defined(__clang__)
#define CATMMLIB_BLOCK_COPY 1
#define CATMMLIB_BLOCK_SIZE (TARGET_SIZEOF_ADDRESS * 4)
#else
#define CATMMLIB_BLOCK_COPY 0
#endif

#if CATMMLIB_BLOCK_COPY
/* Fixed-width values let the compiler hold each captured block in registers.
 * Only their first Width bytes are transferred, independent of object layout. */
template<NUINT Width>
struct CATMMLIB_COPY_BLOCK {
    CATMMLIB_COPY_BLOCK<Width / 2> first, second;
};

template<>
struct CATMMLIB_COPY_BLOCK<1> {
    BYTE value;
};

/* Read both ends before writing either end. A valid extent between Width
 * and twice Width bytes is covered even when the source and destination
 * overlap in either direction. The duplicated middle bytes agree. */
template<NUINT Width>
static inline void catmm_copy_ends(BYTE* output, const BYTE* input, NUINT size) {
    CATMMLIB_COPY_BLOCK<Width> first, last;
    NUINT offset = (NUINT) (size - Width);
    __builtin_memcpy(&first, input, Width);
    __builtin_memcpy(&last, input + offset, Width);
    __builtin_memcpy(output, &first, Width);
    __builtin_memcpy(output + offset, &last, Width);
}

/* Bounded extents are captured before the first write, in either direction. */
static inline void catmm_copy_short(BYTE* output, const BYTE* input, NUINT size) {
    #if TARGET_SIZEOF_ADDRESS >= 4
    if (size > (NUINT) 64) {
        catmm_copy_ends<(NUINT) 64>(output, input, size);
        return;
    }
    if (size > (NUINT) 32) {
        catmm_copy_ends<(NUINT) 32>(output, input, size);
        return;
    }
    #endif
    if (size >= (NUINT) 16) {
        catmm_copy_ends<(NUINT) 16>(output, input, size);
    } else if (size >= (NUINT) 8) {
        catmm_copy_ends<(NUINT) 8>(output, input, size);
    } else if (size >= (NUINT) 4) {
        catmm_copy_ends<(NUINT) 4>(output, input, size);
    } else if (size >= (NUINT) 2) {
        catmm_copy_ends<(NUINT) 2>(output, input, size);
    } else if (size != 0) {
        *output = *input;
    }
}

    #if TARGET_SIZEOF_ADDRESS >= 4
static const NUINT catmm_short_limit = (NUINT) 128;
    #else
static const NUINT catmm_short_limit = (NUINT) 32;
    #endif

/* Copy the edge in the direction of travel, then use aligned destination
 * blocks. Consume exactly the edge bytes so a close overlap remains safe. */
template<BOOL Backward>
static void catmm_copy_bulk(BYTE* output, const BYTE* input, NUINT size) {
    const NUINT alignment = (NUINT) CATMMLIB_BLOCK_SIZE;
    const NUINT stride = (NUINT) (CATMMLIB_BLOCK_SIZE * 4);
    if (Backward) {
        output += size;
        input += size;
    }
    if (size >= (NUINT) (stride * (NUINT) 2)) {
        NUINT offset = (NUINT) ((CATMMLIB_ADDRESS) output % alignment);
        NUINT edge = Backward || offset == 0 ? offset : (NUINT) (alignment - offset);
        if (edge != 0) {
            if (Backward) {
                output -= edge;
                input -= edge;
            }
            catmm_copy_short(output, input, edge);
            if (!Backward) {
                output += edge;
                input += edge;
            }
            size = (NUINT) (size - edge);
        }
    }
    while (size > catmm_short_limit) {
        if (Backward) {
            output -= stride;
            input -= stride;
        }
        catmm_copy_ends<(NUINT) (CATMMLIB_BLOCK_SIZE * 2)>(output, input, stride);
        if (!Backward) {
            output += stride;
            input += stride;
        }
        size = (NUINT) (size - stride);
    }
    if (Backward) {
        output -= size;
        input -= size;
    }
    catmm_copy_short(output, input, size);
}
#endif

void catmm_copy(CATMMLIB_POINTERW destination, CATMMLIB_POINTER source, CATALYST_NUINT size) {
    BYTE* output = (BYTE*) destination;
    const BYTE* input = (const BYTE*) source;
    if (size == 0 || destination == source) return;
    if (size == (NUINT) 1) {
        *output = *input;
        return;
    }
#if CATMMLIB_BLOCK_COPY
    if (size <= catmm_short_limit) {
        catmm_copy_short(output, input, size);
        return;
    }
    catmm_copy_bulk<FALSE>(output, input, size);
#else
    while (size != 0) {
        *output++ = *input++;
        --size;
    }
#endif
}

void catmm_move(CATMMLIB_POINTERW destination, CATMMLIB_POINTER source, CATALYST_NUINT size) {
    BYTE* output = (BYTE*) destination;
    const BYTE* input = (const BYTE*) source;
    if (size == 0 || destination == source) return;
    if (size == (NUINT) 1) {
        *output = *input;
        return;
    }
#if CATMMLIB_BLOCK_COPY
    if (size <= catmm_short_limit) {
        catmm_copy_short(output, input, size);
        return;
    }
#endif
    /* Subtract in ascending address order to avoid end address overflow. */
    const CATMMLIB_ADDRESS outputAddress = (CATMMLIB_ADDRESS) destination;
    const CATMMLIB_ADDRESS inputAddress = (CATMMLIB_ADDRESS) source;
    if (outputAddress > inputAddress && (CATMMLIB_ADDRESS) (outputAddress - inputAddress) < (CATMMLIB_ADDRESS) size) {
#if CATMMLIB_BLOCK_COPY
        catmm_copy_bulk<TRUE>(output, input, size);
#else
        output += size;
        input += size;
        while (size != 0) {
            *--output = *--input;
            --size;
        }
#endif
    } else {
#if CATMMLIB_BLOCK_COPY
        catmm_copy_bulk<FALSE>(output, input, size);
#else
        catmm_copy(destination, source, size);
#endif
    }
}

#if CATMMLIB_BLOCK_COPY && TARGET_PLATFORM_LINUX && defined(__x86_64__)
/* Reduce bytes straight from the bounded extent. Materializing separate
 * word arrays makes GCC store and reload the entire block. */
static inline BOOL catmm_equal_block(const BYTE* first, const BYTE* second) {
    BYTE difference = 0;
    for (BYTE i = 0; i < (BYTE) 128; ++i) {
        difference = (BYTE) (difference | (BYTE) (first[i] ^ second[i]));
    }
    return difference == 0 ? TRUE : FALSE;
}
#endif

CATALYST_SBYTE catmm_compare(CATMMLIB_POINTER memory1, CATMMLIB_POINTER memory2, CATALYST_NUINT size) {
    const BYTE* first = (const BYTE*) memory1;
    const BYTE* second = (const BYTE*) memory2;
    if (memory1 == memory2 || size == 0) return (SBYTE) 0;
    if (size == 1) {
        return *first == *second ? (SBYTE) 0 : *first < *second ? (SBYTE) -1 : (SBYTE) 1;
    }
#if CATMMLIB_BLOCK_COPY && TARGET_PLATFORM_LINUX && defined(__x86_64__)
    if (size >= (NUINT) 128) {
        if (*first != *second) return *first < *second ? (SBYTE) -1 : (SBYTE) 1;
        while (size >= (NUINT) 128 && catmm_equal_block(first, second)) {
            first += (NUINT) 128;
            second += (NUINT) 128;
            size = (NUINT) (size - (NUINT) 128);
        }
    }
#endif
#if CATMMLIB_BLOCK_COPY
    #if CATALYST_SUPPORTS_64BIT
    typedef ULONG CATMMLIB_COMPARE_WORD;
    #elif CATALYST_SUPPORTS_32BIT
    typedef UINT CATMMLIB_COMPARE_WORD;
    #elif CATALYST_SUPPORTS_16BIT
    typedef USHORT CATMMLIB_COMPARE_WORD;
    #endif
    #if CATALYST_SUPPORTS_64BIT || CATALYST_SUPPORTS_32BIT || CATALYST_SUPPORTS_16BIT
    const BYTE width = (BYTE) sizeof(CATMMLIB_COMPARE_WORD);
    const BYTE block = (BYTE) (width * (BYTE) 4);
    while (size >= (NUINT) block) {
        CATMMLIB_COMPARE_WORD firstChunk[4], secondChunk[4];
        __builtin_memcpy(firstChunk, first, sizeof(firstChunk));
        __builtin_memcpy(secondChunk, second, sizeof(secondChunk));
        if (((firstChunk[0] ^ secondChunk[0]) | (firstChunk[1] ^ secondChunk[1]) |
            (firstChunk[2] ^ secondChunk[2]) | (firstChunk[3] ^ secondChunk[3])) != 0) {
        #if CATALYST_SUPPORTS_64BIT && defined(__BYTE_ORDER__) && defined(__ORDER_LITTLE_ENDIAN__) && defined(__ORDER_BIG_ENDIAN__) && (__BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__ || __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__)
            /* Select the first unequal pair from the already loaded words. */
            CATMMLIB_COMPARE_WORD left, right;
            if (firstChunk[0] != secondChunk[0]) {
                left = firstChunk[0];
                right = secondChunk[0];
            } else if (firstChunk[1] != secondChunk[1]) {
                left = firstChunk[1];
                right = secondChunk[1];
            } else if (firstChunk[2] != secondChunk[2]) {
                left = firstChunk[2];
                right = secondChunk[2];
            } else {
                left = firstChunk[3];
                right = secondChunk[3];
            }
            #if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
            left = __builtin_bswap64(left);
            right = __builtin_bswap64(right);
            #endif
            return left < right ? (SBYTE) -1 : (SBYTE) 1;
        #else
            /* Resolve only the first differing word in byte order. */
            BYTE word = firstChunk[0] != secondChunk[0] ? (BYTE) 0 :
                        firstChunk[1] != secondChunk[1] ? (BYTE) 1 :
                        firstChunk[2] != secondChunk[2] ? (BYTE) 2 : (BYTE) 3;
            const BYTE* left = (const BYTE*) &firstChunk[word];
            const BYTE* right = (const BYTE*) &secondChunk[word];
            for (BYTE i = 0; i < width; ++i) {
                if (left[i] != right[i]) return left[i] < right[i] ? (SBYTE) -1 : (SBYTE) 1;
            }
        #endif
        }
        first += block;
        second += block;
        size = (NUINT) (size - (NUINT) block);
    }
    while (size >= (NUINT) width) {
        CATMMLIB_COMPARE_WORD firstChunk, secondChunk;
        __builtin_memcpy(&firstChunk, first, sizeof(firstChunk));
        __builtin_memcpy(&secondChunk, second, sizeof(secondChunk));
        if (firstChunk != secondChunk) {
        #if CATALYST_SUPPORTS_64BIT && defined(__BYTE_ORDER__) && defined(__ORDER_LITTLE_ENDIAN__) && defined(__ORDER_BIG_ENDIAN__)
            #if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
            firstChunk = (CATMMLIB_COMPARE_WORD) __builtin_bswap64(firstChunk);
            secondChunk = (CATMMLIB_COMPARE_WORD) __builtin_bswap64(secondChunk);
            return firstChunk < secondChunk ? (SBYTE) -1 : (SBYTE) 1;
            #elif __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
            return firstChunk < secondChunk ? (SBYTE) -1 : (SBYTE) 1;
            #endif
        #endif
            break;
        }
        first += width;
        second += width;
        size = (NUINT) (size - (NUINT) width);
    }
    #endif
#endif
    while (size != 0) {
        if (*first != *second) {
            return *first < *second ? (SBYTE) -1 : (SBYTE) 1;
        }
        ++first;
        ++second;
        --size;
    }
    return (SBYTE) 0;
}

CATALYST_BOOL catmm_equals(CATMMLIB_POINTER memory1, CATMMLIB_POINTER memory2, CATALYST_NUINT size) {
    if (memory1 == memory2 || size == 0) return TRUE;
    const BYTE* first = (const BYTE*) memory1;
    const BYTE* second = (const BYTE*) memory2;
#if CATMMLIB_BLOCK_COPY && TARGET_PLATFORM_LINUX && defined(__x86_64__)
    if (size >= (NUINT) 128) {
        if (*first != *second) return FALSE;
        while (size >= (NUINT) 128 && catmm_equal_block(first, second)) {
            first += (NUINT) 128;
            second += (NUINT) 128;
            size = (NUINT) (size - (NUINT) 128);
        }
    }
#endif
#if CATMMLIB_BLOCK_COPY && (CATALYST_SUPPORTS_64BIT || CATALYST_SUPPORTS_32BIT || CATALYST_SUPPORTS_16BIT)
    #if CATALYST_SUPPORTS_64BIT
    typedef ULONG CATMMLIB_EQUAL_WORD;
    #elif CATALYST_SUPPORTS_32BIT
    typedef UINT CATMMLIB_EQUAL_WORD;
    #else
    typedef USHORT CATMMLIB_EQUAL_WORD;
    #endif
    const BYTE width = (BYTE) sizeof(CATMMLIB_EQUAL_WORD);
    const BYTE block = (BYTE) (width * (BYTE) 4);
    if (size >= (NUINT) width && size <= (NUINT) (width * (BYTE) 2)) {
        CATMMLIB_EQUAL_WORD a, b;
        __builtin_memcpy(&a, first, sizeof(a));
        __builtin_memcpy(&b, second, sizeof(b));
        if (a != b) return FALSE;
        if (size == (NUINT) width) return TRUE;
        NUINT offset = (NUINT) (size - (NUINT) width);
        __builtin_memcpy(&a, first + offset, sizeof(a));
        __builtin_memcpy(&b, second + offset, sizeof(b));
        return a == b ? TRUE : FALSE;
    }
    while (size >= (NUINT) block) {
        CATMMLIB_EQUAL_WORD a[4], b[4];
        __builtin_memcpy(a, first, sizeof(a));
        __builtin_memcpy(b, second, sizeof(b));
        if (((a[0] ^ b[0]) | (a[1] ^ b[1]) | (a[2] ^ b[2]) | (a[3] ^ b[3])) != 0) return FALSE;
        first += block;
        second += block;
        size = (NUINT) (size - block);
    }
    while (size >= (NUINT) width) {
        CATMMLIB_EQUAL_WORD a, b;
        __builtin_memcpy(&a, first, sizeof(a));
        __builtin_memcpy(&b, second, sizeof(b));
        if (a != b) return FALSE;
        first += width;
        second += width;
        size = (NUINT) (size - width);
    }
#endif
    while (size != 0) {
        if (*first++ != *second++) return FALSE;
        --size;
    }
    return TRUE;
}

void catmm_fill(CATMMLIB_POINTERW memory, CATMMLIB_WORD value, CATALYST_NUINT size) {
    BYTE* output = (BYTE*) memory;
    /* Express one contiguous fill so the compiler can lower the entire
     * extent at once, including the trailing bytes. */
    while (size != 0) {
        *output++ = value;
        --size;
    }
}
