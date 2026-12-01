/* memory.c -- a deliberately simple heap allocator.
 *
 * We have no virtual memory or paging set up yet, so this just manages
 * a fixed, already-mapped chunk of physical memory (the "heap region")
 * sitting right after our kernel image in RAM. The technique is the
 * classic first-fit free list: every allocation is preceded by a small
 * header recording its size and whether it's free, and headers are
 * linked together so kfree() can find neighbours to merge with.
 *
 * This is intentionally not thread-safe or interrupt-safe -- a real
 * kernel would need locks here once it has more than one thing running.
 */
#include "memory.h"

typedef struct block_header {
    uint32_t size;              /* size of the usable region that follows, in bytes */
    int free;
    struct block_header *next;
} block_header_t;

#define HEADER_SIZE sizeof(block_header_t)

static block_header_t *heap_start_block = NULL;
static uint32_t heap_total_size = 0;

void memory_init(uint32_t heap_start, uint32_t heap_size) {
    heap_start_block = (block_header_t *)heap_start;
    heap_start_block->size = heap_size - HEADER_SIZE;
    heap_start_block->free = 1;
    heap_start_block->next = NULL;
    heap_total_size = heap_size;
}

/* Split a free block if it's big enough to usefully carve a second block
   out of it, so we don't hand out far more memory than was asked for. */
static void split_block(block_header_t *block, size_t size) {
    if (block->size >= size + HEADER_SIZE + 16) {
        block_header_t *new_block = (block_header_t *)((uint8_t *)block + HEADER_SIZE + size);
        new_block->size = block->size - size - HEADER_SIZE;
        new_block->free = 1;
        new_block->next = block->next;

        block->size = size;
        block->next = new_block;
    }
}

void *kmalloc(size_t size) {
    if (size == 0) return NULL;
    /* Round up to 4-byte alignment -- keeps subsequent headers aligned,
       which some structures placed on the heap will expect. */
    size = (size + 3) & ~((size_t)3);

    block_header_t *cur = heap_start_block;
    while (cur) {
        if (cur->free && cur->size >= size) {
            split_block(cur, size);
            cur->free = 0;
            return (void *)((uint8_t *)cur + HEADER_SIZE);
        }
        cur = cur->next;
    }
    return NULL; /* out of memory */
}

/* Merge a freed block with its immediate successor if that's also free,
   so long runs of alloc/free don't fragment the heap into uselessly
   small pieces. */
static void coalesce(block_header_t *block) {
    if (block->next && block->next->free) {
        block->size += HEADER_SIZE + block->next->size;
        block->next = block->next->next;
    }
}

void kfree(void *ptr) {
    if (!ptr) return;
    block_header_t *block = (block_header_t *)((uint8_t *)ptr - HEADER_SIZE);
    block->free = 1;

    /* We only have a singly-linked list, so we can only coalesce forward
       from here; a doubly-linked list would let us also merge with the
       previous block, at the cost of a bit more bookkeeping. */
    coalesce(block);
}

uint32_t memory_total(void) {
    return heap_total_size;
}

uint32_t memory_used(void) {
    uint32_t used = 0;
    block_header_t *cur = heap_start_block;
    while (cur) {
        if (!cur->free) used += cur->size;
        used += HEADER_SIZE;
        cur = cur->next;
    }
    return used;
}
