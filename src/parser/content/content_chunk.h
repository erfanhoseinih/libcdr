
#ifndef CDR_PARSER_CONTENT_CHUNK_H
#define CDR_PARSER_CONTENT_CHUNK_H

#include <stdio.h>
#include <stdint.h>
#include "cdr.h"
#include "context/context.h"

int cdr_parse_chunk_bbox(CDR_Context *context, CDR_Context_Bbox *bbox, CDR_Riff_Node *node);

int cdr_parse_chunk_obbx(CDR_Context *context, CDR_Context_OBBX *obbx, CDR_Riff_Node *node);

int cdr_parse_chunk_trfd(CDR_Context *context, CDR_Context_Trfd *trfd, CDR_Riff_Node *node);

int cdr_parse_chunk_ftil(CDR_Context *context, CDR_Context_Ftil *ftil, CDR_Riff_Node *node);

int cdr_parse_chunk_spid(CDR_Context *context, CDR_Context_Spid *spid, CDR_Riff_Node *node);

int cdr_parse_chunk_loda(CDR_Context *context, CDR_Context_Loda *loda, CDR_Riff_Node *node);

int cdr_parse_chunk_txtj(CDR_Context *context, CDR_Context_Txtj *txtj, CDR_Riff_Node *node);

int cdr_parse_chunk_txsm(CDR_Context *context, CDR_Context_Txsm *txsm, CDR_Riff_Node *node);

int cdr_parse_chunk_outl(CDR_Context *context, CDR_Context_Outl *outl, CDR_Riff_Node *node);

int cdr_parse_chunk_fill(CDR_Context *context, CDR_Context_Fill *fill, CDR_Riff_Node *node);

int cdr_parse_chunk_fild(CDR_Context *context, CDR_Context_Fild *fild, CDR_Riff_Node *node);

int cdr_parse_chunk_mcfg(CDR_Context *context, CDR_Context_Mcfg *mcfg, CDR_Riff_Node *node);

int cdr_parse_chunk_flgs(CDR_Context *context, CDR_Context_Flgs *flgs, CDR_Riff_Node *node);

int cdr_parse_chunk_iccd(CDR_Context *context, CDR_Context_Iccd *iccd, CDR_Riff_Node *node);

int cdr_parse_chunk_bmp(CDR_Context *context, CDR_Context_Bmp *bmp, CDR_Riff_Node *node);

#endif