#include "palette.h"

const CDR_Palette *cdr_palette_get(uint16_t fixed_id)
{
    if (fixed_id == CDR_PALETTE_NO_ID)      /* "no id" is not a key: use cdr_palette_get_by_guid() */
        return NULL;
    for (size_t i = 0; i < cdr_palette_count; i++) {
        if (cdr_palettes[i]->fixed_id == fixed_id)
            return cdr_palettes[i];
    }
    return NULL;
}

static int guid_char(const char **p)
{
    while (**p == '{' || **p == '}')
        (*p)++;
    int ch = (unsigned char)**p;
    if (ch == 0)
        return 0;
    (*p)++;
    return (ch >= 'A' && ch <= 'Z') ? ch + ('a' - 'A') : ch;
}

const CDR_Palette *cdr_palette_get_by_guid(const char *guid)
{
    if (!guid)
        return NULL;
    for (size_t i = 0; i < cdr_palette_count; i++) {
        const char *a = guid, *b = cdr_palettes[i]->guid;
        if (!b)
            continue;
        int ca, cb;
        do {
            ca = guid_char(&a);
            cb = guid_char(&b);
        } while (ca == cb && ca != 0);
        if (ca == cb)
            return cdr_palettes[i];
    }
    return NULL;
}

const CDR_Palette_Color *cdr_palette_find(const CDR_Palette *pal, uint16_t color_id)
{
    if (!pal || !pal->colors)
        return NULL;

    size_t lo = 0, hi = pal->count;
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        if (pal->colors[mid].id < color_id)
            lo = mid + 1;
        else
            hi = mid;
    }

    if (lo < pal->count && pal->colors[lo].id == color_id)
        return &pal->colors[lo];
    return NULL;
}