
#ifndef CDR_RIFF_READER_H
#define CDR_RIFF_READER_H

#include "riff_types.h"

int cdr_riff_open(CDR_Riff *riff, const char *path);

int cdr_riff_decode(CDR_Riff *riff, CDR_Buffer buffer);

int cdr_riff_decode_with_sizes(
    CDR_Riff *riff,
    CDR_Buffer buffer,
    uint32_t *riff_sizes);

#endif