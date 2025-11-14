#include "cxx.h"

/**
 * @file list.c
 * @brief Implementation of the doubly-linked list.
 */

/**
 * @brief Creates a new list.
 * 
 * @param gc_instance The garbage collector instance to use for memory management.
 * @return A new list instance.
 */
list_t* listNew(gc_t* gc_instance) {
    gc_t* used_gc = gc_instance ? gc_instance : gc;
    list_t* list = (list_t*)gcLocalMalloc(used_gc, sizeof(list_t));
    if (!list) return NULL;
    list->gc = used_gc;
    list->head = NULL;
    list->tail = NULL;
    list->size = 0;
    return list;
}

/**
 * @brief Frees a list.
 * 
 * @param list The list to free.
 */
void listFree(list_t* list) {
    if (!list) return;
    // The nodes themselves are freed by the garbage collector.
    // This function only frees the list container.
    gcLocalFree(list->gc, list);
}

/**
 * @brief Adds an element to the back of the list.
 * 
 * @param list The list.
 * @param data The data to add.
 */
void listPushBack(list_t* list, void* data) {
    if (!list) return;
    list_node_t* node = (list_node_t*)gcLocalMalloc(list->gc, sizeof(list_node_t));
    if (!node) return;
    node->data = data;
    node->next = NULL;
    node->prev = list->tail;
    if (list->tail) list->tail->next = node;
    list->tail = node;
    if (!list->head) list->head = node;
    list->size++;
}

/**
 * @brief Adds an element to the front of the list.
 * 
 * @param list The list.
 * @param data The data to add.
 */
void listPushFront(list_t* list, void* data) {
    if (!list) return;
    list_node_t* node = (list_node_t*)gcLocalMalloc(list->gc, sizeof(list_node_t));
    if (!node) return;
    node->data = data;
    node->prev = NULL;
    node->next = list->head;
    if (list->head) list->head->prev = node;
    list->head = node;
    if (!list->tail) list->tail = node;
    list->size++;
}

/**
 * @brief Removes and returns the element at the back of the list.
 * 
 * @param list The list.
 * @return The data of the removed element, or NULL if the list is empty.
 */
void* listPopBack(list_t* list) {
    if (!list || !list->tail) return NULL;
    list_node_t* tail_node = list->tail;
    void* data = tail_node->data;
    list->tail = tail_node->prev;
    if (list->tail) list->tail->next = NULL;
    else list->head = NULL;
    gcLocalFree(list->gc, tail_node);
    list->size--;
    return data;
}

/**
 * @brief Removes and returns the element at the front of the list.
 * 
 * @param list The list.
 * @return The data of the removed element, or NULL if the list is empty.
 */
void* listPopFront(list_t* list) {
    if (!list || !list->head) return NULL;
    list_node_t* head_node = list->head;
    void* data = head_node->data;
    list->head = head_node->next;
    if (list->head) list->head->prev = NULL;
    else list->tail = NULL;
    gcLocalFree(list->gc, head_node);
    list->size--;
    return data;
}

/**
 * @brief Gets the number of elements in the list.
 * 
 * @param list The list.
 * @return The number of elements.
 */
size_t listGetSize(list_t* list) {
    return list ? list->size : 0;
}

/**
 * @brief Checks if the list is empty.
 * 
 * @param list The list.
 * @return True if the list is empty, false otherwise.
 */
bool listIsEmpty(list_t* list) {
    return list ? list->size == 0 : true;
}