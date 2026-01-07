/**
 * @file cache.h
 * @brief 
 */

#include <stdarg.h>    /* va_list */
#include <stddef.h>    /* size_t */
#include <sys/types.h> /* ssize_t */
#include <stdbool.h>

#ifndef CACHE_H
#define CACHE_H

#define MAX_CACHE_SIZE (1024 * 1024)
#define MAX_OBJECT_SIZE (100 * 1024)

// cache set block
typedef struct block {
    struct block *next;
    struct block *prev;
    char *response;
    char *url;
    size_t size;
} block_t;

// cache
typedef struct {
    block_t *start;
    block_t *end;
    size_t size;
} cache_t;


void create_cache(cache_t cache);
block_t *read_cache(cache_t cache, const char *path);
void fill_cache(cache_t cache, char *request, const char *path, size_t size);

#endif /* CACHE_H */
