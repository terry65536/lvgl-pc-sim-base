#pragma once

#include <stddef.h>
#include <stdint.h>

#define MALLOC_CAP_EXEC    (1 << 0)
#define MALLOC_CAP_32BIT   (1 << 1)
#define MALLOC_CAP_8BIT    (1 << 2)
#define MALLOC_CAP_DMA     (1 << 3)
#define MALLOC_CAP_SPIRAM  (1 << 10)
#define MALLOC_CAP_INTERNAL (1 << 11)
#define MALLOC_CAP_DEFAULT (1 << 12)
#define MALLOC_CAP_IRAM_8BIT (1 << 13)
#define MALLOC_CAP_RETENTION (1 << 14)
#define MALLOC_CAP_RTCRAM  (1 << 15)
#define MALLOC_CAP_TLSF_32BIT_ONLY (1 << 16)
#define MALLOC_CAP_INVALID (1 << 31)

void *heap_caps_malloc(size_t size, uint32_t caps);
void *heap_caps_calloc(size_t n, size_t size, uint32_t caps);
void *heap_caps_realloc(void *ptr, size_t size, uint32_t caps);
void *heap_caps_aligned_alloc(size_t alignment, size_t size, uint32_t caps);
void heap_caps_free(void *ptr);
size_t heap_caps_get_free_size(uint32_t caps);
