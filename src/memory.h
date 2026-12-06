/* memory.h - Memory manager: stacks and heap */

#ifndef MEMORY_H
#define MEMORY_H

#include "types.h"

/* Same as process.h */
#ifndef STACK_SIZE
#define STACK_SIZE       4096
#endif

#ifndef MAX_STACKS
#define MAX_STACKS       32
#endif

#define HEAP_SIZE        (128 * 1024)   /* 128 KB */

/* Set up stacks and heap */
void memory_init(void);

/* Get a 4 KB stack. Returns its lowest address, or NULL.
 * alloc_stack(size) also works (the macro below handles it).
 */
void* alloc_stack(void);
void* alloc_stack_sized(size_t size);

#if defined(__GNUC__) || defined(__clang__)
#define _ARG2(_0, _1, _2, ...) _2
#define _ALLOC_STACK_CHOOSER(...) _ARG2(__VA_ARGS__, alloc_stack_sized, alloc_stack)
#define alloc_stack(...) _ALLOC_STACK_CHOOSER(dummy __VA_OPT__(,) __VA_ARGS__)(__VA_ARGS__)
#endif

/* Free a stack */
void free_stack(void* ptr);

/* Heap: kmalloc returns NULL if no block fits.
 * kfree merges free neighbours.
 */
void* kmalloc(size_t size);
void  kfree(void* ptr);

/* Statistics */
size_t memory_get_free_stacks(void);
size_t memory_get_free_heap(void);
void   memory_dump_stats(void);

size_t memory_get_allocated_bytes(void);
size_t memory_get_allocated_blocks(void);
size_t memory_get_free_blocks(void);

/* Leak check and tests */
int    memory_check_leaks(void);            /* Bytes still in use */
void   memory_verify_no_leaks(void);
void   process_cleanup_memory(void* stack_base);
void   memory_run_all_tests(void);

#endif
