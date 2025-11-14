#include "cxx.h"
#include <string.h>

// Explicit declarations to resolve persistent implicit declaration warnings
extern void *memcpy(void *dest, const void *src, size_t n);
extern char *strncpy(char *dest, const char *src, size_t n);
extern size_t strlen(const char *s);

/**
 * @brief Converts a double from IEEE 754 format to Microsoft Binary Format (MBF).
 * 
 * @param src8 The source double in IEEE 754 format.
 * @param dest8 Pointer to the destination double in MBF.
 * @return 0 on success, 1 on overflow.
 */
int convert_dieeetomsbin(const double src8, double *dest8)
{
    unsigned char ieee[8];

    unsigned char *msbin = (unsigned char *)dest8;
    unsigned char sign;
    unsigned char any_on = 0;
    short msbin_exp;
    int i;

    // Make a clobberable copy of the source number
    memcpy(ieee, &src8, 8);

    for (i = 0; i < 8; i++)
        msbin[i] = 0;

    // If all are zero in src8, the msbin should be zero
    for (i = 0; i < 8; i++)
        any_on |= ieee[i];

    if (any_on == 0) {
        return 0;
    }

    // Extract sign and exponent from IEEE 754 format
    sign = ieee[7] & 0x80;

    msbin[6] |= sign;

    msbin_exp = (ieee[7] & 0x7f) << 4;
    msbin_exp += (ieee[6] >> 4);

    // Check for overflow
    if ((msbin_exp - 0x3ff) > 0x80)
    {
        return 1;
    }

    // Adjust exponent for MBF format
    msbin[7] = (unsigned char)(msbin_exp - 0x3ff + 0x80 + 1);

    // The ieee mantissa must be shifted up 3 bits
    ieee[6] &= 0x0f; // mask out the exponent in the second byte
    for (i = 6; i >= 1; i--) {
        msbin[i] |= (ieee[i] << 3);
        msbin[i] |= (ieee[i - 1] >> 5);
    }
    msbin[0] |= (ieee[0] << 3);

    return 0;
}

/**
 * @brief Converts a double to a 5-byte MBF string representation.
 * 
 * @param fs The source double.
 * @return A string representation of the 5-byte MBF.
 */
char* convertDoubleToMBF( double fs  )
{
	// C64 KERNAL ROM FIX: The FAC-to-INT conversion routines do not correctly
	// handle -0.0, treating it as a non-zero value. This causes issues in
	// logical operations. We force -0.0 to be treated as +0.0.
	if (fs == 0.0) {
		return gcStrDup((char*)"$00,$00,$00,$00,$00");
	}
	
    double fd = 0 ;

    convert_dieeetomsbin( fs, &fd )  ;

    unsigned char *mbf = (unsigned char *)&fd;

    char f40s[128] ;
    snprintf ( f40s , 128 , "$%02X,$%02X,$%02X,$%02X,$%02X" , mbf[7],mbf[6],mbf[5],mbf[4],mbf[3] ) ;

    return gcStrDup((char*)f40s);
}

/**
 * @brief Converts a double to a 5-byte MBF and stores it in an unsigned char array.
 * 
 * @param fs The source double.
 * @param f40c The destination unsigned char array.
 */
void convertDoubleToMBF_5( double fs  , unsigned char* f40c  )
{
    double fd = 0                 ;

    convert_dieeetomsbin( fs, &fd )      ;

    unsigned char *mbf = (unsigned char *)&fd;

    f40c[0] =  mbf[7] ;
    f40c[1] =  mbf[6] ;
    f40c[2] =  mbf[5] ;
    f40c[3] =  mbf[4] ;
    f40c[4] =  mbf[3] ;
}

/**
 * @brief Converts a float from IEEE 754 format to Microsoft Binary Format (MBF).
 * 
 * @param src4 The source float in IEEE 754 format.
 * @param dest4 Pointer to the destination float in MBF.
 * @return 0 on success, 1 on overflow.
 */
int convert_fieeetomsbin(const float src4, float *dest4)
{
    uint8_t *ieee  = (uint8_t *)&src4;
    uint8_t *msbin = (uint8_t *)dest4;
    uint8_t sign;
    uint8_t msbin_exp;
    int i;

    msbin_exp = 0;
    // See _fmsbintoieee() for details of formats
    sign = ieee[3] & 0x80;
    msbin_exp |= (ieee[3] << 1);
    msbin_exp |= (ieee[2] >> 7);
    // An ieee exponent of 0xfe overflows in MBF
    if (msbin_exp == 0xfe) {
        return 1;
    }
    msbin_exp += 2; // actually, -127 + 128 + 1
    for (i = 0; i < 4; i++) {
        msbin[i] = 0;
    }
    msbin[3] = msbin_exp;
    msbin[2] |= sign;
    msbin[2] |= (ieee[2] & 0x7f);
    msbin[1] = ieee[1];
    msbin[0] = ieee[0];

    return 0;
}

/**
 * @brief Converts the raw bytes of an IEEE float to a 5-byte MBF.
 * 
 * @param source The source byte array (IEEE float).
 * @param dest The destination byte array (5-byte MBF).
 */
static void from_ieee_to_mbf40(const unsigned char *source, unsigned char *dest) {
    unsigned char a, b, c, d, e;
    unsigned char sign;
    int exponent;

    a = source[3];
    b = source[2];
    c = source[1];
    d = source[0];

    sign = (a & 0x80);
    exponent = ((a & 0x7f) << 1) | ((b & 0x80) >> 7);

    if (exponent == 0) {
        dest[0] = 0;
        dest[1] = 0;
        dest[2] = 0;
        dest[3] = 0;
        dest[4] = 0;
        return;
    }

    e = (unsigned char) (exponent + 2);

    a = (b & 0x7f);
    b = c;
    c = d;
    d = 0;

    if (sign) {
        a |= 0x80;
    }

    dest[0] = e;
    dest[1] = a;
    dest[2] = b;
    dest[3] = c;
    dest[4] = d;
}

/**
 * @brief Converts a float to a 5-byte MBF.
 * 
 * @param real The source float.
 * @param dest The destination byte array (5-byte MBF).
 */
static void from_ieee_single_to_mbf40(float real, unsigned char *dest) {
    from_ieee_to_mbf40((unsigned char *) &real, dest);
}

/**
 * @brief Converts a float to a 5-byte MBF string representation.
 * 
 * @param fs The source float.
 * @return A string representation of the 5-byte MBF.
 */
char* convertFloatToMBF( float fs  )
{
	// C64 KERNAL ROM FIX: The FAC-to-INT conversion routines do not correctly
	// handle -0.0, treating it as a non-zero value. This causes issues in
	// logical operations. We force -0.0 to be treated as +0.0.
	if (fs == 0.0) {
		return gcStrDup((char*)"$00,$00,$00,$00,$00");
	}
	
    unsigned char mbf[5];
    from_ieee_single_to_mbf40(fs, mbf);

    char f40s[128] ;
    snprintf ( f40s , 128 , "$%02X,$%02X,$%02X,$%02X,$%02X" , mbf[0],mbf[1],mbf[2],mbf[3],mbf[4] ) ;

    return gcStrDup((char*)f40s);
}

/**
 * @brief Reads the entire content of a file into a buffer.
 * The buffer is allocated using the garbage collector.
 * 
 * @param filename The name of the file to read.
 * @return A buffer with the file content, or NULL on error.
 */
char* cxx_read_file_to_buffer(const char* filename)
{
    FILE* file = fopen(filename, "rb");
    if (!file) {
        return NULL;
    }

    // Get file size
    fseek(file, 0, SEEK_END);
    long file_size = ftell(file);
    fseek(file, 0, SEEK_SET);

    // Allocate buffer
    char* buffer = (char*)gcMalloc((size_t)file_size + 1);
    if (!buffer) {
        fclose(file);
        return NULL;
    }

    // Read file content and null-terminate the buffer
    if (fread(buffer, 1, (size_t)file_size, file) != (size_t)file_size) {
        fclose(file);
        return NULL;
    }
    buffer[file_size] = 0;

    fclose(file);
    return buffer;
}

char* gcStrndup(const char* s, size_t n) {
    if (!s) return NULL;
    char* new_s = (char*)gcMalloc(n + 1);
    if (!new_s) return NULL; 
    strncpy(new_s, s, n);
    new_s[n] = '\0';
    return new_s;
}

/**
 * @brief Preprocesses the buffer by removing backslash-newline sequences (line splicing)
 * and normalizing line endings (CRLF and CR to LF).
 * 
 * @param original_buffer The original buffer to preprocess.
 * @return A new buffer with the preprocessed content.
 */
char* cxx_preprocess_buffer(const char* original_buffer)
{
    if (!original_buffer) return NULL;
    size_t original_size = strlen(original_buffer);
    char* new_buffer = (char*)gcMalloc(original_size + 1);
    if (!new_buffer) return NULL;

    size_t j = 0;
    for (size_t i = 0; i < original_size; ) {
        // Handle backslash-newline (line splicing).
        // This allows to split a long line into multiple lines.
        if (original_buffer[i] == '\\' && i + 1 < original_size) {
            // Backslash followed by LF.
            if (original_buffer[i + 1] == '\n') {
                i += 2; 
                continue;
            }
            // Backslash followed by CRLF.
            if (original_buffer[i + 1] == '\r' && i + 2 < original_size && original_buffer[i + 2] == '\n') {
                i += 3; 
                continue;
            }
        }

        // Handle newline normalization.
        // This converts CRLF and CR to LF.
        if (original_buffer[i] == '\r') {
            // CRLF -> LF
            if (i + 1 < original_size && original_buffer[i + 1] == '\n') {
                new_buffer[j++] = '\n';
                i += 2;
            } else {
                // CR -> LF
                new_buffer[j++] = '\n';
                i++;
            }
        } else {
            // Copy character.
            new_buffer[j++] = original_buffer[i++];
        }
    }
    new_buffer[j] = '\0';
    return new_buffer;
}

int cxx_from_hex(char c) {
    if ('0' <= c && c <= '9')
        return c - '0';
    if ('a' <= c && c <= 'f')
        return c - 'a' + 10;
    if ('A' <= c && c <= 'F')
        return c - 'A' + 10;
    return 0; // Or some error indicator
}