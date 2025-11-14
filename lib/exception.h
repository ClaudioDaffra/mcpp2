#ifndef EXCEPTION_H
#define EXCEPTION_H

#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>

/**
 * @file exception.h
 * @brief A simple, portable exception handling framework for C using setjmp/longjmp.
 */

/**
 * @enum exception_type_t
 * @brief Defines the types of exceptions that can be thrown.
 */
typedef enum {
    NO_EXCEPTION = 0,                // No exception occurred.
    DIVIDE_BY_ZERO_EXCEPTION,        // A division by zero occurred.
    INVALID_ARGUMENT_EXCEPTION,      // An invalid argument was passed to a function.
    NULL_POINTER_EXCEPTION,          // A null pointer was dereferenced.
    INDEX_OUT_OF_BOUNDS_EXCEPTION    // An array was accessed with an out-of-bounds index.
} exception_type_t;

/**
 * @struct except_frame_t
 * @brief Represents a single frame in the exception stack.
 * Each TRY block pushes a frame onto the stack.
 */
typedef struct except_frame_t {
    struct except_frame_t *prev; // Pointer to the previous exception frame.
    jmp_buf env;                 // The environment for setjmp/longjmp.
    const char *file;            // The file where the exception was raised.
    int line;                    // The line number where the exception was raised.
    exception_type_t code;       // The type of the exception.
} except_frame_t;

// The global, thread-local exception stack.
#ifdef _MSC_VER
extern __declspec(thread) except_frame_t *except_stack;
#else
extern __thread except_frame_t *except_stack;
#endif

/**
 * @brief Raises an exception.
 * This function is not meant to be called directly. Use the THROW macro instead.
 * @param code The type of the exception to raise.
 * @param file The file where the exception was raised.
 * @param line The line number where the exception was raised.
 */
void except_raise(exception_type_t code, const char *file, int line);

// Internal flags used by the exception handling macros.
enum { EXCEPT_ENTERED = 0, EXCEPT_RAISED, EXCEPT_HANDLED, EXCEPT_FINALIZED };

/**
 * @def THROW(code)
 * @brief Throws an exception of the given type.
 */
#define THROW(code) except_raise((code), __FILE__, __LINE__)

/**
 * @def RETHROW
 * @brief Rethrows the current exception.
 */
#define RETHROW except_raise(except_frame.code, except_frame.file, except_frame.line)

/**
 * @def RETURN
 * @brief A special return statement to be used within a TRY block.
 */
#define RETURN switch (except_stack = except_frame.prev, 0) default: return

/**
 * @def TRY
 * @brief Starts a block of code that may throw an exception.
 */
#define TRY do { \
    volatile int except_flag; \
    except_frame_t except_frame; \
    except_frame.prev = except_stack; \
    except_stack = &except_frame; \
    except_flag = setjmp(except_frame.env); \
    if (except_flag == EXCEPT_ENTERED) { \

/**
 * @def EXCEPT(e)
 * @brief Catches an exception of a specific type.
 */
#define EXCEPT(e) \
    if (except_flag == EXCEPT_ENTERED) except_stack = except_frame.prev; \
    } else if (except_frame.code == (e)) { \
        except_flag = EXCEPT_HANDLED; \

/**
 * @def ELSE
 * @brief Catches any exception not caught by a preceding EXCEPT block.
 */
#define ELSE \
    if (except_flag == EXCEPT_ENTERED) except_stack = except_frame.prev; \
    } else { \
        except_flag = EXCEPT_HANDLED; \

/**
 * @def FINALLY
 * @brief Defines a block of code that is always executed, whether an exception was thrown or not.
 */
#define FINALLY \
    if (except_flag == EXCEPT_ENTERED) except_stack = except_frame.prev; \
    } { \
        if (except_flag == EXCEPT_ENTERED) \
            except_flag = EXCEPT_FINALIZED; \

/**
 * @def END_TRY
 * @brief Ends a TRY block.
 */
#define END_TRY \
    if (except_flag == EXCEPT_ENTERED) except_stack = except_frame.prev; \
    } if (except_flag == EXCEPT_RAISED) RETHROW; \
} while (0)

#endif // EXCEPTION_H