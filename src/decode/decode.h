#ifndef CDR_DECODE_H
#define CDR_DECODE_H

#include <stdio.h>
#include <stdint.h>
#include "cdr.h"
#include "codec.h"

extern CDR_Format_Generation current_gen;

int cdr_decode(CDR *cdr);

#endif