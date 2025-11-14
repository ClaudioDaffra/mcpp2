#include "cxx.h"

/**
 * @file stack.c
 * @brief Implementation of the stack data structure.
 * This is a thin wrapper around the vector implementation.
 */

/**
 * @brief Creates a new stack.
 * 
 * @param gc_instance The garbage collector instance.
 * @return A new stack instance.
 */
stack_t* stackNew(gc_t* gc_instance) {
    return vectorNew(gc_instance);
}

/**
 * @brief Frees a stack.
 * 
 * @param s The stack to free.
 */
void stackFree(stack_t* s) {
    vectorFree(s);
}

/**
 * @brief Pushes an item onto the stack.
 * 
 * @param s The stack.
 * @param item The item to push.
 */
void stackPush(stack_t* s, void* item) {
    vectorPushBack(s, item);
}

/**
 * @brief Pops an item from the stack.
 * 
 * @param s The stack.
 * @return The popped item.
 */
void* stackPop(stack_t* s) {
    return vectorPopBack(s);
}

/**
 * @brief Peeks at the top item of the stack without removing it.
 * 
 * @param s The stack.
 * @return The top item.
 */
void* stackPeek(stack_t* s) {
    if (!s || vectorIsEmpty(s)) return NULL;
    return vectorGet(s, vectorGetSize(s) - 1);
}

/**
 * @brief Gets the number of items in the stack.
 * 
 * @param s The stack.
 * @return The number of items.
 */
size_t stackGetSize(stack_t* s) {
    return vectorGetSize(s);
}

/**
 * @brief Checks if the stack is empty.
 * 
 * @param s The stack.
 * @return True if the stack is empty, false otherwise.
 */
bool stackIsEmpty(stack_t* s) {
    return vectorIsEmpty(s);
}