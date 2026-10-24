

#ifndef CDR_UTILS_H
#define CDR_UTILS_H

#include <stdio.h>
#include <stdlib.h>

#include "parser.h"
#include "context.h"
#include "utils.h"
#include "tokens.h"
#include "riff/riff.h"

#define C_RESET "\033[0m"
#define C_BOLD "\033[1m"
#define C_DIM "\033[2m"

#define C_RED "\033[31m"
#define C_GREEN "\033[32m"
#define C_YELLOW "\033[33m"
#define C_BLUE "\033[34m"
#define C_MAGENTA "\033[35m"
#define C_CYAN "\033[36m"
#define C_WHITE "\033[37m"

#define C_GRAY "\033[90m"
#define C_BRED "\033[91m"
#define C_BGREEN "\033[92m"
#define C_BYELLOW "\033[93m"
#define C_BBLUE "\033[94m"
#define C_BMAG "\033[95m"
#define C_BCYAN "\033[96m"

#define C_SHAPE "\033[38;5;45m"

void *cdr_realloc_array(void *ptr, size_t new_count, size_t size);

char *cdr_strdup(const char *s);

const char *cdr_get_filename_from_path(const char *path);

void cdr_print_info(CDR *cdr);

uint32_t cdr_read_uint(const unsigned char *buf, int size);

double cdr_read_double(const unsigned char *buf);

void print_indent(int depth);

const char *cdr_path_basename(const char *path);

int32_t cdr_read_int(const unsigned char *buf, int size);

void cdr_guid_to_string(const uint8_t guid[16], char out[37]);

#endif