#include "cxx.h"

/**
 * @file exception.c
 * @brief Implementation of the exception handling framework.
 */

// The global, thread-local exception stack.
// Each thread has its own stack of exception frames.
#ifdef _MSC_VER
__declspec(thread) except_frame_t *except_stack = NULL;
#else
__thread except_frame_t *except_stack = NULL;
#endif

/**
 * @brief Raises an exception.
 * 
 * This function unwinds the exception stack to the most recent TRY block,
 * saves the exception information in the frame, and then performs a longjmp
 * to transfer control to the exception handler.
 * If no handler is found, it prints an error message and exits.
 * 
 * @param code The type of the exception to raise.
 * @param file The file where the exception was raised.
 * @param line The line number where the exception was raised.
 */
void except_raise(exception_type_t code, const char *file, int line) 
{
    except_frame_t *p = except_stack;

    // If the exception stack is empty, it means the exception was not handled.
    if (p == NULL) {
        fprintf(stderr, "Error: Unhandled exception with code %d", code);
        if (file) fprintf(stderr, " at %s:%d", file, line);
        fprintf(stderr, "\n");
        exit((int)(code ? code : 1));
    }

    // Store exception information in the current frame.
    p->code = code;
    p->file = file;
    p->line = line;

    // Unwind the stack.
    except_stack = p->prev;

    // Jump to the exception handler.
    longjmp(p->env, EXCEPT_RAISED);
}