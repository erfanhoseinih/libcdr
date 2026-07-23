#ifndef CDR_DETECT_H
#define CDR_DETECT_H

int cdr_detect_format(CDR *cdr);

int cdr_get_version(unsigned char *buffer, int *version);

int cdr_detect_version(CDR *cdr);

#endif