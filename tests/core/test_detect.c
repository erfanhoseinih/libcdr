#include <stdio.h>
#include <string.h>
#include <assert.h>

#include "cdr.h"
#include "context/detect.h"
#include "zip.h"
#include "tokens.h"
#include "utils.h"
#include "io.h"
#include "detect.h"

/* -------------------------
   helpers
------------------------- */

static FILE *create_file_with_data(const unsigned char *data, size_t size)
{
    FILE *fp = tmpfile();
    fwrite(data, 1, size, fp);
    rewind(fp);
    return fp;
}


/* -------------------------
   test: cdr_detect_format
------------------------- */

void test_detect_format_riff()
{
    unsigned char header[8] = {'R','I','F','F',0,0,0,0};

    CDR cdr = {0};
    CDR_File file = {0};

    file.fp = create_file_with_data(header, sizeof(header));
    cdr.file = &file;

    cdr_detect_format(&cdr);

    assert(cdr.codec->format == CDR_FORMAT_RIFF);

    fclose(file.fp);
}


void test_detect_format_zip()
{
    unsigned char header[8] = {'P','K',3,4,0,0,0,0};

    CDR cdr = {0};
    CDR_File file = {0};

    file.fp = create_file_with_data(header, sizeof(header));
    cdr.file = &file;

    cdr_detect_format(&cdr);

    assert(cdr.codec->format == CDR_FORMAT_ZIP);

    fclose(file.fp);
}


/* -------------------------
   test: cdr_get_version
------------------------- */

void test_get_version_basic()
{
    unsigned char buf[] = {
        'V','R','S','N',
        0,0,0,4,
        0,0,10,100
    };

    int version = 0;

    int r = cdr_get_version(buf, &version);

    assert(r == 0);
    assert(version == 2660);
}


void test_get_version_size16()
{
    unsigned char buf[32] = {
        'V','R','S','N',
        0,0,0,16,
        0,0,0,0,0,0,0,0,
        0,0,10,200
    };

    int version = 0;

    int r = cdr_get_version(buf, &version);

    assert(r == 0);
    assert(version == 2760);
}


/* -------------------------
   test: cdr_detect_version
   RIFF mode
------------------------- */

void test_detect_version_riff()
{
    unsigned char data[] = {
        1,2,3,4,
        'V','R','S','N',
        0,0,0,4,
        0,0,0,50
    };

    CDR_Buffer raw = {0};
    raw.data = data;
    raw.size = sizeof(data);

    CDR_Context context = {0};
    context.raw = raw;

    CDR cdr = {0};
    cdr.context = &context;
    cdr.context->format = CDR_FORMAT_RIFF;

    cdr_detect_version(&cdr);

    assert(cdr.version == 50);
}


 