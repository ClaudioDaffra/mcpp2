#include <stdio.h>
#include <string.h>

#ifndef CXX_H
#define CXX_H

#define _XOPEN_SOURCE_EXTENDED 1

// --- Platform Detection ---

#if defined(_WIN32) || defined(_WIN64)
    #define CXX_WINDOWS
    #if defined(_WIN64)
        #define CXX_WINDOWS64
    #else
        #define CXX_WINDOWS32
    #endif
#elif defined(__linux__)
    #define CXX_LINUX
#elif defined(__APPLE__)
    #define CXX_APPLE
#endif

// --- System Header Inclusion ---

#ifdef CXX_WINDOWS
    #define WIN32_LEAN_AND_MEAN
    #include <windows.h>
    #include <io.h>
    #include <fcntl.h>
    #include <stdlib.h> // for atexit
#endif
/*
#if defined(_WIN32) || defined(_WIN64)
	// OS Name
    #if defined(_WIN64)
        #define OS_NAME   "Windows 64-bit"
    #else
        #define OS_NAME   "Windows 32-bit"
    #endif
	// File Separator
    #define FILE_SEP "\\"
	// Compiler
    #if defined(_MSC_VER)
        #define COMPILER "MSVC"
        #define COMPILER_VER _MSC_VER
    #elif defined(__MINGW32__)
        #define COMPILER "MinGW 32-bit"
    #elif defined(__MINGW64__)
        #define COMPILER "MinGW 64-bit"
    #else
        #define COMPILER "Unknown Windows compiler"
    #endif
#else
	// OS Name
    #define OS_NAME   "POSIX"
	// File Separator
    #define FILE_SEP "/"
	// Compiler
    #if defined(__clang__)
        #define COMPILER "Clang/LLVM"
    #elif defined(__GNUC__)
        #define COMPILER "GCC"
        #define COMPILER_VER __GNUC__
    #else
        #define COMPILER "Unknown POSIX compiler"
    #endif
#endif
*/

#if defined(_WIN32) || defined(_WIN64)
    #define FILE_SEP "\\"
#else
    #define FILE_SEP "/"
#endif

#define gcMaxStringBuffer 4096

// ***********
// Common Header
// ***********

// These are now included at the very top
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <wchar.h>
#include <locale.h>
#include <assert.h>
#include <errno.h>
#include <setjmp.h>
#include <inttypes.h>
#include <stdarg.h>
#include <uchar.h>
 
// ***********
// CTOR/DTOR GLOBAL
// ***********

/**
 * @brief Defines a portable way to declare global constructors and destructors.
 * This is used to run code before main() and after main() exits.
 */
#ifdef __cplusplus
    #define CXX_INITIALIZER(f) \
        static void f(void); \
        struct f##_t_ { f##_t_(void) { f(); } }; static f##_t_ f##_; \
        static void f(void)
#elif defined(_MSC_VER)
    #pragma section(".CRT$XCU", read)
    #define CXX_INITIALIZER2_(f, p) \
        static void f(void); \
        __declspec(allocate(".CRT$XCU")) void (*f##_)(void) = f; \
        __pragma(comment(linker, "/include:" p #f "_")) \
        static void f(void)
    #ifdef _WIN64
        #define CXX_INITIALIZER(f) CXX_INITIALIZER2_(f, "")
    #else
        #define CXX_INITIALIZER(f) CXX_INITIALIZER2_(f, "_")
    #endif
    #define CXX_DESTRUCTOR(f) \
        static void f(void)
    // MSVC specific destructor registration
    #define CXX_DESTRUCTOR_REGISTER(f) \
        atexit(f)
#else // GCC/Clang
    #define CXX_INITIALIZER(f) \
        static void f(void) __attribute__((constructor)); \
        static void f(void)
    #define CXX_DESTRUCTOR(f) \
        static void f(void) __attribute__((destructor)); \
        static void f(void)
#endif

// ***********
// INCLUDE CXX LIB
// ***********

#include "cxx_stdio.h"
#include "gc.h"
#include "hashMap.h"
#include "exception.h"
#include "cxx_string.h"
#include "list.h"
#include "stack.h"
#include "vector.h"

/**
 * @brief Defines portable print macros.
 * On Windows, it uses wprintf for wide character support.
 * On other platforms, it falls back to printf.
 */
/*
#ifdef CXX_WINDOWS
    #define print  wprintf
    #define wprint wprintf
    #define cxx(s) L##s
#else
    #define print printf
    #define wprint(...) printf(__VA_ARGS__) // Fallback for Linux
    #define cxx(s) s
#endif
*/
/**
 * @brief Utility macros for memory management with the global garbage collector.
 */
#define new(type) (type*)gcMalloc(sizeof(type))
#define delete(ptr) \
    do { \
        if (ptr != NULL) { \
            gcFree(ptr); \
            ptr = NULL; \
        } \
    } while (0)

// ***********
// PROTOTYPE
// ***********

/**
 * @brief Converts a double from IEEE 754 format to Microsoft Binary Format (MBF).
 * @param src8 The source double.
 * @param dest8 The destination double.
 * @return 0 on success, 1 on overflow.
 */
int 	convert_dieeetomsbin	( const double src8, double *dest8) ;

/**
 * @brief Converts a double to a 5-byte MBF string representation.
 * @param fs The source double.
 * @return A string representation of the 5-byte MBF.
 */
char* 	convertDoubleToMBF		( double fs  ) ;

/**
 * @brief Converts a double to a 5-byte MBF and stores it in an unsigned char array.
 * @param fs The source double.
 * @param f40c The destination unsigned char array.
 */
void 	convertDoubleToMBF_5	( double fs  , unsigned char* f40c ) ;

/**
 * @brief Converts a float from IEEE 754 format to Microsoft Binary Format (MBF).
 * @param src4 The source float.
 * @param dest4 The destination float.
 * @return 0 on success, 1 on overflow.
 */
int 	convert_fieeetomsbin	( const float src4, float *dest4 ) ;

/**
 * @brief Converts a float to a 5-byte MBF string representation.
 * @param fs The source float.
 * @return A string representation of the 5-byte MBF.
 */
char* 	convertFloatToMBF		( float fs )
;

/**
 * @brief Reads the entire content of a file into a buffer.
 * @param filename The name of the file to read.
 * @return A buffer with the file content, or NULL on error.
 */
char* cxx_read_file_to_buffer(const char* filename);

/**
 * @brief Preprocesses a buffer by handling line splicing and normalizing line endings.
 * @param original_buffer The buffer to preprocess.
 * @return A new, preprocessed buffer.
 */
char* cxx_preprocess_buffer(const char* original_buffer);

/**
 * @brief Duplicates a portion of a string and registers it with the garbage collector.
 * @param s The source string.
 * @param n The maximum number of characters to copy.
 * @return A new, null-terminated string managed by the GC.
 */
char* gcStrndup(const char* s, size_t n);

/**
 * @brief Converts a hexadecimal character to its integer value.
 * @param c The character to convert ('0'-'9', 'a'-'f', 'A'-'F').
 * @return The integer value (0-15), or 0 for an invalid character.
 */
int cxx_from_hex(char c);


#endif // CXX_H
