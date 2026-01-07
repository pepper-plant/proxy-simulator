/**
 * @file cache.c
 * @brief
 *
 * @author Anika Bahri <abahri@andrew.cmu.edu>
 */

#include "csapp.h"
#include "http_parser.h"
#include "cache.h"

#include <assert.h>
#include <ctype.h>
#include <inttypes.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>

#include <errno.h>
#include <netdb.h>
#include <netinet/in.h>
#include <pthread.h>
#include <signal.h>
#include <sys/socket.h>
#include <sys/types.h>


/*
 * Debug macros, which can be enabled by adding -DDEBUG in the Makefile
 * Use these if you find them useful, or delete them if not
 */
#ifdef DEBUG
#define dbg_assert(...) assert(__VA_ARGS__)
#define dbg_printf(...) fprintf(stderr, __VA_ARGS__)
#else
#define dbg_assert(...)
#define dbg_printf(...)
#endif

/*
 * Max cache and object sizes
 * You might want to move these to the file containing your cache implementation
 */

/*******************************************************************************
 * CACHE FUNCTIONS
 ******************************************************************************/

void create_cache(cache_t cache) {
    cache.start = NULL;
    cache.end = NULL;
    cache.size = 0;
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

block_t *read_cache(cache_t cache, const char *path) {
    fprintf(stderr, "reading from cache\n");
    block_t *block = NULL;

    block_t *current = cache.start;
    while (current != NULL) {
        fprintf(stderr, "block url: %s, given url: %s\n", current->url, path);
        if (strcmp(current->url, path) == 0) {
            block = current;

            // Move to front if found
            if (current != cache.start) {
                if (current->prev)
                    current->prev->next = current->next;
                if (current->next)
                    current->next->prev = current->prev;
                if (current == cache.end)
                    cache.end = current->prev;

                current->prev = NULL;
                current->next = cache.start;
                if (cache.start)
                    cache.start->prev = current;
                cache.start = current;
            }

            break;
        }
        current = current->next;
    }
    fprintf(stderr, "block is not null: %d\n", block != NULL);
    fprintf(stderr, "finished reading from cache\n");
    return block;
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

void fill_cache(cache_t cache, char *request, const char *path, size_t size) {

    // Create new cache block
    block_t *new_block = malloc(sizeof(block_t));
    if (!new_block) {
        perror("malloc failed for new cache block");
        return;
    }

    new_block->response = strdup(request);
    new_block->url = strdup((char *)path);
    new_block->size = size;
    new_block->next = NULL;
    new_block->prev = NULL;

    // Check if response size exceeds the maximum object size
    size_t response_size = strlen(request) + strlen(path) + sizeof(new_block);
    if (response_size > MAX_OBJECT_SIZE) {
        dbg_printf("object size exceeds limit, skipping cache\n");
        return;
    }

    if (!new_block->response || !new_block->url) {
        perror("malloc failed for cache block data");
        free(new_block->response);
        free(new_block->url);
        free(new_block);
        return;
    }

    // Add the block to the front of the list
    new_block->next = cache.start;
    if (cache.start)
        cache.start->prev = new_block;
    cache.start = new_block;

    if (!cache.end)
        cache.end = new_block;

    cache.size += response_size;

    // Evict blocks until the cache size is within limits

    while (cache.size > MAX_CACHE_SIZE) {
        block_t *old_block = cache.end;
        if (!old_block)
            break; // Safety check

        cache.end = old_block->prev;
        if (cache.end)
            cache.end->next = NULL;

        cache.size -= strlen(old_block->response) + strlen(old_block->url) +
                      sizeof(block_t);

        free(old_block->response);
        free(old_block->url);
        free(old_block);
    }
    dbg_printf("cache updated for path: %s\n", path);
}
