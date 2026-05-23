#ifndef CDR_XML_H
#define CDR_XML_H

#include <stddef.h>

typedef struct CDR_XML_Attribute
{
    char *name;
    char *value;
    struct CDR_XML_Attribute *next;
} CDR_XML_Attribute;

typedef struct CDR_XML_Node
{
    char *name;

    char *content;             // Inner text
    CDR_XML_Attribute *attributes; // Linked list
    struct CDR_XML_Node *children; // First child
    struct CDR_XML_Node *next;     // Next sibling

    int is_pi;
} CDR_XML_Node;

typedef struct
{
    const char *data;
    size_t length;
    size_t pos;
    CDR_XML_Node *root;
} CDR_XML_Parser;

// its be 4 or 5 situation but idk how to name it
typedef enum
{
    XML_SITUATION_NONE,  // text, whitespace, waiting for '<'
    XML_START_TAG,       // <tag ...>
    XML_END_TAG,         // </tag>
    XML_SELF_CLOSING_TAG // <tag .../>
} CDR_XML_SITUATION;

static const char XML_LT = '<';
static const char XML_GT = '>';
static const char XML_EQ = '=';
static const char XML_SL = '/';
static const char XML_QT = '"';
static const char XML_AP = '\'';
static const char XML_QM = '?';
static const char XML_EX = '!';
static const char XML_DASH = '-';

static const char XML_SP = ' ';
static const char XML_TAB = '\t';
static const char XML_LF = '\n';
static const char XML_CR = '\r';
static const char XML_VT = '\v';
static const char XML_FF = '\f';

#define XML_IS_SPACE(c)                          \
    ((c) == ' ' || (c) == '\t' || (c) == '\n' || \
     (c) == '\r' || (c) == '\v' || (c) == '\f')

CDR_XML_Parser *cdr_xml_parse(const char *buffer);
const char *cdr_xml_node_text(CDR_XML_Node *n);
#endif
