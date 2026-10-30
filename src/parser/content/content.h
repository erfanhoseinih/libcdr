
#ifndef CDR_PARSER_CONTENT_H
#define CDR_PARSER_CONTENT_H

#include <stdio.h>
#include <stdint.h>
#include "cdr.h"
#include "context/context.h"
#include "content_list.h"

extern CDR_Context_Generation current_gen;

int cdr_parser_content(CDR_Context *context);

#endif