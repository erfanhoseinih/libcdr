#include <stdint.h>
#include <stdlib.h>

#include "miniz.h"
#include "deflate.h"

int cdr_deflate_decompress(
    const uint8_t *input,
    size_t input_size,
    uint8_t **output,
    size_t *output_size)
{
    if (!input || !output || !output_size)
        return -1;

    z_stream strm;
    memset(&strm, 0, sizeof(strm));

    if (inflateInit(&strm) != Z_OK)
        return -1;

    strm.next_in  = (Bytef *)input;
    strm.avail_in = input_size;

    size_t capacity = input_size * 4;
    if (capacity < 1024)
        capacity = 1024;

    uint8_t *out = malloc(capacity);
    if (!out)
    {
        inflateEnd(&strm);
        return -1;
    }

    strm.next_out  = out;
    strm.avail_out = capacity;

    int ret;
    while ((ret = inflate(&strm, Z_NO_FLUSH)) == Z_OK)
    {
        if (strm.avail_out == 0)
        {
            capacity *= 2;
            uint8_t *tmp = realloc(out, capacity);
            if (!tmp)
            {
                free(out);
                inflateEnd(&strm);
                return -1;
            }
            out = tmp;
            strm.next_out  = out + strm.total_out;
            strm.avail_out = capacity - strm.total_out;
        }
    }

    if (ret != Z_STREAM_END)
    {
        free(out);
        inflateEnd(&strm);
        return -1;
    }

    *output_size = strm.total_out;
    *output = out;

    inflateEnd(&strm);
    return 0;
}
