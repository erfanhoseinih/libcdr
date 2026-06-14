#include "cdr.h"
#include "io.h"

#include <errno.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

CDR_File *cdr_io_open(const char *path)
{
    if (!path)
    {
        fprintf(stderr, "cdr_io_open: path is NULL\n");
        return NULL;
    }

    CDR_File *file = calloc(1, sizeof(CDR_File));
    if (!file)
    {
        fprintf(stderr, "cdr_io_open: memory allocation failed\n");
        return NULL;
    }

    file->fp = fopen(path, "rb");
    if (!file->fp)
    {
        fprintf(stderr,
                "cdr_io_open: failed to open file '%s' : %s (errno=%d)\n",
                path,
                strerror(errno),
                errno);

        free(file);
        return NULL;
    }

    return file;
}

size_t cdr_io_file_size(CDR_File *file)
{

    long pos = ftell(file->fp);

    fseek(file->fp, 0, SEEK_END);
    long size = ftell(file->fp);

    fseek(file->fp, pos, SEEK_SET);

    if (size < 0)
        return 0;

    return (size_t)size;
}

int cdr_io_read_file(CDR_File *file, CDR_Buffer *out)
{
    size_t size = cdr_io_file_size(file);

    if (size == 0)
        return 1;

    out->data = malloc(size);
    if (!out->data)
        return 1;

    out->size = fread(out->data, 1, size, file->fp);

    if (out->size != size)
    {
        free(out->data);
        return 1;
    }

    return 0;
}

int cdr_io_write_file(CDR_File *file, const CDR_Buffer *in)
{
    if (!file->fp || !in || !in->data || in->size == 0)
        return 1;

    size_t written = fwrite(in->data, 1, in->size, file->fp);
    if (written != in->size)
        return 1;

    if (fflush(file->fp) != 0)
        return 1;

    return 0;
}

int cdr_io_read_range(CDR_File *file, CDR_Buffer *out, size_t offset, size_t size)
{
    if (fseek(file->fp, offset, SEEK_SET) != 0)
        return 1;

    out->data = malloc(size);
    if (!out->data)
        return 1;

    out->size = fread(out->data, 1, size, file->fp);

    if (out->size != size)
    {
        free(out->data);
        return 1;
    }

    return 0;
}

void cdr_io_free(CDR_Buffer *file)
{
    if (file->data)
    {
        free(file->data);
        file->data = NULL;
    }

    file->size = 0;
}

int cdr_io_write_buffer_to_path(const char *path, const CDR_Buffer *buf)
{
    CDR_File *file;
    file->fp = fopen(path, "wb");
    if (!file->fp)
    {
        perror("fopen");
        return -1;
    }

    if (cdr_io_write_file(file, buf) != 0)
    {
        fprintf(stderr, "write failed: %s\n", path);
        fclose(file->fp);
        return -1;
    }

    fclose(file->fp);
    return 0;
}