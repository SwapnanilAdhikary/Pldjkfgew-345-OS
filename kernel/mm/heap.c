#include "heap.h"
#include <stdint.h>
#include <stddef.h>

typedef struct block {
    size_t size;
    int free;
    struct block *next;
} block_t;

static block_t *head;
static void *heap_end;

void heap_init(void *start, size_t bytes) {
    head = (block_t *)start;
    head->size = bytes - sizeof(block_t);
    head->free = 1;
    head->next = 0;
    heap_end = (char *)start + bytes;
}

static block_t *find_free(size_t need) {
    for (block_t *b = head; b; b = b->next) {
        if (b->free && b->size >= need) return b;
    }
    return 0;
}

static void split(block_t *b, size_t need) {
    if (b->size < need + sizeof(block_t) + 16) return;
    block_t *n = (block_t *)((char *)b + sizeof(block_t) + need);
    n->size = b->size - need - sizeof(block_t);
    n->free = 1;
    n->next = b->next;
    b->size = need;
    b->next = n;
}

void *kmalloc(size_t size) {
    if (!size) return 0;
    block_t *b = find_free(size);
    if (!b) return 0;
    split(b, size);
    b->free = 0;
    return (char *)b + sizeof(block_t);
}

static void coalesce(void) {
    for (block_t *b = head; b && b->next; b = b->next) {
        if (b->free && b->next->free) {
            b->size += sizeof(block_t) + b->next->size;
            b->next = b->next->next;
        }
    }
}

void kfree(void *ptr) {
    if (!ptr) return;
    block_t *b = (block_t *)((char *)ptr - sizeof(block_t));
    b->free = 1;
    coalesce();
}

void *krealloc(void *ptr, size_t size) {
    if (!ptr) return kmalloc(size);
    if (!size) { kfree(ptr); return 0; }
    block_t *b = (block_t *)((char *)ptr - sizeof(block_t));
    if (b->size >= size) return ptr;
    void *n = kmalloc(size);
    if (!n) return 0;
    for (size_t i = 0; i < b->size; i++) ((char *)n)[i] = ((char *)ptr)[i];
    kfree(ptr);
    return n;
}
