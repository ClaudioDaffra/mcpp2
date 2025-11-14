#ifndef HASHMAP_H
#define HASHMAP_H

#include <stddef.h>
#include <stdbool.h>
#include "gc.h"

/**
 * @file hashMap.h
 * @brief A simple hash map implementation with string keys and void* values.
 * This implementation uses chaining for collision resolution and is integrated with the garbage collector.
 */

/**
 * @struct hash_map_node_t
 * @brief A node in the hash map, representing a key-value pair.
 */
typedef struct hash_map_node_t {
    const char* key;                // The key of the node.
    void* value;                    // The value of the node.
    struct hash_map_node_t* next;   // Pointer to the next node in the same bucket (for chaining).
} hash_map_node_t;

/**
 * @struct hash_map_t
 * @brief The hash map instance.
 */
typedef struct hash_map_t {
    hash_map_node_t** buckets;      // Array of buckets, each pointing to the first node in a chain.
    size_t capacity;                // Not used, for consistency with other data structures.
    size_t size;                    // The number of key-value pairs in the hash map.
    size_t bucket_count;            // The number of buckets in the hash map.
    gc_t* gc_instance;              // The garbage collector instance.
} hash_map_t;

/**
 * @brief Creates a new hash map.
 * @param gc_instance The garbage collector instance to use for memory management.
 * @return A new hash map instance.
 */
hash_map_t* hashMapNew(gc_t* gc_instance);

/**
 * @brief Frees a hash map.
 * Note: This only frees the hash map structure, not the keys and values themselves.
 * @param map The hash map to free.
 */
void hashMapFree(hash_map_t* map);

/**
 * @brief Sets a key-value pair in the hash map.
 * If the key already exists, its value is updated.
 * @param map The hash map.
 * @param key The key.
 * @param value The value.
 */
void hashMapSet(hash_map_t* map, const char* key, void* value);

/**
 * @brief Gets the value associated with a key in the hash map.
 * @param map The hash map.
 * @param key The key.
 * @return The value associated with the key, or NULL if the key is not found.
 */
void* hashMapGet(struct hash_map_t* map, const char* key);

/**
 * @brief Removes a key-value pair from the hash map.
 * @param map The hash map.
 * @param key The key to remove.
 * @return True if the key was found and removed, false otherwise.
 */
bool hashMapRemove(struct hash_map_t* map, const char* key);

/**
 * @brief Checks if a key exists in the hash map.
 * @param map The hash map.
 * @param key The key to check.
 * @return True if the key exists, false otherwise.
 */
bool hashMapContains(struct hash_map_t* map, const char* key);

/**
 * @brief Gets the number of key-value pairs in the hash map.
 * @param map The hash map.
 * @return The number of key-value pairs.
 */
size_t hashMapGetSize(hash_map_t* map);

#endif // HASHMAP_H