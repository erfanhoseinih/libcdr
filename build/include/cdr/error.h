#ifndef CDR_ERROR_H
#define CDR_ERROR_H

typedef enum
{
    CDR_OK = 0,
    CDR_ERR_ARG = -1,        
    CDR_ERR_NOMEM = -2,       
    CDR_ERR_IO = -3,          
    CDR_ERR_FORMAT = -4,       
    CDR_ERR_UNSUPPORTED = -5,  
    CDR_ERR_PARSE = -6         
} CDR_Error;
 
const char *cdr_strerror(int err);

#endif