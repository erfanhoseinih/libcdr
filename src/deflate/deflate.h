#ifndef CDR_DEFLATE_H
#define CDR_DEFLATE_H

#include <stddef.h>
#include <stdint.h>

 
int cdr_deflate_decompress(
    const uint8_t *input,
    size_t input_size,
    uint8_t **output,
    size_t *output_size);

#endif
