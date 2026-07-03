// #include <stdlib.h>
// #include <string.h>
// #include <stdio.h>

// #include "miniz.h"
// #include "zip.h"

// struct CDR_Zip
// {
//     mz_zip_archive mz;
// };

// int cdr_zip_find_entry(CDR_Zip_Archive *archive, const char *name)
// {
//     if (!archive || !archive->handle || !name)
//         return -1;

//     CDR_Zip *zip = archive->handle;
//     int index = mz_zip_reader_locate_file(&zip->mz, name, NULL, 0);
//     return (index >= 0) ? index : -1;
// }

// int cdr_zip_read_entry(CDR_Zip_Archive *archive, int index, CDR_Buffer *buffer)
// {
//     if (!archive || !archive->handle || !buffer)
//         return -1;

//     CDR_Zip *zip = archive->handle;
//     size_t size = 0;

//     void *data = mz_zip_reader_extract_to_heap(&zip->mz, index, &size, 0);
//     if (!data)
//         return -1;

//     buffer->data = data;
//     buffer->size = size;
//     return 0;
// }

// int cdr_zip_extract_all(CDR_Zip_Archive *archive, const char *out_dir)
// {
//     if (!archive || !archive->handle || !out_dir)
//         return -1;

//     CDR_Zip *zip = archive->handle;
//     int count = (int)mz_zip_reader_get_num_files(&zip->mz);

//     for (int i = 0; i < count; i++)
//     {
//         mz_zip_archive_file_stat st;
//         if (!mz_zip_reader_file_stat(&zip->mz, i, &st))
//             return -1;

//         if (!mz_zip_reader_extract_to_file(&zip->mz, i, st.m_filename, 0))
//             return -1;
//     }

//     return 0;
// }

// int cdr_zip_open(
//     CDR_Zip_Archive *archive,
//     const char *path)
// {
//     if (!archive || !path)
//         return -1;

//     CDR_Zip *zip = malloc(sizeof(CDR_Zip));
//     if (!zip)
//         return -1;

//     memset(zip, 0, sizeof(CDR_Zip));

//     if (!mz_zip_reader_init_file(&zip->mz, path, 0))
//     {
//         free(zip);
//         return -1;
//     }

//     archive->handle = zip;
//     archive->num_entries =
//         (int)mz_zip_reader_get_num_files(&zip->mz);

//     return 0;
// }

// int cdr_zip_open_file(
//     CDR_Zip_Archive *archive,
//     FILE *fp)
// {
//     if (!archive || !fp)
//         return -1;

//     CDR_Zip *zip = malloc(sizeof(CDR_Zip));
//     if (!zip)
//         return -1;

//     memset(zip, 0, sizeof(CDR_Zip));

//     if (!mz_zip_reader_init_cfile(&zip->mz, fp, 0, 0))
//     {
//         free(zip);
//         return -1;
//     }

//     archive->handle = zip;

//     archive->num_entries =
//         (int)mz_zip_reader_get_num_files(&zip->mz);

//     return 0;
// }

// int cdr_zip_num_entries(
//     CDR_Zip_Archive *archive)
// {
//     if (!archive)
//         return -1;

//     return archive->num_entries;
// }

// int cdr_zip_read_file(
//     CDR_Zip_Archive *archive,
//     const char *name,
//     CDR_Buffer *buffer)
// {
//     if (!archive || !archive->handle || !name || !buffer)
//         return -1;

//     CDR_Zip *zip = archive->handle;

//     int index = mz_zip_reader_locate_file(
//         &zip->mz,
//         name,
//         NULL,
//         0);

//     if (index < 0)
//         return -1;

//     size_t size = 0;

//     void *data =
//         mz_zip_reader_extract_to_heap(
//             &zip->mz,
//             index,
//             &size,
//             0);

//     if (!data)
//         return -1;

//     buffer->data = data;
//     buffer->size = size;

//     return 0;
// }

// const char *cdr_zip_get_name(
//     CDR_Zip_Archive *archive,
//     int index)
// {
//     static char name[512];

//     if (!archive || !archive->handle)
//         return NULL;

//     CDR_Zip *zip = archive->handle;

//     if (!mz_zip_reader_get_filename(
//             &zip->mz,
//             index,
//             name,
//             sizeof(name)))
//         return NULL;

//     return name;
// }

// int cdr_zip_close(
//     CDR_Zip_Archive *archive)
// {
//     if (!archive || !archive->handle)
//         return -1;

//     CDR_Zip *zip = archive->handle;

//     mz_zip_reader_end(&zip->mz);

//     free(zip);

//     archive->handle = NULL;
//     archive->num_entries = 0;

//     return 0;
// }

















#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#include "miniz.h"
#include "zip.h"

typedef enum
{
    CDR_ZIP_MODE_NONE = 0,
    CDR_ZIP_MODE_READ,
    CDR_ZIP_MODE_WRITE
} CDR_Zip_Mode;

struct CDR_Zip
{
    mz_zip_archive mz;
    CDR_Zip_Mode mode;
};

/* ---------------------------------------------------------------------
 * Read API
 * ------------------------------------------------------------------- */

int cdr_zip_find_entry(CDR_Zip_Archive *archive, const char *name)
{
    if (!archive || !archive->handle || !name)
        return -1;

    CDR_Zip *zip = archive->handle;
    if (zip->mode != CDR_ZIP_MODE_READ)
        return -1;

    int index = mz_zip_reader_locate_file(&zip->mz, name, NULL, 0);
    return (index >= 0) ? index : -1;
}

int cdr_zip_read_entry(CDR_Zip_Archive *archive, int index, CDR_Buffer *buffer)
{
    if (!archive || !archive->handle || !buffer)
        return -1;

    CDR_Zip *zip = archive->handle;
    if (zip->mode != CDR_ZIP_MODE_READ)
        return -1;

    size_t size = 0;
    void *data = mz_zip_reader_extract_to_heap(&zip->mz, (mz_uint)index, &size, 0);
    if (!data)
        return -1;

    buffer->data = data;
    buffer->size = size;
    return 0;
}

int cdr_zip_extract_all(CDR_Zip_Archive *archive, const char *out_dir)
{
    if (!archive || !archive->handle || !out_dir)
        return -1;

    CDR_Zip *zip = archive->handle;
    if (zip->mode != CDR_ZIP_MODE_READ)
        return -1;

    int count = (int)mz_zip_reader_get_num_files(&zip->mz);

    for (int i = 0; i < count; i++)
    {
        mz_zip_archive_file_stat st;
        if (!mz_zip_reader_file_stat(&zip->mz, (mz_uint)i, &st))
            return -1;

        /* NOTE: st.m_filename is used as-is as the output path. If entries
         * can contain subdirectories or ".." components, sanitize/join
         * against out_dir before extracting to avoid path traversal. */
        if (!mz_zip_reader_extract_to_file(&zip->mz, (mz_uint)i, st.m_filename, 0))
            return -1;
    }

    return 0;
}

int cdr_zip_open(
    CDR_Zip_Archive *archive,
    const char *path)
{
    if (!archive || !path)
        return -1;

    CDR_Zip *zip = malloc(sizeof(CDR_Zip));
    if (!zip)
        return -1;

    memset(zip, 0, sizeof(CDR_Zip));

    if (!mz_zip_reader_init_file(&zip->mz, path, 0))
    {
        free(zip);
        return -1;
    }

    zip->mode = CDR_ZIP_MODE_READ;

    archive->handle = zip;
    archive->num_entries = (int)mz_zip_reader_get_num_files(&zip->mz);

    return 0;
}

int cdr_zip_open_file(
    CDR_Zip_Archive *archive,
    FILE *fp)
{
    if (!archive || !fp)
        return -1;

    CDR_Zip *zip = malloc(sizeof(CDR_Zip));
    if (!zip)
        return -1;

    memset(zip, 0, sizeof(CDR_Zip));

    if (!mz_zip_reader_init_cfile(&zip->mz, fp, 0, 0))
    {
        free(zip);
        return -1;
    }

    zip->mode = CDR_ZIP_MODE_READ;

    archive->handle = zip;
    archive->num_entries = (int)mz_zip_reader_get_num_files(&zip->mz);

    return 0;
}

int cdr_zip_num_entries(
    CDR_Zip_Archive *archive)
{
    if (!archive)
        return -1;

    return archive->num_entries;
}

int cdr_zip_read_file(
    CDR_Zip_Archive *archive,
    const char *name,
    CDR_Buffer *buffer)
{
    if (!archive || !archive->handle || !name || !buffer)
        return -1;

    CDR_Zip *zip = archive->handle;
    if (zip->mode != CDR_ZIP_MODE_READ)
        return -1;

    int index = mz_zip_reader_locate_file(&zip->mz, name, NULL, 0);
    if (index < 0)
        return -1;

    size_t size = 0;
    void *data = mz_zip_reader_extract_to_heap(&zip->mz, (mz_uint)index, &size, 0);
    if (!data)
        return -1;

    buffer->data = data;
    buffer->size = size;

    return 0;
}

const char *cdr_zip_get_name(
    CDR_Zip_Archive *archive,
    int index)
{
    static char name[512];

    if (!archive || !archive->handle)
        return NULL;

    CDR_Zip *zip = archive->handle;
    if (zip->mode != CDR_ZIP_MODE_READ)
        return NULL;

    if (!mz_zip_reader_get_filename(&zip->mz, (mz_uint)index, name, sizeof(name)))
        return NULL;

    return name;
}

/* ---------------------------------------------------------------------
 * Write API
 * ------------------------------------------------------------------- */

int cdr_zip_create(
    CDR_Zip_Archive *archive,
    const char *path)
{
    if (!archive || !path)
        return -1;

    CDR_Zip *zip = malloc(sizeof(CDR_Zip));
    if (!zip)
        return -1;

    memset(zip, 0, sizeof(CDR_Zip));

    if (!mz_zip_writer_init_file(&zip->mz, path, 0))
    {
        free(zip);
        return -1;
    }

    zip->mode = CDR_ZIP_MODE_WRITE;

    archive->handle = zip;
    archive->num_entries = 0;

    return 0;
}

int cdr_zip_add_entry(
    CDR_Zip_Archive *archive,
    const char *name,
    const void *data,
    size_t size)
{
    if (!archive || !archive->handle || !name)
        return -1;

    if (!data && size > 0)
        return -1;

    CDR_Zip *zip = archive->handle;
    if (zip->mode != CDR_ZIP_MODE_WRITE)
        return -1;

    /* miniz is fine with a NULL/zero-size buffer for empty files, but be
     * explicit rather than relying on that behavior. */
    static const unsigned char empty = 0;
    const void *ptr = (size > 0) ? data : &empty;

    if (!mz_zip_writer_add_mem(&zip->mz, name, ptr, size, MZ_DEFAULT_COMPRESSION))
        return -1;

    archive->num_entries++;
    return 0;
}

int cdr_zip_add_file(
    CDR_Zip_Archive *archive,
    const char *name,
    const char *file_path)
{
    if (!archive || !archive->handle || !name || !file_path)
        return -1;

    CDR_Zip *zip = archive->handle;
    if (zip->mode != CDR_ZIP_MODE_WRITE)
        return -1;

    if (!mz_zip_writer_add_file(&zip->mz, name, file_path, NULL, 0, MZ_DEFAULT_COMPRESSION))
        return -1;

    archive->num_entries++;
    return 0;
}

int cdr_zip_finalize(
    CDR_Zip_Archive *archive)
{
    if (!archive || !archive->handle)
        return -1;

    CDR_Zip *zip = archive->handle;
    if (zip->mode != CDR_ZIP_MODE_WRITE)
        return -1;

    if (!mz_zip_writer_finalize_archive(&zip->mz))
        return -1;

    return 0;
}

/* ---------------------------------------------------------------------
 * Common
 * ------------------------------------------------------------------- */

int cdr_zip_close(
    CDR_Zip_Archive *archive)
{
    if (!archive || !archive->handle)
        return -1;

    CDR_Zip *zip = archive->handle;
    int rc = 0;

    if (zip->mode == CDR_ZIP_MODE_WRITE)
    {
        if (!mz_zip_writer_finalize_archive(&zip->mz))
            rc = -1;
        if (!mz_zip_writer_end(&zip->mz))
            rc = -1;
    }
    else if (zip->mode == CDR_ZIP_MODE_READ)
    {
        if (!mz_zip_reader_end(&zip->mz))
            rc = -1;
    }

    free(zip);

    archive->handle = NULL;
    archive->num_entries = 0;

    return rc;
}