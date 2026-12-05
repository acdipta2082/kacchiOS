/* memory.c - Memory manager: process stacks and the kernel heap
 *
 * Stacks are 32 fixed 4 KB slots tracked by a "used" flag per slot.
 *
 * The heap is one 128 KB array split into blocks. Every block starts with
 * a header, and headers are linked two ways:
 *   - physically (next/prev), in address order, so kfree() can find and
 *     merge neighbouring free blocks in O(1);
 *   - in an explicit free list (free_next/free_prev), so kmalloc() only
 *     looks at free blocks.
 *
 * All allocations are logged over serial with a [MEM] prefix.
 */

#include "memory.h"
#include "serial.h"

/* Remove the alloc_stack() macro from memory.h so the function itself can be defined */
#undef alloc_stack

/* Stored in every valid header ("KACH" in ASCII) to detect corruption and bad pointers */
#define BLOCK_MAGIC 0x4B414348

/*
 * Heap block header. It is exactly 32 bytes, a multiple of 16, so the
 * payload that follows it stays 16-byte aligned.
 */
typedef struct block_header {
    size_t size;                    /* Payload size in bytes, excluding this header */
    uint32_t is_free;               /* 1 if block is free, 0 if allocated */
    struct block_header* next;      /* Next physical block in memory */
    struct block_header* prev;      /* Previous physical block in memory */
    struct block_header* free_next; /* Next free block in explicit free list */
    struct block_header* free_prev; /* Previous free block in explicit free list */
    uint32_t magic;                 /* Integrity guard word */
    uint32_t padding;               /* Pads the header to 32 bytes */
} block_header_t;

/* Memory pools. They live in .bss, which boot.S zeroes at startup. */
static uint8_t stack_pool[MAX_STACKS][STACK_SIZE] __attribute__((aligned(16)));
static uint8_t stack_used[MAX_STACKS];

static uint8_t heap_pool[HEAP_SIZE] __attribute__((aligned(16)));
static block_header_t* heap_head = NULL;
static block_header_t* free_list_head = NULL;
static int memory_initialized = 0;

/* ---------- Serial print helpers ---------- */
static void mem_print_dec(uint32_t n) {
    char buf[12];
    int i = 0;
    if (n == 0) {
        serial_putc('0');
        return;
    }
    while (n > 0) {
        buf[i++] = (char)('0' + (n % 10));
        n /= 10;
    }
    while (i > 0) {
        serial_putc(buf[--i]);
    }
}

static void mem_print_hex(uint32_t n) {
    serial_puts("0x");
    for (int i = 28; i >= 0; i -= 4) {
        uint8_t nibble = (uint8_t)((n >> i) & 0xF);
        if (nibble < 10) {
            serial_putc((char)('0' + nibble));
        } else {
            serial_putc((char)('a' + (nibble - 10)));
        }
    }
}

/* ---------- Free list ---------- */

/* Add a block to the front of the free list. */
static void free_list_insert(block_header_t* block) {
    if (block == NULL) {
        return;
    }
    block->free_prev = NULL;
    block->free_next = free_list_head;
    if (free_list_head != NULL) {
        free_list_head->free_prev = block;
    }
    free_list_head = block;
}

/* Unlink a block from the free list. */
static void free_list_remove(block_header_t* block) {
    if (block == NULL) {
        return;
    }
    if (block->free_prev != NULL) {
        block->free_prev->free_next = block->free_next;
    } else {
        if (free_list_head == block) {
            free_list_head = block->free_next;
        }
    }
    if (block->free_next != NULL) {
        block->free_next->free_prev = block->free_prev;
    }
    block->free_prev = NULL;
    block->free_next = NULL;
}

/* ---------- Initialization ---------- */
void memory_init(void) {
    if (memory_initialized) {
        return;
    }

    /* Every stack slot starts free */
    for (int i = 0; i < MAX_STACKS; i++) {
        stack_used[i] = 0;
    }

    /* The whole heap starts as one free block */
    heap_head = (block_header_t*)heap_pool;
    heap_head->size = HEAP_SIZE - sizeof(block_header_t);
    heap_head->is_free = 1;
    heap_head->next = NULL;
    heap_head->prev = NULL;
    heap_head->free_next = NULL;
    heap_head->free_prev = NULL;
    heap_head->magic = BLOCK_MAGIC;
    heap_head->padding = 0;

    /* ...which is the only entry in the free list */
    free_list_head = heap_head;

    memory_initialized = 1;

    serial_puts("[MEM] Memory manager initialized: 32 stacks (4KB each), Heap 128KB at ");
    mem_print_hex((uint32_t)heap_pool);
    serial_puts(" [Explicit Free List Enabled]\n");
}

/* ---------- Stack allocation ---------- */

/* Claim the first free stack slot and return its base (low) address,
 * or NULL if all 32 slots are in use. */
void* alloc_stack(void) {
    if (!memory_initialized) {
        memory_init();
    }

    for (int i = 0; i < MAX_STACKS; i++) {
        if (!stack_used[i]) {
            stack_used[i] = 1;
            void* base = (void*)stack_pool[i];

            serial_puts("[MEM] alloc_stack: allocated slot ");
            mem_print_dec((uint32_t)i);
            serial_puts(" at base ");
            mem_print_hex((uint32_t)base);
            serial_puts(" (top ");
            mem_print_hex((uint32_t)base + STACK_SIZE);
            serial_puts(")\n");

            return base;
        }
    }

    serial_puts("[MEM] alloc_stack: FAILED (all 32 stack slots in use)\n");
    return NULL;
}

/* Same as alloc_stack(), but rejects requests larger than one slot. */
void* alloc_stack_sized(size_t size) {
    if (size > STACK_SIZE) {
        serial_puts("[MEM] alloc_stack: requested size exceeds 4096 bytes\n");
        return NULL;
    }
    return alloc_stack();
}

/* Mark a stack slot free again. ptr must be the base address returned by
 * alloc_stack(); unknown pointers and double frees are reported and ignored. */
void free_stack(void* ptr) {
    if (ptr == NULL) {
        return;
    }

    for (int i = 0; i < MAX_STACKS; i++) {
        if ((void*)stack_pool[i] == ptr) {
            if (!stack_used[i]) {
                serial_puts("[MEM] free_stack: warning, double free detected on slot ");
                mem_print_dec((uint32_t)i);
                serial_puts("\n");
                return;
            }

            stack_used[i] = 0;

            serial_puts("[MEM] free_stack: released slot ");
            mem_print_dec((uint32_t)i);
            serial_puts(" at ");
            mem_print_hex((uint32_t)ptr);
            serial_puts("\n");
            return;
        }
    }

    serial_puts("[MEM] free_stack: warning, pointer not in stack pool ");
    mem_print_hex((uint32_t)ptr);
    serial_puts("\n");
}

/* ---------- Heap allocation ---------- */

/*
 * First fit: walk the free list and take the first block that is big
 * enough. If the block is much larger than needed, split it and leave the
 * remainder in the free list. Returns a 16-byte-aligned pointer, or NULL.
 */
void* kmalloc(size_t size) {
    if (!memory_initialized) {
        memory_init();
    }

    if (size == 0) {
        return NULL;
    }

    /* Round the size up to a multiple of 16 to keep every block aligned */
    size_t aligned_size = (size + 15) & ~((size_t)15);

    block_header_t* curr = free_list_head;
    while (curr != NULL) {
        if (curr->magic != BLOCK_MAGIC) {
            serial_puts("[MEM] kmalloc: heap corruption detected! invalid magic at ");
            mem_print_hex((uint32_t)curr);
            serial_puts("\n");
            return NULL;
        }

        if (curr->size >= aligned_size) {
            /* Split only if the leftover can hold a header plus at least 16 bytes */
            if (curr->size >= aligned_size + sizeof(block_header_t) + 16) {
                block_header_t* new_block = (block_header_t*)((uint8_t*)(curr + 1) + aligned_size);
                new_block->size = curr->size - aligned_size - sizeof(block_header_t);
                new_block->is_free = 1;
                new_block->magic = BLOCK_MAGIC;
                new_block->padding = 0;

                /* Insert the new block after curr in address order */
                new_block->next = curr->next;
                new_block->prev = curr;
                if (curr->next != NULL) {
                    curr->next->prev = new_block;
                }
                curr->next = new_block;
                curr->size = aligned_size;

                /* new_block takes curr's place in the free list */
                new_block->free_prev = curr->free_prev;
                new_block->free_next = curr->free_next;
                if (curr->free_prev != NULL) {
                    curr->free_prev->free_next = new_block;
                } else {
                    free_list_head = new_block;
                }
                if (curr->free_next != NULL) {
                    curr->free_next->free_prev = new_block;
                }
                curr->free_prev = NULL;
                curr->free_next = NULL;
            } else {
                /* Leftover too small to split: hand out the whole block */
                free_list_remove(curr);
            }

            curr->is_free = 0;
            void* payload = (void*)(curr + 1);

            serial_puts("[MEM] kmalloc: allocated ");
            mem_print_dec((uint32_t)size);
            serial_puts(" bytes at ");
            mem_print_hex((uint32_t)payload);
            serial_puts("\n");

            return payload;
        }
        curr = curr->free_next;
    }

    serial_puts("[MEM] kmalloc: FAILED for ");
    mem_print_dec((uint32_t)size);
    serial_puts(" bytes (out of memory)\n");
    return NULL;
}

/* ---------- Heap deallocation ---------- */

/*
 * Free a block from kmalloc(). Invalid pointers (outside the heap,
 * misaligned or with a bad header) and double frees are reported and
 * ignored. The freed block is merged with a free neighbour on either side,
 * so freeing everything always restores one 128 KB free block.
 */
void kfree(void* ptr) {
    if (ptr == NULL) {
        return;
    }

    /* Must point inside the heap */
    if ((uint8_t*)ptr < heap_pool || (uint8_t*)ptr >= heap_pool + HEAP_SIZE) {
        serial_puts("[MEM] kfree: pointer outside heap bounds ");
        mem_print_hex((uint32_t)ptr);
        serial_puts("\n");
        return;
    }

    /* kmalloc() only returns 16-byte-aligned pointers */
    if (((uint32_t)ptr & 15) != 0) {
        serial_puts("[MEM] kfree: unaligned pointer ");
        mem_print_hex((uint32_t)ptr);
        serial_puts("\n");
        return;
    }

    block_header_t* header = (block_header_t*)ptr - 1;

    if (header->magic != BLOCK_MAGIC) {
        serial_puts("[MEM] kfree: corrupted header magic at ");
        mem_print_hex((uint32_t)header);
        serial_puts("\n");
        return;
    }

    if (header->is_free) {
        serial_puts("[MEM] kfree: warning, double free detected at ");
        mem_print_hex((uint32_t)ptr);
        serial_puts("\n");
        return;
    }

    header->is_free = 1;

    serial_puts("[MEM] kfree: freed ");
    mem_print_dec((uint32_t)header->size);
    serial_puts(" bytes at ");
    mem_print_hex((uint32_t)ptr);
    serial_puts("\n");

    /* Merge with the next block if it is free: this block absorbs it */
    if (header->next != NULL && header->next->is_free) {
        block_header_t* next_block = header->next;
        free_list_remove(next_block);

        header->size += sizeof(block_header_t) + next_block->size;
        header->next = next_block->next;
        if (header->next != NULL) {
            header->next->prev = header;
        }
        next_block->magic = 0; /* Its header is now inside our payload */
    }

    /* Merge into the previous block if it is free; otherwise this block
     * joins the free list on its own. */
    if (header->prev != NULL && header->prev->is_free) {
        block_header_t* prev_block = header->prev;

        prev_block->size += sizeof(block_header_t) + header->size;
        prev_block->next = header->next;
        if (header->next != NULL) {
            header->next->prev = prev_block;
        }
        header->magic = 0; /* Our header is now inside prev_block's payload */
        /* prev_block is already in the free list */
    } else {
        free_list_insert(header);
    }
}

/* ---------- Statistics and leak checking ---------- */
size_t memory_get_free_stacks(void) {
    size_t count = 0;
    for (int i = 0; i < MAX_STACKS; i++) {
        if (!stack_used[i]) {
            count++;
        }
    }
    return count;
}

size_t memory_get_free_heap(void) {
    size_t total = 0;
    block_header_t* curr = free_list_head;
    while (curr != NULL) {
        total += curr->size;
        curr = curr->free_next;
    }
    return total;
}

size_t memory_get_allocated_bytes(void) {
    size_t total = 0;
    block_header_t* curr = heap_head;
    while (curr != NULL) {
        if (!curr->is_free && curr->magic == BLOCK_MAGIC) {
            total += curr->size;
        }
        curr = curr->next;
    }
    return total;
}

size_t memory_get_allocated_blocks(void) {
    size_t count = 0;
    block_header_t* curr = heap_head;
    while (curr != NULL) {
        if (!curr->is_free && curr->magic == BLOCK_MAGIC) {
            count++;
        }
        curr = curr->next;
    }
    return count;
}

size_t memory_get_free_blocks(void) {
    size_t count = 0;
    block_header_t* curr = free_list_head;
    while (curr != NULL) {
        count++;
        curr = curr->free_next;
    }
    return count;
}

/* Bytes still allocated on the heap (0 means no leaks). */
int memory_check_leaks(void) {
    return (int)memory_get_allocated_bytes();
}

/* Print a report; PASS means no heap blocks and no stacks are in use. */
void memory_verify_no_leaks(void) {
    size_t leaked_bytes = memory_get_allocated_bytes();
    size_t leaked_blocks = memory_get_allocated_blocks();
    size_t free_stacks = memory_get_free_stacks();

    serial_puts("\n[MEM AUDIT] ========================================\n");
    serial_puts("[MEM AUDIT]        Memory Leak Audit Report         \n");
    serial_puts("[MEM AUDIT] ========================================\n");
    serial_puts("[MEM AUDIT] Active allocated blocks: ");
    mem_print_dec((uint32_t)leaked_blocks);
    serial_puts("\n[MEM AUDIT] Active allocated bytes : ");
    mem_print_dec((uint32_t)leaked_bytes);
    serial_puts(" bytes\n[MEM AUDIT] Free stack slots       : ");
    mem_print_dec((uint32_t)free_stacks);
    serial_puts(" / ");
    mem_print_dec(MAX_STACKS);
    serial_puts("\n[MEM AUDIT] Total free heap space  : ");
    mem_print_dec((uint32_t)memory_get_free_heap());
    serial_puts(" bytes\n[MEM AUDIT] Free block fragments   : ");
    mem_print_dec((uint32_t)memory_get_free_blocks());
    serial_puts("\n");

    if (leaked_bytes == 0 && free_stacks == MAX_STACKS) {
        serial_puts("[MEM AUDIT] RESULT: PASS! Zero memory leaks detected.\n");
        if (memory_get_free_blocks() == 1) {
            serial_puts("[MEM AUDIT] DEFRAGMENTATION: Heap fully coalesced into 1 block.\n");
        }
    } else {
        serial_puts("[MEM AUDIT] RESULT: WARNING! Memory leak or un-freed resource detected!\n");
    }
    serial_puts("[MEM AUDIT] ========================================\n\n");
}

/* Release a terminated process's stack. */
void process_cleanup_memory(void* stack_base) {
    if (stack_base != NULL) {
        free_stack(stack_base);
    }
}

void memory_dump_stats(void) {
    serial_puts("[MEM] === Memory Stats ===\n");
    serial_puts("[MEM] Free stack slots : ");
    mem_print_dec((uint32_t)memory_get_free_stacks());
    serial_puts(" / ");
    mem_print_dec(MAX_STACKS);
    serial_puts("\n[MEM] Total free heap  : ");
    mem_print_dec((uint32_t)memory_get_free_heap());
    serial_puts(" bytes\n[MEM] Active allocs    : ");
    mem_print_dec((uint32_t)memory_get_allocated_blocks());
    serial_puts(" (");
    mem_print_dec((uint32_t)memory_get_allocated_bytes());
    serial_puts(" bytes)\n");
}

/* ---------- Self-tests ---------- */

/* Stress test of stacks and heap; prints PASS or FAIL for each test. */
void memory_run_all_tests(void) {
    serial_puts("\n==================================================\n");
    serial_puts("   kacchiOS Memory Manager - Person 2 Test Suite  \n");
    serial_puts("==================================================\n");

    /* Test 1: fill all 32 stack slots, check a 33rd allocation fails, free
     * them all, and repeat 45 times. */
    serial_puts("\n--- Test 1: Stack Allocation 40+ Reuse Cycles ---\n");
    void* stacks[MAX_STACKS];
    int stack_cycles_passed = 1;

    for (int cycle = 0; cycle < 45; cycle++) {
        for (int i = 0; i < MAX_STACKS; i++) {
            stacks[i] = alloc_stack();
            if (stacks[i] == NULL) {
                stack_cycles_passed = 0;
            }
        }
        /* The pool is full now, so this must fail */
        if (alloc_stack() != NULL) {
            stack_cycles_passed = 0;
        }
        for (int i = 0; i < MAX_STACKS; i++) {
            free_stack(stacks[i]);
        }
    }
    if (stack_cycles_passed && memory_get_free_stacks() == MAX_STACKS) {
        serial_puts("[TEST 1 PASS] 45 stack cycles completed with 0 errors.\n");
    } else {
        serial_puts("[TEST 1 FAIL] Stack reuse cycle failed.\n");
    }

    /* Test 2: allocate 10 blocks, free every second one to leave holes,
     * fill the holes with new blocks, then free everything. */
    serial_puts("\n--- Test 2: Heap Fragmentation & Hole Reuse ---\n");
    void* ptrs[10];
    size_t sizes[10] = {16, 64, 128, 256, 512, 32, 1024, 48, 80, 160};

    for (int i = 0; i < 10; i++) {
        ptrs[i] = kmalloc(sizes[i]);
    }

    /* Free blocks 1, 3, 5, 7, 9 */
    for (int i = 1; i < 10; i += 2) {
        kfree(ptrs[i]);
    }

    /* These small requests should land in the holes */
    void* new_ptrs[5];
    for (int i = 0; i < 5; i++) {
        new_ptrs[i] = kmalloc(24);
    }
    for (int i = 0; i < 5; i++) {
        kfree(new_ptrs[i]);
    }
    for (int i = 0; i < 10; i += 2) {
        kfree(ptrs[i]);
    }

    if (memory_get_free_blocks() == 1) {
        serial_puts("[TEST 2 PASS] Fragmented holes reused and coalesced back to 1 block.\n");
    } else {
        serial_puts("[TEST 2 FAIL] Heap fragmentation not resolved.\n");
    }

    /* Test 3: free the left and right blocks first, then the middle one,
     * which must merge with both neighbours. */
    serial_puts("\n--- Test 3: Bidirectional Coalescing ---\n");
    void* b1 = kmalloc(128);
    void* b2 = kmalloc(128);
    void* b3 = kmalloc(128);

    kfree(b1); /* Left */
    kfree(b3); /* Right */
    kfree(b2); /* Middle: merges with both sides */

    if (memory_get_free_blocks() == 1) {
        serial_puts("[TEST 3 PASS] Bidirectional coalescing merged all 3 blocks into 1.\n");
    } else {
        serial_puts("[TEST 3 FAIL] Bidirectional coalescing failed.\n");
    }

    /* Test 4: bad frees must be reported and ignored, not crash */
    serial_puts("\n--- Test 4: Safety Guards (Double Free, NULL, Out of Bounds) ---\n");
    kfree(NULL); /* Silently ignored */

    void* guard_ptr = kmalloc(64);
    kfree(guard_ptr);
    kfree(guard_ptr); /* Double free */

    kfree((void*)0x1000); /* Pointer outside the heap */

    /* Test 5: everything has been freed, so the leak check must pass */
    serial_puts("\n--- Test 5: Final Memory Leak Audit ---\n");
    memory_verify_no_leaks();

    serial_puts("==================================================\n");
    serial_puts("   Person 2 Test Suite Finished Successfully!     \n");
    serial_puts("==================================================\n\n");
}
