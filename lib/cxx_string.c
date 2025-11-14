#include <stdlib.h>
#include <stdio.h>
#include <assert.h>
#include <locale.h>
#include <stdarg.h>
#include <uchar.h>
#include <limits.h>
#include "cxx_string.h"
#include "cxx.h"
#include <string.h>

#ifdef _MSC_VER
#include <wchar.h>
#endif

// Explicit declarations to resolve persistent implicit declaration warnings
extern void *memmove(void *dest, const void *src, size_t n);
extern void *memcpy(void *dest, const void *src, size_t n);
extern void *memset(void *s, int c, size_t n);
extern size_t strlen(const char *s);
extern int strcmp(const char *s1, const char *s2);
extern int strncmp(const char *s1, const char *s2, size_t n);
extern char *strstr(const char *haystack, const char *needle);
#ifdef _MSC_VER
#include <windows.h>
#endif
#define gcCalloc(count, size) memset(gcMalloc(count * size), 0, count * size)
/**
 * @file string.c
 * @brief Implementation of the dynamic string library.
 */
#define STRING_INITIAL_CAPACITY 8
/**
 * @brief Reallocates the string to a new capacity.
 * @param str The string to reallocate.
 * @param new_capacity The new capacity.
 */
static void stringReallocate(string_t* str, size_t new_capacity) {
    if (!str || new_capacity <= str->capacity) return;
    char* new_data = (char*)gcLocalRealloc(str->gc, str->data, new_capacity * sizeof(char));
    if (!new_data) return;
    str->data = new_data;
    str->capacity = new_capacity;
}
/**
 * @brief Creates a new string.
 * @param gc_instance The garbage collector instance.
 * @return A new string instance.
 */
string_t* stringNew(gc_t* gc_instance)
{
    gc_t* used_gc = gc_instance ? gc_instance : gc;
    string_t* str = (string_t*)gcLocalMalloc(used_gc, sizeof(string_t));
    if (!str) return NULL;
    str->gc = used_gc;
    str->capacity = STRING_INITIAL_CAPACITY;
    str->size = 0;
    str->data = (char*)gcLocalMalloc(used_gc, str->capacity * sizeof(char));
    if (!str->data) {
        gcLocalFree(used_gc, str);
        return NULL;
    }
    str->data[0] = '\0';
    return str;
}
/**
 * @brief Frees a string.
 * @param str The string to free.
 */
void stringFree(string_t* str) {
    if (!str) return;
    gcLocalFree(str->gc, str->data);
    gcLocalFree(str->gc, str);
}
// --- Element Access ---
/**
 * @brief Gets the character at a specific index.
 * @param str The string.
 * @param index The index.
 * @return The character at the given index.
 */
char stringGet(string_t* str, size_t index) {
    assert(str && index < str->size);
    return str->data[index];
}
/**
 * @brief Sets the character at a specific index.
 * @param str The string.
 * @param index The index.
 * @param item The new character.
 */
void stringSet(string_t* str, size_t index, char item) {
    assert(str && index < str->size);
    str->data[index] = item;
}
/**
 * @brief Gets the first character of the string.
 * @param str The string.
 * @return The first character.
 */
char stringFront(string_t* str) {
    assert(str && str->size > 0);
    return str->data[0];
}
/**
 * @brief Gets the last character of the string.
 * @param str The string.
 * @return The last character.
 */
char stringBack(string_t* str) {
    assert(str && str->size > 0);
    return str->data[str->size - 1];
}
/**
 * @brief Returns a pointer to the beginning of the string's data.
 * @param str The string.
 * @return A pointer to the first character.
 */
char* stringBegin(string_t* str) {
    return str ? str->data : NULL;
}
/**
 * @brief Returns a pointer to the end of the string's data.
 * @param str The string.
 * @return A pointer to the character following the last character.
 */
char* stringEnd(string_t* str) {
    return str ? str->data + str->size : NULL;
}
// --- Capacity ---
/**
 * @brief Checks if the string is empty.
 * @param str The string.
 * @return True if the string is empty, false otherwise.
 */
bool stringIsEmpty(string_t* str) {
    return str ? str->size == 0 : true;
}
/**
 * @brief Reduces the capacity of the string to fit its size.
 * @param str The string.
 */
void stringShrinkToFit(string_t* str) {
    if (!str || str->size + 1 == str->capacity) return;
    stringReallocate(str, str->size + 1);
}
/**
 * @brief Reserves storage for the string.
 * @param str The string.
 * @param n The minimum capacity to reserve.
 */
void stringReserve(string_t* str, size_t n) {
    if (!str || n <= str->capacity) return;
    stringReallocate(str, n);
}
/**
 * @brief Appends a character to the end of the string.
 * @param str The string.
 * @param item The character to append.
 */
void stringPushBack(string_t* str, char item) {
    if (!str) return;
    if (str->size + 1 >= str->capacity) {
        stringReallocate(str, str->capacity * 2);
    }
    str->data[str->size] = item;
    str->size++;
    str->data[str->size] = '\0';
}
/**
 * @brief Removes the last character from the string.
 * @param str The string.
 * @return The removed character.
 */
char stringPopBack(string_t* str) {
    if (!str || str->size == 0) return '\0';
    char item = str->data[--str->size];
    str->data[str->size] = '\0';
    // Shrink the string if it's too small.
    if (str->size > 0 && str->size <= str->capacity / 4) {
        stringReallocate(str, str->capacity / 2);
    }
    return item;
}
/**
 * @brief Clears the string, making it empty.
 * This function resets the string's size to 0 and places a null terminator
 * at the beginning of the data buffer. It does not deallocate any memory;
 * the capacity remains unchanged.
 *
 * @param str The string.
 */
void stringClear(string_t* str) {
    if (!str) return;
    str->size = 0;
    if (str->capacity > 0) {
        str->data[0] = '\0';
    }
}
/**
 * @brief Inserts a character at a specific position.
 * @param str The string.
 * @param pos The position to insert at.
 * @param val The character to insert.
 */
void stringInsertVal(string_t* str, size_t pos, char val) {
    assert(str && pos <= str->size);
    if (str->size + 1 >= str->capacity) {
        stringReallocate(str, str->capacity * 2);
    }
    memmove(str->data + pos + 1, str->data + pos, str->size - pos);
    str->data[pos] = val;
    str->size++;
    str->data[str->size] = '\0';
}
/**
 * @brief Erases a character at a specific position.
 * @param str The string.
 * @param pos The position to erase at.
 */
void stringEraseAt(string_t* str, size_t pos) {
    assert(str && pos < str->size);
    memmove(str->data + pos, str->data + pos + 1, str->size - pos);
    str->size--;
}
/**
 * @brief Erases a range of characters.
 * @param str The string.
 * @param pos The starting position.
 * @param n The number of characters to erase.
 */
void stringEraseN(string_t* str, size_t pos, size_t n) {
    assert(str && pos + n <= str->size);
    memmove(str->data + pos, str->data + pos + n, str->size - pos - n);
    str->size -= n;
    str->data[str->size] = '\0';
}
/**
 * @brief Copies a string.
 * @param dest The destination string.
 * @param src The source string.
 */
void stringCopy(string_t* dest, const string_t* src) {
    assert(dest && src);
    stringClear(dest);
    stringAppend(dest, src);
}
/**
 * @brief Appends a string.
 * @param dest The destination string.
 * @param src The source string.
 */
void stringAppend(string_t* dest, const string_t* src) {
    assert(dest && src);
    stringInsertStringN(dest, dest->size, src, 0, src->size);
}
/**
 * @brief Inserts a string at a specific position.
 * @param dest The destination string.
 * @param pos The position to insert at.
 * @param src The source string.
 */
void stringInsertString(string_t* dest, size_t pos, const string_t* src) {
    assert(dest && src);
    stringInsertStringN(dest, pos, src, 0, src->size);
}
/**
 * @brief Inserts a substring at a specific position.
 * @param dest The destination string.
 * @param pos The position to insert at.
 * @param src The source string.
 * @param src_pos The starting position in the source string.
 * @param n The number of characters to insert.
 */
void stringInsertStringN(string_t* dest, size_t pos, const string_t* src, size_t src_pos, size_t n) {
    assert(dest && src && pos <= dest->size && src_pos + n <= src->size);
    if (n == 0) return;
    if (dest->size + n >= dest->capacity) {
        stringReallocate(dest, dest->size + n + 1);
    }
    memmove(dest->data + pos + n, dest->data + pos, dest->size - pos);
    memcpy(dest->data + pos, src->data + src_pos, n);
    dest->size += n;
    dest->data[dest->size] = '\0';
}
/**
 * @brief Resizes the string to a new length.
 * If the new size `n` is smaller than the current size, the string is truncated.
 * If `n` is larger, the string is extended, and the new characters are filled
 * with the given `val`. Memory will be reallocated if `n` exceeds the current capacity.
 *
 * @param str The string.
 * @param n The new size.
 * @param val The character to fill with if the size increases.
 */
void stringResize(string_t* str, size_t n, char val) {
    if (!str) return;
    if (n >= str->capacity) {
        stringReallocate(str, n + 1);
    }
    if (n > str->size) {
        // Fill the new space with the specified value.
        memset(str->data + str->size, val, n - str->size);
    }
    str->size = n;
    str->data[str->size] = '\0';
}
// ... [Other simple function implementations] ...
/**
 * @brief Creates a string from a C-style string.
 * @param str The destination string.
 * @param cstr The source C-style string.
 */
void stringFromCStr(string_t* str, const char* cstr) {
    if (!str || !cstr) return;
    stringClear(str);
    size_t len = strlen(cstr);
    // Resize without filling, as memcpy will overwrite it.
    stringResize(str, len, '\0');
    memcpy(str->data, cstr, len * sizeof(char));
}
/**
 * @brief Formats a string using a format string and a variable number of arguments.
 * @param str The destination string.
 * @param format The format string.
 * @param ... The variable arguments.
 */
void stringFormat(string_t* str, const char* format, ...) {
    if (!str) return;
    va_list args;
    va_start(args, format);
    // Determine the required length of the formatted string.
    va_list args_copy;
    va_copy(args_copy, args);
    int len;
#if defined(_MSC_VER)
    len = _vscprintf(format, args_copy);
#else
    len = vsnprintf(NULL, 0, format, args_copy);
#endif
    va_end(args_copy);
    if (len < 0) {
        va_end(args);
        return;
    }
    // Allocate a temporary buffer to hold the formatted string.
    char* buffer = gcMalloc((size_t)len + 1);
    if (!buffer) {
        va_end(args);
        return;
    }
#if defined(_MSC_VER)
    vsprintf_s(buffer, (size_t)len + 1, format, args);
#else
    vsnprintf(buffer, (size_t)len + 1, format, args);
#endif
    va_end(args);
    // Copy the buffer into the string_t.
    stringClear(str);
    stringFromCStr(str, buffer);
    gcFree(buffer);
}
/**
 * @brief Replaces all occurrences of a substring with another substring.
 * This is a convenience wrapper around the repl_str helper function.
 *
 * @param str The string to modify.
 * @param from The substring to replace.
 * @param to The replacement substring.
 */
void stringReplaceAll(string_t* str, const char* from, const char* to) {
    if (!str) return;
    char* new_data = repl_str(str->gc, str->data, from, to);
    if (new_data) {
        gcLocalFree(str->gc, str->data);
        str->data = new_data;
        str->size = strlen(new_data);
        str->capacity = str->size + 1;
    }
}
// --- Comparison and Length ---
/**
 * @brief Gets the length of the string in bytes.
 * @param str The string.
 * @return The number of bytes in the string, excluding the null terminator.
 */
size_t stringLen(const string_t* str) {
    return str ? str->size : 0;
}
/**
 * @brief Gets the number of items (characters) in the string.
 * @param str The string.
 * @return The number of items.
 */
size_t stringGetSize(string_t* str) {
    return str ? str->size : 0;
}
/**
 * @brief Compares two strings.
 * @param s1 The first string.
 * @param s2 The second string.
 * @return <0 if s1 < s2, 0 if s1 == s2, >0 if s1 > s2.
 */
int stringCompare(const string_t* s1, const string_t* s2) {
    if (!s1 || !s2) return s1 ? 1 : (s2 ? -1 : 0);
    return strcmp(s1->data, s2->data);
}
/**
 * @brief Compares the first n characters of two strings.
 * @param s1 The first string.
 * @param s2 The second string.
 * @param n The number of characters to compare.
 * @return <0 if s1 < s2, 0 if s1 == s2, >0 if s1 > s2.
 */
int stringCompareN(const string_t* s1, const string_t* s2, size_t n) {
    if (!s1 || !s2) return s1 ? 1 : (s2 ? -1 : 0);
    return strncmp(s1->data, s2->data, n);
}
/**
 * @brief Compares a string_t with a C-style string.
 * @param s1 The string_t.
 * @param cstr The C-style string.
 * @return True if the strings are equal, false otherwise.
 */
bool stringEqualsCStr(const string_t* s1, const char* cstr) {
    if (!s1 || !cstr) return false;
    return strcmp(s1->data, cstr) == 0;
}
/**
 * @brief Appends a C-style string to a string_t.
 * @param dest The destination string_t.
 * @param cstr The C-style string to append.
 */
void stringAppendCStr(string_t* dest, const char* cstr) {
    if (!dest || !cstr) return;
    size_t cstr_len = strlen(cstr);
    if (cstr_len == 0) return;
    if (dest->size + cstr_len >= dest->capacity) {
        stringReallocate(dest, dest->size + cstr_len + 1);
    }
    memcpy(dest->data + dest->size, cstr, cstr_len);
    dest->size += cstr_len;
    dest->data[dest->size] = '\0';
}
/**
 * @brief Gets the length of the string in multibyte characters.
 * @param str The string.
 * @return The number of multibyte characters.
 */
size_t stringMbLen(const string_t* str) {
    if (!str || !str->data) return 0;
   
    // Set the locale to the user's default to handle multibyte characters correctly.
    char* old_locale = setlocale(LC_CTYPE, "");
   
    size_t len = mbstowcs(NULL, str->data, 0);
    // Restore the old locale.
    setlocale(LC_CTYPE, old_locale);
    // If mbstowcs returns (size_t)-1, it indicates an error.
    return (len == (size_t)-1) ? str->size : len;
}
// --- WString (wchar_t) functions ---
#define WSTRING_INITIAL_CAPACITY 8
/**
 * @brief Reallocates the wstring to a new capacity.
 * @param str The wstring to reallocate.
 * @param new_capacity The new capacity.
 */
static void wstringReallocate(wstring_t* str, size_t new_capacity) {
    if (!str || new_capacity <= str->capacity) return;
    wchar_t* new_data = (wchar_t*)gcLocalRealloc(str->gc, str->data, new_capacity * sizeof(wchar_t));
    if (!new_data) return;
    str->data = new_data;
    str->capacity = new_capacity;
}
/**
 * @brief Creates a new wstring.
 * @param gc_instance The garbage collector instance.
 * @return A new wstring instance.
 */
wstring_t* wstringNew(gc_t* gc_instance) {
    gc_t* used_gc = gc_instance ? gc_instance : gc;
    wstring_t* str = (wstring_t*)gcLocalMalloc(used_gc, sizeof(wstring_t));
    if (!str) return NULL;
    str->gc = used_gc;
    str->capacity = WSTRING_INITIAL_CAPACITY;
    str->size = 0;
    str->data = (wchar_t*)gcLocalMalloc(used_gc, str->capacity * sizeof(wchar_t));
    if (!str->data) {
        gcLocalFree(used_gc, str);
        return NULL;
    }
    str->data[0] = L'\0';
    return str;
}
/**
 * @brief Frees a wstring.
 * @param str The wstring to free.
 */
void wstringFree(wstring_t* str) {
    if (!str) return;
    gcLocalFree(str->gc, str->data);
    gcLocalFree(str->gc, str);
}
// --- Element Access ---
/**
 * @brief Gets the wide character at a specific index.
 * @param str The wstring.
 * @param index The index.
 * @return The wide character at the given index.
 */
wchar_t wstringGet(wstring_t* str, size_t index) {
    assert(str && index < str->size);
    return str->data[index];
}
/**
 * @brief Sets the wide character at a specific index.
 * @param str The wstring.
 * @param index The index.
 * @param item The new wide character.
 */
void wstringSet(wstring_t* str, size_t index, wchar_t item) {
    assert(str && index < str->size);
    str->data[index] = item;
}
/**
 * @brief Gets the first wide character of the wstring.
 * @param str The wstring.
 * @return The first wide character.
 */
wchar_t wstringFront(wstring_t* str) {
    assert(str && str->size > 0);
    return str->data[0];
}
/**
 * @brief Gets the last wide character of the wstring.
 * @param str The wstring.
 * @return The last wide character.
 */
wchar_t wstringBack(wstring_t* str) {
    assert(str && str->size > 0);
    return str->data[str->size - 1];
}
/**
 * @brief Returns a pointer to the beginning of the wstring's data.
 * @param str The wstring.
 * @return A pointer to the first wide character.
 */
wchar_t* wstringBegin(wstring_t* str) {
    return str ? str->data : NULL;
}
/**
 * @brief Returns a pointer to the end of the wstring's data.
 * @param str The wstring.
 * @return A pointer to the wide character following the last wide character.
 */
wchar_t* wstringEnd(wstring_t* str) {
    return str ? str->data + str->size : NULL;
}
// --- Capacity ---
/**
 * @brief Gets the number of items (wide characters) in the wstring.
 * @param str The wstring.
 * @return The number of items.
 */
size_t wstringGetSize(wstring_t* str) {
    return str ? str->size : 0;
}
/**
 * @brief Checks if the wstring is empty.
 * @param str The wstring.
 * @return True if the wstring is empty, false otherwise.
 */
bool wstringIsEmpty(wstring_t* str) {
    return str ? str->size == 0 : true;
}
/**
 * @brief Reduces the capacity of the wstring to fit its size.
 * @param str The wstring.
 */
void wstringShrinkToFit(wstring_t* str) {
    if (!str || str->size + 1 == str->capacity) return;
    wstringReallocate(str, str->size + 1);
}
/**
 * @brief Reserves storage for the wstring.
 * @param str The wstring.
 * @param n The minimum capacity to reserve.
 */
void wstringReserve(wstring_t* str, size_t n) {
    if (!str || n <= str->capacity) return;
    wstringReallocate(str, n);
}
// --- Modifiers ---
/**
 * @brief Appends a wide character to the end of the wstring.
 * @param str The wstring.
 * @param item The wide character to append.
 */
void wstringPushBack(wstring_t* str, wchar_t item) {
    if (!str) return;
    if (str->size + 1 >= str->capacity) {
        wstringReallocate(str, str->capacity * 2);
    }
    str->data[str->size] = item;
    str->size++;
    str->data[str->size] = L'\0';
}
/**
 * @brief Removes the last wide character from the wstring.
 * @param str The wstring.
 * @return The removed wide character.
 */
wchar_t wstringPopBack(wstring_t* str) {
    if (!str || str->size == 0) return L'\0';
    wchar_t item = str->data[--str->size];
    str->data[str->size] = L'\0';
    if (str->size > 0 && str->size <= str->capacity / 4) {
        wstringReallocate(str, str->capacity / 2);
    }
    return item;
}
/**
 * @brief Clears the wstring, making it empty.
 * @param str The wstring.
 */
void wstringClear(wstring_t* str) {
    if (!str) return;
    str->size = 0;
    if (str->capacity > 0) {
        str->data[0] = L'\0';
    }
}
/**
 * @brief Inserts a wide character at a specific position.
 * @param str The wstring.
 * @param pos The position to insert at.
 * @param val The wide character to insert.
 */
void wstringInsertVal(wstring_t* str, size_t pos, wchar_t val) {
    assert(str && pos <= str->size);
    if (str->size + 1 >= str->capacity) {
        wstringReallocate(str, str->capacity * 2);
    }
    wmemmove(str->data + pos + 1, str->data + pos, str->size - pos);
    str->data[pos] = val;
    str->size++;
    str->data[str->size] = L'\0';
}
/**
 * @brief Erases a wide character at a specific position.
 * @param str The wstring.
 * @param pos The position to erase at.
 */
void wstringEraseAt(wstring_t* str, size_t pos) {
    assert(str && pos < str->size);
    wmemmove(str->data + pos, str->data + pos + 1, str->size - pos);
    str->size--;
}
/**
 * @brief Erases a range of wide characters.
 * @param str The wstring.
 * @param pos The starting position.
 * @param n The number of wide characters to erase.
 */
void wstringEraseN(wstring_t* str, size_t pos, size_t n) {
    assert(str && pos + n <= str->size);
    wmemmove(str->data + pos, str->data + pos + n, str->size - pos - n);
    str->size -= n;
    str->data[str->size] = L'\0';
}
/**
 * @brief Resizes the wstring to a new length.
 * @param str The wstring.
 * @param n The new size.
 * @param val The wide character to fill with if the size increases.
 */
void wstringResize(wstring_t* str, size_t n, wchar_t val) {
    if (!str) return;
    if (n >= str->capacity) {
        wstringReallocate(str, n + 1);
    }
    if (n > str->size) {
        wmemset(str->data + str->size, val, n - str->size);
    }
    str->size = n;
    str->data[str->size] = L'\0';
}
/**
 * @brief Copies a wstring.
 * @param dest The destination wstring.
 * @param src The source wstring.
 */
void wstringCopy(wstring_t* dest, const wstring_t* src) {
    assert(dest && src);
    wstringClear(dest);
    wstringAppend(dest, src);
}
/**
 * @brief Appends a wstring.
 * @param dest The destination wstring.
 * @param src The source wstring.
 */
void wstringAppend(wstring_t* dest, const wstring_t* src) {
    assert(dest && src);
    wstringInsertStringN(dest, dest->size, src, 0, src->size);
}
/**
 * @brief Inserts a wstring at a specific position.
 * @param dest The destination wstring.
 * @param pos The position to insert at.
 * @param src The source wstring.
 */
void wstringInsertString(wstring_t* dest, size_t pos, const wstring_t* src) {
    assert(dest && src);
    wstringInsertStringN(dest, pos, src, 0, src->size);
}
/**
 * @brief Inserts a sub-wstring at a specific position.
 * @param dest The destination wstring.
 * @param pos The position to insert at.
 * @param src The source wstring.
 * @param src_pos The starting position in the source wstring.
 * @param n The number of wide characters to insert.
 */
void wstringInsertStringN(wstring_t* dest, size_t pos, const wstring_t* src, size_t src_pos, size_t n) {
    assert(dest && src && pos <= dest->size && src_pos + n <= src->size);
    if (n == 0) return;
    if (dest->size + n >= dest->capacity) {
        wstringReallocate(dest, dest->size + n + 1);
    }
    wmemmove(dest->data + pos + n, dest->data + pos, dest->size - pos);
    wmemcpy(dest->data + pos, src->data + src_pos, n);
    dest->size += n;
    dest->data[dest->size] = L'\0';
}
/**
 * @brief Creates a wstring from a C-style wide string.
 * @param str The destination wstring.
 * @param wcstr The source C-style wide string.
 */
void wstringFromWCStr(wstring_t* str, const wchar_t* wcstr) {
    if (!str || !wcstr) return;
    wstringClear(str);
    size_t len = wcslen(wcstr);
    wstringResize(str, len, L'\0');
    wmemcpy(str->data, wcstr, len * sizeof(wchar_t));
}
/**
 * @brief Creates a wstring from a C-style multi-byte string.
 * @param str The destination wstring.
 * @param cstr The source C-style multi-byte string.
 */
void wstringFromCStr(wstring_t* str, const char* cstr) {
    if (!str || !cstr) return;
    wstringClear(str);
    size_t len = mbstowcs(NULL, cstr, 0);
    if (len == (size_t)-1) return;
    wstringResize(str, len, L'\0');
    (void)mbstowcs(str->data, cstr, len);
}
/**
 * @brief Formats a wstring using a format string and a variable number of arguments.
 * @param str The destination wstring.
 * @param format The format string.
 * @param ... The variable arguments.
 */
void wstringFormat(wstring_t* str, const wchar_t* format, ...) {
    if (!str) return;
    va_list args;
    va_start(args, format);
    va_list args_copy;
    va_copy(args_copy, args);
    int len = vswprintf(NULL, 0, format, args_copy);
    va_end(args_copy);
    if (len < 0) {
        va_end(args);
        return;
    }
    wchar_t* buffer = gcMalloc(((size_t)len + 1) * sizeof(wchar_t));
    if (!buffer) {
        va_end(args);
        return;
    }
    vswprintf(buffer, (size_t)len + 1, format, args);
    va_end(args);
    wstringClear(str);
    wstringFromWCStr(str, buffer);
    gcFree(buffer);
}
/**
 * @brief Replaces all occurrences of a sub-wstring with another sub-wstring.
 * @param str The wstring to modify.
 * @param from The sub-wstring to replace.
 * @param to The replacement sub-wstring.
 */
void wstringReplaceAll(wstring_t* str, const wchar_t* from, const wchar_t* to) {
    if (!str) return;
    wchar_t* new_data = repl_wcs(str->gc, str->data, from, to);
    if (new_data) {
        gcLocalFree(str->gc, str->data);
        str->data = new_data;
        str->size = wcslen(new_data);
        str->capacity = str->size + 1;
    }
}
// --- Comparison and Length ---
/**
 * @brief Compares two wstrings.
 * @param s1 The first wstring.
 * @param s2 The second wstring.
 * @return <0 if s1 < s2, 0 if s1 == s2, >0 if s1 > s2.
 */
int wstringCompare(const wstring_t* s1, const wstring_t* s2) {
    if (!s1 || !s2) return s1 ? 1 : (s2 ? -1 : 0);
    return wcscmp(s1->data, s2->data);
}
/**
 * @brief Compares the first n wide characters of two wstrings.
 * @param s1 The first wstring.
 * @param s2 The second wstring.
 * @param n The number of wide characters to compare.
 * @return <0 if s1 < s2, 0 if s1 == s2, >0 if s1 > s2.
 */
int wstringCompareN(const wstring_t* s1, const wstring_t* s2, size_t n) {
    if (!s1 || !s2) return s1 ? 1 : (s2 ? -1 : 0);
    return wcsncmp(s1->data, s2->data, n);
}
/**
 * @brief Gets the length of the wstring (number of wide characters).
 * @param str The wstring.
 * @return The number of wide characters in the wstring.
 */
size_t wstringLen(const wstring_t* str) {
    return str ? str->size : 0;
}
// --- Utility ---
/**
 * @brief Replaces all occurrences of a sub-wstring with another sub-wstring (wide character).
 * @param gc_instance The garbage collector instance.
 * @param str The wstring to modify.
 * @param from The sub-wstring to replace.
 * @param to The replacement sub-wstring.
 * @return A new wstring with the replacements.
 */
#ifdef _MSC_VER
#pragma warning(disable: 4018)
#endif
wchar_t *repl_wcs(gc_t* gc_instance, const wchar_t *str, const wchar_t *from, const wchar_t *to) {
    if (!str || !from || !to) return NULL;
    size_t fromlen = wcslen(from);
    if (fromlen == 0) {
        wchar_t* copy = (wchar_t*)gcLocalMalloc(gc_instance, (wcslen(str) + 1) * sizeof(wchar_t));
        if (copy) wcscpy(copy, str);
        return copy;
    }
    size_t tolen = wcslen(to);
    const wchar_t *ptr = str;
    size_t count = 0;
    while ((ptr = wcsstr(ptr, from)) != (const wchar_t*)NULL) {
        count++;
        ptr += fromlen;
    }
    size_t new_len_base = wcslen(str);
    long long diff_per_occurrence = (long long)tolen - (long long)fromlen;
    size_t new_len = (size_t)((long long)new_len_base + (long long)count * diff_per_occurrence);
    wchar_t *new_str = (wchar_t*)gcLocalMalloc(gc_instance, (new_len + 1) * sizeof(wchar_t));
    if (!new_str) return NULL;
    wchar_t *new_ptr = new_str;
    ptr = str;
    while (*ptr) {
        const wchar_t *found = wcsstr(ptr, from);
        if (found == ptr) {
            wmemcpy(new_ptr, to, tolen);
            new_ptr += tolen;
            ptr += fromlen;
        }
        else {
            *new_ptr++ = *ptr++;
        }
    }
    *new_ptr = L'\0';
    return new_str;
}
#ifdef _MSC_VER
#pragma warning(default: 4018)
#endif
#ifdef _MSC_VER
#pragma warning(disable: 4018)
#endif
/**
 * @brief Replaces all occurrences of a substring with another substring.
 * This helper function performs the core replacement logic and returns a new,
 * freshly allocated string with the result.
 *
 * @param gc_instance The garbage collector instance.
 * @param str The string to modify.
 * @param from The substring to replace.
 * @param to The replacement substring.
 * @return A new string with the replacements.
 */
char *repl_str(gc_t* gc_instance, const char *str, const char *from, const char *to) {
    if (!str || !from || !to) return NULL;
    size_t fromlen = strlen(from);
    // If the string to find is empty, return a copy of the original to avoid infinite loops.
    if (fromlen == 0) return gcLocalStrDup(gc_instance, str);
    size_t tolen = strlen(to);
    const char *ptr = str;
    size_t count = 0;
    while ((ptr = strstr(ptr, from)) != (const char*)NULL) {
        count++;
        ptr += fromlen;
    }
    size_t new_len_base = strlen(str);
    long long diff_per_occurrence = (long long)tolen - (long long)fromlen;
    size_t new_len = (size_t)((long long)new_len_base + (long long)count * diff_per_occurrence);
    char *new_str = (char*)gcLocalMalloc(gc_instance, new_len + 1);
    if (!new_str) return NULL;
    char *new_ptr = new_str;
    ptr = str;
    while (*ptr) {
        // Find the next occurrence of the `from` string.
        const char *found = strstr(ptr, from);
        if (found == ptr) {
            // If found at the current position, copy the `to` string.
            memcpy(new_ptr, to, tolen);
            new_ptr += tolen;
            ptr += fromlen;
        } else {
            *new_ptr++ = *ptr++;
        }
    }
    return new_str;
}
#ifdef _MSC_VER
#pragma warning(default: 4018)
#endif
/**
 * @brief Converts a string with special characters to a printable representation.
 * @param token The string to convert.
 * @return A new string with the printable representation.
 */
char* outputSpecialCharInString(char* token) {
    if (token == NULL) return gcStrDup("{null}");
    string_t* s = stringNew(gc);
    if (!s) return gcStrDup("{error}");
    for (size_t i = 0; token[i] != '\0'; i++) {
        unsigned char c_uchar = (unsigned char)token[i];
        if (c_uchar >= 32) { // Printable ASCII
            stringPushBack(s, (char)c_uchar);
        } else { // Control characters
            const char* replacement = NULL;
            switch (c_uchar) {
                case '\n': replacement = "\\n"; break;
                case '\r': replacement = "\\r"; break;
                case '\t': replacement = "\\t"; break;
                default: {
                    char hex_buf[5];
                    snprintf(hex_buf, sizeof(hex_buf), "$%02X", c_uchar);
                    for(size_t j=0; hex_buf[j]!='\0'; ++j) stringPushBack(s, hex_buf[j]);
                    break;
                }
            }
            if (replacement) {
                for(size_t j=0; replacement[j]!='\0'; ++j) stringPushBack(s, replacement[j]);
            }
        }
    }
    char* result = gcStrDup(s->data);
    stringFree(s);
    return result;
}
// ............................................... vIn len 16 / 32
size_t str16len(const char16_t* strarg)
{
   if(!strarg) return 0;
  
   const char16_t* vIn = strarg;
  
   for(;*vIn;++vIn)
     ;
    
   return (size_t)(vIn-strarg);
}
size_t str32len(const char32_t* strarg)
{
   if(!strarg) return 0;
  
   const char32_t* vIn = strarg;
  
   for(;*vIn;++vIn)
     ;
    
   return (size_t)(vIn-strarg);
}
size_t str8len(const char* strarg)
{
   if(!strarg) return 0;
  
   const char* vIn = strarg;
  
   for(;*vIn;++vIn)
     ;
    
   return (size_t)(vIn-strarg);
}
size_t strwlen(const wchar_t* strarg)
{
   if(!strarg) return 0;
  
   const wchar_t* vIn = strarg;
  
   for(;*vIn;++vIn)
     ;
    
   return (size_t)(vIn-strarg);
}
// https://en.cppreference.com/w/c/string/multibyte/mblen
size_t strmblen(const char* strarg)
{
    if(!strarg) return 0;
      
    size_t result = 0;
    const char* end = strarg + strlen(strarg);
    mblen(NULL, 0); // reset the conversion state
    while(strarg < end)
    {
        int next = mblen(strarg, (size_t)(end - strarg));
        if(next == -1) {
           perror("strlen_mb");
           break;
        }
        strarg += next;
        ++result;
    }
    return result;
}
// ............................................... convert String 16 / 32 to Multi Byte
char* convS16toMBS( const char16_t * pt )
{
    char buffer[MB_LEN_MAX];
    size_t i ;
    size_t length ;
    mbstate_t mbs = {0};
    string_t* mbstemp = stringNew(gc);
    if (!mbstemp) return NULL;
    while(*pt)
    {
        length = c16rtomb(buffer,*pt,&mbs);
        if ((length==0)||(((size_t)length)>((size_t)MB_CUR_MAX))) break ;
        for ( i=0;i<length;i++) stringPushBack ( mbstemp , buffer[i] ) ;
        ++pt ;
    }
    char* result = gcStrDup(mbstemp->data);
    stringFree(mbstemp);
    return result;
}
char* convS32toMBS( const char32_t * pt )
{
    char buffer[MB_LEN_MAX];
    size_t i ;
    size_t length ;
    mbstate_t mbs = {0};
    string_t* mbstemp = stringNew(gc);
    if (!mbstemp) return NULL;
    while(*pt)
    {
        length = c32rtomb(buffer,*pt,&mbs);
        if ((length==0)||(((size_t)length)>((size_t)MB_CUR_MAX))) break ;
        for ( i=0;i<length;i++) stringPushBack ( mbstemp , buffer[i] ) ;
        ++pt ;
    }
    char* result = gcStrDup(mbstemp->data);
    stringFree(mbstemp);
    return result;
}
// ........................................................... convert S8 <-> MB ( WINDOWS ) and viceversa
// https://stackoverflow.com/questions/42793735/
// how-to-convert-between-widecharacter-and-multi-byte-character-string-in-windows
#ifdef _MSC_VER
static
WCHAR* convert_to_wstring(const char* vIn)
{
    int str_len = (int) strlen(vIn);
    int num_chars = MultiByteToWideChar(CP_UTF8, 0, vIn, str_len, NULL, 0);
    WCHAR* wstrTo = (WCHAR*) gcMalloc((num_chars + 1) * sizeof(WCHAR));
    if (wstrTo)
    {
        MultiByteToWideChar(CP_UTF8, 0, vIn, str_len, wstrTo, num_chars);
        wstrTo[num_chars] = L'\0';
    }
    return wstrTo;
}
static
CHAR* convert_from_wstring(const WCHAR* wstr)
{
    int wstr_len = (int) wcslen(wstr);
    int num_chars = WideCharToMultiByte(CP_UTF8, 0, wstr, wstr_len, NULL, 0, NULL, NULL);
    CHAR* strTo = (CHAR*) gcMalloc((num_chars + 1) * sizeof(CHAR));
    if (strTo)
    {
        WideCharToMultiByte(CP_UTF8, 0, wstr, wstr_len, strTo, num_chars, NULL, NULL);
        strTo[num_chars] = '\0';
    }
    return strTo;
}
#endif
wchar_t* cnvS8toWS(const char * vIn)
{
    #if defined(_MSC_VER)
        return convert_to_wstring(vIn);
    #else
        size_t len = mbstowcs(NULL, vIn, 0);
        if (len == (size_t)-1) return NULL;
        wchar_t * vOut = gcMalloc ( (len+1) * sizeof(wchar_t) ) ;
        (void)mbstowcs (vOut, vIn, len+1 );
        return vOut;
    #endif
}
// ........................................................... convert vIn to MB
char* cnvWStoS8( const wchar_t* vIn )
{
    #if defined(_MSC_VER)
        return convert_from_wstring(vIn);
    #else
        size_t len = wcstombs(NULL, vIn, 0);
        if (len == (size_t)-1) return NULL;
        char* vOut = gcMalloc (len + 1);
        (void)wcstombs ( vOut, vIn, len + 1 ) ;
        return vOut ;
    #endif
}
// ........................................................... convert real32 to S8 vIn
char* cnvR32toS8(float vIn)
{
    char vOutChar [17];
   
    #if defined(_MSC_VER)
    _gcvt_s(vOutChar,sizeof(vOutChar),(double)vIn,8);
    #else
    #pragma GCC diagnostic push
    #pragma GCC diagnostic ignored "-Wunused-result"
    gcvt(vIn,8,vOutChar);
    #pragma GCC diagnostic pop
    #endif
    return gcStrDup(vOutChar);
}
wchar_t* cnvR32toWS(float vIn)
{
    char vOutChar [17];
   
    #if defined(_MSC_VER)
    _gcvt_s(vOutChar,sizeof(vOutChar),(double)vIn,8);
    #else
    #pragma GCC diagnostic push
    #pragma GCC diagnostic ignored "-Wunused-result"
    gcvt(vIn,8,vOutChar);
    #pragma GCC diagnostic pop
    #endif
    wchar_t vOut[17];
    #if defined (_MSC_VER)
    mbstowcs_s(NULL,vOut,sizeof(vOut)/sizeof(wchar_t),vOutChar,sizeof(vOutChar));
    #else
    (void)mbstowcs (vOut, vOutChar, sizeof(vOut)/sizeof(wchar_t) );
    #endif
    return gcWcsDup(vOut);
}
// ........................................................... convert real64 to S8 vIn
char* cnvR64toS8(double vIn)
{
    const unsigned char maxBufferLen=32;
    char* vOut=gcCalloc(sizeof(char),maxBufferLen);
    const size_t digits=8;
   
    #if defined(_MSC_VER)
    _gcvt_s( vOut, 32, vIn, (int)digits );
    #else
    #pragma GCC diagnostic push
    #pragma GCC diagnostic ignored "-Wunused-result"
    gcvt(vIn,(int)digits,vOut);
    #pragma GCC diagnostic pop
    #endif
    return gcStrDup(vOut);
}
wchar_t* cnvR64toWS(double vIn)
{
    char vOutChar [26];
    #if defined (_MSC_VER)
    _gcvt_s(vOutChar,sizeof(vOutChar),vIn,17);
    #else
    #pragma GCC diagnostic push
    #pragma GCC diagnostic ignored "-Wunused-result"
    gcvt(vIn,17,vOutChar);
    #pragma GCC diagnostic pop
    #endif
   
    wchar_t vOut[26];
   
    #if defined (_MSC_VER)
    mbstowcs_s(NULL,vOut,sizeof(vOut)/sizeof(wchar_t),vOutChar,sizeof(vOutChar));
    #else
    (void)mbstowcs (vOut, vOutChar, sizeof(vOut)/sizeof(wchar_t) );
    #endif
   
    return gcWcsDup(vOut);
}
// ........................................................... convert I80 to S8 --
char* cnvI80toS8(long long vIn)
{
    const unsigned char maxBufferLen=32;
    char* vOut=gcCalloc(sizeof(char),maxBufferLen);
    snprintf(vOut, maxBufferLen, "%lld", vIn);
    return vOut ;
}
wchar_t* cnvI80toWS(long long vIn)
{
    const unsigned char maxBufferLen=32;
    wchar_t* vOut=gcCalloc(sizeof(wchar_t),maxBufferLen);
    swprintf(vOut, maxBufferLen, L"%lld", vIn);
    return gcWcsDup(vOut) ;
}
// ........................................................... convert I64 to S8 vIn
char* cnvI32toS8(int vIn)
{
    char vOut [12];
   
    #if defined (_MSC_VER)
    _itoa_s(vIn,vOut,sizeof(vOut),10);
    #else
    sprintf( vOut, "%d", vIn);
    #endif
    return gcStrDup(vOut) ;
}
wchar_t* cnvI32toWS(int vIn)
{
#if defined (_MSC_VER)
    wchar_t vOut [12];
    _itow_s(vIn,vOut,sizeof(vOut)/sizeof(wchar_t),10);
    return gcWcsDup(vOut);
#else
    const unsigned char maxBufferLen=32;
    wchar_t* vOut=gcCalloc(sizeof(wchar_t),maxBufferLen);
    swprintf(vOut, maxBufferLen, L"%d", vIn);
    return vOut ;
#endif
}
char* cnvI64toS8(long vIn)
{
    const unsigned char maxBufferLen=32;
    char* vOut=gcCalloc(sizeof(char),maxBufferLen);
    snprintf(vOut, maxBufferLen, "%ld", vIn);
    return vOut ;
}
wchar_t* cnvI64toWS(long vIn)
{
#if defined (_MSC_VER)
    wchar_t vOut [12];
    _itow_s((int)vIn,vOut,sizeof(vOut)/sizeof(wchar_t),10);
    return gcWcsDup(vOut);
#else
    const unsigned char maxBufferLen=32;
    wchar_t* vOut=gcCalloc(sizeof(wchar_t),maxBufferLen);
    swprintf(vOut, maxBufferLen, L"%ld", vIn);
    return vOut ;
#endif
}
// ........................................................... convert I64 to S8 vIn
char* cnvPTRtoS8(void* vIn)
{
    const unsigned char maxBufferLen=32;
    char* vOut=gcCalloc(sizeof(char),maxBufferLen);
   
    #if defined (_MSC_VER)
    snprintf(vOut, maxBufferLen, "0x%p", vIn);
    #else
    snprintf(vOut, maxBufferLen, "%p", vIn);
    #endif
   
    return vOut ;
}
 
wchar_t* cnvPTRtoWS(void* vIn)
{
    const unsigned char maxBufferLen=32;
    wchar_t* vOut=gcCalloc(sizeof(wchar_t),maxBufferLen+1);
   
    #if defined (_MSC_VER)
    swprintf(vOut, maxBufferLen*sizeof(wchar_t), L"0x%p", vIn);
    #else
    swprintf(vOut, maxBufferLen*sizeof(wchar_t), L"%p", vIn);
    #endif
   
    return vOut ;
}
wchar_t* wsFormat_(const wchar_t* format,...)
{
    va_list args,a2 ;
    va_start (args , format );
    va_start (a2 , format );
    // calcola la lunghezza della stringa
    int len = -1;
   
#if defined(_MSC_VER)
    len = _vscwprintf(format, args);
#else
    len = vswprintf(NULL, 0, format, args);
#endif
    assert(len>=0);
    wchar_t* temp = gcMalloc( ((size_t)len+1)*sizeof(wchar_t) );
    assert(temp!=NULL);
   
    // formattala
#if defined(_MSC_VER)
    len=vswprintf_s( temp , (size_t)len+1, format, a2 );
#else
    len=vswprintf( temp , (size_t)len+1, format, a2 );
#endif
    assert(len>=0);
   
    va_end (args);
    va_end (a2);
   
    return temp;
}
   
char* s8Format_(const char* format,...)
{
    va_list args,a2 ;
    va_start (args , format );
    va_start (a2 , format );
    // calcola la lunghezza della stringa
    int len = -1;
   
#if defined(_MSC_VER)
    len = _vscprintf(format, args);
#else
    len = vsnprintf(NULL, 0, format, args);
#endif
    assert(len>=0);
    char* temp = gcMalloc( ((size_t)len+1)*sizeof(char) );
    assert(temp!=NULL);
   
    // formattala
#if defined(_MSC_VER)
    len=vsprintf_s( temp, (size_t)len+1, format, a2 );
#else
    len=vsnprintf( temp, (size_t)len+1, format, a2 );
#endif
    assert(len>=0);
   
    va_end (args);
    va_end (a2);
   
    return temp;
}
wchar_t ws_outputSpecialCharInChar( wchar_t _wchar )
{
    if ( _wchar==0 ) return L'§';
   
    // \r viene saltato \f \v \t \f \' \" \\ vengono trasformati
    wchar_t wchar = _wchar ;
   
    switch ( _wchar )
    {
        case L'\a' : wchar = L'A'; break ;
        case L'\n' : wchar = L'N'; break ;
        case L'\t' : wchar = L'T'; break ;
        case L'\v' : wchar = L'V'; break ;
        case L'\f' : wchar = L'F'; break ;
        case L'\'':
            wchar = L'\'';
            break;
        case L'\"' : wchar = L'\"'; break ;
        case L'\\' : wchar = L'\\'; break ;
        default : break;
    }
    return wchar ;
}
wchar_t* ws_outputSpecialCharInString( wchar_t* token )
{
    if ( token == NULL ) return gcWcsDup(L"{null}");
   
    for ( size_t i=0; (size_t)i < (size_t)wcslen( token ) ; i++ )
    {
        token[i] = ws_outputSpecialCharInChar( token[i] ) ;
    }
    return token ;
}
