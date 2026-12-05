/* memory.h - Memory manager: process stacks and the kernel heap
 *
 * Stacks: 32 fixed slots of 4 KB, one per process.
 * Heap:   128 KB for variable-size blocks (kmalloc / kfree).
 */

#ifndef MEMORY_H
#define MEMORY_H

#include "types.h"

/* Must match STACK_SIZE in process.h */
#ifndef STACK_SIZE
#define STACK_SIZE       4096
#endif

#ifndef MAX_STACKS
#define MAX_STACKS       32
#endif

#define HEAP_SIZE        (128 * 1024)   /* 128 KB kernel heap */

/* Set up the stack slots and the heap. Called automatically on the first
 * allocation if it has not been called yet. */
void memory_init(void);

/*
 * Stack allocation
 *
 * Returns the LOW address (base) of a free 4096-byte, 16-byte-aligned
 * stack, or NULL if all 32 slots are in use. The stack grows down, so its
 * top is base + STACK_SIZE.
 *
 * Both alloc_stack() and alloc_stack(size) are accepted; the macro below
 * picks alloc_stack_sized() when a size is given.
 */
void* alloc_stack(void);
void* alloc_stack_sized(size_t size);

#if defined(__GNUC__) || defined(__clang__)
#define _ARG2(_0, _1, _2, ...) _2
#define _ALLOC_STACK_CHOOSER(...) _ARG2(__VA_ARGS__, alloc_stack_sized, alloc_stack)
#define alloc_stack(...) _ALLOC_STACK_CHOOSER(dummy __VA_OPT__(,) __VA_ARGS__)(__VA_ARGS__)
#endif

/* Release a stack, given the base address alloc_stack() returned.
 * The slot can be reused immediately. */
void free_stack(void* ptr);

/*
 * Heap allocation
 *
 * kmalloc: first-fit search of an explicit free list; returns a
 *          16-byte-aligned block, or NULL if no free block is big enough.
 * kfree:   validates the pointer, then merges the block with free
 *          neighbours on both sides to limit fragmentation.
 */
void* kmalloc(size_t size);
void  kfree(void* ptr);

/* Statistics, used by the "mem" command and the tests */
size_t memory_get_free_stacks(void);
size_t memory_get_free_heap(void);
void   memory_dump_stats(void);

size_t memory_get_allocated_bytes(void);
size_t memory_get_allocated_blocks(void);
size_t memory_get_free_blocks(void);

/* Leak checking and self-tests */
int    memory_check_leaks(void);            /* Bytes still allocated */
void   memory_verify_no_leaks(void);        /* Prints a leak report */
void   process_cleanup_memory(void* stack_base);
void   memory_run_all_tests(void);

#endif /* MEMORY_H */
