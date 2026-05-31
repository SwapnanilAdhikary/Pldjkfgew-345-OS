#include "pmm.h"
#include "heap.h"
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#define PMM_MAX_KB 65536
#define PAGE_SIZE 4096

static uint32_t bitmap[(PMM_MAX_KB * 1024) / PAGE_SIZE / 32 + 1];
static uint32_t total_pages;
static uint32_t used_pages;
static uint32_t first_free_page;

static void set_used(uint32_t i) {
    bitmap[i / 32] |= (1u << (i % 32));
    used_pages++;
}

static void set_free(uint32_t i) {
    bitmap[i / 32] &= ~(1u << (i % 32));
    used_pages--;
}

static bool is_used(uint32_t i) {
    return (bitmap[i / 32] >> (i % 32)) & 1;
}

extern char __bss_end[];

void pmm_init(uint32_t mem_kb) {
    if (mem_kb > PMM_MAX_KB) mem_kb = PMM_MAX_KB;
    total_pages = (mem_kb * 1024) / PAGE_SIZE;
    for (uint32_t i = 0; i < sizeof(bitmap) / 4; i++) bitmap[i] = 0;
    used_pages = 0;
    /* Reserve everything below end of kernel BSS + SigilFS temp @ 0x90000 */
    uint32_t kern_end = ((uint32_t)(uintptr_t)__bss_end + PAGE_SIZE - 1) / PAGE_SIZE;
    if (kern_end < 256) kern_end = 256;
    uint32_t sigil_end = (0x90000 + 32 * 512 + PAGE_SIZE - 1) / PAGE_SIZE;
    uint32_t reserve = kern_end > sigil_end ? kern_end : sigil_end;
    for (uint32_t p = 0; p < reserve; p++) set_used(p);
    first_free_page = reserve;
    heap_init((void *)(reserve * PAGE_SIZE), 64 * PAGE_SIZE);
}

void *pmm_alloc_page(void) {
    for (uint32_t i = first_free_page; i < total_pages; i++) {
        if (!is_used(i)) {
            set_used(i);
            return (void *)(i * PAGE_SIZE);
        }
    }
    return 0;
}

void pmm_free_page(void *page) {
    uint32_t i = (uint32_t)page / PAGE_SIZE;
    if (i < total_pages) set_free(i);
}

void pmm_get_stats(uint32_t *total_out, uint32_t *used_out) {
    if (total_out) *total_out = total_pages;
    if (used_out) *used_out = used_pages;
}
