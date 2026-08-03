
#ifndef CDR_PARSER_CHUNKS_H
#define CDR_PARSER_CHUNKS_H

#include <stdio.h>
#include <stdint.h>
#include "cdr.h"
#include "context/context.h"


extern CDR_Context_Generation current_gen;
 
int cdr_parse_chuck_mcfg(CDR_Context *codec, CDR_Context_Mcfg *bbox, uint8_t *ptr);

int cdr_parse_chuck_bbox(CDR_Context *codec, CDR_Context_Bbox *bbox, uint8_t *ptr);

int cdr_parse_chuck_obbx(CDR_Context *codec, CDR_Context_OBBX *obbx, uint8_t *ptr);

int cdr_parse_chuck_spid(CDR_Context *codec, CDR_Context_Spid *spid, uint8_t *ptr);

int cdr_parse_chuck_loda(CDR_Context *codec, CDR_Context_Loda *loda, uint8_t *ptr);

int cdr_parse_chuck_ftil(CDR_Context *codec, CDR_Context_Ftil *ftil, uint8_t *ptr);

int cdr_parse_chuck_trfd(CDR_Context *codec, CDR_Context_Trfd *trfd, uint8_t *ptr);

int cdr_parse_chuck_txsm(CDR_Context *codec, CDR_Context_Txsm *txsm, uint8_t *ptr);

int cdr_parse_chuck_txtj(CDR_Context *codec, CDR_Context_Txtj *txtj, uint8_t *ptr);

int cdr_parse_chuck_flgs(CDR_Context *codec, CDR_Context_Flags *flags, uint8_t *ptr);

int cdr_decode_cmpr(CDR_Riff_Node *node, CDR_Riff **out_riff);

#endif