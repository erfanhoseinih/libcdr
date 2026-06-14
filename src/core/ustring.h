#ifndef USTRING_H
#define USTRING_H

#include <stddef.h>
#include <stdint.h>

typedef enum
{
    CDR_STR_NONE = 0,
    CDR_UTF_8,
    CDR_UTF_16_LE
} CDR_String_Type;

typedef struct
{
    CDR_String_Type type;

    char *string_utf8;
    size_t string_utf8_size;

    uint16_t *string_utf16;
    size_t string_utf16_size;
} CDR_String;

/**
 * Convert a UTF-16 LE buffer to a newly allocated UTF-8 string.
 *
 * @param input             UTF-16 LE input buffer
 * @param input_size_bytes  Size of input in bytes
 * @return Newly allocated UTF-8 string, or NULL on failure
 *
 * Caller must free() the returned pointer.
 */
char *cdr_utf16le_to_utf8(const uint16_t *input, size_t input_size_bytes);

/**
 * Return UTF-8 view of a CDR_String.
 *
 * - If the string is already UTF-8, returns the internal pointer.
 * - If the string is UTF-16 LE, converts it to UTF-8 and returns a newly allocated buffer.
 *
 * @param str              Input string object
 * @param out_needs_free   Set to 1 if caller must free returned pointer, otherwise 0
 * @return UTF-8 string pointer or NULL
 */
char *cdr_string_to_utf8(const CDR_String *str, int *out_needs_free);

/**
 * Debug print helper for CDR_String.
 */
void cdr_string_debug_print(const char *label, const CDR_String *str);

/**
 * Set string as UTF-8.
 * This function stores the pointer as-is; it does not copy memory.
 */
void cdr_string_set_utf8(CDR_String *str, char *data, size_t size);

/**
 * Set string as UTF-16 LE.
 * This function stores the pointer as-is; it does not copy memory.
 */
void cdr_string_set_utf16(CDR_String *str, uint16_t *data, size_t size);

/**
 * Initialize string object to empty state.
 */
void cdr_string_init(CDR_String *str);

/**
 * Clear string object fields.
 * Does not free pointed memory because ownership is external in current design.
 */
void cdr_string_clear(CDR_String *str);

double cdr_string_to_double(const char *s);

float cdr_string_to_float(const char *s);

int cdr_string_to_int(const char *s);

#endif
