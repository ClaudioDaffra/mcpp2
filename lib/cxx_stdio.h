#ifndef cdSTDIO
#define cdSTDIO

#include <stdio.h>

/**
 * @file stdio.h
 * @brief Provides utility functions for standard I/O, including platform-specific setup for UTF-8.
 */

// Forward declaration of the garbage collector instance.
struct gc_t;

/**
 * @brief Sets the console to use UTF-8 encoding.
 * On Windows, this sets the console code page and font.
 * On POSIX systems, it sets the locale.
 */
void stdioSetUTF8(void);

/**
 * @brief Opens a file with wide character support and tracks it with the garbage collector.
 * @param map The garbage collector instance.
 * @param fileName The name of the file to open.
 * @param flag The file open mode.
 * @param ccs The character encoding scheme (e.g., "ccs=UTF-8").
 * @return A pointer to the opened file, or NULL on error.
 */
FILE* gcLocalFileOpenW(struct gc_t *map , char* fileName , const char* flag , const char* ccs );

/**
 * @def gcFileOpenW(FN,FG,CCS)
 * @brief A macro that opens a file with wide character support using the global garbage collector.
 */
#define gcFileOpenW(FN,FG,CCS) gcLocalFileOpenW(gc,FN,FG,CCS)

#endif