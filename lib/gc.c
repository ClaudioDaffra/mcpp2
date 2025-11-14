#include "cxx.h"
#include <string.h> // Required for strdup

#ifdef _MSC_VER
#include <wchar.h>
#endif

// Explicit declarations to resolve persistent implicit declaration warnings
extern char *strdup(const char *s);

/**
 * @file gc.c
 * @brief Implementation of the garbage collector.
 */

#define GC_INITIAL_SIZE 16
#define GC_LOAD_FACTOR 0.75

// Global GC instance
gc_t* gc = NULL;

#ifdef CXX_WINDOWS
/**
 * @brief Wrapper for the global GC destructor on Windows.
 */
static void gcGlobalDestructorWrapper(void) {
    gcFreeInstance(gc);
}
#endif

/**
 * @brief Global constructor for the GC.
 * Initializes the global GC instance.
 */
CXX_INITIALIZER(gcGlobalConstructor) {
    gc = gcNew();
#ifdef CXX_WINDOWS
    // On Windows, we need to manually register the destructor.
    atexit(gcGlobalDestructorWrapper);
#endif
}

#ifndef CXX_WINDOWS
/**
 * @brief Global destructor for the GC.
 * Frees the global GC instance.
 */
CXX_DESTRUCTOR(gcGlobalDestructor) {
    gcFreeInstance(gc);
}
#endif

/**
 * @brief Hashes a pointer to an index in the GC's hash table.
 * 
 * @param ptr The pointer to hash.
 * @param table_size The size of the hash table.
 * @return The hash index.
 */
static size_t gcHashPtr(void* ptr, size_t table_size) 
{
    uintptr_t val = (uintptr_t)ptr;
    size_t hash = (sizeof(size_t) == 8) ? 14695981039346656037UL : 2166136261U;
    const char* p = (const char*)&val;
    for (size_t i = 0; i < sizeof(uintptr_t); ++i) {
        hash ^= (size_t)p[i];
        hash *= (sizeof(size_t) == 8) ? 1099511628211UL : 16777619U;
    }
    return hash % table_size;
}

/**
 * @brief Resizes the GC's hash table when the load factor is exceeded.
 * 
 * @param gc_instance The GC instance.
 */
static void gcResize(gc_t* gc_instance) 
{
    size_t old_size = gc_instance->size;
    gc_node_t** old_table = gc_instance->table;
    size_t new_size = old_size * 2;
    gc_node_t** new_table = (gc_node_t**)calloc(new_size, sizeof(gc_node_t*));
    if (!new_table) {
        fprintf(stderr, "GC Error: Failed to resize hash table.\n");
        return;
    }

    // Rehash all nodes into the new table.
    for (size_t i = 0; i < old_size; ++i) {
        gc_node_t* node = old_table[i];
        while (node) {
            gc_node_t* next = node->next;
            size_t new_index = gcHashPtr(node->ptr, new_size);
            node->next = new_table[new_index];
            new_table[new_index] = node;
            node = next;
        }
    }
    free(old_table);
    gc_instance->table = new_table;
    gc_instance->size = new_size;
}

/**
 * @brief Finds a node in the GC's hash table.
 * 
 * @param gc_instance The GC instance.
 * @param ptr The pointer to find.
 * @param prev_link A pointer to the link to the node, for easy removal.
 * @return The node if found, NULL otherwise.
 */
static gc_node_t* gcFindNode(gc_t* gc_instance, void* ptr, gc_node_t*** prev_link) 
{
    size_t index = gcHashPtr(ptr, gc_instance->size);
    if (prev_link) *prev_link = &gc_instance->table[index];
    gc_node_t* node = gc_instance->table[index];
    while (node) {
        if (node->ptr == ptr) return node;
        if (prev_link) *prev_link = &node->next;
        node = node->next;
    }
    return NULL;
}

/**
 * @brief Creates a new garbage collector instance.
 * 
 * @return A new GC instance.
 */
gc_t* gcNew(void) 
{
    gc_t* gc_instance = (gc_t*)malloc(sizeof(gc_t));
    if (!gc_instance) return NULL;
    gc_instance->size = GC_INITIAL_SIZE;
    gc_instance->count = 0;
    gc_instance->total_memory = 0;
    gc_instance->table = (gc_node_t**)calloc(gc_instance->size, sizeof(gc_node_t*));
    if (!gc_instance->table) {
        free(gc_instance);
        return NULL;
    }
    return gc_instance;
}

/**
 * @brief Frees a garbage collector instance and all tracked memory.
 * 
 * @param gc_instance The GC instance to free.
 */
void gcFreeInstance(gc_t* gc_instance) 
{
    if (!gc_instance) return;
    // Iterate through the hash table and free all nodes and their associated memory.
    for (size_t i = 0; i < gc_instance->size; ++i) {
        gc_node_t* node = gc_instance->table[i];
        while (node) {
            gc_node_t* next = node->next;
            if (node->destructor) {
                node->destructor(node->ptr);
            }
            free(node);
            node = next;
        }
    }
    free(gc_instance->table);
    free(gc_instance);
    
    fwprintf (stdout,L"\n");

}

/**
 * @brief Tracks a memory allocation with the given GC instance.
 * 
 * @param gc_instance The GC instance.
 * @param ptr The pointer to the memory to track.
 * @param destructor A custom destructor for the memory.
 */
void gcLocalTrack(gc_t* gc_instance, void* ptr, gc_destructor_t destructor) 
{
    if (!gc_instance || !ptr) return;
    if (gcFindNode(gc_instance, ptr, NULL)) return; // Already tracked
    // Resize the hash table if the load factor is exceeded.
    if ((gc_instance->count + 1) * 4 > gc_instance->size * 3) {
        gcResize(gc_instance);
    }
    size_t index = gcHashPtr(ptr, gc_instance->size);
    gc_node_t* new_node = (gc_node_t*)malloc(sizeof(gc_node_t));
    if (!new_node) return;
    new_node->ptr = ptr;
    new_node->size = 0;
    new_node->destructor = destructor;
    new_node->next = gc_instance->table[index];
    gc_instance->table[index] = new_node;
    gc_instance->count++;
}

/**
 * @brief Untracks a memory allocation from the given GC instance.
 * 
 * @param gc_instance The GC instance.
 * @param ptr The pointer to the memory to untrack.
 */
void gcLocalUntrack(gc_t* gc_instance, void* ptr) 
{
    if (!gc_instance || !ptr) return;
    gc_node_t** prev_link;
    gc_node_t* node = gcFindNode(gc_instance, ptr, &prev_link);
    if (node) {
        *prev_link = node->next;
        free(node);
        gc_instance->count--;
    }
}

/**
 * @brief Allocates memory and tracks it with the given GC instance.
 * 
 * @param gc_instance The GC instance.
 * @param size The size of the memory to allocate.
 * @return A pointer to the allocated memory.
 */
void* gcLocalMalloc(gc_t* gc_instance, size_t size) 
{
    gc_t* used_gc = gc_instance ? gc_instance : gc;
    if (!used_gc || size == 0) return NULL;
    void* ptr = malloc(size);
    if (!ptr) return NULL;
    gcLocalTrack(used_gc, ptr, gcDestructorFree);
    gc_node_t* node = gcFindNode(used_gc, ptr, NULL);
    if (node) {
        node->size = size;
        used_gc->total_memory += size;
    }
    return ptr;
}

/**
 * @brief Reallocates memory and tracks it with the given GC instance.
 * 
 * @param gc_instance The GC instance.
 * @param ptr The pointer to the memory to reallocate.
 * @param new_size The new size of the memory.
 * @return A pointer to the reallocated memory.
 */
void* gcLocalRealloc(gc_t* gc_instance, void* ptr, size_t new_size) 
{
    gc_t* used_gc = gc_instance ? gc_instance : gc;
    if (!used_gc) return NULL;
    if (!ptr) return gcLocalMalloc(used_gc, new_size);
    if (new_size == 0) {
        gcLocalFree(used_gc, ptr);
        return NULL;
    }
    gc_node_t* node = gcFindNode(used_gc, ptr, NULL);
    if (!node) return realloc(ptr, new_size); // Not tracked, fallback to realloc
    size_t old_size = node->size;
    gc_destructor_t destructor = node->destructor;
    gcLocalUntrack(used_gc, ptr);
    void* new_ptr = realloc(ptr, new_size);
    if (!new_ptr) {
        gcLocalTrack(used_gc, ptr, destructor); // Restore old tracking
        return NULL;
    }
    gcLocalTrack(used_gc, new_ptr, destructor);
    node = gcFindNode(used_gc, new_ptr, NULL);
    if (node) {
        node->size = new_size;
        used_gc->total_memory = used_gc->total_memory - old_size + new_size;
    }
    return new_ptr;
}

/**
 * @brief Frees memory and untracks it from the given GC instance.
 * 
 * @param gc_instance The GC instance.
 * @param ptr The pointer to the memory to free.
 */
void gcLocalFree(gc_t* gc_instance, void* ptr) 
{
    gc_t* used_gc = gc_instance ? gc_instance : gc;
    if (!used_gc || !ptr) return;
    gc_node_t** prev_link;
    gc_node_t* node = gcFindNode(used_gc, ptr, &prev_link);
    if (node) {
        if (node->destructor) node->destructor(node->ptr);
        *prev_link = node->next;
        used_gc->total_memory -= node->size;
        free(node);
        used_gc->count--;
    }
}

/**
 * @brief Gets the total memory allocated by the given GC instance.
 * 
 * @param gc_instance The GC instance.
 * @return The total memory allocated in bytes.
 */
size_t gcGetTotalMemory(gc_t* gc_instance) 
{
    gc_t* used_gc = gc_instance ? gc_instance : gc;
    return used_gc ? used_gc->total_memory : 0;
}

/**
 * @brief A standard destructor that calls free().
 * 
 * @param ptr The pointer to the memory to free.
 */
void gcDestructorFree(void* ptr) 
{
    if (ptr) free(ptr);
}

/**
 * @brief A standard destructor that calls fclose().
 * 
 * @param ptr The pointer to the FILE to close.
 */
void gcDestructorFclose(void* ptr) 
{
    if (ptr) fclose((FILE*)ptr);
}

/**
 * @brief A standard destructor that calls free().
 * 
 * @param ptr The pointer to the memory to free.
 */
void gcFreeDtor(void* ptr)
{
    if (ptr) free(ptr);
}

/**
 * @brief Tracks a memory allocation with the given GC instance.
 * This is an alias for gcLocalTrack.
 * 
 * @param gc_instance The GC instance.
 * @param key The pointer to the memory to track.
 * @param destructor A custom destructor for the memory.
 * @param flags Flags for the tracking (currently ignored).
 */
void gcMapPut(gc_t* gc_instance, void* key, gc_destructor_t destructor, int flags)
{
    // For now, we'll treat gcMapPut as gcLocalTrack.
    // The 'flags' parameter is ignored as its specific use is not yet defined.
    (void)flags;
    gcLocalTrack(gc_instance, key, destructor);
}

/**
 * @brief Duplicates a string and tracks it with the GC.
 * 
 * @param gc The GC instance.
 * @param str The string to duplicate.
 * @return A pointer to the duplicated string.
 */
char* gcLocalStrDup( gc_t* a_gc, const char* str)
{
    char* strnew = strdup(str);

    gcMapPut(  a_gc, (void*)strnew , gcFreeDtor, GC_FAST );
    
    return strnew ;
}

/**
 * @brief Duplicates a wide string and tracks it with the GC.
 * 
 * @param gc The GC instance.
 * @param str The wide string to duplicate.
 * @return A pointer to the duplicated wide string.
 */
wchar_t* gcLocalWcsDup( gc_t* a_gc, const wchar_t* str)
{
    wchar_t* strnew=wcsdup(str);

    gcMapPut(   a_gc, (void*)strnew , gcFreeDtor, GC_FAST );
    
    return strnew ;
}

/**
 * @brief Opens a file and tracks it with the GC.
 * 
 * @param gc The GC instance.
 * @param fileName The name of the file to open.
 * @param flag The file open mode.
 * @return A pointer to the opened file.
 */
FILE* gcLocalFileOpen(gc_t *a_gc , const char* fileName , const char* flag)
{
    FILE* ptr= fopen ( fileName , flag ) ;
    
    gcMapPut( a_gc, (void*)ptr , gcDestructorFclose, GC_FAST );

    return ptr ;
}

/**
 * @brief A destructor for files opened with gcLocalFileOpen.
 * 
 * @param ptr The pointer to the FILE to close.
 */
void gcFCloseDtor( void * ptr )
{
    if (ptr != NULL) fclose((FILE*)ptr);
}