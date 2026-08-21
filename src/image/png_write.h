 
#ifndef CDR_PNG_WRITE_H
#define CDR_PNG_WRITE_H

#include <stddef.h>
#include <stdbool.h>
 
 
typedef void (*CDR_PNG_Write_Func)(void *context, const void *data, size_t size);

 
bool cdr_png_write_to_func(CDR_PNG_Write_Func func, void *context,
                            int width, int height, int channels,
                            const unsigned char *pixels, int stride_bytes);
 

#endif /* CDR_PNG_WRITE_H */