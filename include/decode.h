

/*
 
RIFF-CDR header structure
    Size  Type    Value
    4     asci4   "RIFF"
    4     uint4   The length of the following data (file size - 8)
    4     asci4   "CDR" + a byte, identifying the format version
    *     RiffChunkS  The sequence of chunks

RIFF_CDR chunk structure
    Size  Type    Value
    4     asci4   Identifier of the chunk
    4     uint4   N : the size of the chunk content
    N     bytes   The content of the chunk


RIFF-CDR inside structure
    ID     Size   list-type
    fver   16
    vrsn   16
    DISP   *
    RiffList   24     INFO
    RiffList   52     cmpr
    RiffList   *      cmpr
    sumi   60
 
*/

#ifndef CDR_DECODE_H
#define CDR_DECODE_H



#include "structs.h"



 

void printRIFFChunk(RiffChunk chunk);

void printRIFFList(RiffList list);

void free_chunk(RiffChunk *chunk);

int read_chunk(FILE *file, RiffChunk *chunk);

int read_list(FILE *file, RiffList *list);

CDRRiffFile open_riff_cdr(char *filename);

CDRRiff cdr_riff_decode(CDRRiffFile file);

void close_riff_cdr(CDRRiffFile RIFFcdrfile);

#endif
