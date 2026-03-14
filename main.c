 
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zip.h>
#include <libxml/parser.h>
#include <libxml/tree.h>

int main()
{
    const char *filename = "./assets/sample-1.cdr";

    int err;
    zip_t *archive = zip_open(filename, 0, &err);
    if (!archive)
    {
        printf("Cannot open zip file\n");
        return 1;
    }

    zip_int64_t num_entries = zip_get_num_entries(archive, 0);

    for (zip_uint64_t i = 0; i < num_entries; i++)
    {
        const char *name = zip_get_name(archive, i, 0);
        printf("File in zip: %s\n", name);

        /* Only attempt XML files */
        if (!strstr(name, ".xml"))
            continue;

        struct zip_stat st;
        zip_stat_init(&st);
        zip_stat(archive, name, 0, &st);

        zip_file_t *zf = zip_fopen(archive, name, 0);
        if (!zf)
            continue;

        char *buffer = malloc(st.size);
        if (!buffer)
        {
            zip_fclose(zf);
            continue;
        }

        zip_fread(zf, buffer, st.size);

        xmlDocPtr doc = xmlReadMemory(buffer, st.size, name, NULL, XML_PARSE_NONET);
        if (doc)
        {
            printf("Parsed XML: %s\n", name);
            xmlFreeDoc(doc);
        }
        else
        {
            printf("Failed to parse XML: %s\n", name);
        }

        free(buffer);
        zip_fclose(zf);
    }

    zip_close(archive);
    xmlCleanupParser();

    return 0;
}