#include <zip.h>
#include <sys/stat.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#include "structs.h"
#include "decode.h"
#include "utils.h"

CDR cdr_open(char *filename)
{
    CDR cdr = {0};

    int err = 0;
    zip_t *archive = zip_open(filename, ZIP_RDONLY, &err);

    if (!archive)
    {
        fprintf(stderr, "error to open CDR file.\n");
        return cdr;
    }

    zip_int64_t numEntries = zip_get_num_entries(archive, 0);

    cdr.name = filename;
    cdr.num_entries = numEntries;
    cdr.data = archive;
    cdr.riff_files = malloc(128 * sizeof(CDRRiffFile));
    cdr.riff_file_count = 0;

    return cdr;
}

CDR cdr_extract(CDR cdr)
{
    
    const char *outputDir = "./output";
    
    for (zip_int64_t i = 0; i < cdr.num_entries; i++)
    {
        
        const char *name = zip_get_name(cdr.data, i, 0);
        
        if (name)
        {
            
            zip_file_t *file = zip_fopen(cdr.data, name, 0);

            if (file)
            {

                if (strstr(name, "root.dat") != NULL)
                {

                    zip_stat_t sb;
                    zip_stat_init(&sb);
                    zip_stat(cdr.data, name, 0, &sb);

                    char *temp_data = malloc(sb.size);
                    zip_fread(file, temp_data, sb.size);

                    char temp_path[] = "/tmp/cdr_root_XXXXXX";
                    int fd = mkstemp(temp_path);
                    if (fd == -1)
                    {
                        perror("mkstemp failed");
                        exit(1);
                    }

                    FILE *temp_fp = fdopen(fd, "wb+");
                    if (!temp_fp)
                    {
                        perror("fdopen failed");
                        close(fd);
                        exit(1);
                    }

                    fwrite(temp_data, 1, sb.size, temp_fp);
                    rewind(temp_fp);

                    CDRRiffFile cdrRiffFile;
                    cdrRiffFile.data = temp_fp;
                    cdrRiffFile.filename = strdup(name);
                    cdr.riff_files[cdr.riff_file_count] = cdrRiffFile;
                    cdr.riff_file_count++;

                    free(temp_data);
                }



                char outputFilePath[512];
                snprintf(outputFilePath, sizeof(outputFilePath), "%s/%s", outputDir, name);

                char *dir = strdup(outputFilePath);
                for (char *p = dir + 1; *p; p++)
                {
                    if (*p == '/')
                    {
                        *p = '\0';
                        mkdir(dir, S_IRWXU);
                        *p = '/';
                    }
                }
                free(dir);

                FILE *outFile = fopen(outputFilePath, "wb");

                if (outFile)
                {
                    char buffer[1024];
                    zip_uint64_t bytesRead;
                    while ((bytesRead = zip_fread(file, buffer, sizeof(buffer))) > 0)
                    {
                        fwrite(buffer, 1, bytesRead, outFile);
                    }
                    fclose(outFile);
                }
                zip_fclose(file);
            }
        }
    }

    return cdr;
}

void cdr_close(CDR cdr)
{
    zip_close(cdr.data);
    free(cdr.riff_files);
}
