#ifndef CDR_PALETTE_H
#define CDR_PALETTE_H

#include <stddef.h>
#include <stdint.h>

 

/* ---------------------------------------------------------------------
 * One color. All values that the source XML had are stored as-is;
 * `flags` says which of them are valid. Nothing is derived at build time.
 * ------------------------------------------------------------------- */
enum {
    CDR_PC_CMYK = 1 << 0,   /* c,m,y,k valid */
    CDR_PC_LAB  = 1 << 1,   /* lab_l, lab_a, lab_b valid */
    CDR_PC_RGB  = 1 << 2    /* r,g,b valid (sRGB) */
};

typedef struct {
    uint16_t    id;                   /* fixedID inside the palette (NOT contiguous) */
    uint8_t     flags;                /* CDR_PC_* */
    uint8_t     r, g, b;              /* sRGB 0..255 */
    uint8_t     c, m, y, k;           /* 0..100 */
    float       lab_l, lab_a, lab_b;  /* CIELAB, D50 white */
    const char *name;                 /* "PANTONE Yellow C", NULL if the palette has no names */
} CDR_Palette_Color;

/* ---------------------------------------------------------------------
 * One palette
 * ------------------------------------------------------------------- */
typedef enum {
    CDR_PAL_SPOT = 0,        /* named spot colors (Pantone, HKS, Toyo, ...) -> PDF Separation */
    CDR_PAL_PROCESS_CMYK,    /* process colors, CMYK is the main value        */
    CDR_PAL_PROCESS_RGB,     /* process colors, RGB is the main value         */
    CDR_PAL_GRAY256,         /* formula: K = round(100 * (1 - id/255))        */
    CDR_PAL_GRAY100          /* formula: K = id                                */
} CDR_Palette_Kind;

/* fixed_id of palettes whose XML has no fixedID (they are found by guid only) */
#define CDR_PALETTE_NO_ID 0xFFFFu

typedef struct {
    uint16_t                 fixed_id;   /* the palette_id stored in the CDR fill, or CDR_PALETTE_NO_ID */
    CDR_Palette_Kind         kind;
    const char              *name;       /* "PANTONE+ Solid Coated" */
    const CDR_Palette_Color *colors;     /* sorted by id; NULL for formula palettes */
    size_t                   count;
    const char              *guid;       /* lowercase, no braces: "fc6ccd74-10a8-4152-8901-a51facb47785"; may be NULL */
} CDR_Palette;

/* ---------------------------------------------------------------------
 * Registry (defined in the generated palette_data.c)
 * ------------------------------------------------------------------- */
extern const CDR_Palette *const cdr_palettes[];
extern const size_t             cdr_palette_count;

/* NULL if the palette id is unknown. If several palettes share the same fixedID
 * (e.g. "PANTONE+ Solid Coated" and the older "PANTONE solid coated") the first one in
 * cdr_palettes[] wins; use cdr_palette_get_by_guid() to get a specific one. */
const CDR_Palette       *cdr_palette_get(uint16_t fixed_id);

/* guid text compare, case-insensitive, optional {braces} are ignored; NULL if not found */
const CDR_Palette       *cdr_palette_get_by_guid(const char *guid);

/* binary search by color id; NULL if not found or the palette is a formula palette */
const CDR_Palette_Color *cdr_palette_find(const CDR_Palette *pal, uint16_t color_id);

 


#define CDR_SHADES_OF_GRAY_COUNT 255
 



/*
palette id 
roland palette
*/
#define CDRPALETTELAB_COUNT 1342
 


/*

palette id 3
 no need to create palette for this just 35
*/


/*

palette id 9
palette color id 0 - 255 
*/

// static const CDR_Palette percentGray[100] = {
 

// }


/*

palette id 5
RGB Palette

*/


/*

palette id 25
pantone palette

*/

 




/*

palette id 14
pantone palette

*/






#endif /* CDR_PALETTE_H */