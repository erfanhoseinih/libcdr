#include <string.h>

#include "cdr.h"
#include "codec.h"
#include "zip.h"
#include "tokens.h"
#include "utils.h"
#include "io.h"

int cdr_detect_format(CDR *cdr)
{
    unsigned char header[8];
    size_t n;

    n = fread(header, 1, sizeof(header), cdr->file->fp);

    rewind(cdr->file->fp);

    if (n >= 4 && memcmp(header, CDR_MAGIC_RIFF, 4) == 0)
        cdr->codec->format = CDR_FORMAT_RIFF;
    else if (n >= 2 && memcmp(header, CDR_MAGIC_ZIP, 2) == 0)
        cdr->codec->format = CDR_FORMAT_ZIP;
    else if (n >= 2 && memcmp(header, CDR_MAGIC_WL, 2) == 0)
        cdr->codec->format = CDR_FORMAT_WL;
    return 0;
}

int cdr_get_version(unsigned char *buffer, int *version)
{
    if (CDR_MATCH4(buffer, CDR_CHUNK_VRSN))
    {
        uint32_t version_size;
        int version_offset = 0;

        memcpy(&version_size, buffer + 4, 4);

        if (version_size == 16)
            version_offset = 8;

        if (version_size > 4)
            version_size = 4;

        *version = cdr_read_int(buffer + 8 + version_offset, version_size);

        return 0;
    }

    return 1;
}

static void cdr_scan_version_buffer(CDR *cdr, CDR_Buffer *buffer)
{
    int version;

    for (size_t i = 0; i + 4 <= buffer->size; i++)
    {
        if (!cdr_get_version(buffer->data + i, &version))
        {
            cdr->version = version;
            cdr->codec->layout->version = version;
            break;
        }
    }
}

static void cdr_scan_version_wl(CDR *cdr, CDR_Buffer *buffer)
{
    cdr->version = cdr_read_int(buffer->data + 2, 2);
}

int cdr_detect_version(CDR *cdr)
{
    if (!cdr)
        return -1;

    if (cdr->codec->format == CDR_FORMAT_ZIP)
    {
        CDR_Buffer file = {0};

        /* try root.dat */
        if (!cdr_zip_read_file(&cdr->codec->archive, "content/root.dat", &file))
        {
            cdr_scan_version_buffer(cdr, &file);
            free(file.data);
        }
        /* fallback */
        else if (!cdr_zip_read_file(&cdr->codec->archive, "content/riffData.cdr", &file))
        {
            cdr_scan_version_buffer(cdr, &file);
            free(file.data);
        }
    }
    else if (cdr->codec->format == CDR_FORMAT_RIFF)
    {
        cdr_scan_version_buffer(cdr, &cdr->codec->raw);
    }
    else if (cdr->codec->format == CDR_FORMAT_WL)
    {
        cdr_scan_version_wl(cdr, &cdr->codec->raw);
    }

    return 0;
}
