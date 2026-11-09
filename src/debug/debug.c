#include <zip.h>
#include <sys/stat.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <wchar.h>

#include "parser.h"
#include "utils.h"
#include "tokens.h"
#include "context.h"

#include "debug.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#include <dirent.h>

#include <unistd.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "zip/zip.h"

#ifdef _WIN32
#include <direct.h>
#define MKDIR(path) _mkdir(path)
#else
#include <errno.h>
#define MKDIR(path) mkdir(path, 0755)
#endif

static void mkdir_if_needed(const char *path)
{
    if (!path || !*path)
        return;
    MKDIR(path);
}

static void make_parent_dirs(const char *filepath)
{
    char tmp[1024];
    size_t len = strlen(filepath);

    if (len >= sizeof(tmp))
        return;

    strcpy(tmp, filepath);

    for (size_t i = 1; i < len; i++)
    {
        if (tmp[i] == '/' || tmp[i] == '\\')
        {
            char old = tmp[i];
            tmp[i] = '\0';
            mkdir_if_needed(tmp);
            tmp[i] = old;
        }
    }
}

int remove_directory_recursive(const char *path)
{
    DIR *dir = opendir(path);
    if (!dir)
        return -1;

    struct dirent *entry;
    char fullpath[1024];

    while ((entry = readdir(dir)) != NULL)
    {

        if (strcmp(entry->d_name, ".") == 0 ||
            strcmp(entry->d_name, "..") == 0)
            continue;

        snprintf(fullpath, sizeof(fullpath), "%s/%s", path, entry->d_name);

        struct stat statbuf;
        if (stat(fullpath, &statbuf) == 0)
        {
            if (S_ISDIR(statbuf.st_mode))
            {

                remove_directory_recursive(fullpath);
            }
            else
            {

                remove(fullpath);
            }
        }
    }

    closedir(dir);

    return rmdir(path);
}

int directory_exists(const char *path)
{
    struct stat st;
    return (stat(path, &st) == 0 && S_ISDIR(st.st_mode));
}

int cdr_debug_unzip(const char *input, const char *outdir)
{

    if (directory_exists(outdir))
    {

        remove_directory_recursive(outdir);
    }

    mkdir_if_needed(outdir);

    CDR_Zip_Archive archive = {0};

    if (cdr_zip_open(&archive, input) != 0)
    {
        printf("Failed to open CDR: %s\n", input);
        return 1;
    }

    int count = cdr_zip_num_entries(&archive);

    for (int i = 0; i < count; i++)
    {
        const char *name = cdr_zip_get_name(&archive, i);
        if (!name || !*name)
            continue;

        char outpath[1024];
        snprintf(outpath, sizeof(outpath), "%s/%s", outdir, name);

        size_t name_len = strlen(name);

        if (name[name_len - 1] == '/' || name[name_len - 1] == '\\')
        {
            make_parent_dirs(outpath);
            mkdir_if_needed(outpath);
            printf("dir  %s\n", outpath);
            continue;
        }

        make_parent_dirs(outpath);

        CDR_Buffer file = {0};
        if (cdr_zip_read_file(&archive, name, &file) != 0)
        {
            printf("skip %s (read failed)\n", name);
            continue;
        }

        FILE *f = fopen(outpath, "wb");
        if (!f)
        {
            printf("skip %s (cannot write %s)\n", name, outpath);
            free(file.data);
            continue;
        }

        fwrite(file.data, 1, file.size, f);
        fclose(f);

        // printf("file %s (%zu bytes)\n", outpath, file.size);

        free(file.data);
    }

    cdr_zip_close(&archive);

    // printf("Done\n");
    return 0;
}

void print_indent(int depth)
{
    for (int i = 0; i < depth * 2; i++)
        printf(" ");
}

void print_guid(uint8_t *guid)
{
    printf("%02x%02x%02x%02x-%02x%02x-%02x%02x-%02x%02x-%02x%02x%02x%02x%02x%02x\n",
           guid[0], guid[1], guid[2], guid[3],
           guid[4], guid[5],
           guid[6], guid[7],
           guid[8], guid[9],
           guid[10], guid[11], guid[12], guid[13], guid[14], guid[15]);
}

void cdr_debug_print_riff_list(CDR_Riff_Node *list, CDR_Context_Generation gen, int depth)
{
    const char *color = cdr_token_color(list->token);
    switch (list->token)
    {

    case CDR_TOKEN_CDR:
        printf("%s%.4s: type=%.4s (size=%u offset=%ld) \n%s", color, list->id, list->name, list->size, list->offset, CDR_CLR_RESET);
        break;

    case CDR_TOKEN_CMPR:
        printf("%s%.4s: cmpr (compressed) (size=%u offset=%ld)%s\n", color, list->id, list->size, list->offset, CDR_CLR_RESET);
        break;

    case CDR_TOKEN_STLT:
        printf("%s%.4s: stlt (styles) (size=%u offset=%ld)%s\n", color, list->id, list->size, list->offset, CDR_CLR_RESET);
        break;

    case CDR_TOKEN_INFO:
        printf("%s%.4s: info (size=%u offset=%ld)\n%s", color, list->id, list->size, list->offset, CDR_CLR_RESET);
        break;

    case CDR_TOKEN_OBJ:
        printf("%s%.4s: %.4s (size=%u offset=%ld)%s \n", color, list->id, list->name, list->size, list->offset, CDR_CLR_RESET);
        break;

    default:
        printf("%s%.4s: %.4s (size=%u offset=%ld)%s \n", color, list->id, list->name, list->size, list->offset, CDR_CLR_RESET);
        break;
    }
}

void cdr_debug_print_riff_chunk_data(CDR_Riff_Node *chunk, CDR_Context_Generation gen)
{

    int values_len = chunk->size < 4 ? 1 : chunk->size / 4;
    uint32_t *values = calloc(values_len, sizeof(uint32_t));

    for (int i = 0; i < values_len; i++)
    {
        values[i] = cdr_read_uint(chunk->data + i * 4, 4);
    }

    uint32_t size = chunk->size;
    uint32_t offset = chunk->offset;

    // char **tags = calloc(3, sizeof(char *));
    // // tags[0] = "file_id";
    // // tags[1] = "size_object";
    // // tags[2] = "offset_object";

    // tags[0] = "value1";
    // tags[1] = "value2";
    // tags[2] = "value3";
    if (gen == CDR_FORMAT_GEN_4)
    {
        printf("file_id=%d size_object=%d offset_object=%d value4=%d", values[0], values[1], values[2], values[3]);
    }
    else
    {
        // printf("value1=%d value2=%d value3=%d value4=%d", values[0], values[1], values[2], values[3]);
    }

    free(values);
}

void cdr_debug_print_riff_chunk(CDR_Riff_Node *chunk, CDR_Context_Generation gen)
{
    CDR_TokenType token = chunk->token;

    const char *color = cdr_token_color(token);

    uint32_t size = chunk->size;
    uint32_t offset = chunk->offset;
    char *id = chunk->id;

    switch (token)
    {
    case CDR_TOKEN_LODA:
        printf("%sCHUNK: loda (size=%u offset=%d) ", color, size, offset);
        cdr_debug_print_riff_chunk_data(chunk, gen);
        printf("%s\n", CDR_CLR_RESET);
        break;
    case CDR_TOKEN_VRSN:
        printf("%sCHUNK: vrsn (size=%u offset=%d) ", color, size, offset);
        cdr_debug_print_riff_chunk_data(chunk, gen);
        printf("%s\n", CDR_CLR_RESET);
        break;

    case CDR_TOKEN_DISP:
        printf("%sCHUNK: DISP (size=%u offset=%d) ", color, size, offset);
        cdr_debug_print_riff_chunk_data(chunk, gen);
        printf("%s\n", CDR_CLR_RESET);
        break;

    case CDR_TOKEN_SPID:
        printf("%sCHUNK: spid (size=%u offset=%d) ", color, size, offset);
        cdr_debug_print_riff_chunk_data(chunk, gen);
        printf("%s\n", CDR_CLR_RESET);
        break;

    case CDR_TOKEN_SUMI:
        printf("%sCHUNK: sumi (size=%u offset=%d) ", color, size, offset);
        cdr_debug_print_riff_chunk_data(chunk, gen);
        printf("%s\n", CDR_CLR_RESET);
        break;

    case CDR_TOKEN_FLGS:
        printf("%sCHUNK: flgs (size=%u offset=%d) ", color, size, offset);
        cdr_debug_print_riff_chunk_data(chunk, gen);
        printf("%s\n", CDR_CLR_RESET);
        break;

    case CDR_TOKEN_BBOX:
        printf("%sCHUNK: bbox (size=%u offset=%d) ", color, size, offset);
        cdr_debug_print_riff_chunk_data(chunk, gen);
        printf("%s\n", CDR_CLR_RESET);
        break;

    case CDR_TOKEN_OBBX:
        printf("%sCHUNK: obbx (size=%u offset=%d) ", color, size, offset);
        cdr_debug_print_riff_chunk_data(chunk, gen);
        printf("%s\n", CDR_CLR_RESET);
        break;

    case CDR_TOKEN_USDN:
        printf("%sCHUNK: usdn (size=%u offset=%d) ", color, size, offset);
        cdr_debug_print_riff_chunk_data(chunk, gen);
        printf("%s\n", CDR_CLR_RESET);
        break;

    case CDR_TOKEN_TRFD:
        printf("%sCHUNK: trfd (size=%u offset=%d) ", color, size, offset);
        cdr_debug_print_riff_chunk_data(chunk, gen);
        printf("%s\n", CDR_CLR_RESET);
        break;

    case CDR_TOKEN_FTIL:
        printf("%sCHUNK: ftil (size=%u offset=%d) ", color, size, offset);
        cdr_debug_print_riff_chunk_data(chunk, gen);
        printf("%s\n", CDR_CLR_RESET);
        break;

    case CDR_TOKEN_MCFG:
        printf("%sCHUNK: mcfg (size=%u offset=%d) ", color, size, offset);
        cdr_debug_print_riff_chunk_data(chunk, gen);
        printf("%s\n", CDR_CLR_RESET);
        break;

    case CDR_TOKEN_PREF:
        printf("%sCHUNK: pref (size=%u offset=%d) ", color, size, offset);
        cdr_debug_print_riff_chunk_data(chunk, gen);
        printf("%s\n", CDR_CLR_RESET);
        break;

    case CDR_TOKEN_PTRT:
        printf("%sCHUNK: ptrt (size=%u offset=%d) ", color, size, offset);
        cdr_debug_print_riff_chunk_data(chunk, gen);
        printf("%s\n", CDR_CLR_RESET);
        break;

    case CDR_TOKEN_FILD:
        printf("%sCHUNK: fild (size=%u offset=%d) ", color, size, offset);
        cdr_debug_print_riff_chunk_data(chunk, gen);
        printf("%s\n", CDR_CLR_RESET);
        break;

    case CDR_TOKEN_OUTL:
        printf("%sCHUNK: outl (size=%u offset=%d) ", color, size, offset);
        cdr_debug_print_riff_chunk_data(chunk, gen);
        printf("%s\n", CDR_CLR_RESET);
        break;

    case CDR_TOKEN_STLT:
        printf("%sCHUNK: stlt (size=%u offset=%d) ", color, size, offset);
        cdr_debug_print_riff_chunk_data(chunk, gen);
        printf("%s\n", CDR_CLR_RESET);
        break;

    default:
        printf("%sCHUNK: %.4s (size=%u offset=%d) ", color, id, size, offset);
        cdr_debug_print_riff_chunk_data(chunk, gen);
        printf("%s\n", CDR_CLR_RESET);
        break;
    }
}

void cdr_debug_riff_print_tree(CDR_Riff_Node *node, CDR_Context_Generation gen, int depth)
{
    while (node)
    {
        print_indent(depth);

        if (node->type == CDR_RIFF_NODE_LIST)
            cdr_debug_print_riff_list(node, gen, depth);
        else
            cdr_debug_print_riff_chunk(node, gen);

        if (node->children)
            cdr_debug_riff_print_tree(node->children, gen, depth + 1);

        node = node->next;
    }
}

void cdr_debug_print_riff(CDR_Riff *riff, CDR_Context_Generation gen)
{

    printf("Buffer Size: %lu\n", riff->raw.size);

    cdr_debug_riff_print_tree(riff->root, gen, 0);
}

void cdr_print_trfd(CDR_Context_Trfd *trfd)
{
    double a = trfd->data.matrix_a;
    double b = trfd->data.matrix_c;
    double c = trfd->data.matrix_b;
    double d = trfd->data.matrix_d;

    double posX = trfd->data.translate_x;
    double posY = trfd->data.translate_y;

    // -----------------------------------------
    // 1) Scale
    // -----------------------------------------
    double sx = sqrt(a * a + b * b);
    double sy = sqrt(c * c + d * d);

    if (sx < 1e-9)
        sx = 0.0;
    if (sy < 1e-9)
        sy = 0.0;

    //
    double norm_a = (sx != 0) ? (a / sx) : 1.0;
    double norm_b = (sx != 0) ? (b / sx) : 0.0;
    double norm_c = (sy != 0) ? (c / sy) : 0.0;
    double norm_d = (sy != 0) ? (d / sy) : 1.0;

    // -----------------------------------------
    // 2) Rotation
    // -----------------------------------------
    double angle_rad = atan2(norm_b, norm_a);
    double angle_deg = angle_rad * 180.0 / M_PI;

    // -----------------------------------------
    // 3) Flip
    // -----------------------------------------
    double cos_a = cos(-angle_rad);
    double sin_a = sin(-angle_rad);

    double pure_flip_x = norm_a * cos_a - norm_b * sin_a;
    double pure_flip_y = norm_c * sin_a + norm_d * cos_a;

    bool flipX = (pure_flip_x < 0);
    bool flipY = (pure_flip_y < 0);

    // -----------------------------------------
    // PRINT
    // -----------------------------------------

    printf("            Scale X      : %.6f (%.2f%%)\n", sx, sx * 100);
    printf("            Scale Y      : %.6f (%.2f%%)\n", sy, sy * 100);
    printf("            Rotation     : %.6f deg\n", angle_deg);

    printf("            Flip X       : %s\n", flipX ? "YES" : "NO");
    printf("            Flip Y       : %s\n", flipY ? "YES" : "NO");

    printf("            Position X   : %.6f\n", posX);
    printf("            Position Y   : %.6f\n", posY);

    printf("            Matrix       :");
    printf(" [ %.6f  %.6f ]\n", a, b);
    printf("                           [ %.6f  %.6f ]\n", c, d);

    printf("            Param1       : %u\n", trfd->data.param1);
    printf("            Param2       : %u\n", trfd->data.param2);
    printf("            Param3       : %u\n", trfd->data.param3);
    printf("            Param4       : %u\n", trfd->data.param4);
    printf("            Param5       : %u\n", trfd->data.param5);
    printf("            Param6       : %u\n", trfd->data.param6);
    printf("            Param7       : %u\n", trfd->data.param7);
    printf("            Param8       : %u\n", trfd->data.param8);
    printf("            Param9       : %f\n", trfd->data.param9);
    printf("            Param16      : %f\n", trfd->data.param16);

    printf("\n");
}

void cdr_print_node_type(unsigned char type)
{
    switch (type)
    {
    case CDR_NODE_START:
        printf("CDR_NODE_START (0x04)\n");
        break;

    case CDR_NODE_START_CLOSE_DIRECT:
        printf("CDR_NODE_START_CLOSE_DIRECT (0x0C)\n");
        break;

    case CDR_NODE_START_CLOSE_DUPLICATE:
        printf("CDR_NODE_START_CLOSE_DUPLICATE (0x0D)\n");
        break;

    case CDR_NODE_SMOOTH:
        printf("CDR_NODE_SMOOTH (0x44)\n");
        break;

    case CDR_NODE_END_CLOSE_DIRECT:
        printf("CDR_NODE_END_CLOSE_DIRECT (0x48)\n");
        break;

    case CDR_NODE_END_CLOSE_DUPLICATE:
        printf("CDR_NODE_END_CLOSE_DUPLICATE (0x49)\n");
        break;

    case CDR_NODE_ANCHOR_WITH_HANDLE:
        printf("CDR_NODE_ANCHOR_WITH_HANDLE (0x84)\n");
        break;

    case CDR_NODE_ANCHOR_WITH_HANDLE_DUP:
        printf("CDR_NODE_ANCHOR_WITH_HANDLE_DUP (0x85)\n");
        break;

    case CDR_NODE_CUSP_WITH_HANDLE:
        printf("CDR_NODE_CUSP_WITH_HANDLE (0x94)\n");
        break;

    case CDR_NODE_HANDLE:
        printf("CDR_NODE_HANDLE (0xC0)\n");
        break;

    case CDR_NODE_HANDLE_DUP:
        printf("CDR_NODE_HANDLE_DUP (0xC5)\n");
        break;

    default:
        printf("UNKNOWN NODE TYPE: 0x%02X\n", type);
        break;
    }
}

char *cdr_path_without_ext(const char *path)
{
    if (!path)
        return NULL;

    size_t len = strlen(path);
    char *out = malloc(len + 1);
    if (!out)
        return NULL;

    strcpy(out, path);

    if (len >= 4)
        out[len - 4] = '\0';

    return out;
}

int cdr_debug_context_print(CDR *cdr)
{
    CDR_Context *context = cdr->context;
    CDR_Context_Root *root = context->root;
    CDR_File *content_files = context->resources.content_files;
    size_t content_file_count = context->resources.content_file_count;

    if (root->page_count == 0)
    {
        return 1;
    }

    printf("CDR Root Pages: %ld\n", root->page_count);

    for (int i = 0; i < root->page_count; i++)
    {
        CDR_Context_Layer **layers = root->pages[i]->layers;
        size_t layer_count = root->pages[i]->layer_count;

        printf("    Page: \n");

        for (int j = 0; j < layer_count; j++)
        {
            CDR_Context_Object **objects = layers[j]->objects;
            size_t object_count = layers[j]->object_count;

            printf("      Layer: \n");
            for (int k = 0; k < object_count; k++)
            {
                CDR_Context_Object *object = objects[k];

                printf("        Object\n");
                printf("        -----------------------------------\n");

                if (cdr->context->generation == CDR_FORMAT_GEN_4)
                {

                    printf("        Root Size   : %d\n", object->root_size);
                    printf("        Root Offset : %d\n", object->root_offset);
                    printf("        Size        : %d\n", object->size);
                    printf("        Offset      : %d\n", object->offset);
                    printf("        File ID     : %s\n", content_files[object->file_id].filename);
                }
                else
                {
                    printf("        Size        : %d\n", object->size);
                    printf("        Offset      : %d\n", object->offset);
                }

                if (object->spid.size)
                {
                    printf("\n          SPID\n");
                    if (cdr->context->generation == CDR_FORMAT_GEN_4)
                    {

                        printf("          Root Size   : %d\n", object->spid.root_size);
                        printf("          Root Offset : %d\n", object->spid.root_offset);

                        printf("          Size        : %d\n", object->spid.size);
                        printf("          Offset      : %d\n", object->spid.offset);
                        printf("          File ID     : %s\n\n", content_files[object->spid.file_id].filename);
                    }
                    else
                    {
                        printf("          Size        : %d\n", object->spid.size);
                        printf("          Offset      : %d\n\n", object->spid.offset);
                    }

                    printf("            GUID       : ");
                    print_guid(object->spid.guid);
                }

                printf("\n          BBOX\n");
                if (cdr->context->generation == CDR_FORMAT_GEN_4)
                {

                    printf("          Root Size   : %d\n", object->bbox.root_size);
                    printf("          Root Offset : %d\n", object->bbox.root_offset);

                    printf("          Size        : %d\n", object->bbox.size);
                    printf("          Offset      : %d\n", object->bbox.offset);
                    printf("          File ID     : %s\n\n", content_files[object->bbox.file_id].filename);
                }
                else
                {
                    printf("          Size        : %d\n", object->bbox.size);
                    printf("          Offset      : %d\n\n", object->bbox.offset);
                }

                printf("            xmin       : %f\n", object->bbox.xmin);
                printf("            xmax       : %f\n", object->bbox.xmax);
                printf("            ymin       : %f\n", object->bbox.ymin);
                printf("            ymax       : %f\n", object->bbox.ymax);

                printf("\n          OBBX\n");
                if (cdr->context->generation == CDR_FORMAT_GEN_4)
                {

                    printf("          Root Size   : %d\n", object->obbx.root_size);
                    printf("          Root Offset : %d\n", object->obbx.root_offset);

                    printf("          Size        : %d\n", object->obbx.size);
                    printf("          Offset      : %d\n", object->obbx.offset);
                    printf("          File ID     : %s\n\n", content_files[object->obbx.file_id].filename);
                }
                else
                {
                    printf("          Size        : %d\n", object->obbx.size);
                    printf("          Offset      : %d\n\n", object->obbx.offset);
                }
                printf("            xmin       : %f\n", object->obbx.xmin);
                printf("            xmax       : %f\n", object->obbx.xmax);
                printf("            ymin       : %f\n", object->obbx.ymin);
                printf("            ymax       : %f\n", object->obbx.ymax);
                printf("            Param1     : %f\n", object->obbx.param1);
                printf("            Param2     : %f\n", object->obbx.param2);
                printf("            Param3     : %f\n", object->obbx.param3);
                printf("            Param4     : %f\n", object->obbx.param4);

                printf("\n          LODA\n");
                if (cdr->context->generation == CDR_FORMAT_GEN_4)
                {

                    printf("          Root Size   : %d\n", object->loda.root_size);
                    printf("          Root Offset : %d\n", object->loda.root_offset);
                    printf("          Size        : %d\n", object->loda.size);
                    printf("          Offset      : %d\n", object->loda.offset);
                    printf("          File ID     : %s\n\n", content_files[object->loda.file_id].filename);
                }
                else
                {
                    printf("          Size        : %d\n", object->loda.size);
                    printf("          Offset      : %d\n\n", object->loda.offset);
                }
                printf("            Type       : %u\n", object->loda.shape_type);

                switch (object->loda.shape_type)
                {
                case CDR_LODA_ELLIPSE:
                {
                    CDR_Context_Loda_Ellipse *e = &object->loda.data.ellipse;
                    printf("            ---- Ellipse ----\n");
                    printf("            Width       : %d (%.3f cm)\n", e->geometry.width, fabs((double)e->geometry.width / 100000));
                    printf("            Height      : %d (%.3f cm)\n", e->geometry.height, fabs((double)e->geometry.height / 100000));
                    double start_angle = 360 - ((double)e->geometry.start_angle / 1000000.0);
                    start_angle = start_angle == 360 ? 0 : start_angle;
                    printf("            Start Angle : %d (%.2f deg)\n", e->geometry.start_angle, start_angle);
                    double end_angle = 360 - ((double)e->geometry.end_angle / 1000000.0);
                    end_angle = end_angle == 360 ? 0 : end_angle;
                    printf("            End Angle   : %d (%.2f deg)\n", e->geometry.end_angle, end_angle);
                    printf("            Param1      : %d\n", e->geometry.num1);
                    if (e->styles)
                    {
                        printf("            Styles JSON  : ");
                        cdr_json_print(e->styles);
                    }
                    break;
                }

                case CDR_LODA_RECT:
                {
                    CDR_Context_Loda_Rect *r = &object->loda.data.rect;

                    printf("            ---- Rectangle ----\n");
                    printf("            Width        : %f (%.3f cm)\n", r->geometry.width, r->geometry.width / 100000);
                    printf("            Height       : %f (%.3f cm)\n", r->geometry.height, -r->geometry.height / 100000);
                    printf("            Param1       : %f \n", r->geometry.param1);
                    printf("            Param2       : %f \n", r->geometry.param2);
                    printf("            Param3       : %d \n", r->geometry.param3);
                    printf("            Param4       : %d \n", r->geometry.param4);
                    printf("            corneradius1 : %f \n", r->geometry.corneradius1);
                    printf("            cornermode1  : %d \n", r->geometry.cornermode1);
                    printf("            Param6       : %d \n", r->geometry.param6);

                    printf("            Param7       : %d \n", r->geometry.param7);
                    printf("            Param8       : %d \n", r->geometry.param8);
                    printf("            corneradius2 : %f \n", r->geometry.corneradius2);
                    printf("            cornermode2  : %d \n", r->geometry.cornermode2);
                    printf("            Param9       : %d \n", r->geometry.param9);

                    printf("            Param10      : %d \n", r->geometry.param10);
                    printf("            Param11      : %d \n", r->geometry.param11);
                    printf("            corneradius3 : %f \n", r->geometry.corneradius3);
                    printf("            cornermode3  : %d \n", r->geometry.cornermode3);
                    printf("            Param12      : %d \n", r->geometry.param12);

                    printf("            Param13      : %d \n", r->geometry.param13);
                    printf("            Param14      : %d \n", r->geometry.param14);
                    printf("            corneradius4 : %f \n", r->geometry.corneradius4);
                    printf("            cornermode4  : %d \n", r->geometry.cornermode4);
                    printf("            Param15      : %d \n", r->geometry.param15);
                    if (r->styles)
                    {
                        printf("            Styles JSON  : ");
                        cdr_json_print(r->styles);
                    }
                    break;
                }

                case CDR_LODA_CURVE:
                {
                    CDR_Context_Loda_Curve *c = &object->loda.data.curve;
                    printf("            ---- Curve ----\n");
                    printf("            Point count   : %u\n", c->geometry.point_count);
                    if (c->geometry.points)
                    {
                        for (uint32_t i = 0; i < c->geometry.point_count; i++)
                        {
                            printf("              Point %u: (%d, %d)  type=",
                                   i, c->geometry.points[i].x, c->geometry.points[i].y);
                            cdr_print_node_type(c->geometry.points[i].type);
                        }
                        printf("\n");
                    }
                    else
                    {
                        printf("              (no point data)\n");
                    }

                    if (c->styles)
                    {
                        printf("            Styles JSON  : ");
                        cdr_json_print(c->styles);
                    }
                    break;
                }

                case CDR_LODA_TEXT:
                {
                    CDR_Context_Loda_Text *t = &object->loda.data.text;
                    printf("            ---- Text ----\n");
                    // printf("%ld\n", t->styles_size);
                    if (t->styles)
                    {
                        printf("            Styles JSON  : ");
                        cdr_json_print(t->styles);
                    }
                    break;
                }
                case CDR_LODA_TABLE:
                {
                    CDR_Context_Loda_Table *t = &object->loda.data.table;
                    printf("            ---- Table ----\n");
                    if (t->styles)
                    {
                        printf("            Styles JSON  : ");
                        cdr_json_print(t->styles);
                    }
                    break;
                }

                case CDR_LODA_POLYGON:
                {
                    CDR_Context_Loda_Polygon *p = &object->loda.data.polygon;

                    printf("            ---- Polygon ----\n");
                    printf("            Sides count  : %u\n", p->setting.sides_count);
                    printf("            Param1       : %u\n", p->setting.param1);
                    printf("            Param2       : %u\n", p->setting.param2);
                    printf("            Param3       : %u\n", p->setting.param3);
                    printf("            scale_x       : %f\n", p->setting.scale_x);
                    printf("            scale_y       : %f\n", p->setting.scale_y);
                    printf("            Param6       : %d\n", p->setting.param6);
                    printf("            Param7       : %d\n", p->setting.param7);
                    // printf("            Param8       : %d\n", p->setting.param8);
                    // printf("            Param9       : %d\n", p->setting.param9);
                    printf("            Sharpness    : %u\n", p->setting.sharpness);
                    printf("            Param11      : %u\n", p->setting.param11);
                    printf("            Point count   : %u\n", p->geometry.point_count);
                    if (p->geometry.points)
                    {
                        for (uint32_t i = 0; i < p->geometry.point_count; i++)
                        {
                            printf("              Point %u: (%d, %d)  type=",
                                   i, p->geometry.points[i].x, p->geometry.points[i].y);
                            cdr_print_node_type(p->geometry.points[i].type);
                        }
                        printf("\n");
                    }

                    if (p->styles)
                    {
                        printf("            Styles JSON  : ");
                        cdr_json_print(p->styles);
                    }

                    break;
                }

                case CDR_LODA_COMMON_SHAPE:
                {
                    CDR_Context_Loda_Common_Shape *c = &object->loda.data.common_shape;

                    printf("            ---- Common Shape ----\n");

                    if (c->styles)
                    {
                        printf("            Styles JSON  : ");
                        cdr_json_print(c->styles);
                    }

                    break;
                }

                case CDR_LODA_BITMAP:
                {
                    CDR_Context_Loda_Bitmap *b = &object->loda.data.bitmap;

                    printf("            ---- Bitmap ----\n");
                    printf("            Param1         : %u\n", b->setting.param1);
                    printf("            display_width  : %u\n", b->setting.display_width);
                    printf("            display_height : %u\n", b->setting.display_height);
                    printf("            Param4         : %u\n", b->setting.param4);
                    printf("            Param5         : %u\n", b->setting.param5);
                    printf("            Param6         : %u\n", b->setting.param6);
                    printf("            Param7         : %u\n", b->setting.param7);
                    printf("            Param8         : %u\n", b->setting.param8);
                    printf("            Param9         : %u\n", b->setting.param9);
                    printf("            pixel_width    : %u\n", b->setting.pixel_width);
                    printf("            pixel_height   : %u\n", b->setting.pixel_height);
                    printf("            Param12        : %u\n", b->setting.param12);
                    printf("            id             : %u\n", b->setting.id);
                    printf("            Param14        : %u\n", b->setting.param14);
                    printf("            Param15        : %u\n", b->setting.param15);
                    printf("            Param16        : %u\n", b->setting.param16);
                    printf("            Param17        : %u\n", b->setting.param17);
                    printf("            Param18        : %u\n", b->setting.param18);

                    printf("            Point count   : %u\n", b->geometry.point_count);
                    if (b->geometry.points)
                    {
                        for (uint32_t i = 0; i < b->geometry.point_count; i++)
                        {
                            printf("              Point %u: (%d, %d)  type=",
                                   i, b->geometry.points[i].x, b->geometry.points[i].y);
                            cdr_print_node_type(b->geometry.points[i].type);
                        }
                        printf("\n");
                    }
                    if (b->styles)
                    {
                        printf("            Styles JSON  : ");
                        cdr_json_print(b->styles);
                    }

                    break;
                }
                default:
                    printf("            ---- Unknown shape type ----\n");
                    break;
                }

                printf("\n          FTIL\n");
                if (cdr->context->generation == CDR_FORMAT_GEN_4)
                {

                    printf("          Root Size   : %d\n", object->ftil.root_size);
                    printf("          Root Offset : %d\n", object->ftil.root_offset);
                    printf("          Size        : %d\n", object->ftil.size);
                    printf("          Offset      : %d\n", object->ftil.offset);
                    printf("          File ID     : %s\n\n", content_files[object->ftil.file_id].filename);
                }
                else
                {
                    printf("          Size        : %d\n", object->ftil.size);
                    printf("          Offset      : %d\n\n", object->ftil.offset);
                }
                printf("            Param1       : %f\n", object->ftil.data.param1);
                printf("            Param2       : %f\n", object->ftil.data.param2);
                printf("            Param3       : %f\n", object->ftil.data.param3);
                printf("            Param4       : %f\n", object->ftil.data.param4);
                printf("            Param5       : %f\n", object->ftil.data.param5);
                printf("            Param6       : %f\n", object->ftil.data.param6);

                printf("\n          TRFD\n");
                if (cdr->context->generation == CDR_FORMAT_GEN_4)
                {

                    printf("          Root Size   : %d\n", object->trfd.root_size);
                    printf("          Root Offset : %d\n", object->trfd.root_offset);
                    printf("          Size        : %d\n", object->trfd.size);
                    printf("          Offset      : %d\n", object->trfd.offset);
                    printf("          File ID     : %s\n\n", content_files[object->trfd.file_id].filename);
                }
                else
                {
                    printf("          Size        : %d\n", object->trfd.size);
                    printf("          Offset      : %d\n\n", object->trfd.offset);
                }
                cdr_print_trfd(&object->trfd);

                if (object->has_txsm)
                {
                    printf("\n          TXSM\n");
                    if (cdr->context->generation == CDR_FORMAT_GEN_4)
                    {

                        printf("          Root Size   : %d\n", object->txsm.root_size);
                        printf("          Root Offset : %d\n", object->txsm.root_offset);
                        printf("          Size        : %d\n", object->txsm.size);
                        printf("          Offset      : %d\n", object->txsm.offset);
                        printf("          File ID     : %s\n\n", content_files[object->txsm.file_id].filename);
                    }
                    else
                    {
                        printf("          Size        : %d\n", object->txsm.size);
                        printf("          Offset      : %d\n\n", object->txsm.offset);
                    }
                    int needs_free = 0;
                    for (int l = 0; l < object->txsm.style_count; l++)
                    {
                        cdr_json_print(object->txsm.styles[l]);
                    }
                    // char *utf8 = cdr_string_to_utf8(&object->txsm.styles[0], &needs_free);

                    // if (utf8)
                    // {
                    //     printf("            Data         : %s\n", utf8);
                    //     if (needs_free)
                    //         free(utf8);
                    // }
                    // else
                    // {
                    //     printf("            Data         : (null)\n");
                    // }

                    printf("            Text         : %s\n", object->txsm.text);
                }

                if (object->has_txtj)
                {
                    printf("\n          TXTJ\n");
                    if (cdr->context->generation == CDR_FORMAT_GEN_4)
                    {

                        printf("          Root Size   : %d\n", object->txtj.root_size);
                        printf("          Root Offset : %d\n", object->txtj.root_offset);
                        printf("          Size        : %d\n", object->txtj.size);
                        printf("          Offset      : %d\n", object->txtj.offset);
                        printf("          File ID     : %s\n\n", content_files[object->txtj.file_id].filename);
                    }
                    else
                    {
                        printf("          Size        : %d\n", object->txtj.size);
                        printf("          Offset      : %d\n\n", object->txtj.offset);
                    }
                }

                printf("\n");
            }
        }
    }

    return 0;
}

// void cdr_debug_print(CDR *cdr)
// {
//     printf("\n");
//     printf("filename: %s\n", cdr->file->filename);
//     printf("Path: %s\n", cdr->file->path);
//     printf("Format: %s\n", cdr->context->format == CDR_FORMAT_RIFF ? "RIFF" : "ZIP (xml , riff)");
//     printf("Version: %d\n", cdr->version);
//     if (cdr->has_create_date)
//     {
//         struct tm cd = cdr->create_date;
//         printf("CreateDate: %d-%d-%dT%d:%d:%d\n", cd.tm_year, cd.tm_mon, cd.tm_mday, cd.tm_hour, cd.tm_min, cd.tm_sec);
//     }
//     if (cdr->has_modify_date)
//     {
//         struct tm md = cdr->modify_date;
//         printf("ModifyDate: %d-%d-%dT%d:%d:%d\n", md.tm_year, md.tm_mon, md.tm_mday, md.tm_hour, md.tm_min, md.tm_sec);
//     }
//     if (cdr->has_author)
//     {
//         printf("Author: %s\n", cdr->author);
//     }

//     if (cdr->context->generation == CDR_FORMAT_GEN_3)
//     {
//         printf("Width: %d (%.2f cm)\n", cdr->context->root->doc.mcfg.width, ((double)(cdr->context->root->doc.mcfg.width) / 100000));
//         printf("Height: %d (%.2f cm)\n", cdr->context->root->doc.mcfg.height, ((double)(cdr->context->root->doc.mcfg.height) / 100000));
//     }

//     else if (cdr->context->generation == CDR_FORMAT_GEN_1)
//     {
//         printf("Width: %d (%.3f inches)\n", cdr->context->root->doc.mcfg.width, ((double)(cdr->context->root->doc.mcfg.width) / 1000));
//         printf("Height: %d (%.3f inches)\n", cdr->context->root->doc.mcfg.height, ((double)(cdr->context->root->doc.mcfg.height) / 1000));
//     }
//     printf("NumPages: %ld\n", cdr->page_count);

//     printf("Pages: %ld\n", cdr->context->root->page_count);
//     printf("\n");

//     if (cdr->context->content_file_count > 0)
//     {
//         printf("Embedded Files (%zu):\n", cdr->context->content_file_count);
//         printf("-----------------------------------------------\n");
//         printf("%-4s %-40s %10s\n", "#", "Filename", "Size");
//         printf("-----------------------------------------------\n");

//         for (size_t i = 0; i < cdr->context->content_file_count; i++)
//         {
//             printf("%-4zu %-40s %10ld\n",
//                    i,
//                    cdr->context->content_files[i].filename,
//                    cdr->context->content_files[i].raw.size);
//         }

//         printf("\n");
//     }

//     // // riff print section
//     if (cdr->context->riff != NULL)
//     {
//         printf("RIFF Structure\n");
//         cdr_debug_print_riff(cdr->context->riff, cdr->context->generation);
//     }

//     if (cdr->context->riffs_cmpr != NULL)
//     {
//         printf("\n");
//         printf("RIFF COMPRESSED Structure\n");
//         for (size_t i = 0; i < cdr->context->riff_cmpr_count; i++)
//         {
//             cdr_debug_print_riff(cdr->context->riffs_cmpr[i], cdr->context->generation);
//         }
//     }

//     printf("\n");

//     cdr_debug_context_print(cdr);
// }

void cdr_debug_print(CDR *cdr)
{
    CDR_Context *context = cdr->context;

    printf("\n");
    printf("filename: %s\n", cdr->file->filename);
    printf("Path: %s\n", cdr->file->path);
    printf("Format: %s\n", cdr->context->format == CDR_FORMAT_RIFF ? "RIFF" : "ZIP (xml , riff)");
    printf("Version: %d\n", cdr->version);
    if (cdr->has_create_date)
    {
        struct tm cd = cdr->create_date;
        printf("CreateDate: %d-%d-%dT%d:%d:%d\n", cd.tm_year, cd.tm_mon, cd.tm_mday, cd.tm_hour, cd.tm_min, cd.tm_sec);
    }
    if (cdr->has_modify_date)
    {
        struct tm md = cdr->modify_date;
        printf("ModifyDate: %d-%d-%dT%d:%d:%d\n", md.tm_year, md.tm_mon, md.tm_mday, md.tm_hour, md.tm_min, md.tm_sec);
    }
    if (cdr->has_author)
    {
        printf("Author: %s\n", cdr->author);
    }

    if (cdr->context->generation == CDR_FORMAT_GEN_3)
    {
        printf("Width: %d (%.2f cm)\n", cdr->context->root->doc.mcfg.width, ((double)(cdr->context->root->doc.mcfg.width) / 100000));
        printf("Height: %d (%.2f cm)\n", cdr->context->root->doc.mcfg.height, ((double)(cdr->context->root->doc.mcfg.height) / 100000));
    }

    else if (cdr->context->generation == CDR_FORMAT_GEN_1)
    {
        printf("Width: %d (%.3f inches)\n", cdr->context->root->doc.mcfg.width, ((double)(cdr->context->root->doc.mcfg.width) / 1000));
        printf("Height: %d (%.3f inches)\n", cdr->context->root->doc.mcfg.height, ((double)(cdr->context->root->doc.mcfg.height) / 1000));
    }
    // printf("NumPages: %ld\n", cdr->page_count);

    printf("Pages: %ld\n", cdr->context->root->page_count);
    printf("\n");

    CDR_File *content_files = context->resources.content_files;
    size_t content_file_count = context->resources.content_file_count;

    if (content_file_count > 0)
    {
        printf("Embedded Files (%zu):\n", content_file_count);
        printf("-----------------------------------------------\n");
        printf("%-4s %-40s %10s\n", "#", "Filename", "Size");
        printf("-----------------------------------------------\n");

        for (size_t i = 0; i < content_file_count; i++)
        {
            printf("%-4zu %-40s %10ld\n",
                   i,
                   content_files[i].filename,
                   content_files[i].raw.size);
        }

        printf("\n");
    }

    CDR_Riff *riff = context->source.riff;
    CDR_Riff **riffs_cmpr = context->source.riffs_cmpr;
    size_t riff_cmpr_count = context->source.riff_cmpr_count;

    // // riff print section
    if (riff != NULL)
    {
        printf("RIFF Structure\n");
        cdr_debug_print_riff(riff, context->generation);
    }

    if (riffs_cmpr != NULL)
    {
        printf("\n");
        printf("RIFF COMPRESSED Structure\n");
        for (size_t i = 0; i < riff_cmpr_count; i++)
        {
            cdr_debug_print_riff(riffs_cmpr[i], cdr->context->generation);
        }
    }

    printf("\n");

    // cdr_debug_context_print(cdr);
}
