
#include <sys/stat.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#include "cdr.h"
#include "codec.h"
#include "zip.h"
#include "detect.h"
#include "decode.h"
#include "io.h"

int cdr_read(CDR *cdr)
{

    if (!cdr)
        return -1;

    cdr_detect_format(cdr);

    if (cdr->codec->format == CDR_FORMAT_ZIP)
    {
        cdr_zip_open_file(&cdr->codec->archive, cdr->file->fp);
    }

    if (cdr->codec->format == CDR_FORMAT_RIFF)
    {
        cdr_io_read_file(cdr->file, &cdr->codec->raw);
    }

    if (cdr->codec->format == CDR_FORMAT_WL)
    {
        cdr_io_read_file(cdr->file, &cdr->codec->raw);
    }

    cdr_detect_version(cdr);
 
    cdr_decode(cdr);

    return 0;
}
