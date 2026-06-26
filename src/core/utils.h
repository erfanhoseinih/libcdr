

#ifndef CDR_UTILS_H
#define CDR_UTILS_H

#include <stdio.h>
#include <stdlib.h>

#include "parse.h"
#include "codec.h"
#include "utils.h"
#include "tokens.h"
#include "riff.h"

const char *cdr_get_filename_from_path(const char *path);

void cdr_print_riff(CDR_Riff *riff, CDR_Format_Generation gen);

void cdr_print_info(CDR *cdr);

uint32_t cdr_read_int(const unsigned char *buf, int size);

double cdr_read_double(const unsigned char *buf);

void print_indent(int depth);

#endif