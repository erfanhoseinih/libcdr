#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "json.h"


//////////// json print utils ////////////

static void cdr_json_print_indent(int indent)
{
    for (int i = 0; i < indent; i++)
        putchar(' ');
}

static void cdr_json_print_string(const char *s)
{
    putchar('"');
    while (*s)
    {
        switch (*s)
        {
        case '\\': printf("\\\\"); break;
        case '"':  printf("\\\""); break;
        case '\n': printf("\\n"); break;
        case '\r': printf("\\r"); break;
        case '\t': printf("\\t"); break;
        default:
            if ((unsigned char)*s < 32)
                printf("\\u%04x", (unsigned char)*s);
            else
                putchar(*s);
        }
        s++;
    }
    putchar('"');
}

static void cdr_json_print_internal(CDR_JSON *j, int indent)
{
    if (!j)
        return;

    switch (j->type)
    {
    case JSON_NULL:
        printf("null");
        break;

    case JSON_BOOL:
        printf(j->data.boolean ? "true" : "false");
        break;

    case JSON_NUMBER:
        printf("%g", j->data.number);
        break;

    case JSON_STRING:
        cdr_json_print_string(j->data.string);
        break;

    case JSON_ARRAY:
        printf("[\n");
        for (int i = 0; i < j->data.array.count; i++)
        {
            cdr_json_print_indent(indent + 2);
            cdr_json_print_internal(j->data.array.items[i], indent + 2);
            if (i < j->data.array.count - 1)
                printf(",");
            printf("\n");
        }
        cdr_json_print_indent(indent);
        printf("]");
        break;

    case JSON_OBJECT:
        printf("{\n");
        for (int i = 0; i < j->data.object.count; i++)
        {
            cdr_json_print_indent(indent + 2);
            cdr_json_print_string(j->data.object.pairs[i].key);
            printf(": ");
            cdr_json_print_internal(j->data.object.pairs[i].value, indent + 2);
            if (i < j->data.object.count - 1)
                printf(",");
            printf("\n");
        }
        cdr_json_print_indent(indent);
        printf("}");
        break;
    }
}

void cdr_json_print(CDR_JSON *root)
{
    cdr_json_print_internal(root, 0);
    printf("\n");
}