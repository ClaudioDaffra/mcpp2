#include "cxx.h"
#include <string.h>

// Explicit declarations to resolve persistent implicit declaration warnings
extern void *memset(void *s, int c, size_t n);
extern int strcmp(const char *s1, const char *s2);
extern size_t strlen(const char *s);
extern char *strcpy(char *dest, const char *src);

/**
 * @file hashMap.c
 * @brief Implementation of the hash map.
 */

#define HASHMAP_INITIAL_SIZE 16
#define HASHMAP_LOAD_FACTOR 0.75

/**
 * @brief Hashes a string to an index in the hash map's bucket array.
 * This function uses the djb2 algorithm.
 * 
 * @param str The string to hash.
 * @param bucket_count The number of buckets in the hash map.
 * @return The hash index.
 */
static size_t hashMapHashString(const char* str, size_t bucket_count) {
    size_t hash = 5381;
    int c;
    while ((c = *str++)) {
        hash = ((hash << 5) + hash) + (size_t)c; // hash * 33 + c
    }
    return hash % bucket_count;
}

/**
 * @brief Resizes the hash map when the load factor is exceeded.
 * 
 * @param map The hash map to resize.
 */
static void hashMapResize(hash_map_t* map) {
    size_t old_bucket_count = map->bucket_count;
    hash_map_node_t** old_buckets = map->buckets;
    
    size_t new_bucket_count = old_bucket_count * 2;
    hash_map_node_t** new_buckets = (hash_map_node_t**)gcLocalMalloc(map->gc_instance, sizeof(hash_map_node_t*) * new_bucket_count);
    if (!new_buckets) {
        return; // Fallback, do not resize
    }
    memset(new_buckets, 0, sizeof(hash_map_node_t*) * new_bucket_count);

    // Rehash all nodes into the new buckets.
    for (size_t i = 0; i < old_bucket_count; i++) {
        hash_map_node_t* node = old_buckets[i];
        while (node) {
            hash_map_node_t* next = node->next;
            size_t new_index = hashMapHashString(node->key, new_bucket_count);
            node->next = new_buckets[new_index];
            new_buckets[new_index] = node;
            node = next;
        }
    }
    gcLocalFree(map->gc_instance, old_buckets);
    map->buckets = new_buckets;
    map->bucket_count = new_bucket_count;
}

/**
 * @brief Creates a new hash map.
 * 
 * @param gc_instance The garbage collector instance to use for memory management.
 * @return A new hash map instance.
 */
hash_map_t* hashMapNew(gc_t* gc_instance) {
    gc_t* used_gc = gc_instance ? gc_instance : gc;
    hash_map_t* map = (hash_map_t*)gcLocalMalloc(used_gc, sizeof(hash_map_t));
    if (!map) return NULL;
    
    map->gc_instance = used_gc;
    map->bucket_count = HASHMAP_INITIAL_SIZE;
    map->size = 0;
    map->buckets = (hash_map_node_t**)gcLocalMalloc(used_gc, sizeof(hash_map_node_t*) * map->bucket_count);
    if (!map->buckets) {
        gcLocalFree(used_gc, map);
        return NULL;
    }
    memset(map->buckets, 0, sizeof(hash_map_node_t*) * map->bucket_count);
    return map;
}

/**
 * @brief Frees a hash map.
 * 
 * @param map The hash map to free.
 */
void hashMapFree(hash_map_t* map) {
    if (!map) return;
    gcLocalFree(map->gc_instance, map->buckets);
    gcLocalFree(map->gc_instance, map);
}

/**
 * @brief Sets a key-value pair in the hash map.
 * 
 * @param map The hash map.
 * @param key The key.
 * @param value The value.
 */
void hashMapSet(hash_map_t* map, const char* key, void* value) {
    if (!map || !key) return;
    
    // Resize the hash map if the load factor is exceeded.
    if (map->size * 4 > map->bucket_count * 3) {
        hashMapResize(map);
    }
    
    size_t index = hashMapHashString(key, map->bucket_count);
    hash_map_node_t* node = map->buckets[index];
    // If the key already exists, update the value.
    while (node) {
        if (strcmp(node->key, key) == 0) {
            node->value = value;
            return;
        }
        node = node->next;
    }
    
    // If the key does not exist, create a new node.
    hash_map_node_t* new_node = (hash_map_node_t*)gcLocalMalloc(map->gc_instance, sizeof(hash_map_node_t));
    if (!new_node) return;
    
    char* new_key = (char*)gcLocalMalloc(map->gc_instance, strlen(key) + 1);
    if (!new_key) {
        gcLocalFree(map->gc_instance, new_node);
        return;
    }
    strcpy(new_key, key);
    
    new_node->key = new_key;
    new_node->value = value;
    new_node->next = map->buckets[index];
    map->buckets[index] = new_node;
    map->size++;
}

/**
 * @brief Gets the value associated with a key in the hash map.
 * 
 * @param map The hash map.
 * @param key The key.
 * @return The value associated with the key, or NULL if the key is not found.
 */
void* hashMapGet(hash_map_t* map, const char* key) {
    if (!map || !key) return NULL;
    size_t index = hashMapHashString(key, map->bucket_count);
    hash_map_node_t* node = map->buckets[index];
    while (node) {
        if (strcmp(node->key, key) == 0) {
            return node->value;
        }
        node = node->next;
    }
    return NULL;
}

/**
 * @brief Removes a key-value pair from the hash map.
 * 
 * @param map The hash map.
 * @param key The key to remove.
 * @return True if the key was found and removed, false otherwise.
 */
bool hashMapRemove(hash_map_t* map, const char* key) {
    if (!map || !key) return false;
    size_t index = hashMapHashString(key, map->bucket_count);
    hash_map_node_t* node = map->buckets[index];
    hash_map_node_t* prev = NULL;
    while (node) {
        if (strcmp(node->key, key) == 0) {
            if (prev) {
                prev->next = node->next;
            } else {
                map->buckets[index] = node->next;
            }
            gcLocalFree(map->gc_instance, (void*)node->key);
            gcLocalFree(map->gc_instance, node);
            map->size--;
            return true;
        }
        prev = node;
        node = node->next;
    }
    return false;
}

/**
 * @brief Checks if a key exists in the hash map.
 * 
 * @param map The hash map.
 * @param key The key to check.
 * @return True if the key exists, false otherwise.
 */
bool hashMapContains(hash_map_t* map, const char* key) {
    return hashMapGet(map, key) != NULL;
}

/**
 * @brief Gets the number of key-value pairs in the hash map.
 * 
 * @param map The hash map.
 * @return The number of key-value pairs.
 */
size_t hashMapGetSize(hash_map_t* map) {
    return map ? map->size : 0;
}