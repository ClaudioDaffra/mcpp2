#ifndef STRING_H
#define STRING_H

#include <stddef.h>
#include <stdbool.h>
#include "gc.h"
#include <wchar.h>
#include <stdarg.h>
#include <uchar.h>

/**
 * @file string.h
 * @brief A comprehensive, GC-managed dynamic string library for both char and wchar_t.
 */

/**
 * @struct string_t
 * @brief A dynamic string structure for char.
 */
typedef struct {
    char* data;         // The character data.
    size_t capacity;    // The allocated capacity.
    size_t size;        // The current size of the string.
    gc_t* gc;           // The garbage collector instance.
} string_t;

/**
 * @struct wstring_t
 * @brief A dynamic string structure for wchar_t.
 */
typedef struct {
    wchar_t* data;    // The wide character data.
    size_t capacity;    // The allocated capacity.
    size_t size;        // The current size of the string.
    gc_t* gc;           // The garbage collector instance.
} wstring_t;

// --- String (char) functions ---

// --- Creation and Destruction ---
string_t* stringNew(gc_t* gc_instance);
void stringFree(string_t* str);

// --- Element Access ---
char stringGet(string_t* str, size_t index);
void stringSet(string_t* str, size_t index, char item);
char stringFront(string_t* str);
char stringBack(string_t* str);
char* stringBegin(string_t* str);
char* stringEnd(string_t* str);

// --- Capacity ---
size_t stringGetSize(string_t* str);
bool stringIsEmpty(string_t* str);
void stringShrinkToFit(string_t* str);
void stringReserve(string_t* str, size_t n);

// --- Modifiers ---
void stringPushBack(string_t* str, char item);
char stringPopBack(string_t* str);
void stringClear(string_t* str);
void stringInsertVal(string_t* str, size_t pos, char val);
void stringEraseAt(string_t* str, size_t pos);
void stringEraseN(string_t* str, size_t pos, size_t n);
void stringResize(string_t* str, size_t n, char val);
void stringCopy(string_t* dest, const string_t* src);
void stringAppend(string_t* dest, const string_t* src);
void stringInsertString(string_t* dest, size_t pos, const string_t* src);
void stringInsertStringN(string_t* dest, size_t pos, const string_t* src, size_t src_pos, size_t n);
void stringFromCStr(string_t* str, const char* cstr);
void stringFormat(string_t* str, const char* format, ...);
void stringReplaceAll(string_t* str, const char* from, const char* to);

// --- Comparison and Length ---
int stringCompare(const string_t* s1, const string_t* s2);
int stringCompareN(const string_t* s1, const string_t* s2, size_t n);
bool stringEqualsCStr(const string_t* s1, const char* cstr);
size_t stringLen(const string_t* str);
size_t stringMbLen(const string_t* str);

// --- Utility ---
char *repl_str(gc_t* gc_instance, const char *str, const char *from, const char *to);
char outputSpecialCharInChar(char _char);
char* outputSpecialCharInString(char* token);
char* s8Format_(const char* format,...);
void stringAppendCStr(string_t* dest, const char* cstr);


// --- WString (wchar_t) functions ---

// --- Creation and Destruction ---
wstring_t* wstringNew(gc_t* gc_instance);
void wstringFree(wstring_t* str);

// --- Element Access ---
wchar_t wstringGet(wstring_t* str, size_t index);
void wstringSet(wstring_t* str, size_t index, wchar_t item);
wchar_t wstringFront(wstring_t* str);
wchar_t wstringBack(wstring_t* str);
wchar_t* wstringBegin(wstring_t* str);
wchar_t* wstringEnd(wstring_t* str);

// --- Capacity ---
size_t wstringGetSize(wstring_t* str);
bool wstringIsEmpty(wstring_t* str);
void wstringShrinkToFit(wstring_t* str);
void wstringReserve(wstring_t* str, size_t n);

// --- Modifiers ---
void wstringPushBack(wstring_t* str, wchar_t item);
wchar_t wstringPopBack(wstring_t* str);
void wstringClear(wstring_t* str);
void wstringInsertVal(wstring_t* str, size_t pos, wchar_t val);
void wstringEraseAt(wstring_t* str, size_t pos);
void wstringEraseN(wstring_t* str, size_t pos, size_t n);
void wstringResize(wstring_t* str, size_t n, wchar_t val);
void wstringCopy(wstring_t* dest, const wstring_t* src);
void wstringAppend(wstring_t* dest, const wstring_t* src);
void wstringInsertString(wstring_t* dest, size_t pos, const wstring_t* src);
void wstringInsertStringN(wstring_t* dest, size_t pos, const wstring_t* src, size_t src_pos, size_t n);
void wstringFromWCStr(wstring_t* str, const wchar_t* wcstr);
void wstringFromCStr(wstring_t* str, const char* cstr);
void wstringFormat(wstring_t* str, const wchar_t* format, ...);
void wstringReplaceAll(wstring_t* str, const wchar_t* from, const wchar_t* to);

// --- Comparison and Length ---
int wstringCompare(const wstring_t* s1, const wstring_t* s2);
int wstringCompareN(const wstring_t* s1, const wstring_t* s2, size_t n);
size_t wstringLen(const wstring_t* str);

// --- Utility ---
wchar_t *repl_wcs(gc_t* gc_instance, const wchar_t *str, const wchar_t *from, const wchar_t *to);
wchar_t ws_outputSpecialCharInChar(wchar_t _wchar);
wchar_t* ws_outputSpecialCharInString(wchar_t* token);
wchar_t* wsFormat_(const wchar_t* format,...);

// --- Generic Length functions ---
size_t str16len(const char16_t* strarg);
size_t str32len(const char32_t* strarg);
size_t str8len(const char* strarg);
size_t strwlen(const wchar_t* strarg);
size_t strmblen(const char* strarg);

// --- Conversion functions ---
char* convS16toMBS(const char16_t* pt);
char* convS32toMBS(const char32_t* pt);
wchar_t* cnvS8toWS(const char* vIn);
char* cnvWStoS8(const wchar_t* vIn);
char* cnvI32toS8(int vIn);
wchar_t* cnvI32toWS(int vIn);
char* cnvI64toS8(long vIn);
wchar_t* cnvI64toWS(long vIn);
char* cnvI80toS8(long long vIn);
wchar_t* cnvI80toWS(long long vIn);
char* cnvPTRtoS8(void* vIn);
wchar_t* cnvPTRtoWS(void* vIn);
char* cnvR32toS8(float vIn);
wchar_t* cnvR32toWS(float vIn);
char* cnvR64toS8(double vIn);
wchar_t* cnvR64toWS(double vIn);

#endif // STRING_H
