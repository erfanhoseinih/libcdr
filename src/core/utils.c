#include <zip.h>
#include <sys/stat.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <wchar.h>

#include "parse.h"
#include "utils.h"
#include "tokens.h"
#include "codec.h"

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

uint32_t cdr_read_int(const unsigned char *buf, int size)
{
    uint32_t value = 0;

    for (int i = 0; i < size; i++)
    {
        value |= ((uint32_t)buf[i]) << (8 * i);
    }

    return value;
}

double cdr_read_double(const unsigned char *buf)
{
    double value;
    memcpy(&value, buf, 8);
    return value;
}
