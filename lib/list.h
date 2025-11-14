#ifndef LIST_H
#define LIST_H

#include "cxx.h"

/**
 * @file list.h
 * @brief A simple doubly-linked list implementation.
 * This implementation is integrated with the garbage collector.
 */

/**
 * @struct list_node_t
 * @brief A node in the doubly-linked list.
 */
typedef struct list_node_t {
    void* data;                 // Pointer to the data of the node.
    struct list_node_t* next;   // Pointer to the next node in the list.
    struct list_node_t* prev;   // Pointer to the previous node in the list.
} list_node_t;

/**
 * @struct list_t
 * @brief The doubly-linked list instance.
 */
typedef struct {
    list_node_t* head;          // Pointer to the head of the list.
    list_node_t* tail;          // Pointer to the tail of the list.
    size_t size;                // The number of elements in the list.
    gc_t* gc;                   // The garbage collector instance.
} list_t;

/**
 * @brief Creates a new list.
 * @param gc_instance The garbage collector instance to use for memory management.
 * @return A new list instance.
 */
list_t* listNew			(gc_t* gc_instance);

/**
 * @brief Frees a list.
 * Note: This only frees the list structure, not the data in the nodes.
 * @param list The list to free.
 */
void 	listFree		(list_t* list);

/**
 * @brief Adds an element to the back of the list.
 * @param list The list.
 * @param data The data to add.
 */
void 	listPushBack	(list_t* list, void* data);

/**
 * @brief Adds an element to the front of the list.
 * @param list The list.
 * @param data The data to add.
 */
void 	listPushFront	(list_t* list, void* data);

/**
 * @brief Removes and returns the element at the back of the list.
 * @param list The list.
 * @return The data of the removed element, or NULL if the list is empty.
 */
void* 	listPopBack		(list_t* list);

/**
 * @brief Removes and returns the element at the front of the list.
 * @param list The list.
 * @return The data of the removed element, or NULL if the list is empty.
 */
void* 	listPopFront	(list_t* list);

/**
 * @brief Gets the number of elements in the list.
 * @param list The list.
 * @return The number of elements.
 */
size_t 	listGetSize		(list_t* list);

/**
 * @brief Checks if the list is empty.
 * @param list The list.
 * @return True if the list is empty, false otherwise.
 */
bool 	listIsEmpty		(list_t* list);

#endif // LIST_H