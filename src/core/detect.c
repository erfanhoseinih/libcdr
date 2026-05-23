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
        cdr->format = CDR_FMT_RIFF;
    else if (n >= 2 && header[0] == 'P' && header[1] == 'K')
        cdr->format = CDR_FMT_ZIP;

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
            break;
        }
    }
}

int cdr_detect_version(CDR *cdr)
{
    if (!cdr)
        return -1;

    if (cdr->format == CDR_FMT_ZIP)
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
    else if (cdr->format == CDR_FMT_RIFF)
    {
        cdr_scan_version_buffer(cdr, &cdr->codec->raw);
    }

    return 0;
}
