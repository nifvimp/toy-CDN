/**
 * @file cache.h
 *
 * A simple cache.
 */

#ifndef _HDDCACHE_H
#define _HDDCACHE_H

// expecting items of average 100KB
#define CACHE_CONTENT_LIMIT 16777216  // 17MB
#define CACHE_DISK_SIZE 65536        // 64KB
#define CACHE_MAGIC 34067189

/**
 * Load and initialize the given cache image.
 *
 * @param image_path Path to the disk image file.
 */
void cache_init(const char *image_path);
/**
 * Close the disk image.
 */
void cache_free(void);
/**
 * Get the content associated with the given key.
 *
 * @param key Key to get.
 * @param len Length of content fetched.
 *
 * @return Content or NULL if the content doesn't exist.
 */
char *cache_get(char *key, size_t *len);
/**
 * Put a key-value entry into the cache with the key being a
 * string identifier and value being the content to cache.
 *
 * @param key Key to put.
 * @param val Content to put.
 * @param len Length of content to put.
 *
 * @return 0 on success, -1 on failure.
 */
int cache_put(char *key, char *val, size_t len);
/**
 * Remove the content associated with the specified key from
 * the cache.
 *
 * @param key Key to remove.
 *
 * @return 0 on success, -1 on failure.
 */
int cache_pop(char *key);

#endif /* _HDDCACHE_H */