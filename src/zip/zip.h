#ifndef CDR_ZIP_H
#define CDR_ZIP_H

#include "cdr.h"

/* opaque zip handle */
typedef struct CDR_Zip CDR_Zip;

typedef struct
{
    CDR_Zip *handle;
    int num_entries;

} CDR_Zip_Archive;

/* open zip archive */
int cdr_zip_open(
    CDR_Zip_Archive *archive,
    const char *path);

/* open zip archive from FILE* */
int cdr_zip_open_file(
    CDR_Zip_Archive *archive,
    FILE *fp);

/* get number of entries */
int cdr_zip_num_entries(
    CDR_Zip_Archive *archive);

/* read a file from zip archive */
int cdr_zip_read_file(
    CDR_Zip_Archive *archive,
    const char *name,
    CDR_Buffer *buffer);

/* get entry name by index */
const char *cdr_zip_get_name(
    CDR_Zip_Archive *archive,
    int index);

/* close zip archive */
int cdr_zip_close(
    CDR_Zip_Archive *archive);

#endif
