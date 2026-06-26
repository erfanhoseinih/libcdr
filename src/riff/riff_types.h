

#ifndef CDR_RIFF_TYPES_H
#define CDR_RIFF_TYPES_H

#include <stdio.h>
#include <stdint.h>
#include "cdr.h"
#include "tokens.h"

typedef enum
{
    CDR_RIFF_LE,
    CDR_RIFF_BE
} CDR_Riff_Endian;

typedef struct
{
    char magic[4];
    uint32_t size;
    char name[4];
    CDR_Riff_Endian endian;
    
} CDR_Riff_Header;

typedef enum
{
    CDR_RIFF_NODE_LIST,
    CDR_RIFF_NODE_CHUNK
} CDR_Riff_Node_Type;

typedef struct CDR_Riff_Node
{
    CDR_Riff_Node_Type type;

    char id[4];
    uint32_t size;
    uint64_t offset;

    CDR_TokenType token;

    /* LIST specific */
    char name[4];

    /* CHUNK specific */
    uint8_t *data;
    uint32_t data_size;

    struct CDR_Riff_Node *parent;
    struct CDR_Riff_Node *prev;
    struct CDR_Riff_Node *children;
    struct CDR_Riff_Node *next;

} CDR_Riff_Node;

typedef struct
{
    CDR_Buffer raw;
    CDR_Riff_Header header;
    size_t node_count;
    CDR_Riff_Node *root;

} CDR_Riff;

#endif
