
#ifndef CDR_PARSER_METADATA_H
#define CDR_PARSER_METADATA_H

#include <stdio.h>
#include <stdint.h>
#include "cdr.h"
#include "context/context.h"

int cdr_read_xml(CDR_Context *context, CDR_Buffer xml_file, const char *name);

#endif