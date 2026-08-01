
#ifndef CDR_PARSE_METADATA_H
#define CDR_PARSE_METADATA_H

#include <stdio.h>
#include <stdint.h>
#include "cdr.h"
#include "context/context.h"

int cdr_read_xml(CDR *cdr, CDR_Buffer xml_file, const char *name);

#endif