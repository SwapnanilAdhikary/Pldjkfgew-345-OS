#ifndef PMM_H
#define PMM_H

#include <stdint.h>
#include <stddef.h>

void pmm_init(uint32_t mem_kb);
void *pmm_alloc_page(void);
void pmm_free_page(void *page);
void pmm_get_stats(uint32_t *total_out, uint32_t *used_out);

#endif
