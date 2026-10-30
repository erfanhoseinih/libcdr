#include <stdlib.h>
#include "cdr.h"
#include "context.h"

#include <sys/stat.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#include "cdr.h"

#include "zip.h"
#include "detect.h"
#include "parser.h"
#include "io.h"
#include "builder.h"

static int cdr_read(CDR *cdr)
{

    if (!cdr)
        return -1;

    cdr_detect_format(cdr);

    if (cdr->context->format == CDR_FORMAT_ZIP)
    {
        cdr_zip_open_file(&cdr->context->source.archive, cdr->file->fp);
    }

    if (cdr->context->format == CDR_FORMAT_RIFF)
    {
        cdr_io_read_file(cdr->file, &cdr->context->source.raw);
    }

    if (cdr->context->format == CDR_FORMAT_WL)
    {
        cdr_io_read_file(cdr->file, &cdr->context->source.raw);
    }

    cdr_detect_version(cdr);

    cdr_parser(cdr);

    cdr_builder(cdr);

    return 0;
}

int cdr_load(CDR *cdr, const char *path)
{
    if (!cdr || !path)
        return -1;

    if (cdr_open(cdr, path) != 0)
        return -1;

    if (cdr_read(cdr) != 0)
    {
        cdr_close(cdr);
        return -1;
    }

    return 0;
}
