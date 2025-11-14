#ifndef VECTOR_H
#define VECTOR_H

#include <stddef.h>
#include <stdbool.h>
#include "gc.h"

/**
 * @file vector.h
 * @brief A simple dynamic array (vector) implementation.
 * This implementation is integrated with the garbage collector.
 */

/**
 * @struct vector_t
 * @brief The dynamic array (vector) instance.
 */
typedef struct {
    void** items;       // The items in the vector.
    size_t capacity;    // The allocated capacity.
    size_t size;        // The current number of items.
    gc_t* gc;           // The garbage collector instance.
} vector_t;

/**
 * @brief Creates a new vector.
 * @param gc_instance The garbage collector instance to use for memory management.
 * @return A new vector instance.
 */
vector_t* 	vectorNew		(gc_t* gc_instance);

/**
 * @brief Frees a vector.
 * Note: This only frees the vector structure and its internal item array, not the items themselves.
 * @param vec The vector to free.
 */
void 		vectorFree		(vector_t* vec);

/**
 * @brief Adds an item to the end of the vector.
 * @param vec The vector.
 * @param item The item to add.
 */
void 		vectorPushBack	(vector_t* vec, void* item);

/**
 * @brief Removes and returns the last item of the vector.
 * @param vec The vector.
 * @return The last item, or NULL if the vector is empty.
 */
void* 		vectorPopBack	(vector_t* vec);

/**
 * @brief Gets the item at a specific index in the vector.
 * @param vec The vector.
 * @param index The index of the item.
 * @return The item at the given index.
 */
void* 		vectorGet		(vector_t* vec, size_t index);

/**
 * @brief Sets the item at a specific index in the vector.
 * @param vec The vector.
 * @param index The index of the item.
 * @param item The new item.
 */
void 		vectorSet		(vector_t* vec, size_t index, void* item);

/**
 * @brief Creates a new vector and copies all elements from the source vector.
 * @param src The source vector to copy.
 * @return A new vector containing copies of the source vector's elements.
 */
vector_t*   vectorCopy      (vector_t* src);

/**
 * @brief Gets the number of items in the vector.
 * @param vec The vector.
 * @return The number of items.
 */
size_t 		vectorGetSize	(vector_t* vec);

/**
 * @brief Checks if the vector is empty.
 * @param vec The vector.
 * @return True if the vector is empty, false otherwise.
 */
bool 		vectorIsEmpty	(vector_t* vec);

#endif // VECTOR_H