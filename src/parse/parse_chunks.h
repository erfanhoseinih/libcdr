
#ifndef CDR_PARSE_CHUNKS_H
#define CDR_PARSE_CHUNKS_H

#include <stdio.h>
#include <stdint.h>
#include "cdr.h"
#include "codec.h"


extern CDR_Format_Generation current_gen;
 
int cdr_parse_chuck_mcfg(CDR_Codec *codec, CDR_Layout_Mcfg *bbox, uint8_t *ptr);

int cdr_parse_chuck_bbox(CDR_Codec *codec, CDR_Layout_Bbox *bbox, uint8_t *ptr);

int cdr_parse_chuck_obbx(CDR_Codec *codec, CDR_Layout_OBBX *obbx, uint8_t *ptr);

int cdr_parse_chuck_spid(CDR_Codec *codec, CDR_Layout_Spid *spid, uint8_t *ptr);

int cdr_parse_chuck_loda(CDR_Codec *codec, CDR_Layout_Loda *loda, uint8_t *ptr);

int cdr_parse_chuck_ftil(CDR_Codec *codec, CDR_Layout_Ftil *ftil, uint8_t *ptr);

int cdr_parse_chuck_trfd(CDR_Codec *codec, CDR_Layout_Trfd *trfd, uint8_t *ptr);

int cdr_parse_chuck_txsm(CDR_Codec *codec, CDR_Layout_Txsm *txsm, uint8_t *ptr);

int cdr_parse_chuck_txtj(CDR_Codec *codec, CDR_Layout_Txtj *txtj, uint8_t *ptr);

int cdr_parse_chuck_flgs(CDR_Codec *codec, CDR_Layout_Flags *flags, uint8_t *ptr);

int cdr_decode_cmpr(CDR_Riff_Node *node, CDR_Riff **out_riff);

#endif