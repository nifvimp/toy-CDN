/**
 * @file hddlrucache.c
 *
 * A simple disk mapped lru cache.
 */

#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "hddlrucache.h"
#include "bitmap.h"

// ASSERT MACRO
#define assert(condition, message)                           \
    do {                                                     \
        if (!(condition)) {                                  \
            fprintf(stderr, "Assertion failed: %s\n",        \
                    message);                                \
            if (errno) {                                     \
                fprintf(stderr, "Error code: %d (%s)\n",     \
                        errno, strerror(errno));             \
            }                                                \
            fprintf(stderr, "Program: %s\n", __FILE__);      \
            fprintf(stderr, "Function: %s\n", __func__);     \
            fprintf(stderr, "Line: %d\n", __LINE__);         \
            exit(EXIT_FAILURE);                              \
        }                                                    \
    } while (0)

// HASH CONSTANTS
#define FNV_OFFSET_BASIS32 2166136261
#define FNV_PRIME32 16777619

// CACHE GLOBALS
static char *image_base = NULL;  // Image memory base pointer
static int image_fd = -1;        // Image file descriptor

// Load and initialize the given disk image.
void cache_init(const char *image_path) {
  // assert enough memory is allocated
  assert(CACHE_METADATA_SIZE + CACHE_NODE_TABLE_SIZE <= CACHE_DISK_SIZE, "cache disk size too small.");
  // open image files
  image_fd = open(image_path, O_CREAT | O_RDWR, 0644);
  assert(image_fd != -1, "failed to open image.");
  // make sure the disk images is the correct size
  int rv = ftruncate(image_fd, CACHE_DISK_SIZE);
  assert(rv == 0, "failed to truncate image.");
  // map the image to memory
  image_base = mmap(0, CACHE_DISK_SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, image_fd, 0);
  assert(image_base != MAP_FAILED, "failed to map memory.");
  // initialize cached-content directory
  assert(mkdir(CACHED_CONTENT_DIRECTORY, 0777) == 0 || errno == EEXIST, "failed to initialize caching directory.");
  // initialize cache
  struct cache *metadata = cache_get_metadata();
  // hard reset image if corrupted
  if (metadata->magic != CACHE_MAGIC || metadata->capacity != TABLE_CAPACITY) {
    // clear cached-content directory
    char rm_cmd[256];
    sprintf(rm_cmd, "rm -rf %s", CACHED_CONTENT_DIRECTORY);
    system(rm_cmd);
    assert(mkdir(CACHED_CONTENT_DIRECTORY, 0777) == 0 || errno == EEXIST, "failed to reinitialize caching directory.");
    // zero image memory
    memset(image_base, 0, CACHE_DISK_SIZE);
  }
  // set cache constants
  metadata->magic = CACHE_MAGIC;
  metadata->capacity = TABLE_CAPACITY;
  // node 0 sentinel node for queue
  bitmap_put(cache_get_bitmap(), 0, 1);
}

// Close the disk image.
void cache_free(void) {
  // unmap memory
  int rv = munmap(image_base, CACHE_DISK_SIZE);
  assert(rv == 0, "failed to unmap memory.");
}

// get cache metadata
struct cache *cache_get_metadata() {
  return (struct cache*) image_base;
}

// get cache node bitmap
void *cache_get_bitmap() {
  return (void*) (cache_get_metadata() + 1);
}

// allocate free cache node
int cache_node_alloc() {
  char *nbm = cache_get_bitmap();
  for (int ii = 1; ii < CACHE_NODE_COUNT; ++ii) {
    if (!bitmap_get(nbm, ii)) {
      bitmap_put(nbm, ii, 1);
//      printf("+ cache_node_alloc() -> %d\n", ii);
      return ii;
    }
  }
  return -1;
}

// free allocated cache node
void cache_node_free(int node_num) {
//  printf("+ cache_node_free(%d)\n", node_num);
  char *nbm = cache_get_bitmap();
  bitmap_put(nbm, node_num, 0);
}

// get cache node of specified index
node_t *cache_node_get(int node_num) {
  return (node_t*) (((char*) image_base) + CACHE_METADATA_SIZE + (CACHE_NODE_SIZE * node_num));
}

// get queue head
int cache_get_qhead() {
  return cache_node_get(0)->q.next;
}

// get queue tail
int cache_get_qtail() {
  return cache_node_get(0)->q.prev;
}

// append to queue tail
int cache_qadd(int node_num) {
  if (node_num <= 0 || !bitmap_get(cache_get_bitmap(), node_num)) {
    return -1;
  }
  node_t *node = cache_node_get(node_num);
  int tail_num = cache_get_qtail();
  node_t *tail = cache_node_get(tail_num);
  int tnext_num = tail->q.next;
  node_t *tnext = cache_node_get(tnext_num);
  tnext->q.prev = node_num;
  node->q.next = tnext_num;
  node->q.prev = tail_num;
  tail->q.next = node_num;
  cache_get_metadata()->qsize++;
  return 0;
}

// delete node from queue
int cache_qdel(int node_num) {
  if (node_num <= 0 || !bitmap_get(cache_get_bitmap(), node_num)) {
    return -1;
  }
  node_t *node = cache_node_get(node_num);
  int next_num = node->q.next;
  int prev_num = node->q.prev;
  node_t *next = cache_node_get(next_num);
  node_t *prev = cache_node_get(prev_num);
  prev->q.next = next_num;
  next->q.prev = prev_num;
  cache_get_metadata()->qsize--;
  return 0;
}

// print queue
void cache_qprint(const char *format) {
  int iter_idx = cache_get_qhead();
  while (iter_idx != 0) {
    node_t *curr = cache_node_get(iter_idx);
    printf(format, curr->q.data);
    iter_idx= curr->q.next;
    putchar('\n');
  }
}

/* 32-bit FNV-1 hash algorithm */
int cache_hash(int bound, char *key, size_t len) {
  unsigned int hash = FNV_OFFSET_BASIS32;
  for (int i = 0; i < len; i++) {
    hash *= FNV_PRIME32;
    hash ^= key[i];
  }
  return hash % bound;
}

// get queue node number from hashtable
int cache_htget(char *key) {
  int bucket_idx = cache_hash(TABLE_CAPACITY, key, strlen(key));
  int curr_idx = cache_get_metadata()->bucket[bucket_idx];
  while (curr_idx != 0) {
    node_t *curr_node = cache_node_get(curr_idx);
    if (strncmp(curr_node->ht.key, key, MAX_LEN - 1) == 0) {
      return curr_node->ht.val;
    }
    curr_idx = curr_node->ht.next;
  }
  return 0;
}

// put queue node number into hashtable
int cache_htput(char *key, int val) {
  if (val <= 0) return -1;
  int bucket_idx = cache_hash(TABLE_CAPACITY, key, strlen(key));
  int node_idx = cache_node_alloc();
  if (node_idx == 0) return -1;
  node_t *node = cache_node_get(node_idx);
  strncpy(node->ht.key, key, MAX_LEN - 1);
  node->ht.key[MAX_LEN - 1] = '\0';
  node->ht.val = val;
  node->ht.next = 0;
  cache_node_get(val)->q.ref = node_idx;

  struct cache *cache = cache_get_metadata();
  if (cache->bucket[bucket_idx] == 0) {
    cache->bucket[bucket_idx] = node_idx;
  } else {
    node->ht.next = cache->bucket[bucket_idx];
    cache->bucket[bucket_idx] = node_idx;
  }
  cache->htsize++;
  return 0;
}

// delete key from hashtable
int cache_htremove(char *key) {
  int bucket_idx = cache_hash(TABLE_CAPACITY, key,  strlen(key));
  struct cache *metadata = cache_get_metadata();
  int curr_idx = metadata->bucket[bucket_idx];
  int prev_idx = 0;

  while (curr_idx != 0) {
    node_t *curr_node = cache_node_get(curr_idx);
    node_t *prev_node = cache_node_get(prev_idx);
    // if node matches, pop / remove node
    if (strncmp(curr_node->ht.key, key, MAX_LEN - 1) == 0) {
      if (curr_idx == metadata->bucket[bucket_idx]) {
        metadata->bucket[bucket_idx] = curr_node->ht.next;
      } else {
        prev_node->ht.next = curr_node->ht.next;
      }
      cache_node_free(curr_idx);
      metadata->htsize--;
      return 0;
    }
    prev_idx = curr_idx;
    curr_idx = curr_node->ht.next;
  }
  return -1;
}

// print hashtable
void cache_htprint(const char *format) {
  struct cache *metadata = cache_get_metadata();
  for (int i = 0; i < TABLE_CAPACITY; i++) {
    int curr_idx = metadata->bucket[i];
    if (curr_idx != 0) printf("bucket: %d ->\n", i);
    while (curr_idx != 0) {
      node_t *curr = cache_node_get(curr_idx);
      printf(format, curr->ht.key, curr->ht.val);
      curr_idx = curr->ht.next;
      putchar('\n');
    }
  }
}

char *file_read(char *path, size_t *len) {
  // open file
  int fd = open(path, O_RDONLY | O_DIRECT, 0777);
  if (fd < 0) {
    return NULL;
  }
  // get file length
  size_t file_len = lseek(fd, 0, SEEK_END);
  lseek(fd, 0, SEEK_SET);
  // allocate read buffer
  char *content = malloc(file_len + 1);
  if (content == NULL) {
    close(fd);
    return NULL;
  }
  // read content
  if (read(fd, content, file_len) < 0) {
    free(content);
    close(fd);
    return NULL;
  }
  // close file
  close(fd);
  content[file_len] = '\0';
  if (NULL != len) {
    *len = file_len;
  }
  return content;
  }

// NOTE: does not handle IO errors
// get content from cache
char *cache_get(char *key, size_t *len) {
  // check hashtable for key
  int qnode = cache_htget(key);
  if (qnode == 0) {
    return NULL;
  }
  char *path = cache_node_get(qnode)->q.data;
  char *content = file_read(path, len);
  assert(content != NULL, "failed to read cached content.");
  // move qnode to head
  cache_qdel(qnode);
  cache_qadd(qnode);
  return content;
}

int file_write(char *path, char *data, size_t len) {
  int fd = open(path, O_CREAT | O_WRONLY | O_TRUNC | O_DIRECT, 0777);
  if (fd < 0) return -1;
  int written = write(fd, data, len);
  close(fd);
  return (written < 0) ? -1: 0;
}


// NOTE: does not handle 'image out of space' errors
// NOTE: does not handle IO errors
// put content into cache
int cache_put(char *key, char *val, size_t len) {
  // check if key already exists in cache
  int qnode = cache_htget(key);
  char path[256];
  if (qnode != 0) {
    // update existing entry
    strcpy(path, cache_node_get(qnode)->q.data);
    cache_qdel(qnode);
    cache_qadd(qnode);
  } else {
    // create file to cache content to
    int qnode = cache_node_alloc();
    assert (qnode != 0, "failed to allocate new cache node - cache disk size too small.");
    sprintf(path, "%s/cached-XXXXXX", CACHED_CONTENT_DIRECTORY);
    int fd = mkstemp(path);
    assert(fd >= 0, "failed to create temp file to cache content to.");
    close(fd);
    strncpy(cache_node_get(qnode)->q.data, path, MAX_LEN - sizeof(int) - 1);
    cache_node_get(qnode)->q.data[MAX_LEN - sizeof(int) - 1] = '\0';
    cache_qadd(qnode);
    assert (cache_htput(key, qnode) == 0, "failed to allocate new cache node - cache disk size too small.");
  }
  // write content to cache
  struct cache *metadata = cache_get_metadata();
  // ignore content larger than cache size
  if (len > CACHE_CONTENT_LIMIT) return 0;
  // evict least recently used items until there is
  // enough room for the new content to cache
  while (len + metadata->cached > CACHE_CONTENT_LIMIT) {
    int head = cache_get_qhead();
    int ref = cache_node_get(head)->q.ref;
    cache_pop(cache_node_get(ref)->ht.key);
  }
  assert(file_write(path, val, len) == 0, "failed to write cached content.");
  metadata->cached += len;
  return 0;
}

int file_delete(char *path) {
  int err = remove(path) != 0;
  return (err) ? -1 : 0;
}

int file_length(char *path) {
  // open file
  int fd = open(path, O_RDONLY | O_DIRECT, 0777);
  if (fd < 0) {
    return -1;
  }
  // get file length
  int len = lseek(fd, 0, SEEK_END);
  lseek(fd, 0, SEEK_SET);
  close(fd);
  return (int) len;
}

// NOTE: does not handle IO errors
// remove content from cache
int cache_pop(char *key) {

  // check if key exists in cache
  int qnode = cache_htget(key);
  if (qnode == 0) {
    return -1;
  }
  // delete cache entry
  struct cache *metadata = cache_get_metadata();
  char path[256];
  strcpy(path, cache_node_get(qnode)->q.data);
  int len = file_length(path);
  assert(len >= 0, "failed to get cached content size.");
  cache_qdel(qnode);
  cache_htremove(key);
  cache_node_free(qnode);
  assert(file_delete(path) == 0, "failed to delete cached content.");
  metadata->cached -= len;
  return 0;
}