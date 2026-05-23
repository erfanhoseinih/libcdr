#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#include "miniz.h"
#include "zip.h"

struct CDR_Zip
{
    mz_zip_archive mz;
};

int cdr_zip_find_entry(CDR_Zip_Archive *archive, const char *name)
{
    if (!archive || !archive->handle || !name)
        return -1;

    CDR_Zip *zip = archive->handle;
    int index = mz_zip_reader_locate_file(&zip->mz, name, NULL, 0);
    return (index >= 0) ? index : -1;
}

int cdr_zip_read_entry(CDR_Zip_Archive *archive, int index, CDR_Buffer *buffer)
{
    if (!archive || !archive->handle || !buffer)
        return -1;

    CDR_Zip *zip = archive->handle;
    size_t size = 0;

    void *data = mz_zip_reader_extract_to_heap(&zip->mz, index, &size, 0);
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
    int count = (int)mz_zip_reader_get_num_files(&zip->mz);

    for (int i = 0; i < count; i++)
    {
        mz_zip_archive_file_stat st;
        if (!mz_zip_reader_file_stat(&zip->mz, i, &st))
            return -1;

        if (!mz_zip_reader_extract_to_file(&zip->mz, i, st.m_filename, 0))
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

    archive->handle = zip;
    archive->num_entries =
        (int)mz_zip_reader_get_num_files(&zip->mz);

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

    archive->handle = zip;

    archive->num_entries =
        (int)mz_zip_reader_get_num_files(&zip->mz);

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

    int index = mz_zip_reader_locate_file(
        &zip->mz,
        name,
        NULL,
        0);

    if (index < 0)
        return -1;

    size_t size = 0;

    void *data =
        mz_zip_reader_extract_to_heap(
            &zip->mz,
            index,
            &size,
            0);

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

    if (!mz_zip_reader_get_filename(
            &zip->mz,
            index,
            name,
            sizeof(name)))
        return NULL;

    return name;
}

int cdr_zip_close(
    CDR_Zip_Archive *archive)
{
    if (!archive || !archive->handle)
        return -1;

    CDR_Zip *zip = archive->handle;

    mz_zip_reader_end(&zip->mz);

    free(zip);

    archive->handle = NULL;
    archive->num_entries = 0;

    return 0;
}
