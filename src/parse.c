#include <zip.h>
#include <sys/stat.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <libxml/parser.h>
#include <libxml/tree.h>
#include <time.h>

#include "structs.h"
#include "decode.h"
#include "utils.h"



static void traverse_xml(xmlNode *node, CDR *cdr)
{

    for (xmlNode *c = node; c; c = c->next)
    {

        if (strstr(c->name, "CreateDate"))
        {
            xmlChar *content = xmlNodeGetContent(c);
            strptime((const char *)content, "%Y-%m-%dT%H:%M:%SZ", &cdr->create_date);
            cdr->create_date.tm_year += 1900;
            cdr->create_date.tm_mon += 1;
        }
        else if (strstr(c->name, "ModifyDate"))
        {
            xmlChar *content = xmlNodeGetContent(c);
            strptime((const char *)content, "%Y-%m-%dT%H:%M:%SZ", &cdr->modify_date);
            cdr->modify_date.tm_year += 1900;
            cdr->modify_date.tm_mon += 1;
        }
        else if (strstr(c->name, "MetadataDate"))
        {
            // printf("%s: ", c->name);
            xmlChar *content = xmlNodeGetContent(c);
            // printf("%s\n", content);
        }
        else if (strstr(c->name, "identifier"))
        {
            // printf("%s: ", c->name);
            xmlChar *content = xmlNodeGetContent(c);
            // printf("%s\n", content);
        }
        else if (strstr(c->name, "InstanceID"))
        {
            // printf("%s: ", c->name);
            xmlChar *content = xmlNodeGetContent(c);
            // printf("%s\n", content);
        }
        else if (strstr(c->name, "DocumentID"))
        {
            // printf("%s: ", c->name);
            xmlChar *content = xmlNodeGetContent(c);
            // printf("%s\n", content);
        }
        else if (strstr(c->name, "LastAuthor"))
        {
            xmlChar *content = xmlNodeGetContent(c);
            cdr->author = (char *)content;
        }
        else if (strstr(c->name, "ProductName"))
        {
            // printf("%s: ", c->name);
            xmlChar *content = xmlNodeGetContent(c);
            // printf("%s\n", content);
        }
        else if (strstr(c->name, "CoreVersion"))
        {

            xmlChar *content = xmlNodeGetContent(c);
            const char *str = (const char *)content;
            cdr->version = atoi(str);
        }
        else if (strstr(c->name, "NumPages"))
        {

            xmlChar *content = xmlNodeGetContent(c);
            const char *str = (const char *)content;
            cdr->page_count = atoi(str);
        }
        else if (strstr(c->name, "PageWidth"))
        {

            xmlChar *content = xmlNodeGetContent(c);
            const char *str = (const char *)content;
            cdr->width = atoi(str);
        }
        else if (strstr(c->name, "PageHeight"))
        {

            xmlChar *content = xmlNodeGetContent(c);
            const char *str = (const char *)content;
            cdr->height = atoi(str);
        }
        else if (strstr(c->name, "PageDimensions"))
        {
            // printf("%s: ", c->name);
            xmlChar *content = xmlNodeGetContent(c);
            // printf("%s\n", content);
        }
        else if (strstr(c->name, "PageSizeName"))
        {
            // printf("%s: ", c->name);
            xmlChar *content = xmlNodeGetContent(c);
            // printf("%s\n", content);
        }
        else if (strstr(c->name, "PageOrientation"))
        {
            // printf("%s: ", c->name);
            xmlChar *content = xmlNodeGetContent(c);
            // printf("%s\n", content);
        }
        else if (strstr(c->name, "ResolutionX"))
        {
            // printf("%s: ", c->name);
            xmlChar *content = xmlNodeGetContent(c);
            // printf("%s\n", content);
        }
        else if (strstr(c->name, "ResolutionY"))
        {
            // printf("%s: ", c->name);
            xmlChar *content = xmlNodeGetContent(c);
            // printf("%s\n", content);
        }

        else
        {
            traverse_xml(c->children, cdr);
        }
    }
}

int cdr_read_xml(CDR *cdr, CDR_File_Buffer xml_file, const char *name)
{

    xmlDocPtr doc = xmlReadMemory(xml_file.buffer, xml_file.size, name, NULL, 0);
    xmlNode *root = xmlDocGetRootElement(doc);
    traverse_xml(root, cdr);
}

int cdr_parse(CDR *cdr)
{

    for (zip_uint64_t i = 0; i < cdr->archive.num_entries; i++)
    {
        const char *name = zip_get_name(cdr->archive.zip, i, 0);
        // printf("File in zip: %s\n", name);

        /* Only attempt XML files */
        if (!strstr(name, ".xml"))
            continue;

        if (!strstr(name, "metadata.xml"))
            continue;

        CDR_File_Buffer xml_file;

        cdr_read_archive_file(cdr, &xml_file, name);

        cdr_read_xml(cdr, xml_file, name);

        // free(buffer);
    }
    return 0;
}