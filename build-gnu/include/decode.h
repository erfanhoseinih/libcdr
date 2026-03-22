

#ifndef CDR_DECODE_H
#define CDR_DECODE_H

#include "structs.h"

void printRIFFChunk(CDR_Riff_Chunk chunk);

void printRIFFList(CDR_Riff_List list);

void free_chunk(CDR_Riff_Chunk *chunk);

int read_chunk(FILE *file, CDR_Riff_Chunk *chunk);

int read_list(FILE *file, CDR_Riff_List *list);

int cdr_open_riff(CDR *cdr);

int cdr_decode_riff(CDR *cdr);

int cdr_close_riff_cdr(CDR *cdr);

int cdr_decode(CDR *cdr);

#endif
