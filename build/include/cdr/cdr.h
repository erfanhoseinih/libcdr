#ifndef CDR_H
#define CDR_H

#include <stdio.h>
#include <stdint.h>
#include <time.h>
#include <stdbool.h>

#include "document.h"
#include "page.h"
#include "layer.h"
#include "object.h"
#include "style.h"
#include "load.h"
#include "save.h"
#include "font.h"

typedef struct CDR_Context CDR_Context;
typedef struct tm CDR_Time;

typedef enum
{
    CDR_VER_UNKNOWN = 0,

    /* Original DOS/early Windows series */
    CDR_VER_100 = 100, /* CorelDRAW 1.0  (1989) */
    CDR_VER_200 = 200, /* CorelDRAW 2.0  (1991) */
    CDR_VER_300 = 300, /* CorelDRAW 3.0  (1992) */
    CDR_VER_400 = 400, /* CorelDRAW 4.0  (1993) */
    CDR_VER_500 = 500, /* CorelDRAW 5.0  (1994) */
    CDR_VER_600 = 600, /* CorelDRAW 6.0  (1996) */
    CDR_VER_700 = 700, /* CorelDRAW 7.0  (1997) */
    CDR_VER_800 = 800, /* CorelDRAW 8.0  (1998) */
    CDR_VER_900 = 900, /* CorelDRAW 9.0  (1999) */

    /* Windows modern integer versions */
    CDR_VER_1000 = 1000, /* CorelDRAW 10   (2000) */
    CDR_VER_1100 = 1100, /* CorelDRAW 11   (2002) */
    CDR_VER_1200 = 1200, /* CorelDRAW 12   (2003) */

    /* X-series (13–18) mapped to 1300–1800 */
    CDR_VER_1300 = 1300, /* CorelDRAW X3   (2005) */
    CDR_VER_1400 = 1400, /* CorelDRAW X4   (2008) */
    CDR_VER_1500 = 1500, /* CorelDRAW X5   (2010) */
    CDR_VER_1600 = 1600, /* CorelDRAW X6   (2012) */
    CDR_VER_1700 = 1700, /* CorelDRAW X7   (2014) */
    CDR_VER_1800 = 1800, /* CorelDRAW X8   (2016) */

    /* Year-based versions (19.x → 1900 … 27.x → 2700) */
    CDR_VER_1900 = 1900, /* CorelDRAW 2017 */
    CDR_VER_2000 = 2000, /* CorelDRAW 2018 */
    CDR_VER_2100 = 2100, /* CorelDRAW 2019 */
    CDR_VER_2200 = 2200, /* CorelDRAW 2020 */
    CDR_VER_2300 = 2300, /* CorelDRAW 2021 */
    CDR_VER_2400 = 2400, /* CorelDRAW 2022 */
    CDR_VER_2500 = 2500, /* CorelDRAW 2023 */
    CDR_VER_2600 = 2600, /* CorelDRAW 2024 */
    CDR_VER_2700 = 2700  /* CorelDRAW 2025 */
} CDR_Version;

typedef struct
{
    uint8_t *data;
    size_t size;
} CDR_Buffer;

typedef struct
{
    FILE *fp;             // file pointer
    const char *path;     // full path (immutable)
    const char *filename; // filename only (immutable)
    CDR_Buffer raw;       // raw file
} CDR_File;

typedef struct CDR
{
    CDR_Version version;

    bool has_create_date;
    CDR_Time create_date;
    bool has_modify_date;
    CDR_Time modify_date;

    char *identifier;
    char *instance_id;
    char *document_id;

    int width;
    int height;

    char *title;
    bool has_author;
    char *author;

    CDR_Color_Mode color_mode;

    CDR_File *file;

    CDR_Context *context;

    size_t page_count;
    CDR_Page *pages;

    bool has_master_page;
    CDR_Page master_page;

} CDR;

void cdr_close(CDR *cdr);

int cdr_load(CDR *cdr, const char *path);

int cdr_open(CDR *cdr, const char *path);

void cdr_destroy(CDR *cdr);

void cdr_print(CDR *cdr);

CDR *cdr_create(void);

int cdr_export_svg(CDR *cdr, const char *filename);

int cdr_export_pdf(CDR *cdr, const char *filename);

void cdr_debug_print(CDR *cdr);

char *cdr_path_without_ext(const char *path);

int cdr_debug_unzip(const char *input, const char *outdir);

#endif