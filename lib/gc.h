#ifndef GC_H
#define GC_H

#include <stddef.h>
#include <stdio.h>

/**
 * @file gc.h
 * @brief A simple mark-and-sweep garbage collector.
 * This GC tracks memory allocations and frees them automatically when they are no longer needed.
 */

// Type definitions with _t suffix
typedef struct gc_node_t gc_node_t;
typedef struct gc_t gc_t;

/**
 * @brief A callback function for a custom destructor.
 */
typedef void (*gc_destructor_t)(void* ptr);

/**
 * @struct gc_node_t
 * @brief A node in the garbage collector's hash table, representing a tracked memory allocation.
 */
struct gc_node_t {
    void* ptr;                  // Pointer to the allocated memory.
    size_t size;                // Size of the allocated memory.
    gc_destructor_t destructor; // Custom destructor for the allocated memory.
    gc_node_t* next;            // Pointer to the next node in the hash table bucket.
};

/**
 * @struct gc_t
 * @brief The garbage collector instance.
 */
struct gc_t {
    gc_node_t** table;          // Hash table of allocated memory nodes.
    size_t size;                // Size of the hash table.
    size_t count;               // Number of allocated memory nodes.
    size_t total_memory;        // Total memory allocated by the GC.
};

/**
 * @brief The global garbage collector instance.
 */
extern gc_t* gc;

// Functions with 'gc' namespace

/**
 * @brief Creates a new garbage collector instance.
 * @return A new GC instance.
 */
gc_t* 	gcNew				(void);

/**
 * @brief Frees a garbage collector instance and all tracked memory.
 * @param gc_instance The GC instance to free.
 */
void 	gcFreeInstance		(gc_t* gc_instance);

/**
 * @brief Allocates memory and tracks it with the given GC instance.
 * @param gc_instance The GC instance.
 * @param size The size of the memory to allocate.
 * @return A pointer to the allocated memory.
 */
void* 	gcLocalMalloc		(gc_t* gc_instance, size_t size);

/**
 * @brief Reallocates memory and tracks it with the given GC instance.
 * @param gc_instance The GC instance.
 * @param ptr The pointer to the memory to reallocate.
 * @param new_size The new size of the memory.
 * @return A pointer to the reallocated memory.
 */
void* 	gcLocalRealloc		(gc_t* gc_instance, void* ptr, size_t new_size);

/**
 * @brief Frees memory and untracks it from the given GC instance.
 * @param gc_instance The GC instance.
 * @param ptr The pointer to the memory to free.
 */
void 	gcLocalFree			(gc_t* gc_instance, void* ptr);

/**
 * @brief Tracks a memory allocation with the given GC instance.
 * @param gc_instance The GC instance.
 * @param ptr The pointer to the memory to track.
 * @param destructor A custom destructor for the memory.
 */
void 	gcLocalTrack		(gc_t* gc_instance, void* ptr, gc_destructor_t destructor);

/**
 * @brief Untracks a memory allocation from the given GC instance.
 * @param gc_instance The GC instance.
 * @param ptr The pointer to the memory to untrack.
 */
void 	gcLocalUntrack		(gc_t* gc_instance, void* ptr);

/**
 * @brief Gets the total memory allocated by the given GC instance.
 * @param gc_instance The GC instance.
 * @return The total memory allocated in bytes.
 */
size_t 	gcGetTotalMemory	(gc_t* gc_instance);

// Wrappers for the Global GC
#define gcMalloc(size) gcLocalMalloc(gc, size)
#define gcRealloc(ptr, new_size) gcLocalRealloc(gc, ptr, new_size)
#define gcFree(ptr) gcLocalFree(gc, ptr)
#define gcTrack(ptr, destructor) gcLocalTrack(gc, ptr, destructor)
#define gcUntrack(ptr) gcLocalUntrack(gc, ptr)

// Standard Destructors

/**
 * @brief A standard destructor that calls free().
 * @param ptr The pointer to the memory to free.
 */
void gcDestructorFree(void* ptr);

/**
 * @brief A standard destructor that calls fclose().
 * @param ptr The pointer to the FILE to close.
 */
void gcDestructorFclose(void* ptr);

/**
 * @brief A standard destructor that calls free().
 * @param ptr The pointer to the memory to free.
 */
void gcFreeDtor(void* ptr);

// String Duplication

/**
 * @brief Duplicates a string and tracks it with the given GC instance.
 * @param gc_instance The GC instance.
 * @param str The string to duplicate.
 * @return A pointer to the duplicated string.
 */
char* gcLocalStrDup(gc_t* gc_instance, const char* str);

/**
 * @brief Duplicates a wide string and tracks it with the given GC instance.
 * @param gc_instance The GC instance.
 * @param wstr The wide string to duplicate.
 * @return A pointer to the duplicated wide string.
 */
wchar_t* gcLocalWcsDup(gc_t* gc_instance, const wchar_t* wstr);

#define gcStrDup(STR)	gcLocalStrDup(gc,STR)
#define gcWcsDup(STR)	gcLocalWcsDup(gc,STR)

/**
 * @brief Tracks a memory allocation with the given GC instance.
 * This is an alias for gcLocalTrack.
 * @param gc_instance The GC instance.
 * @param key The pointer to the memory to track.
 * @param destructor A custom destructor for the memory.
 * @param flags Flags for the tracking (currently ignored).
 */
void gcMapPut(gc_t* gc_instance, void* key, gc_destructor_t destructor, int flags);

// GC Flags
#define GC_FAST 1 // Assuming GC_FAST is a flag for gcMapPut

// File Operations

/**
 * @brief Opens a file and tracks it with the given GC instance.
 * @param gc The GC instance.
 * @param fileName The name of the file to open.
 * @param flag The file open mode.
 * @return A pointer to the opened file.
 */
FILE* gcLocalFileOpen(gc_t *gc , const char* fileName , const char* flag) ;

/**
 * @brief A destructor for files opened with gcLocalFileOpen.
 * @param ptr The pointer to the FILE to close.
 */
void gcFCloseDtor( void * ptr ) ;

#define gcLocalFileOpen(a_GC,FILENAME,FILEATTR)     gcLocalFileOpen(a_GC,FILENAME,FILEATTR)
#define gcFileOpen(FILENAME,FILEATTR)             gcLocalFileOpen(gc,FILENAME,FILEATTR)

#define gcFileLocalClose(GC,PTR)                  gcLocalFree(GC,(void*)PTR)

#define gcFileClose(PTR)                          gcLocalFree(gc,(void*)PTR)

#endif // GC_H
