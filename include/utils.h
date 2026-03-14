

#ifndef CDR_UTILS_H
#define CDR_UTILS_H

#include <stdio.h>
#include <stdlib.h>
#include <zip.h>
#include <sys/stat.h>

void extractZip(const char *zipFilePath, const char *outputDir);

#endif