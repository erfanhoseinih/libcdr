#ifndef CDR_JSON_H
#define CDR_JSON_H

typedef enum
{
    JSON_NULL,
    JSON_BOOL,
    JSON_NUMBER,
    JSON_STRING,
    JSON_OBJECT,
    JSON_ARRAY
} JSON_Type;

typedef struct CDR_JSON CDR_JSON;
typedef struct JSON_Pair JSON_Pair;

struct JSON_Pair
{
    char *key;
    CDR_JSON *value;
};

struct CDR_JSON
{
    JSON_Type type;
    union
    {
        double number;
        int boolean;
        char *string;

        struct
        {
            JSON_Pair *pairs;
            int count;
        } object;

        struct
        {
            CDR_JSON **items;
            int count;
        } array;
    } data;
};

CDR_JSON *cdr_json_parse(const char *text);
void cdr_json_free(CDR_JSON *json);

CDR_JSON *cdr_json_get_object(CDR_JSON *root, const char *key);
const char *cdr_json_get_string(CDR_JSON *root, const char *key);
double cdr_json_get_number(CDR_JSON *root, const char *key);
int cdr_json_get_bool(CDR_JSON *root, const char *key);

void cdr_json_print(CDR_JSON *root);

#endif
