#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "json.h"

static const char *skip_ws(const char *p)
{
    while (*p && isspace(*p))
        p++;
    return p;
}

static char *cdr_json_strdup(const char *start, int len)
{
    char *s = (char *)malloc(len + 1);
    memcpy(s, start, len);
    s[len] = 0;
    return s;
}

 
static CDR_JSON *cdr_json_parse_value(const char **p);

 
static CDR_JSON *cdr_json_parse_string(const char **p)
{
    const char *start;
    (*p)++; // skip "

    start = *p;
    while (**p && **p != '"')
        (*p)++;

    int len = (int)(*p - start);

    CDR_JSON *j = (CDR_JSON *)calloc(1, sizeof(CDR_JSON));
    j->type = JSON_STRING;
    j->data.string = cdr_json_strdup(start, len);

    if (**p == '"')
        (*p)++; // skip dest quote

    return j;
}

 
static CDR_JSON *cdr_json_parse_number(const char **p)
{
    const char *start = *p;

    while (isdigit(**p) || **p == '-' || **p == '+' || **p == '.' || **p == 'e' || **p == 'E')
        (*p)++;

    char tmp[64];
    int len = (int)(*p - start);
    if (len >= 63)
        len = 63;

    memcpy(tmp, start, len);
    tmp[len] = 0;

    CDR_JSON *j = (CDR_JSON *)calloc(1, sizeof(CDR_JSON));
    j->type = JSON_NUMBER;
    j->data.number = atof(tmp);

    return j;
}

 
static CDR_JSON *cdr_json_parse_object(const char **p)
{
    CDR_JSON *obj = (CDR_JSON *)calloc(1, sizeof(CDR_JSON));
    obj->type = JSON_OBJECT;

    (*p)++; // skip {

    *p = skip_ws(*p);

    if (**p == '}')
    {
        (*p)++;
        return obj;
    }

    while (**p)
    {
        *p = skip_ws(*p);

        CDR_JSON *key = cdr_json_parse_string(p);
        *p = skip_ws(*p);

        if (**p == ':')
            (*p)++;

        *p = skip_ws(*p);

        CDR_JSON *value = cdr_json_parse_value(p);

        obj->data.object.pairs = (JSON_Pair *)realloc(obj->data.object.pairs, sizeof(JSON_Pair) * (obj->data.object.count + 1));

        obj->data.object.pairs[obj->data.object.count].key = key->data.string;
        obj->data.object.pairs[obj->data.object.count].value = value;
        obj->data.object.count++;

        free(key);

        *p = skip_ws(*p);

        if (**p == '}')
        {
            (*p)++;
            break;
        }
        if (**p == ',')
            (*p)++;
    }

    return obj;
}

 
static CDR_JSON *cdr_json_parse_array(const char **p)
{
    CDR_JSON *arr = (CDR_JSON *)calloc(1, sizeof(CDR_JSON));
    arr->type = JSON_ARRAY;

    (*p)++; // skip [

    *p = skip_ws(*p);
    if (**p == ']')
    {
        (*p)++;
        return arr;
    }

    while (**p)
    {
        CDR_JSON *v = cdr_json_parse_value(p);

        arr->data.array.items =
            (CDR_JSON **)realloc(arr->data.array.items, sizeof(CDR_JSON *) * (arr->data.array.count + 1));
        arr->data.array.items[arr->data.array.count] = v;
        arr->data.array.count++;

        *p = skip_ws(*p);

        if (**p == ']')
        {
            (*p)++;
            break;
        }
        if (**p == ',')
            (*p)++;
    }

    return arr;
}

 
static CDR_JSON *cdr_json_parse_value(const char **p)
{
    *p = skip_ws(*p);

    if (**p == '"')
        return cdr_json_parse_string(p);
    if (**p == '{')
        return cdr_json_parse_object(p);
    if (**p == '[')
        return cdr_json_parse_array(p);

    if (strncmp(*p, "true", 4) == 0)
    {
        (*p) += 4;
        CDR_JSON *j = calloc(1, sizeof(CDR_JSON));
        j->type = JSON_BOOL;
        j->data.boolean = 1;
        return j;
    }

    if (strncmp(*p, "false", 5) == 0)
    {
        (*p) += 5;
        CDR_JSON *j = calloc(1, sizeof(CDR_JSON));
        j->type = JSON_BOOL;
        j->data.boolean = 0;
        return j;
    }

    if (strncmp(*p, "null", 4) == 0)
    {
        (*p) += 4;
        CDR_JSON *j = calloc(1, sizeof(CDR_JSON));
        j->type = JSON_NULL;
        return j;
    }

    return cdr_json_parse_number(p);
}

 
CDR_JSON *cdr_json_parse(const char *text)
{
    return cdr_json_parse_value(&text);
}

 
void cdr_json_free(CDR_JSON *j)
{
    if (!j)
        return;

    switch (j->type)
    {
    case JSON_STRING:
        free(j->data.string);
        break;

    case JSON_OBJECT:
        for (int i = 0; i < j->data.object.count; i++)
        {
            free(j->data.object.pairs[i].key);
            cdr_json_free(j->data.object.pairs[i].value);
        }
        free(j->data.object.pairs);
        break;

    case JSON_ARRAY:
        for (int i = 0; i < j->data.array.count; i++)
            cdr_json_free(j->data.array.items[i]);
        free(j->data.array.items);
        break;

    default:
        break;
    }

    free(j);
}

//////////// json getter utils ////////////

 
CDR_JSON *cdr_json_get_object(CDR_JSON *root, const char *key)
{
    if (!root || root->type != JSON_OBJECT)
        return NULL;

    for (int i = 0; i < root->data.object.count; i++)
        if (strcmp(root->data.object.pairs[i].key, key) == 0)
            return root->data.object.pairs[i].value;

    return NULL;
}

const char *cdr_json_get_string(CDR_JSON *root, const char *key)
{
    CDR_JSON *v = cdr_json_get_object(root, key);
    if (v && v->type == JSON_STRING)
        return v->data.string;
    return NULL;
}

double cdr_json_get_number(CDR_JSON *root, const char *key)
{
    CDR_JSON *v = cdr_json_get_object(root, key);
    if (v && v->type == JSON_NUMBER)
        return v->data.number;
    return 0.0;
}

int cdr_json_get_bool(CDR_JSON *root, const char *key)
{
    CDR_JSON *v = cdr_json_get_object(root, key);
    if (v && v->type == JSON_BOOL)
        return v->data.boolean;
    return 0;
}

