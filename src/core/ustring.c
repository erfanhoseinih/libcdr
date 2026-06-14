#include "ustring.h"

#include <stdio.h>
#include <stdlib.h>

void cdr_string_init(CDR_String *str)
{
    if (!str)
        return;

    str->type = CDR_STR_NONE;
    str->string_utf8 = NULL;
    str->string_utf8_size = 0;
    str->string_utf16 = NULL;
    str->string_utf16_size = 0;
}

void cdr_string_clear(CDR_String *str)
{
    if (!str)
        return;

    str->type = CDR_STR_NONE;
    str->string_utf8 = NULL;
    str->string_utf8_size = 0;
    str->string_utf16 = NULL;
    str->string_utf16_size = 0;
}

void cdr_string_set_utf8(CDR_String *str, char *data, size_t size)
{
    if (!str)
        return;

    str->type = CDR_UTF_8;
    str->string_utf8 = data;
    str->string_utf8_size = size;
    str->string_utf16 = NULL;
    str->string_utf16_size = 0;
}

void cdr_string_set_utf16(CDR_String *str, uint16_t *data, size_t size)
{
    if (!str)
        return;

    str->type = CDR_UTF_16_LE;
    str->string_utf8 = NULL;
    str->string_utf8_size = 0;
    str->string_utf16 = data;
    str->string_utf16_size = size;
}

char *cdr_utf16le_to_utf8(const uint16_t *input, size_t input_size_bytes)
{
    if (!input || input_size_bytes == 0)
        return NULL;

    size_t len = input_size_bytes / sizeof(uint16_t);

    size_t out_capacity = (len * 4) + 1;
    char *out = (char *)malloc(out_capacity);
    if (!out)
        return NULL;

    size_t i = 0;
    size_t j = 0;

    while (i < len)
    {
        uint32_t codepoint;
        uint16_t w1 = input[i++];

        if (w1 == 0)
            break;

        if (w1 >= 0xD800 && w1 <= 0xDBFF)
        {
            if (i < len)
            {
                uint16_t w2 = input[i];
                if (w2 >= 0xDC00 && w2 <= 0xDFFF)
                {
                    i++;
                    codepoint = 0x10000 + (((w1 - 0xD800) << 10) | (w2 - 0xDC00));
                }
                else
                {
                    codepoint = 0xFFFD;
                }
            }
            else
            {
                codepoint = 0xFFFD;
            }
        }
        else if (w1 >= 0xDC00 && w1 <= 0xDFFF)
        {
            codepoint = 0xFFFD;
        }
        else
        {
            codepoint = w1;
        }

        if (codepoint <= 0x7F)
        {
            out[j++] = (char)codepoint;
        }
        else if (codepoint <= 0x7FF)
        {
            out[j++] = (char)(0xC0 | (codepoint >> 6));
            out[j++] = (char)(0x80 | (codepoint & 0x3F));
        }
        else if (codepoint <= 0xFFFF)
        {
            out[j++] = (char)(0xE0 | (codepoint >> 12));
            out[j++] = (char)(0x80 | ((codepoint >> 6) & 0x3F));
            out[j++] = (char)(0x80 | (codepoint & 0x3F));
        }
        else
        {
            out[j++] = (char)(0xF0 | (codepoint >> 18));
            out[j++] = (char)(0x80 | ((codepoint >> 12) & 0x3F));
            out[j++] = (char)(0x80 | ((codepoint >> 6) & 0x3F));
            out[j++] = (char)(0x80 | (codepoint & 0x3F));
        }
    }

    out[j] = '\0';
    return out;
}

char *cdr_string_to_utf8(const CDR_String *str, int *out_needs_free)
{
    if (out_needs_free)
        *out_needs_free = 0;

    if (!str)
        return NULL;

    if (str->type == CDR_UTF_8)
    {
        return str->string_utf8;
    }

    if (str->type == CDR_UTF_16_LE)
    {
        char *converted = cdr_utf16le_to_utf8(str->string_utf16, str->string_utf16_size);
        if (converted && out_needs_free)
            *out_needs_free = 1;
        return converted;
    }

    return NULL;
}

void cdr_string_debug_print(const char *label, const CDR_String *str)
{
    int needs_free = 0;
    char *utf8 = cdr_string_to_utf8(str, &needs_free);

    if (utf8)
    {
        printf("%s: %s\n", label, utf8);
        if (needs_free)
            free(utf8);
    }
    else
    {
        printf("%s: (null)\n", label ? label : "(null)");
    }
}


double cdr_string_to_double(const char *s)
{
    char *end;
    double v;

    if (!s)
        return 0.0;

    v = strtod(s, &end);

    if (end == s)
        return 0.0; /* conversion failed */

    return v;
}

float cdr_string_to_float(const char *s)
{
    char *end;
    float v;

    if (!s)
        return 0.0f;

    v = strtof(s, &end);

    if (end == s)
        return 0.0f;

    return v;
}

int cdr_string_to_int(const char *s)
{
    char *end;
    long v;

    if (!s)
        return 0;

    v = strtol(s, &end, 10);

    if (end == s)
        return 0;

    return (int)v;
}
