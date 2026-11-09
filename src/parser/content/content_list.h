
#ifndef CDR_PARSER_CONTENT_LIST_H
#define CDR_PARSER_CONTENT_LIST_H

#include <stdio.h>
#include <stdint.h>
#include "cdr.h"
#include "context/context.h"

int cdr_parse_list_obj(CDR_Context *context, CDR_Context_Object *obj, CDR_Riff_Node *node);

int cdr_parse_list_grp(CDR_Context *context, CDR_Context_Layer *lyr, CDR_Riff_Node *node);

int cdr_parse_list_layr(CDR_Context *context, CDR_Context_Layer *lyr, CDR_Riff_Node *node);

int cdr_parse_list_otlt(CDR_Context *context, CDR_Context_Otlt *otlt, CDR_Riff_Node *node);

int cdr_parse_list_page(CDR_Context *context, CDR_Context_Page *page, CDR_Riff_Node *node);

int cdr_parse_list_filc(CDR_Context *context, CDR_Context_Filc *filc, CDR_Riff_Node *node);

int cdr_parse_list_filt(CDR_Context *context, CDR_Context_Filt *filt, CDR_Riff_Node *node);

int cdr_parse_list_iccp(CDR_Context *context, CDR_Context_Iccp *iccp, CDR_Riff_Node *node);

int cdr_parse_list_bmpt(CDR_Context *context, CDR_Context_Bmpt *bmpt, CDR_Riff_Node *node);

int cdr_parse_list_doc(CDR_Context *context, CDR_Riff_Node *node);

#endif