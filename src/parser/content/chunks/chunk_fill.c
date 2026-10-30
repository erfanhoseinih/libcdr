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
#include "icc.h"
#include "palette.h"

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
#include "content/content.h"

#include "math/measure.h"

int cdr_parse_chunk_fill(CDR_Context *context, CDR_Context_Fill *fill, CDR_Riff_Node *node)
{
    // printf("cdr_parse_chunk_fild\n");

    uint8_t *ptr = node->data;

    if (context->generation == CDR_FORMAT_GEN_4)
    {
        // parsing root chunck
        fill->file_id = cdr_read_uint(ptr + 0, 4);
        fill->size = cdr_read_uint(ptr + 4, 4);
        fill->offset = cdr_read_uint(ptr + 8, 4);

        fill->root_size = node->size;
        fill->root_offset = node->offset;

        ptr = context->resources.content_files[fill->file_id].raw.data + fill->offset;
    }
    else
    {

        fill->size = node->size;
        fill->offset = node->offset;
    }

    // printf("fill->size %d fill->offset %d\n", fill->size, fill->offset);
    int pos = 0;
    fill->id = cdr_read_uint(ptr + pos, 4);
    pos += 4;
    //   printf("fill->id %d\n", fill->id);

    fill->param2 = cdr_read_uint(ptr + pos, 4);
    pos += 4;
    // printf("fill->param2 %d\n", fill->param2);
    fill->param3 = cdr_read_uint(ptr + pos, 4);
    pos += 4;
    // printf("fill->param3 %d\n", fill->param3);

    pos = 35;
    if (context->version <= CDR_VER_1200 && context->version >= CDR_VER_500)
        pos = 16;

    fill->c = cdr_read_uint(ptr + pos, 1);
    pos += 1;
    // printf("fill->c %d\n", fill->c);
    fill->m = cdr_read_uint(ptr + pos, 1);
    pos += 1;
    // printf("fill->m %d\n", fill->m);
    fill->y = cdr_read_uint(ptr + pos, 1);
    pos += 1;
    // printf("fill->y %d\n", fill->y);
    fill->k = cdr_read_uint(ptr + pos, 1);
    pos += 1;
    // printf("fill->k %f\n", ((float)fill->k / 255.0) * 100);

    return 0;
}

// no fill = 0 , uniform fill = 1 ,
// gradiant fill = 2 , archimedes = 6 , 2color - fill = 8 ,
//  bitmap fill = 9 , pattern fill = 10 , texture fill = 11

static const char *cdr_fill_name(uint16_t mode)
{
    switch (mode)
    {

    case CDR_FILL_NO:
        return "CDR_FILL_NO";

    case CDR_FILL_UNIFORM:
        return "CDR_FILL_UNIFORM";

    case CDR_FILL_GRADIENT:
        return "CDR_FILL_GRADIENT";

    case CDR_FILL_POSTSCRIPT:
        return "CDR_FILL_POSTSCRIPT";

    case CDR_FILL_TWO_COLOR:
        return "CDR_FILL_TWO_COLOR";

    case CDR_FILL_BITMAP:
        return "CDR_FILL_BITMAP";

    case CDR_FILL_PATTERN:
        return "CDR_FILL_PATTERN";

    case CDR_FILL_TEXTURE:
        return "CDR_FILL_TEXTURE";

    default:
        return "UNKNOWN";
    }
}

static const char *cdr_uniform_fill_name(uint16_t mode)
{
    switch (mode)
    {

    case CDR_FILL_DOC_PALETTE:
        return "DOC_PALETTE";

    case CDR_FILL_PALETTE_LAB:
        return "CDR_FILL_PALETTE_LAB";

    case CDR_FILL_RGB:
        return "RGB";

    case CDR_FILL_CMY:
        return "CMY";

    case CDR_FILL_HSB:
        return "HSB";

    case CDR_FILL_HLS:
        return "HLS";

    case CDR_FILL_GRAY:
        return "GRAY";

    case CDR_FILL_YIQ:
        return "YIQ";

    case CDR_FILL_CMYK:
        return "CMYK";

    case CDR_FILL_LAB:
        return "LAB";

    case CDR_FILL_PALETTE:
        return "PALETTE";

    case CDR_FILL_REG:
        return "REGISTRATION";

    default:
        return "UNKNOWN";
    }
}

/* تعداد بایت لازم برای هر مدل؛ 0 یعنی مدل پشتیبانی نمی‌شود */
static size_t cdr_color_mode_size(uint16_t mode)
{
    switch (mode)
    {
    case CDR_FILL_RGB:
    case CDR_FILL_CMY:
    case CDR_FILL_LAB:
    case CDR_FILL_YIQ:
        return 3;
    case CDR_FILL_CMYK:
    case CDR_FILL_HSB:
    case CDR_FILL_HLS:
        return 4;
    case CDR_FILL_GRAY:
        return 1;
    default:
        return 0;
    }
}

/* p به ابتدای بایت‌های رنگ اشاره می‌کند. avail = بایت‌های باقی‌مانده تا آخر داده */
static int cdr_read_color_by_mode(uint16_t mode, const uint8_t *p, size_t avail,
                                  CDR_Context_Color_Value *out)
{
    memset(out, 0, sizeof *out);
    out->mode = mode;

    size_t need = cdr_color_mode_size(mode);
    if (need == 0 || avail < need)
        return -1;

    memcpy(out->raw, p, need);

    switch (mode)
    {
    case CDR_FILL_RGB: /* ترتیب فایل: B, G, R */
        out->b = p[0];
        out->g = p[1];
        out->r = p[2];
        break;
    case CDR_FILL_CMYK:
        out->c = p[0];
        out->m = p[1];
        out->y = p[2];
        out->k = p[3];
        break;
    case CDR_FILL_CMY:
        out->c = p[0];
        out->m = p[1];
        out->y = p[2];
        break;
    case CDR_FILL_GRAY:
        out->k = p[0]; /* نیاز به تأیید با dump */
        break;
    case CDR_FILL_HSB:
        out->h = (uint16_t)cdr_read_uint(p, 2);
        out->s = p[2];
        out->b = p[3];
        break;
    case CDR_FILL_HLS:
        out->h = (uint16_t)cdr_read_uint(p, 2);
        out->l = p[2];
        out->s = p[3];
        break;
    case CDR_FILL_LAB:
        out->l = p[0];
        out->a = p[1];
        out->b = p[2];
        break;
    case CDR_FILL_YIQ:
        out->y = p[0];
        out->i = p[1];
        out->q = p[2];
        break;
    default:
        return -1;
    }
    return 0;
}

static void cdr_print_palette_fill(const CDR_Context_Fild *fild,
                                   const CDR_Palette *palette,
                                   const CDR_Palette_Color *pc)
{
    const typeof(fild->uniform_fill) *u = &fild->uniform_fill;

    printf("fild->uniform PALETTE palette_id=%u color_id=%u tint=%u%%\n",
           (unsigned)u->palette_id,
           (unsigned)u->palette_color_id,
           (unsigned)u->palette_color_tint);

    if (u->palette_has_guid && u->palette_guid)
    {
        char guid[37];
        cdr_guid_to_string(u->palette_guid, guid);
        printf("  guid=%s\n", guid);
    }

    if (!palette)
    {
        printf("  palette: NOT FOUND\n");
        return;
    }

    printf("  palette_name=%s\n", palette->name ? palette->name : "(unnamed)");

    if (!pc)
    {
        printf("  color: id %u NOT FOUND in palette\n", (unsigned)u->palette_color_id);
        return;
    }

    printf("  color_name=%s  c=%u m=%u y=%u k=%u\n",
           pc->name ? pc->name : "(unnamed)",
           (unsigned)pc->c, (unsigned)pc->m,
           (unsigned)pc->y, (unsigned)pc->k);
}

static void cdr_print_color_value(const char *prefix, const CDR_Context_Color_Value *v)
{
    if (!prefix)
        prefix = "";

    size_t n = cdr_color_mode_size(v->mode);
    if (n == 0 || n > sizeof v->raw)
        n = sizeof v->raw;

    /* بایت‌های خام به صورت یک رشته‌ی hex */
    char raw[4 * 3 + 1] = {0};
    for (size_t i = 0; i < n; i++)
        snprintf(raw + i * 3, sizeof raw - i * 3, "%02X ", v->raw[i]);
    if (n > 0)
        raw[n * 3 - 1] = '\0'; /* حذف فاصله‌ی آخر */

    const char *name = cdr_uniform_fill_name(v->mode);

    switch (v->mode)
    {
    case CDR_FILL_RGB:
        printf("%s %s r=%u g=%u b=%u  hex=#%02X%02X%02X  [raw %s]\n",
               prefix, name, v->r, v->g, v->b, v->r, v->g, v->b, raw);
        break;

    case CDR_FILL_CMYK:
        printf("%s %s c=%.1f%% m=%.1f%% y=%.1f%% k=%.1f%%  [raw %s]\n",
               prefix, name,
               v->c / 255.0 * 100, v->m / 255.0 * 100,
               v->y / 255.0 * 100, v->k / 255.0 * 100, raw);
        break;

    case CDR_FILL_CMY:
        printf("%s %s c=%.1f%% m=%.1f%% y=%.1f%%  [raw %s] (scale unverified)\n",
               prefix, name,
               v->c / 255.0 * 100, v->m / 255.0 * 100, v->y / 255.0 * 100, raw);
        break;

    case CDR_FILL_GRAY:
        printf("%s %s k=%u (%.1f%%)  [raw %s] (scale unverified)\n",
               prefix, name, v->k, v->k / 255.0 * 100, raw);
        break;

    case CDR_FILL_HSB:
        printf("%s %s h=%u s=%.1f%% b=%.1f%%  [raw %s]\n",
               prefix, name, v->h,
               v->s / 255.0 * 100, v->b / 255.0 * 100, raw);
        break;

    case CDR_FILL_HLS:
        printf("%s %s h=%u l=%.1f%% s=%.1f%%  [raw %s]\n",
               prefix, name, v->h,
               v->l / 255.0 * 100, v->s / 255.0 * 100, raw);
        break;

    case CDR_FILL_LAB:
        printf("%s %s L=%.1f a=%.1f b=%d  [raw %s]\n",
               prefix, name,
               v->l / 255.0 * 100,
               v->a / 255.0 * 100 / 2,
               (int)v->b - 128, raw);
        break;

    case CDR_FILL_YIQ:
        printf("%s %s y=%u i=%u q=%u  [raw %s] (scale unverified)\n",
               prefix, name, v->y, v->i, v->q, raw);
        break;

    default:
        printf("%s %s (mode=%u) unsupported  [raw %s]\n",
               prefix, name, (unsigned)v->mode, raw);
        break;
    }
}

static void cdr_apply_color_to_uniform(CDR_Context_Fild *fild, const CDR_Context_Color_Value *v)
{
    fild->uniform_fill.r = v->r;
    fild->uniform_fill.g = v->g;
    fild->uniform_fill.c = v->c;
    fild->uniform_fill.m = v->m;
    fild->uniform_fill.h = v->h;
    fild->uniform_fill.l = v->l;
    fild->uniform_fill.a = v->a;
    fild->uniform_fill.i = v->i;
    fild->uniform_fill.q = v->q;
    fild->uniform_fill.s = v->s;

    switch (v->mode)
    {
    case CDR_FILL_RGB:
    case CDR_FILL_HSB:
    case CDR_FILL_LAB:
        fild->uniform_fill.b = v->b;
        break;
    default:
        break;
    }
    switch (v->mode)
    {
    case CDR_FILL_CMYK:
    case CDR_FILL_CMY:
    case CDR_FILL_YIQ:
        fild->uniform_fill.y = v->y;
        break;
    default:
        break;
    }
    fild->uniform_fill.k = v->k;
}

static int cdr_parse_fild_palette(CDR_Context *context, CDR_Context_Fild *fild,
                                  const uint8_t *ptr, int pos)
{
    fild->uniform_fill.palette_color_id = cdr_read_uint(ptr + pos, 2);
    pos += 2;
    fild->uniform_fill.palette_color_tint = cdr_read_uint(ptr + pos, 1);

    const CDR_Palette *palette = NULL;
    pos = 44;

    if (context->version >= CDR_VER_1300 && context->version <= CDR_VER_1700)
    {
        free(fild->uniform_fill.palette_guid);
        fild->uniform_fill.palette_guid = malloc(16);
        if (!fild->uniform_fill.palette_guid)
            return -1;

        memcpy(fild->uniform_fill.palette_guid, ptr + pos, 16);
        fild->uniform_fill.palette_has_guid = 1;

        char guid_string[37];
        cdr_guid_to_string(fild->uniform_fill.palette_guid, guid_string);
        palette = cdr_palette_get_by_guid(guid_string);
    }
    else if (context->version == CDR_VER_1100 || context->version == CDR_VER_1200)
    {
        palette = cdr_palette_get(fild->uniform_fill.palette_id);
    }

    const CDR_Palette_Color *pc = palette
                                      ? cdr_palette_find(palette, fild->uniform_fill.palette_color_id)
                                      : NULL;

    cdr_print_palette_fill(fild, palette, pc);

    if (!pc)
        return 0;

    fild->uniform_fill.c = pc->c;
    fild->uniform_fill.m = pc->m;
    fild->uniform_fill.y = pc->y;
    fild->uniform_fill.k = pc->k;
    return 0;
}

static int cdr_parse_fild_uniform(CDR_Context *context, CDR_Context_Fild *fild,
                                  const uint8_t *ptr)
{
    int pos;

    if (context->version >= CDR_VER_1300 && context->version <= CDR_VER_1700)
    {
        fild->uniform_fill.mode = cdr_read_uint(ptr + 27, 2);
        fild->uniform_fill.palette_id = cdr_read_uint(ptr + 29, 2);
    }
    else if (context->version == CDR_VER_1200 || context->version == CDR_VER_1100)
    {
        fild->uniform_fill.mode = cdr_read_uint(ptr + 8, 2);
        fild->uniform_fill.palette_id = cdr_read_uint(ptr + 10, 2);
    }

    pos = (context->version <= CDR_VER_1200 && context->version >= CDR_VER_500) ? 16 : 35;

    printf("fild->uniform_fill.mode: %s (%u)\n",
           cdr_uniform_fill_name(fild->uniform_fill.mode),
           (unsigned)fild->uniform_fill.mode);

#if CDR_ENABLE_PALETTES
    if (fild->uniform_fill.mode == CDR_FILL_PALETTE)
        return cdr_parse_fild_palette(context, fild, ptr, pos);
#endif

    CDR_Context_Color_Value v;
    if (fild->size < (size_t)pos ||
        cdr_read_color_by_mode(fild->uniform_fill.mode, ptr + pos,
                               fild->size - (size_t)pos, &v) != 0)
        return 0;

    cdr_apply_color_to_uniform(fild, &v);
    cdr_print_color_value("fild->uniform", &v);
    return 0;
}

#define CDR_GRAD_TYPE_OFFSET 22
#define CDR_GRAD_ANGLE_OFFSET 32
#define CDR_GRAD_MID_OFFSET 60
#define CDR_GRAD_COUNT_OFFSET 62
#define CDR_GRAD_STOPS_OFFSET 64
#define CDR_GRAD_STOP_SIZE 45
#define CDR_GRAD_STOP_MODE 5 /* uint16 */
#define CDR_GRAD_STOP_COLOR 13
#define CDR_GRAD_STOP_POSITION 43 /* uint16 */

static int cdr_parse_fild_gradient(CDR_Context_Fild *fild, const uint8_t *ptr)
{
    CDR_Context_Gradient *g = &fild->gradient;

    memset(g, 0, sizeof *g);

    if (fild->size < CDR_GRAD_STOPS_OFFSET)
        return 0;

    g->type = cdr_read_uint(ptr + CDR_GRAD_TYPE_OFFSET, 4);
    g->angle = (int32_t)cdr_read_uint(ptr + CDR_GRAD_ANGLE_OFFSET, 4) / 1000000.0;
    g->midpoint = cdr_read_uint(ptr + CDR_GRAD_MID_OFFSET, 2);
    g->count = cdr_read_uint(ptr + CDR_GRAD_COUNT_OFFSET, 2);

    printf("fild->gradient.type %u angle %.3f midpoint %u count %u\n",
           (unsigned)g->type, g->angle, (unsigned)g->midpoint, (unsigned)g->count);

    if (g->count == 0 ||
        CDR_GRAD_STOPS_OFFSET + (size_t)g->count * CDR_GRAD_STOP_SIZE > fild->size)
    {
        fprintf(stderr, "[FILD] invalid gradient stop count %u\n", (unsigned)g->count);
        g->count = 0;
        return 0;
    }

    g->stops = calloc(g->count, sizeof *g->stops);
    if (!g->stops)
    {
        g->count = 0;
        return -1;
    }

    for (uint16_t i = 0; i < g->count; i++)
    {
        const uint8_t *s = ptr + CDR_GRAD_STOPS_OFFSET + (size_t)i * CDR_GRAD_STOP_SIZE;

        CDR_Context_Gradient_Stop *st = &g->stops[i];

        uint16_t model = cdr_read_uint(s + CDR_GRAD_STOP_MODE, 2);
        st->position = cdr_read_uint(s + CDR_GRAD_STOP_POSITION, 2);

        if (cdr_read_color_by_mode(model, s + CDR_GRAD_STOP_COLOR,
                                   CDR_GRAD_STOP_POSITION - CDR_GRAD_STOP_COLOR,
                                   &st->color) != 0)
        {
            st->color.mode = model;
            memcpy(st->color.raw, s + CDR_GRAD_STOP_COLOR, 4);
        }

        printf("  stop %u pos=%u ", (unsigned)i, (unsigned)st->position);
        cdr_print_color_value("", &st->color);
    }

    size_t type2_off = CDR_GRAD_STOPS_OFFSET + (size_t)g->count * CDR_GRAD_STOP_SIZE + 72;
    g->spread = cdr_read_uint(ptr + type2_off, 2);

    return 0;
}

int cdr_parse_chunk_fild(CDR_Context *context, CDR_Context_Fild *fild, CDR_Riff_Node *node)
{
    int pos = 0;
    uint8_t *ptr = node->data;

    if (context->generation == CDR_FORMAT_GEN_4)
    {
        fild->file_id = cdr_read_uint(ptr + 0, 4);
        fild->size = cdr_read_uint(ptr + 4, 4);
        fild->offset = cdr_read_uint(ptr + 8, 4);
        fild->root_size = node->size;
        fild->root_offset = node->offset;
        ptr = context->resources.content_files[fild->file_id].raw.data + fild->offset;
    }
    else
    {
        fild->size = node->size;
        fild->offset = node->offset;
    }

    fild->id = cdr_read_uint(ptr + pos, 4);
    pos += 4;

    if (context->version >= CDR_VER_1300 && context->version <= CDR_VER_1700)
    {
        fild->version = cdr_read_uint(ptr + pos, 4);
        pos += 4;
        fild->param3 = cdr_read_uint(ptr + pos, 4);
        pos += 4;
        fild->mode = cdr_read_uint(ptr + pos, 2);
    }
    else if (context->version == CDR_VER_1200 || context->version == CDR_VER_1100)
    {
        fild->mode = cdr_read_uint(ptr + pos, 2);
    }

    printf("fild->mode: %s (%u)\n", cdr_fill_name(fild->mode), (unsigned)fild->mode);

    if (fild->mode == CDR_FILL_UNIFORM)
        return cdr_parse_fild_uniform(context, fild, ptr);

    if (fild->mode == CDR_FILL_GRADIENT)
        return cdr_parse_fild_gradient(fild, ptr);

    return 0;
}

void cdr_fild_free(CDR_Context_Fild *fild)
{
    if (!fild)
        return;

    free(fild->uniform_fill.palette_guid);
    fild->uniform_fill.palette_guid = NULL;

    free(fild->gradient.stops);
    fild->gradient.stops = NULL;
    fild->gradient.count = 0;
}

// int cdr_parse_chunk_fild(CDR_Context *context, CDR_Context_Fild *fild, CDR_Riff_Node *node)
// {

//     int pos = 0;
//     uint8_t *ptr = node->data;
//     if (context->generation == CDR_FORMAT_GEN_4)
//     {
//         fild->file_id = cdr_read_uint(ptr + 0, 4);
//         fild->size = cdr_read_uint(ptr + 4, 4);
//         fild->offset = cdr_read_uint(ptr + 8, 4);
//         fild->root_size = node->size;
//         fild->root_offset = node->offset;
//         ptr = context->resources.content_files[fild->file_id].raw.data + fild->offset;
//     }
//     else
//     {
//         fild->size = node->size;
//         fild->offset = node->offset;
//     }

//     fild->id = cdr_read_uint(ptr + pos, 4);
//     pos += 4;

//     if (context->version >= CDR_VER_1300 && context->version <= CDR_VER_1700)
//     {
//         fild->version = cdr_read_uint(ptr + pos, 4);
//         pos += 4;
//         fild->param3 = cdr_read_uint(ptr + pos, 4);
//         pos += 4;
//         fild->mode = cdr_read_uint(ptr + pos, 2);
//     }
//     else if (context->version == CDR_VER_1200 || context->version == CDR_VER_1100)
//     {
//         fild->mode = cdr_read_uint(ptr + pos, 2);
//     }

//     printf("fild->mode: %s (%u)\n",
//            cdr_fill_name(fild->mode),
//            (unsigned)fild->mode);

//     if (fild->mode == CDR_FILL_UNIFORM)
//     {

//         if (context->version >= CDR_VER_1300 && context->version <= CDR_VER_1700)
//         {
//             pos = 27;
//             fild->uniform_fill.mode = cdr_read_uint(ptr + pos, 2);
//             pos = 29;
//             fild->uniform_fill.palette_id = cdr_read_uint(ptr + pos, 2);
//         }
//         else if (context->version == CDR_VER_1200 || context->version == CDR_VER_1100)
//         {
//             pos = 8;
//             fild->uniform_fill.mode = cdr_read_uint(ptr + pos, 2);
//             pos = 10;
//             fild->uniform_fill.palette_id = cdr_read_uint(ptr + pos, 2);
//         }

//         if (context->version <= CDR_VER_1200 && context->version >= CDR_VER_500)
//             pos = 16;
//         else
//             pos = 35;

//         printf("fild->uniform_fill.mode: %s (%u)\n",
//                cdr_uniform_fill_name(fild->uniform_fill.mode),
//                (unsigned)fild->uniform_fill.mode);

//         if (fild->uniform_fill.mode == CDR_FILL_RGB)
//         {
//             fild->uniform_fill.b = cdr_read_uint(ptr + pos, 1);
//             pos += 1;
//             fild->uniform_fill.g = cdr_read_uint(ptr + pos, 1);
//             pos += 1;
//             fild->uniform_fill.r = cdr_read_uint(ptr + pos, 1);

//             printf("fild->r %f\n", ((float)fild->uniform_fill.r));
//             printf("fild->g %f\n", ((float)fild->uniform_fill.g));
//             printf("fild->b %f\n", ((float)fild->uniform_fill.b));
//         }
//         else if (fild->uniform_fill.mode == CDR_FILL_CMYK)
//         {
//             fild->uniform_fill.c = cdr_read_uint(ptr + pos, 1);
//             pos += 1;
//             fild->uniform_fill.m = cdr_read_uint(ptr + pos, 1);
//             pos += 1;
//             fild->uniform_fill.y = cdr_read_uint(ptr + pos, 1);
//             pos += 1;
//             fild->uniform_fill.k = cdr_read_uint(ptr + pos, 1);
//             pos += 1;

//             printf("fild->c %f\n", ((float)fild->uniform_fill.c / 255.0) * 100);
//             printf("fild->m %f\n", ((float)fild->uniform_fill.m / 255.0) * 100);
//             printf("fild->y %f\n", ((float)fild->uniform_fill.y / 255.0) * 100);
//             printf("fild->k %f\n", ((float)fild->uniform_fill.k / 255.0) * 100);
//         }
//         else if (fild->uniform_fill.mode == CDR_FILL_HSB)
//         {
//             fild->uniform_fill.h = cdr_read_uint(ptr + pos, 2);
//             pos += 2;
//             fild->uniform_fill.s = cdr_read_uint(ptr + pos, 1);
//             pos += 1;
//             fild->uniform_fill.b = cdr_read_uint(ptr + pos, 1);

//             printf("fild->h %f\n", ((float)fild->uniform_fill.h));
//             printf("fild->s %f\n", ((float)fild->uniform_fill.s / 255.0) * 100);
//             printf("fild->b %f\n", ((float)fild->uniform_fill.b / 255.0) * 100);
//         }
//         else if (fild->uniform_fill.mode == CDR_FILL_HLS)
//         {
//             fild->uniform_fill.h = cdr_read_uint(ptr + pos, 2);
//             pos += 2;
//             fild->uniform_fill.l = cdr_read_uint(ptr + pos, 1);
//             pos += 1;
//             fild->uniform_fill.s = cdr_read_uint(ptr + pos, 1);

//             printf("fild->h %f\n", ((float)fild->uniform_fill.h));
//             printf("fild->l %f\n", ((float)fild->uniform_fill.l / 255.0) * 100);
//             printf("fild->s %f\n", ((float)fild->uniform_fill.s / 255.0) * 100);
//         }
//         else if (fild->uniform_fill.mode == CDR_FILL_LAB)
//         {
//             fild->uniform_fill.l = cdr_read_uint(ptr + pos, 1);
//             pos += 1;
//             fild->uniform_fill.a = cdr_read_uint(ptr + pos, 1);
//             pos += 1;
//             fild->uniform_fill.b = cdr_read_uint(ptr + pos, 1);

//             printf("fild->l %f\n", ((float)fild->uniform_fill.l / 255.0) * 100);
//             printf("fild->a %f\n", ((float)fild->uniform_fill.a / 255.0) * 100 / 2);
//             printf("fild->b %f\n", ((float)fild->uniform_fill.b) - 128);
//         }
//         else if (fild->uniform_fill.mode == CDR_FILL_YIQ)
//         {
//             fild->uniform_fill.y = cdr_read_uint(ptr + pos, 1);
//             pos += 1;
//             fild->uniform_fill.i = cdr_read_uint(ptr + pos, 1);
//             pos += 1;
//             fild->uniform_fill.q = cdr_read_uint(ptr + pos, 1);

//             printf("fild->y %f\n", ((float)fild->uniform_fill.y));
//             printf("fild->i %f\n", ((float)fild->uniform_fill.i));
//             printf("fild->q %f\n", ((float)fild->uniform_fill.q));
//         }
//         else if (fild->uniform_fill.mode == CDR_FILL_PALETTE)
//         {
//             printf("fild->palette_id %d\n", fild->uniform_fill.palette_id);

//             fild->uniform_fill.palette_color_id = cdr_read_uint(ptr + pos, 2);
//             pos += 2;

//             fild->uniform_fill.palette_color_tint = cdr_read_uint(ptr + pos, 1);
//             pos += 1;

//             printf("fild->palette_color_id %u\n",
//                    (unsigned)fild->uniform_fill.palette_color_id);

//             printf("fild->palette_color_tint %u\n",
//                    (unsigned)fild->uniform_fill.palette_color_tint);

//             /* Read palette GUID */
//             pos = 44;
//             const CDR_Palette *palette = NULL;

//             if (context->version >= CDR_VER_1300 && context->version <= CDR_VER_1700)
//             {
//                 fild->uniform_fill.palette_guid = malloc(16);
//                 memcpy(fild->uniform_fill.palette_guid, ptr + pos, 16);
//                 fild->uniform_fill.palette_has_guid = 1;

//                 char guid_string[37];
//                 cdr_guid_to_string(fild->uniform_fill.palette_guid, guid_string);

//                 palette = cdr_palette_get_by_guid(guid_string);
//             }
//             else if (context->version == CDR_VER_1100 || context->version == CDR_VER_1200)
//             {
//                 palette = cdr_palette_get(fild->uniform_fill.palette_id);
//             }

//             if (!palette)
//             {
//                 fprintf(stderr, "[FILD] Palette not found by GUID\n");

//                 for (int i = 0; i < 16; i++)
//                     printf("%02X", fild->uniform_fill.palette_guid[i]);

//                 printf("\n");
//                 return 0;
//             }

//             printf("palette_name: %s\n",
//                    palette->name ? palette->name : "(unnamed)");

//             /* Find color in palette */
//             const CDR_Palette_Color *palette_color =
//                 cdr_palette_find(palette, fild->uniform_fill.palette_color_id);

//             if (!palette_color)
//             {
//                 fprintf(stderr,
//                         "[FILD] Color ID %u not found in palette '%s'\n",
//                         (unsigned)fild->uniform_fill.palette_color_id,
//                         palette->name ? palette->name : "(unnamed)");
//                 return 0;
//             }

//             printf("palette_name_color: %s\n",
//                    palette_color->name ? palette_color->name : "(unnamed)");

//             printf("fild->c %u\n", (unsigned)palette_color->c);
//             printf("fild->m %u\n", (unsigned)palette_color->m);
//             printf("fild->y %u\n", (unsigned)palette_color->y);
//             printf("fild->k %u\n", (unsigned)palette_color->k);

//             fild->uniform_fill.c = palette_color->c;
//             fild->uniform_fill.y = palette_color->y;
//             fild->uniform_fill.k = palette_color->k;
//             fild->uniform_fill.m = palette_color->m;
//         }
//     }
//     else if (fild->mode == CDR_FILL_GRADIENT)
//     {
//         enum { GRAD_STOP_SIZE = 45, GRAD_STOPS_OFFSET = 64 };

//         fild->gradient.type     = cdr_read_uint(ptr + 22, 4);
//         fild->gradient.angle    = (int32_t)cdr_read_uint(ptr + 32, 4) / 1000000.0;
//         fild->gradient.midpoint = cdr_read_uint(ptr + 60, 2);
//         fild->gradient.count    = cdr_read_uint(ptr + 62, 2);
//         fild->gradient.stops    = NULL;

//         printf("fild->gradient.type %u\n", (unsigned)fild->gradient.type);
//         printf("fild->gradient.angle %.3f\n", fild->gradient.angle);
//         printf("fild->gradient.midpoint %u\n", (unsigned)fild->gradient.midpoint);
//         printf("fild->gradient.count %u\n", (unsigned)fild->gradient.count);

//         /* جلوگیری از خواندن بیرون از chunk در فایل خراب */
//         if (fild->gradient.count == 0 ||
//             GRAD_STOPS_OFFSET + (size_t)fild->gradient.count * GRAD_STOP_SIZE > fild->size)
//         {
//             fprintf(stderr, "[FILD] invalid gradient stop count %u\n",
//                     (unsigned)fild->gradient.count);
//             fild->gradient.count = 0;
//             return 0;
//         }

//         fild->gradient.stops = calloc(fild->gradient.count,
//                                       sizeof *fild->gradient.stops);
//         if (!fild->gradient.stops)
//         {
//             fild->gradient.count = 0;
//             return -1;
//         }

//         for (uint16_t i = 0; i < fild->gradient.count; i++)
//         {
//             const uint8_t *s = ptr + GRAD_STOPS_OFFSET + (size_t)i * GRAD_STOP_SIZE;
//             CDR_Context_Gradient_Stop *st = &fild->gradient.stops[i];

//             st->model    = cdr_read_uint(s + 5, 2);
//             memcpy(st->raw, s + 13, 4);
//             st->position = cdr_read_uint(s + 43, 2);

//             /* مدل 5 در dump: B, G, R */
//             st->b = s[13];
//             st->g = s[14];
//             st->r = s[15];

//             printf("  stop %u: model=%u raw=%02X %02X %02X %02X pos=%u\n",
//                    (unsigned)i, (unsigned)st->model,
//                    s[13], s[14], s[15], s[16], (unsigned)st->position);
//         }
//     }
//     return 0;
// }