// #ifndef CDR_ZIP_H
// #define CDR_ZIP_H

// #include "cdr.h"

// /* opaque zip handle */
// typedef struct CDR_Zip CDR_Zip;

// typedef struct
// {
//     CDR_Zip *handle;
//     int num_entries;

// } CDR_Zip_Archive;

// /* open zip archive */
// int cdr_zip_open(
//     CDR_Zip_Archive *archive,
//     const char *path);

// /* open zip archive from FILE* */
// int cdr_zip_open_file(
//     CDR_Zip_Archive *archive,
//     FILE *fp);

// /* get number of entries */
// int cdr_zip_num_entries(
//     CDR_Zip_Archive *archive);

// /* read a file from zip archive */
// int cdr_zip_read_file(
//     CDR_Zip_Archive *archive,
//     const char *name,
//     CDR_Buffer *buffer);

// /* get entry name by index */
// const char *cdr_zip_get_name(
//     CDR_Zip_Archive *archive,
//     int index);

// /* close zip archive */
// int cdr_zip_close(
//     CDR_Zip_Archive *archive);

// #endif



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

/* ---------------------------------------------------------------------
 * Read API (existing)
 * ------------------------------------------------------------------- */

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

/* locate an entry by name, returns index or -1 if not found */
int cdr_zip_find_entry(
    CDR_Zip_Archive *archive,
    const char *name);

/* read an entry by index into a freshly allocated CDR_Buffer */
int cdr_zip_read_entry(
    CDR_Zip_Archive *archive,
    int index,
    CDR_Buffer *buffer);

/* read a file from zip archive by name */
int cdr_zip_read_file(
    CDR_Zip_Archive *archive,
    const char *name,
    CDR_Buffer *buffer);

/* extract every entry in the archive to out_dir, preserving entry names */
int cdr_zip_extract_all(
    CDR_Zip_Archive *archive,
    const char *out_dir);

/* get entry name by index */
const char *cdr_zip_get_name(
    CDR_Zip_Archive *archive,
    int index);

/* ---------------------------------------------------------------------
 * Write API (new)
 * ------------------------------------------------------------------- */

/* create a new zip archive on disk for writing */
int cdr_zip_create(
    CDR_Zip_Archive *archive,
    const char *path);

/* add an in-memory buffer as a named entry to a write-mode archive */
int cdr_zip_add_entry(
    CDR_Zip_Archive *archive,
    const char *name,
    const void *data,
    size_t size);

/* add a file straight from disk as a named entry to a write-mode archive */
int cdr_zip_add_file(
    CDR_Zip_Archive *archive,
    const char *name,
    const char *file_path);

/* flush the central directory without closing the archive/handle */
int cdr_zip_finalize(
    CDR_Zip_Archive *archive);

/* ---------------------------------------------------------------------
 * Common
 * ------------------------------------------------------------------- */

/* close archive (finalizes automatically if it was opened for writing) */
int cdr_zip_close(
    CDR_Zip_Archive *archive);

#endif