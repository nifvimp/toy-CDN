/**
 * @file hddlrucache.h
 *
 * A simple disk mapped lru cache.
 */

#ifndef _HDDLRUCACHE_H
#define _HDDLRUCACHE_H
#include "hddcache.h"

/** --------------------------------------------------------------- **/
/*                         ARITHMETIC MACROS                         */
/** --------------------------------------------------------------- **/
#ifndef MAX
#define MAX(x, y) (((x) > (y)) ? (x) : (y))
#endif
#ifndef MIN
#define MIN(x, y) (((x) < (y)) ? (x) : (y))
#endif
#ifndef SAFE_DIV
#define SAFE_DIV(x, y) ((y != 0) ? ((x / y)) : 0)
#endif
// DEFAULT DEFINE 0 IF ENV DOES NOT SUPPORT
#ifndef O_DIRECT
#define O_DIRECT 0
#endif

/** --------------------------------------------------------------- **/
/*                         CACHE SIZE MACROS                         */
/** --------------------------------------------------------------- **/
#define CACHE_NODE_BITMAP_SIZE ((SAFE_DIV(CACHE_NODE_TABLE_SIZE, CACHE_NODE_SIZE) + 7) / 8)
#define CACHE_METADATA_SIZE ((sizeof(struct cache) + CACHE_NODE_BITMAP_SIZE))
#define CACHE_NODE_TABLE_SIZE (CACHE_NODE_COUNT * CACHE_NODE_SIZE)
#define CACHE_NODE_SIZE (sizeof(union cache_node))
#define CACHE_NODE_COUNT ((long) ((float) (CACHE_DISK_SIZE - sizeof(struct cache)) / ((float) 1/8 + CACHE_NODE_SIZE)))
/*  -- CACHE NODE COUNT ARITHEMETIC (CONSIDERING FOR BITMAP SIZE) --
 * metadata_size = metadata_base_size + (node_count / 8)
 * node_table_size = node_size * node_count
 * ---------------------------------------------------------------------------
 * metadata_size + node_table_size <= disk_size
 * metadata_base_size + (node_count / 8) + node_size * node_count <= disk_size
 * node_count(1/8 + node_size) <= disk_size - metadata_base_size
 * node_count <= (disk_size - metadata_base_size) / (1/8 + node_size)
 */

/** --------------------------------------------------------------- **/
/*                         CACHE PARAMETERS                          */
/** --------------------------------------------------------------- **/
#define CACHED_CONTENT_DIRECTORY "cached-content"
#define TABLE_CAPACITY 200
#define BUF_SIZE 256
#define MAX_LEN 52

/** --------------------------------------------------------------- **/
/*                          CACHE METADATA                           */
/** --------------------------------------------------------------- **/
struct cache {
  int magic;  // magic number (validation)
  int cached;  // amount of cached content in bytes
  int capacity;  // capacity of the hashtable
  int htsize;  // number of elements in the hashtable
  int qsize;  // number of elements in the queue
  int bucket[TABLE_CAPACITY];  // hashtable bucket
};

/** --------------------------------------------------------------- **/
/*                         NODE DEFINITION                           */
/** --------------------------------------------------------------- **/
typedef union cache_node {
  // Hashtable Node (chained hashtable implementation)
  struct ht_node {
    char key[MAX_LEN];
    int val;
    int next;
    int size;
  } ht;
  // Queue Node (doubly linked list implementation)
  struct q_node {
    char data[MAX_LEN];
    int next;
    int prev;
    int ref;  // cache number of hashtable node referencing this node
  } q;
} node_t;

/** --------------------------------------------------------------- **/
/*                         ACCESS FUNCTIONS                          */
/** --------------------------------------------------------------- **/
/**
 * Return a pointer to the cache metadata.
 *
 * @return A pointer to the cache metadata.
 */
struct cache *cache_get_metadata();
/**
 * Return a pointer to the beginning of the cache node bitmap.
 *
 * @return A pointer to the beginning of the cache node bitmap.
 */
void *cache_get_bitmap();

/** --------------------------------------------------------------- **/
/*                         NODE MANIPULATION                         */
/** --------------------------------------------------------------- **/
/**
 * Allocate a new cache node and return its number.
 *
 * Grabs the first unused node and marks it as allocated.
 *
 * @return The index of the newly allocated node.
 */
int cache_node_alloc();
/**
 * Deallocate the node with the given number.
 *
 * @param node_num The node number to deallocate.
 */
void cache_node_free(int node_num);
/**
 * Get the node with the given index.
 *
 * @param node_num Node number (index).
 *
 * @return Pointer to the node in memory.
 */
node_t* cache_node_get(int node_num);

/** --------------------------------------------------------------- **/
/*                           QUEUE METHODS                           */
/** --------------------------------------------------------------- **/
/**
 * Get the node number of the head of the queue.
 *
 * @return The index of the queue head.
 */
int cache_get_qhead();
/**
 * Get the node number of the tail of the queue.
 *
 * @return The index of the queue tail.
 */
int cache_get_qtail();
/**
 * Append the node (already allocated) of the given index to the end of the queue.
 *
 * @return 0 on success, -1 on failure.
 */
int cache_qadd(int node_num);
/**
 * Remove the node of the given index from the queue.
 *
 * @return 0 on success, -1 on failure.
 */
int cache_qdel(int node_num);
/**
 * Prints the queue from head to tail with each item in the specified format.
 *
 * @param format Format to print with. (newline automatically used as seperator)
 */
void cache_qprint(const char *format);

/** --------------------------------------------------------------- **/
/*                         HASHTABLE METHODS                         */
/** --------------------------------------------------------------- **/
/**
 * Fetches the queue node associated with the given key in the hashtable.
 *
 * @param key Key of queue node to get.
 *
 * @return The queue node number associated with key, or 0 if the key is
  *        not in hashtable.
 */
int cache_htget(char *key);
/**
 * Puts the given key-value pair into the hashtable, a string key and
 * queue node number in this case
 *
 * @param key Key to put.
 * @param val Queue node number to put.
 *
 * @return 0 on success, -1 on failure.
 */
int cache_htput(char *key, int val);
/**
 * Removes the given key from the hashtable.
 *
 * @param key Key to remove.
 *
 * @return 0 on success, -1 on failure.
 */
int cache_htremove(char *key);
/**
 * Prints the hashtable with each key-value pair in specified format.
 *
 * @param format Format to print with. (newline automatically used as seperator)
 */
void cache_htprint(const char *format);

#endif /* _HDDLRUCACHE_H */