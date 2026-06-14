
#include <stdlib.h>
#include <time.h>
#include <math.h>
#include <string.h>

#include "utils.h"
#include "zip.h"
#include "cdr.h"
#include "codec.h"
#include "xml.h"
#include "json.h"



static void parse_iso8601(const char *src, CDR_Time *out)
{
    memset(out, 0, sizeof(CDR_Time));
    strptime(src, "%Y-%m-%dT%H:%M:%SZ", out);
    out->tm_year += 1900;
    out->tm_mon += 1;
}

static inline const char *xml_local_name(const char *name)
{
    const char *c = strchr(name, ':');
    return c ? c + 1 : name;
}

static inline int xml_name_is(CDR_XML_Node *node, const char *name)
{
    if (!node || !node->name || !name)
        return 0;

    const char *local = xml_local_name(node->name);

    return strcmp(local, name) == 0;
}

static void parse_metadata_tag(CDR_XML_Node *n, CDR *cdr)
{
    const char *txt = cdr_xml_node_text(n); // returns node->content or NULL
    if (!txt)
        return;

    if (xml_name_is(n, "CreateDate"))
    {
        parse_iso8601((char *)txt, &cdr->create_date);
        cdr->has_create_date = true;
    }
    else if (xml_name_is(n, "ModifyDate"))
    {
        parse_iso8601((char *)txt, &cdr->modify_date);
        cdr->has_modify_date = true;
    }
    else if (xml_name_is(n, "LastAuthor"))
    {
        cdr->author = strdup((char *)txt);
        cdr->has_author = true;
    }
    else if (xml_name_is(n, "CoreVersion"))
    {
        cdr->version = atoi((char *)txt);
    }
    else if (xml_name_is(n, "NumPages"))
    {
        // cdr->page_count = atoi((char *)txt);
    }
    else if (xml_name_is(n, "PageWidth"))
    {
        cdr->width = atoi((char *)txt);
    }
    else if (xml_name_is(n, "PageHeight"))
    {
        cdr->height = atoi((char *)txt);
    }
}

static void traverse_xml(CDR_XML_Node *node, CDR *cdr)
{
    for (CDR_XML_Node *n = node; n; n = n->next)
    {
        parse_metadata_tag(n, cdr); // always an element in miniXML

        if (n->children)
            traverse_xml(n->children, cdr);
    }
}

int cdr_read_xml(CDR *cdr, CDR_Buffer xml_file, const char *name)
{
    // xml_file.data MUST be null‑terminated or we must copy and append '\0'
    char *buffer = NULL;

    // Safety: ensure zero termination
    buffer = malloc(xml_file.size + 1);
    if (!buffer)
        return -1;

    memcpy(buffer, xml_file.data, xml_file.size);
    buffer[xml_file.size] = '\0';

    // printf("name: %s %d\n",name, xml_file.size);
    // Parse XML using our mini parser
    CDR_XML_Parser *xml = cdr_xml_parse(buffer);
    free(buffer);

    if (!xml)
        return -1;

    // Traverse the tree
    traverse_xml(xml->root, cdr);

    // Cleanup
    // xml_free(xml);
    return 0;
}

