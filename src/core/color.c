

#include "string.h"
#include "stdio.h"

#include "color.h"

int cdr_hex_to_color(const char *hex, CDR_Color *out)
{
    unsigned int r, g, b;

    if (!hex || !out)
        return 0;

    if (hex[0] == '#')
        hex++;

    if (strlen(hex) != 6)
        return 0;

    if (sscanf(hex, "%02x%02x%02x", &r, &g, &b) != 3)
        return 0;

    out->type = CDR_PAINT_SOLID;
    out->r = (unsigned char)r;
    out->g = (unsigned char)g;
    out->b = (unsigned char)b;
    out->a = 255;

    return 1;
}