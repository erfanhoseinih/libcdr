#ifndef CDR_RIFF_UTILS_H
#define CDR_RIFF_UTILS_H

#include "riff_types.h"

void cdr_riff_print_node(CDR_Riff_Node *node);

CDR_Riff_Node *cdr_riff_node_create(CDR_Riff_Node_Type type);

CDR_Riff_Node *cdr_riff_create_list(const uint8_t id[4], const uint8_t name[4], uint32_t size, uint64_t offset);
CDR_Riff_Node *cdr_riff_create_chunk(const uint8_t id[4], uint32_t size, uint64_t offset, uint8_t *data);
CDR_Riff_Node *cdr_riff_create_riff(const uint8_t name[4], uint32_t size);

void cdr_riff_add_child(CDR_Riff_Node *parent, CDR_Riff_Node *child);
void cdr_riff_add_sibling(CDR_Riff_Node *node, CDR_Riff_Node *sibling);

void cdr_riff_free_tree(CDR_Riff_Node *node);
void cdr_riff_close(CDR_Riff *riff);

CDR_Riff_Node *cdr_riff_find(CDR_Riff_Node *node, CDR_TokenType token);

void cdr_riff_dump_raw_data(const CDR_Riff *riff, const char *filename);


void cdr_riff_print(CDR_Riff *riff);


#endif