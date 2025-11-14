#include <stdio.h>
#include "cxx.h"
#include <string.h>

#ifdef _MSC_VER
#include <wchar.h>
#pragma warning(disable:4996)
#endif

// Explicit declarations to resolve persistent implicit declaration warnings
extern void *memset(void *s, int c, size_t n);
extern char *strdup(const char *s);
extern size_t strlen(const char *s);

/**
 * @file stdio.c
 * @brief Implementation of stdio utility functions.
 */

/**
 * @struct stdio_s
 * @brief A struct to hold stdio configuration information.
 */
typedef struct stdio_s
{
	#if defined(CXX_WINDOWS)
		CONSOLE_FONT_INFOEX     info;           // Windows-specific console font information.
	#else
		int                     info;           // Placeholder for non-Windows platforms.
	#endif
	int                         chcp;           // The console code page.
	int                         stream_stdout;  // Stream mode for stdout.
	int                         stream_stdin;   // Stream mode for stdin.
	int                         stream_stderr;  // Stream mode for stderr.
} stdio_t ;

// Global stdio configuration instance.
stdio_t* stdio = NULL;

/**
 * @brief Global destructor for the stdio configuration.
 * Frees the global stdio instance.
 */
CXX_DESTRUCTOR(stdioDestructor) {
    free(stdio);
}

/**
 * @brief Global constructor for the stdio configuration.
 * Initializes the global stdio instance.
 */
CXX_INITIALIZER(stdioConstructor) {
    stdio = (stdio_t*)malloc(sizeof(stdio_t));
    if (stdio == NULL) {
        fprintf(stderr, "Fatal Error: Failed to allocate memory for stdio configuration.\n");
        exit(EXIT_FAILURE);
    }
    memset(stdio, 0, sizeof(stdio_t));
    #ifdef _MSC_VER
    CXX_DESTRUCTOR_REGISTER(stdioDestructor);
    #endif
}

/**
 * @brief Sets the console to use UTF-8 encoding.
 */
void stdioSetUTF8(void)
{
#ifdef CXX_WINDOWS

    // Default values for Windows console
    const wchar_t   _fontName[] =    L"SimSun-ExtB";
    const SHORT     _fontWeight =    FW_NORMAL;
    const SHORT     _fontSizeY  =    16;
    const SHORT     _fontSizeX  =    0;
    const int        chcp       =    65001; // UTF-8 code page

    // Set console font to support UTF-8 characters.
    stdio->info.cbSize       = sizeof(stdio->info);
    stdio->info.dwFontSize.Y = _fontSizeY;
    stdio->info.dwFontSize.X = _fontSizeX;
    stdio->info.FontWeight   = _fontWeight;
    wcscpy_s(stdio->info.FaceName, _countof(_fontName), _fontName);
    SetCurrentConsoleFontEx(GetStdHandle(STD_OUTPUT_HANDLE), false, &stdio->info);

    // Set the locale for wide character string functions.
    _wsetlocale(LC_ALL, L"it_IT.UTF-8");

    // Set the console code page to UTF-8.
    stdio->chcp = chcp;
    SetConsoleCP(chcp);
    SetConsoleOutputCP(chcp);

    // Set the numeric locale to "C" to avoid issues with decimal separators.
    setlocale(LC_NUMERIC, "C");

    stdio->stream_stdout    = -1;
    stdio->stream_stdin     = -1;
    stdio->stream_stderr    = -1;

#else

    // On POSIX systems, setting the locale is usually sufficient.
    setlocale(LC_ALL, "C.UTF-8");
    setlocale(LC_NUMERIC, "C");

    stdio->stream_stdin     = 1;
    stdio->stream_stdout    = 1;
    stdio->stream_stderr    = 1;

#endif
}

/**
 * @brief A helper function to open a file with wide character support on Windows.
 * 
 * @param pf A pointer to the FILE* to be opened.
 * @param fileName The name of the file to open.
 * @param flag The file open mode.
 * @param ccs The character encoding scheme.
 * @return 1 on success, -1 on error, 2 on invalid flags.
 */
int cdFileWOpen(
    FILE** pf,
    char* fileName,
    const char* flag,
    const char* ccs
)
{
#if defined(CXX_WINDOWS)
    wchar_t buffer[128];
    buffer[0]=L'\0';

    wchar_t _fileName[1024];
    mbstowcs(_fileName, fileName, 1024);

    wchar_t _flag[128];
    mbstowcs(_flag, flag, 128);

    wchar_t _ccs[128];
    mbstowcs(_ccs, ccs, 128);

    if (wcslen(_flag) + wcslen(_ccs) > 14)
    {
        return 2;
    }

    wcscat(buffer, _flag);
    wcscat(buffer, L",");
    wcscat(buffer, _ccs);

    wchar_t *tmpw = wcsdup(_fileName);
    if (!tmpw) return -1;

    // Normalize path separators for Windows.
    for (uint32_t i = 0; i < wcslen(_fileName); i++)
    {
       if (tmpw[i] == L'/') tmpw[i] = L'\\';
    }

    errno_t err = _wfopen_s(pf, tmpw, buffer);

    free(tmpw); 

    if (err)
    {
        return -1;
    }
#else
    (void)ccs;
    char *tmp = strdup(fileName);
    if (tmp != NULL)
    {
        // Normalize path separators for POSIX.
        for (uint32_t i = 0; i < strlen(fileName); i++)
        {
           if (tmp[i] == '\\') tmp[i] = '/';
        }

        *pf = fopen(tmp, flag);
        if (*pf == NULL)
        {
            free(tmp);
            return -1;
        }
        
        free(tmp);
    }
    else
    {
        return 0;
    }
#endif

    return 1 ;
}

/**
 * @brief Opens a file with wide character support and tracks it with the garbage collector.
 * 
 * @param map The garbage collector instance.
 * @param fileName The name of the file to open.
 * @param flag The file open mode.
 * @param ccs The character encoding scheme.
 * @return A pointer to the opened file, or NULL on error.
 */
FILE* gcLocalFileOpenW(gc_t *map , char* fileName , const char* flag , const char* ccs )
{
    FILE* pf = NULL ;

    cdFileWOpen ( &pf, fileName , flag , ccs ) ;
    
    if(pf)
    {
        gcLocalTrack(map, (void*)pf, gcDestructorFclose);
    }
 
    return pf ;
}