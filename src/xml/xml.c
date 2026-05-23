

#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdio.h>
#include "xml.h"

static char cdr_xml_next(CDR_XML_Parser *p)
{
    if (p->pos < p->length)
        return p->data[p->pos++];
    return 0;
}

const char *cdr_xml_node_text(CDR_XML_Node *n)
{
    if (!n)
        return NULL;

    CDR_XML_Node *c = n->children;

    while (c)
    {
        if (!c->name && c->content)
            return c->content;

        c = c->next;
    }

    return NULL;
}

static char cdr_xml_peek_char(CDR_XML_Parser *p)
{
    if (p->pos < p->length)
        return p->data[p->pos];
    return 0;
}

static int cdr_xml_peek_string(CDR_XML_Parser *p, const char **out, size_t max_len)
{
    if (p->pos >= p->length)
        return 0;

    size_t remain = p->length - p->pos;
    if (remain < max_len)
        max_len = remain;

    *out = p->data + p->pos;
    return (int)max_len;
}

static int cdr_xml_chrcmp(char a, char b)
{
    return a == b;
}

static int cdr_xml_strncmp(CDR_XML_Parser *p, const char *s, size_t len)
{
    if (p->pos + len > p->length)
        return -1;
    return strncmp(p->data + p->pos, s, len);
}

static void cdr_xml_skip_space(CDR_XML_Parser *p)
{
    while (p->pos < p->length && XML_IS_SPACE(p->data[p->pos]))
        p->pos++;
}

static int cdr_xml_starts_with(CDR_XML_Parser *p, const char *s)
{
    size_t len = strlen(s);
    return (p->pos + len <= p->length &&
            memcmp(p->data + p->pos, s, len) == 0);
}

static int cdr_xml_is_name_start_char(char c)
{
    return (c == ':' || c == '_' ||
            (c >= 'A' && c <= 'Z') ||
            (c >= 'a' && c <= 'z'));
}

static int cdr_xml_is_name_char(char c)
{
    return cdr_xml_is_name_start_char(c) ||
           (c >= '0' && c <= '9') ||
           c == '-' || c == '.';
}

static char *cdr_xml_read_name(CDR_XML_Parser *p)
{
    if (p->pos >= p->length)
        return NULL;

    char c = p->data[p->pos];

    if (!cdr_xml_is_name_start_char(c))
        return NULL;

    size_t start = p->pos;

    while (p->pos < p->length)
    {
        c = p->data[p->pos];
        if (!cdr_xml_is_name_char(c))
            break;
        p->pos++;
    }

    size_t len = p->pos - start;
    char *name = malloc(len + 1);
    if (!name)
        return NULL;

    memcpy(name, p->data + start, len);
    name[len] = '\0';
    // printf("%s\n", name);
    return name;
}

static char *cdr_xml_read_quoted_value(CDR_XML_Parser *p)
{
    cdr_xml_skip_space(p);
    if (p->pos >= p->length)
        return NULL;

    char quote = p->data[p->pos];
    if (quote != '"' && quote != '\'')
        return NULL; // XML invalid

    p->pos++; // consume opening quote

    size_t start = p->pos;

    while (p->pos < p->length && p->data[p->pos] != quote)
        p->pos++;

    size_t len = p->pos - start;
    char *value = malloc(len + 1);
    if (!value)
        return NULL;

    memcpy(value, p->data + start, len);
    value[len] = '\0';

    if (p->pos < p->length && p->data[p->pos] == quote)
        p->pos++; // consume closing quote

    return value;
}

static CDR_XML_Attribute *cdr_xml_read_attribute(CDR_XML_Parser *p)
{
    cdr_xml_skip_space(p);
    if (p->pos >= p->length)
        return NULL;

    // 1) allocate struct
    CDR_XML_Attribute *attrib = calloc(1, sizeof(CDR_XML_Attribute));
    if (!attrib)
        return NULL;

    // 2) read attribute name
    char *name = cdr_xml_read_name(p);
    if (!name)
    {
        free(attrib);
        return NULL;
    }
    attrib->name = name;

    cdr_xml_skip_space(p);

    // 3) باید '=' بیاید
    if (p->pos >= p->length || p->data[p->pos] != '=')
    {
        // XML invalid; می‌توانی stricter باشی یا فقط برگردی
        free(attrib->name);
        free(attrib);
        return NULL;
    }

    p->pos++; // consume '='

    // 4) read quoted value
    char *value = cdr_xml_read_quoted_value(p);
    if (!value)
    {
        free(attrib->name);
        free(attrib);
        return NULL;
    }

    attrib->value = value;
    attrib->next = NULL;

    return attrib;
}

static void cdr_xml_add_child_node(CDR_XML_Node *parent, CDR_XML_Node *child)
{
    if (!parent->children)
    {
        parent->children = child;
        return;
    }

    CDR_XML_Node *cur = parent->children;
    while (cur->next)
        cur = cur->next;

    cur->next = child;
}

static int cdr_xml_parse_node(CDR_XML_Parser *p, CDR_XML_Node *parent)
{

    cdr_xml_skip_space(p);

    if (p->pos >= p->length)
        return 0;

    while (p->pos < p->length)
    {
        char c = cdr_xml_peek_char(p);

        // TEXT (not starting with <)
        if (c != '<')
        {
            size_t start = p->pos;
            while (p->pos < p->length && cdr_xml_peek_char(p) != '<')
                cdr_xml_next(p);

            size_t len = p->pos - start;
            if (len > 0)
            {
                int only_space = 1;
                for (size_t i = 0; i < len; i++)
                {
                    if (!XML_IS_SPACE(p->data[start + i]))
                    {
                        only_space = 0;
                        break;
                    }
                }

                if (!only_space)
                {
                    CDR_XML_Node *text = calloc(1, sizeof(CDR_XML_Node));
                    text->content = strndup(p->data + start, len);
                    cdr_xml_add_child_node(parent, text);
                }
            }

            continue;
        }

        // <tag> or </tag> or <tag/>
        cdr_xml_next(p); // consume '<'
        c = cdr_xml_peek_char(p);

        // PROCESSING INSTRUCTION e.g. <?xml version="1.0"?>
        if (c == '?')
        {
            cdr_xml_next(p); // consume '?'

            CDR_XML_Node *pi = calloc(1, sizeof(CDR_XML_Node));
            pi->is_pi = 1;
            cdr_xml_add_child_node(parent, pi);

            // read PI target (usually "xml")
            pi->name = cdr_xml_read_name(p);

            cdr_xml_skip_space(p);

            // read PI attributes
            while (1)
            {
                char c2 = cdr_xml_peek_char(p);

                if (c2 == '?' || c2 == 0)
                    break;

                CDR_XML_Attribute *a = cdr_xml_read_attribute(p);

                if (pi->attributes == NULL)
                    pi->attributes = a;
                else
                {
                    CDR_XML_Attribute *cur = pi->attributes;
                    while (cur->next)
                        cur = cur->next;
                    cur->next = a;
                }

                cdr_xml_skip_space(p);
            }

            // expect "?>"
            if (cdr_xml_peek_char(p) == '?')
            {
                cdr_xml_next(p);
                if (cdr_xml_peek_char(p) == '>')
                    cdr_xml_next(p);
            }

            continue;
        }
        // END TAG </name>
        if (c == '/')
        {
            cdr_xml_next(p); // skip '/'

            char *endname = cdr_xml_read_name(p);

            // skip until '>'
            while (cdr_xml_peek_char(p) != '>' && p->pos < p->length)
                cdr_xml_next(p);
            cdr_xml_next(p);

            // ONLY return if end tag matches parent
            if (parent->name && endname && strcmp(parent->name, endname) == 0)
            {
                free(endname);
                return 0; // correct closing
            }

            // otherwise ignore mismatched end tags
            free(endname);
            continue;
        }

        // START TAG
        CDR_XML_Node *node = calloc(1, sizeof(CDR_XML_Node));
        cdr_xml_add_child_node(parent, node);

        node->name = cdr_xml_read_name(p);

        cdr_xml_skip_space(p);

        // attributes
        while (1)
        {
            char c = cdr_xml_peek_char(p);

            if (c == '/' || c == '>' || c == '?' || c == 0)
                break;

            CDR_XML_Attribute *a = cdr_xml_read_attribute(p);

            // append to attribute list
            if (node->attributes == NULL)
                node->attributes = a;
            else
            {
                CDR_XML_Attribute *cur = node->attributes;
                while (cur->next)
                    cur = cur->next;
                cur->next = a;
            }

            cdr_xml_skip_space(p);
        }

        // self closing <tag .../>
        if (cdr_xml_peek_char(p) == '/')
        {
            cdr_xml_next(p); // '/'
            cdr_xml_next(p); // '>'
            continue;
        }

        // normal tag <tag ...>
        cdr_xml_next(p); // '>'

        // break;
        // parse children
        cdr_xml_parse_node(p, node);
    }

    // return 0;
}

CDR_XML_Parser *cdr_xml_parse(const char *buffer)
{
    // XML_Parser p = {
    //     .data = buffer,
    //     .length = strlen(buffer),
    //     .pos = 0};
    CDR_XML_Parser *p = calloc(1, sizeof(CDR_XML_Parser));
    p->data = buffer;
    p->length = strlen(buffer);
    p->pos = 0;
    p->root = calloc(1, sizeof(CDR_XML_Node));
    // printf("root %p\n", p.root);
    cdr_xml_parse_node(p, p->root);

    return p;
}

////////////// cdr xml print //////////////

static void cdr_xml_print_node(CDR_XML_Node *node, int indent)
{
    while (node)
    {
        for (int i = 0; i < indent; i++)
            printf("  ");

        if (node->is_pi)
        {
            printf("<?%s", node->name);

            CDR_XML_Attribute *a = node->attributes;
            while (a)
            {
                printf(" %s=\"%s\"", a->name, a->value);
                a = a->next;
            }

            printf("?>\n");

            node = node->next;
            continue;
        }

        if (node->name == NULL)
        {
            if (node->content && node->content[0])
                printf("   %s\n", node->content);

            node = node->next;
            continue;
        }

        // Normal element
        printf("<%s", node->name);

        CDR_XML_Attribute *a = node->attributes;
        while (a)
        {
            printf(" %s=\"%s\"", a->name, a->value);
            a = a->next;
        }

        printf(">\n");

        if (node->children)
            cdr_xml_print_node(node->children, indent + 1);

        for (int i = 0; i < indent; i++)
            printf("  ");
        printf("</%s>\n", node->name);

        node = node->next;
    }
}