#include "cxx.h"

/**
 * @file vector.c
 * @brief Implementation of the dynamic array (vector).
 */

#define VECTOR_INITIAL_CAPACITY 4

/**
 * @brief Resizes the vector to a new capacity.
 * @param vec The vector to resize.
 * @param new_capacity The new capacity.
 */
static void vectorResize(vector_t* vec, size_t new_capacity)
{
	if (!vec) return;
	void** new_items = (void**)gcLocalRealloc(vec->gc, vec->items, sizeof(void*) * new_capacity);
	if (new_items) {
		vec->items = new_items;
		vec->capacity = new_capacity;
	}
}

/**
 * @brief Creates a new vector.
 * @param gc_instance The garbage collector instance.
 * @return A new vector instance.
 */
vector_t* vectorNew(gc_t* gc_instance)
{
	gc_t* used_gc = gc_instance ? gc_instance : gc;
	vector_t* vec = (vector_t*)gcLocalMalloc(used_gc, sizeof(vector_t));
	if (!vec) return NULL;
	vec->gc = used_gc;
	vec->capacity = VECTOR_INITIAL_CAPACITY;
	vec->size = 0;
	vec->items = (void**)gcLocalMalloc(used_gc, sizeof(void*) * vec->capacity);
	if (!vec->items) {
		gcLocalFree(used_gc, vec);
		return NULL;
	}
	return vec;
}

/**
 * @brief Frees a vector.
 * @param vec The vector to free.
 */
void vectorFree(vector_t* vec)
{
	if (!vec) return;
	// The items themselves are not freed, only the vector container and its internal item array.
	gcLocalFree(vec->gc, vec->items);
	gcLocalFree(vec->gc, vec);
}

/**
 * @brief Adds an item to the end of the vector.
 * @param vec The vector.
 * @param item The item to add.
 */
void vectorPushBack(vector_t* vec, void* item) {
	if (!vec) return;
	// If the vector is full, double its capacity.
	if (vec->size == vec->capacity) {
		vectorResize(vec, vec->capacity * 2);
	}
	vec->items[vec->size++] = item;
}

/**
 * @brief Removes and returns the last item of the vector.
 * @param vec The vector.
 * @return The last item.
 */
void* vectorPopBack(vector_t* vec) {
	if (!vec || vec->size == 0) return NULL;
	void* item = vec->items[--vec->size];
	// If the vector is too empty, shrink it.
	if (vec->size > 0 && vec->size <= vec->capacity / 4) {
		vectorResize(vec, vec->capacity / 2);
	}
	return item;
}

/**
 * @brief Gets the item at a specific index in the vector.
 * @param vec The vector.
 * @param index The index of the item.
 * @return The item at the given index.
 */
void* vectorGet(vector_t* vec, size_t index) {
	if (!vec || index >= vec->size) {
		THROW(INDEX_OUT_OF_BOUNDS_EXCEPTION);
	}
	return vec->items[index];
}

/**
 * @brief Sets the item at a specific index in the vector.
 * @param vec The vector.
 * @param index The index of the item.
 * @param item The new item.
 */
void vectorSet(vector_t* vec, size_t index, void* item) {
	if (!vec || index >= vec->size) {
		THROW(INDEX_OUT_OF_BOUNDS_EXCEPTION);
	}
	vec->items[index] = item;
}

/**
 * @brief Creates a new vector and copies all elements from the source vector.
 * @param src The source vector to copy.
 * @return A new vector containing copies of the source vector's elements.
 */
vector_t* vectorCopy(vector_t* src) {
    if (!src) return NULL;

    vector_t* dest = vectorNew(src->gc);
    if (!dest) return NULL;

    // Ensure destination has enough capacity
    if (src->capacity > dest->capacity) {
        vectorResize(dest, src->capacity);
    }

    // Copy elements
    for (size_t i = 0; i < src->size; i++) {
        vectorPushBack(dest, vectorGet(src, i));
    }
    return dest;
}

/**
 * @brief Gets the number of items in the vector.
 * @param vec The vector.
 * @return The number of items.
 */
size_t vectorGetSize(vector_t* vec) {
	return vec ? vec->size : 0;
}

/**
 * @brief Checks if the vector is empty.
 * @param vec The vector.
 * @return True if the vector is empty, false otherwise.
 */
bool vectorIsEmpty(vector_t* vec) {
	return vec ? (vec->size == 0) : true;
}