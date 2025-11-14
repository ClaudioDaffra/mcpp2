#ifndef STACK_H
#define STACK_H

#include "vector.h"

/**
 * @file stack.h
 * @brief A simple stack implementation based on the vector data structure.
 */

/**
 * @typedef stack_t
 * @brief The stack is implemented as a wrapper around the vector.
 */
typedef vector_t stack_t;

/**
 * @brief Creates a new stack.
 * @param gc_instance The garbage collector instance to use for memory management.
 * @return A new stack instance.
 */
stack_t* stackNew(gc_t* gc_instance);

/**
 * @brief Frees a stack.
 * @param s The stack to free.
 */
void stackFree(stack_t* s);

/**
 * @brief Pushes an item onto the stack.
 * @param s The stack.
 * @param item The item to push.
 */
void stackPush(stack_t* s, void* item);

/**
 * @brief Pops an item from the stack.
 * @param s The stack.
 * @return The popped item, or NULL if the stack is empty.
 */
void* stackPop(stack_t* s);

/**
 * @brief Peeks at the top item of the stack without removing it.
 * @param s The stack.
 * @return The top item, or NULL if the stack is empty.
 */
void* stackPeek(stack_t* s);

/**
 * @brief Gets the number of items in the stack.
 * @param s The stack.
 * @return The number of items.
 */
size_t stackGetSize(stack_t* s);

/**
 * @brief Checks if the stack is empty.
 * @param s The stack.
 * @return True if the stack is empty, false otherwise.
 */
bool stackIsEmpty(stack_t* s);

#endif // STACK_H