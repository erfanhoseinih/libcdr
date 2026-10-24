#include <zip.h>
#include <sys/stat.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <wchar.h>

#include <stdint.h>
#include <stdio.h>

#include "parser.h"
#include "utils.h"
#include "tokens.h"
#include "context.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

const char *cdr_get_filename_from_path(const char *path)
{
    if (!path)
        return NULL;

    const char *slash1 = strrchr(path, '/');
    const char *slash2 = strrchr(path, '\\');

    const char *p = slash1;
    if (slash2 && (!p || slash2 > p))
        p = slash2;

    return p ? p + 1 : path;
}

uint32_t cdr_read_uint(const unsigned char *buf, int size)
{
    uint32_t value = 0;

    for (int i = 0; i < size; i++)
    {
        value |= ((uint32_t)buf[i]) << (8 * i);
    }

    return value;
}

int32_t cdr_read_int(const unsigned char *buf, int size)
{
    uint32_t raw = 0;
    for (int i = 0; i < size; i++)
        raw |= ((uint32_t)buf[i]) << (8 * i);

    uint32_t sign_bit = 1u << (8 * size - 1);
    if (raw & sign_bit)
        raw |= ~((sign_bit << 1) - 1);   

    return (int32_t)raw;
}

double cdr_read_double(const unsigned char *buf)
{
    double value;
    memcpy(&value, buf, 8);
    return value;
}


#define INITIAL_CAPACITY 4

  void *cdr_realloc_array(void *ptr, size_t new_count, size_t size)
{
    void *p = realloc(ptr, new_count * size);
    return p;
}

 char *cdr_strdup(const char *s)
{
    if (!s)
        return NULL;

    size_t len = strlen(s) + 1;
    char *d = malloc(len);

    if (!d)
        return NULL;

    memcpy(d, s, len);
    return d;
}

const char *cdr_path_basename(const char *path)
{
    const char *slash = strrchr(path, '/');
    return slash ? slash + 1 : path;
}



void cdr_guid_to_string(const uint8_t guid[16], char out[37])
{
    snprintf(out, 37,
        "%08X-%04X-%04X-%02X%02X-%02X%02X%02X%02X%02X%02X",
        ((uint32_t)guid[3] << 24) |
        ((uint32_t)guid[2] << 16) |
        ((uint32_t)guid[1] << 8)  |
        (uint32_t)guid[0],

        ((uint16_t)guid[5] << 8) |
        (uint16_t)guid[4],

        ((uint16_t)guid[7] << 8) |
        (uint16_t)guid[6],

        guid[8], guid[9],
        guid[10], guid[11], guid[12],
        guid[13], guid[14], guid[15]);
}
