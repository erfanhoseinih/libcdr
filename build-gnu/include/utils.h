

#ifndef CDR_UTILS_H
#define CDR_UTILS_H

#include <stdio.h>
#include <stdlib.h>
 
#include "structs.h"
#include "decode.h"
#include "utils.h"
#include "tokens.h"

void cdr_print(CDR *cdr);

int cdr_read_archive_file(CDR *cdr, CDR_File_Buffer *file_buffer, const char *name);

CDR_TokenType cdr_get_chunk_token(const uint8_t id[4]);

CDR_TokenType cdr_get_list_token(const uint8_t name[4]);

const char* cdr_token_color(CDR_TokenType t);

#endif