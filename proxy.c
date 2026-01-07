/**
 * @file proxy.c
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
// #define MAX_CACHE_SIZE (1024 * 1024)
// #define MAX_OBJECT_SIZE (100 * 1024)
pthread_mutex_t mutex;
cache_t cache;

/*******************************************************************************
 * CACHE FUNCTIONS
 *******************************************************************************/

// cache set block
// typedef struct block {
//     struct block *next;
//     struct block *prev;
//     char *response;
//     char *url;
//     size_t size;
// } block_t;

// // cache
// typedef struct {
//     block_t *start;
//     block_t *end;
//     size_t size;
// } cache_t;

// cache_t cache;

// //- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

// void create_cache() {
//     pthread_mutex_init(&mutex, NULL);
//     cache.start = NULL;
//     cache.end = NULL;
//     cache.size = 0;
// }

// //- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

// block_t *read_cache(const char *path) {
//     fprintf(stderr, "reading from cache\n");
//     block_t *block = NULL;

//     block_t *current = cache.start;
//     while (current != NULL) {
//         fprintf(stderr, "block url: %s, given url: %s\n", current->url, path);
//         if (strcmp(current->url, path) == 0) {
//             block = current;

//             // Move to front if found
//             if (current != cache.start) {
//                 if (current->prev)
//                     current->prev->next = current->next;
//                 if (current->next)
//                     current->next->prev = current->prev;
//                 if (current == cache.end)
//                     cache.end = current->prev;

//                 current->prev = NULL;
//                 current->next = cache.start;
//                 if (cache.start)
//                     cache.start->prev = current;
//                 cache.start = current;
//             }

//             break;
//         }
//         current = current->next;
//     }
//     fprintf(stderr, "block is not null: %d\n", block != NULL);
//     fprintf(stderr, "finished reading from cache\n");
//     return block;
// }

// //- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

// void fill_cache(char *request, const char *path, size_t size) {
//     // fprintf(stderr, "HELLOO??\n");
//     // fprintf(stderr, "fill_cache called with cache_buf:\n%s\n", request);
//     // fprintf(stderr, "Path: %s, Total size: %zu\n", path, size);
//     // dbg_printf("filling cache for path: %s\n", path);

//     // Create new cache block
//     block_t *new_block = malloc(sizeof(block_t));
//     if (!new_block) {
//         perror("malloc failed for new cache block");
//         return;
//     }

//     // new_block->response = NULL;
//     // memcpy(new_block->response, request, size);
//     // new_block->response = strdup(request);
//     //     new_block->url = strdup(path);
//     new_block->response = strdup(request);
//     new_block->url = strdup((char *)path);
//     // memcpy(new_block->url, path, sizeof(path));
//     // memcpy(new_block->url, new_block->url, path);
//     new_block->size = size;
//     new_block->next = NULL;
//     new_block->prev = NULL;

//     // Check if response size exceeds the maximum object size
//     size_t response_size = strlen(request) + strlen(path) + sizeof(new_block);
//     if (response_size > MAX_OBJECT_SIZE) {
//         dbg_printf("object size exceeds limit, skipping cache\n");
//         return;
//     }

//     if (!new_block->response || !new_block->url) {
//         perror("malloc failed for cache block data");
//         free(new_block->response);
//         free(new_block->url);
//         free(new_block);
//         return;
//     }

//     // Add the block to the front of the list
//     new_block->next = cache.start;
//     if (cache.start)
//         cache.start->prev = new_block;
//     cache.start = new_block;

//     if (!cache.end)
//         cache.end = new_block;

//     cache.size += response_size;

//     // Evict blocks until the cache size is within limits

//     while (cache.size > MAX_CACHE_SIZE) {
//         block_t *old_block = cache.end;
//         if (!old_block)
//             break; // Safety check

//         cache.end = old_block->prev;
//         if (cache.end)
//             cache.end->next = NULL;

//         cache.size -= strlen(old_block->response) + strlen(old_block->url) +
//                       sizeof(block_t);

//         free(old_block->response);
//         free(old_block->url);
//         free(old_block);
//     }
//     dbg_printf("cache updated for path: %s\n", path);
// }

//------------------------------------------------------------------------------

static const char *header_user_agent = "Mozilla/5.0"
                                       " (X11; Linux x86_64; rv:3.10.0)"
                                       " Gecko/20241120 Firefox/63.0.1";
;
// static const char *conn_hdr = "Connection: close\r\n";
// static const char *prox_hdr = "Proxy-Connection: close\r\n";
static const char *host_hdr_format = "Host: %s\r\n";
static const char *requestlint_hdr_format = "GET %s HTTP/1.0\r\n";
static const char *endof_hdr = "\r\n";

static const char *connection_key = "Connection";
static const char *user_agent_key = "User-agent";
static const char *proxy_connection_key = "Proxy-connection";
static const char *host_key = "Host";

void clienterror(int fd, const char *errnum, const char *shortmsg,
                 const char *longmsg);
int client_to_server(int server_fd, parser_t *parser, char *buf);
int server_to_client(int server_fd, int client_fd, const char *path);
void echo(int conn_fd);
void *thread(void *vargp);

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

int main(int argc, char **argv) {
    int listen_fd, *conn_fd;
    socklen_t clientlen;
    char hostname[MAXLINE], port[MAXLINE];
    struct sockaddr_storage clientaddr;
    pthread_t tid;

    if (argc != 2) {
        dbg_printf(stderr, "usage :%s <port> \n", argv[0]);
        exit(1);
    }

    Signal(SIGPIPE, SIG_IGN);

    create_cache(cache);
    pthread_mutex_init(&mutex, NULL);

    listen_fd = open_listenfd(argv[1]);
    while (1) {
        clientlen = sizeof(clientaddr);
        conn_fd = malloc(sizeof(int));
        *conn_fd =
            accept(listen_fd, (struct sockaddr *)&clientaddr, &clientlen);

        getnameinfo((struct sockaddr *)&clientaddr, clientlen, hostname,
                    MAXLINE, port, MAXLINE, 0);
        printf("accepted connection from (%s %s).\n", hostname, port);

        pthread_create(&tid, NULL, thread, conn_fd);
    }
    cache.start = NULL;
    cache.end = NULL;
    cache.size = 0;
    pthread_mutex_destroy(&mutex);
    return 0;
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

void clienterror(int fd, const char *errnum, const char *shortmsg,
                 const char *longmsg) {
    char buf[MAXLINE];
    char body[MAXBUF];
    size_t buflen;
    size_t bodylen;

    bodylen = snprintf(body, MAXBUF,
                       "<!DOCTYPE html>\r\n"
                       "<html>\r\n"
                       "<head><title>Tiny Error</title></head>\r\n"
                       "<body bgcolor=\"ffffff\">\r\n"
                       "<h1>%s: %s</h1>\r\n"
                       "<p>%s</p>\r\n"
                       "<hr /><em>The Tiny Web server</em>\r\n"
                       "</body></html>\r\n",
                       errnum, shortmsg, longmsg);
    if (bodylen >= MAXBUF) {
        return;
    }

    buflen = snprintf(buf, MAXLINE,
                      "HTTP/1.0 %s %s\r\n"
                      "Content-Type: text/html\r\n"
                      "Content-Length: %zu\r\n\r\n",
                      errnum, shortmsg, bodylen);
    if (buflen >= MAXLINE) {
        return;
    }

    if (rio_writen(fd, buf, buflen) < 0) {
        fprintf(stderr, "Error writing error response headers to client\n");
        return;
    }

    if (rio_writen(fd, body, bodylen) < 0) {
        fprintf(stderr, "Error writing error response body to client\n");
        return;
    }
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

int client_to_server(int server_fd, parser_t *parser, char *buf) {
    char hostname[MAXLINE], request_hdr[MAXLINE];
    char *request_hdr_pos = request_hdr;
    const char *request_hdr_end = request_hdr + sizeof(request_hdr);
    header_t *hdr;

    while ((hdr = parser_retrieve_next_header(parser))) {

        if (!strcmp(hdr->name, user_agent_key) ||
            !strcmp(hdr->name, connection_key) ||
            !strcmp(hdr->name, proxy_connection_key))
            continue;

        if (!strcmp(hdr->name, host_key))
            snprintf(hostname, sizeof(hostname), host_hdr_format, hdr->value);
        else
            request_hdr_pos +=
                snprintf(request_hdr_pos, request_hdr_end - request_hdr_pos,
                         "%s: %s\r\n", hdr->name, hdr->value);
    }

    if (rio_writen(server_fd, buf, strlen(buf)) < 0 ||
        rio_writen(server_fd, hostname, strlen(hostname)) < 0 ||
        rio_writen(server_fd, request_hdr, strlen(request_hdr)) < 0 ||
        rio_writen(server_fd, endof_hdr, strlen(endof_hdr)) < 0)
        return 1;

    return 0;
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

int server_to_client(int server_fd, int client_fd, const char *path) {
    char buf[MAXLINE];
    size_t len = 0;
    rio_t rio;
    size_t total_size = 0;
    size_t size = 0;
    char cache_buf[MAX_OBJECT_SIZE];

    rio_readinitb(&rio, server_fd);

    while (1) {

        len = rio_readnb(&rio, buf, MAXLINE);
        if (!len) { // len == 0
            if (len == 0 && total_size > 0 && total_size <= MAX_OBJECT_SIZE) {
                // pthread_mutex_lock(&mutex);
                fill_cache(cache, cache_buf, path, size);
                // pthread_mutex_unlock(&mutex);
            }
            return 0;
        }

        if (len < 0)
            return 1;
        else if (!len)
            return 0;

        if (rio_writen(client_fd, buf, len) >= 0) {
            size += len;
            if (total_size + len <= MAX_OBJECT_SIZE && len > 0) {
                memcpy(cache_buf + total_size, buf, len);
                total_size += len;
            }
        } else {
            return 1;
        }
    }

    return 0;
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

void echo(int fd) {
    int server_fd = (int)(unsigned long)fd;
    char buf[MAXLINE], http_header[MAXLINE];
    const char *hostname, *method, *path, *uri;
    // char cache_key[MAXLINE];
    char *cache_key;
    char *port = "80";
    rio_t rio;
    parser_t *parser = parser_new();

    rio_readinitb(&rio, server_fd);
    if (rio_readlineb(&rio, (void *)buf, MAXLINE) < 0) {
        close(server_fd);
        return;
    }

    if (parser_parse_line(parser, buf) < 0) {
        fprintf(stderr, "parse error\n");
        clienterror(server_fd, "400", "Bad request", "Failed to parse request");
        close(server_fd);
        parser_free(parser);
        return;
    }

    if (parser_retrieve(parser, HOST, &hostname) < 0) {
        clienterror(server_fd, "400", "Bad request", "Failed to retrieve host");
        close(server_fd);
        parser_free(parser);
        return;
    }

    const char *pn = (const char *)port;
    if (parser_retrieve(parser, PORT, &pn) < 0) {
        clienterror(server_fd, "400", "Bad request", "Failed to retrieve port");
        close(server_fd);
        parser_free(parser);
        return;
    }

    if (parser_retrieve(parser, METHOD, &method) < 0) {
        clienterror(server_fd, "400", "Bad request",
                    "Failed to retrieve method");
        close(server_fd);
        parser_free(parser);
        return;
    }

    if (parser_retrieve(parser, PATH, &path) < 0) {
        clienterror(server_fd, "400", "Bad request", "Failed to retrieve path");
        close(server_fd);
        parser_free(parser);
        return;
    }

    // snprintf(cache_key, sizeof(cache_key), "%s:%s%s", hostname, port, path);
    // snprintf(cache_key, sizeof(cache_key), "%s\n", parser_retrieve(parser,
    // URI, &uri));

    parser_retrieve(parser, URI, &uri);
    // pthread_mutex_lock(&mutex);
    block_t *block = read_cache(cache, uri);
    // pthread_mutex_unlock(&mutex);
    if (block) {
        sio_printf("Cache hit: Serving cached response for URI: %s\n",
                   cache_key);
        rio_writen(fd, block->response, block->size);
        parser_free(parser);
        return;
    }

    int clietnt_fd = open_clientfd(hostname, pn);
    if (clietnt_fd < 0) {
        fprintf(stderr, "opening server connection failed\n");
        clienterror(server_fd, "502", "Bad gateway",
                    "Failed to establish connection with server");
        close(server_fd);
        parser_free(parser);
        return;
    }

    snprintf(http_header, MAXBUF,
             "%s %s HTTP/1.0\r\n"
             "User-Agent: %s\r\n"
             "Connection: close\r\n"
             "Proxy-Connection: close\r\n",
             method, path, header_user_agent);

    ssize_t num_bytes;
    while ((num_bytes = rio_readlineb(&rio, buf, MAXLINE)) != 0) {
        if (num_bytes < 0) {
            close(server_fd);
            parser_free(parser);
            clienterror(server_fd, "400", "Bad request",
                        "Failed to retrieve client");
            return;
        }
        if (!memcmp(buf, "\r\n", sizeof("\r\n"))) {
            break;
        }
        num_bytes = parser_parse_line(parser, buf);
        if (num_bytes == ERROR || num_bytes < 0) {
            fprintf(stderr, "parse error\n");
            close(server_fd);
            parser_free(parser);
            clienterror(server_fd, "400", "Bad request",
                        "Failed to parse lines");
            return;
        }
    }

    if (client_to_server(clietnt_fd, parser, http_header)) {
        clienterror(server_fd, "502", "Bad gateway",
                    "Failed to send data from client to server");
        close(clietnt_fd);
        close(server_fd);
        parser_free(parser);
        return;
    }

    if (server_to_client(clietnt_fd, server_fd, uri)) {
        clienterror(server_fd, "502", "Bad gateway",
                    "Failed to send data from server to client");
        close(clietnt_fd);
        close(server_fd);
        parser_free(parser);
        return;
    }

    close(clietnt_fd);
    close(server_fd);
    parser_free(parser);
    return;
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -

void *thread(void *vargp) {
    int conn_fd = *((int *)vargp);
    pthread_detach(pthread_self());
    free(vargp);
    echo(conn_fd);
    close(conn_fd);
    return NULL;
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -