#include <stdlib.h>
#include "cdr.h"
#include "utils.h"

#include "parser.h"
#include "riff/riff.h"
#include "zip.h"
#include "tokens.h"
#include "deflate/deflate.h"
#include "io.h"
#include "color.h"

#include <stdlib.h>
#include <time.h>
#include <math.h>
#include <string.h>

#include "utils.h"
#include "zip.h"
#include "cdr.h"
#include "context/context.h"
#include "xml/xml.h"
#include "json/json.h"
 

int cdr_parser_wl(CDR_Context *context)
{
    if (context->source.raw.size < sizeof(CDR_Context_WL))
        return -1;

    uint8_t *ptr = context->source.raw.data;

    memcpy(context->source.wl, ptr, sizeof(CDR_Context_WL));

    printf("Magic: %.2s\n", context->source.wl->magic);
    printf("Version: %d\n", context->source.wl->version);

    return 0;
}
