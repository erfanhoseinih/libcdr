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
#include "./content.h"
#include "./content_chunk.h"

int cdr_parse_list_obj(CDR_Context *context, CDR_Context_Object *obj, CDR_Riff_Node *node)
{

    // int i =0;

    while (node)
    {

        // cdr_riff_print_node(node);

        switch (node->token)
        {
        case CDR_TOKEN_SPID:
        {

            cdr_parse_chunk_spid(context, &obj->spid, node);

            break;
        }
        case CDR_TOKEN_BBOX:
        {

            cdr_parse_chunk_bbox(context, &obj->bbox, node);

            break;
        }

        case CDR_TOKEN_OBBX:
        {

            cdr_parse_chunk_obbx(context, &obj->obbx, node);

            break;
        }

        case CDR_TOKEN_LODA:
        {

            cdr_parse_chunk_loda(context, &obj->loda, node);

            break;
        }
        case CDR_TOKEN_FTIL:
        {

            cdr_parse_chunk_ftil(context, &obj->ftil, node);

            break;
        }
        case CDR_TOKEN_TRFD:
        {

            cdr_parse_chunk_trfd(context, &obj->trfd, node);

            break;
        }
        case CDR_TOKEN_TXSM:
        {

            cdr_parse_chunk_txsm(context, &obj->txsm, node);
            obj->has_txsm = true;

            break;
        }
        case CDR_TOKEN_TXTJ:
        {

            cdr_parse_chunk_txtj(context, &obj->txtj, node);
            obj->has_txtj = true;

            break;
        }
        default:
            break;
        }

        if (node->children)
            cdr_parse_list_obj(context, obj, node->children);

        node = node->next;
    }
    return 0;
}

int cdr_parse_list_grp(CDR_Context *context, CDR_Context_Layer *lyr, CDR_Riff_Node *node)
{
    while (node)
    {
        if (node->token == CDR_TOKEN_FLGS)
        {
            cdr_parse_chunk_flgs(context, &lyr->flags, node);
        }

        else if (node->token == CDR_TOKEN_OBJ)
        {

            CDR_Context_Object *object = cdr_create_context_object();
            object->size = node->size;
            object->offset = node->offset;
            context->state->current_object = object;
            context->state->node_parent = CDR_TOKEN_OBJ;

            cdr_parse_list_obj(context, object, node->children);
            cdr_add_context_object(context->state->current_layer, object);
        }
        else if (node->token == CDR_TOKEN_GRP)
        {

            cdr_parse_list_grp(context, lyr, node->children);
        }
        node = node->next;
    }

    return 0;
}

int cdr_parse_list_layr(CDR_Context *context, CDR_Context_Layer *lyr, CDR_Riff_Node *node)
{
    while (node)
    {

        if (node->token == CDR_TOKEN_FLGS)
        {
            cdr_parse_chunk_flgs(context, &lyr->flags, node);
        }
        else if (node->token == CDR_TOKEN_GRP)
        {

            cdr_parse_list_grp(context, lyr, node->children);
        }
        else if (node->token == CDR_TOKEN_OBJ)
        {

            CDR_Context_Object *object = cdr_create_context_object();
            object->size = node->size;
            object->offset = node->offset;
            context->state->current_object = object;
            context->state->node_parent = CDR_TOKEN_OBJ;

            cdr_parse_list_obj(context, object, node->children);
            cdr_add_context_object(context->state->current_layer, object);
        }

        node = node->next;
    }

    return 0;
}

int cdr_parse_list_otlt(CDR_Context *context, CDR_Context_Otlt *otlt, CDR_Riff_Node *node)
{

    while (node)
    {

        if (node->token == CDR_TOKEN_OUTL)
        {

            CDR_Context_Outl entry = {0};

            cdr_parse_chunk_outl(context, &entry, node);

            if (otlt->outl_count > 0)
            {
                CDR_Context_Outl *tmp = cdr_realloc_context_outl(otlt->outl, otlt->outl_count, otlt->outl_count + 1);
                if (!tmp)
                    return -1;
                otlt->outl = tmp;
            }
            else
            {
                otlt->outl = cdr_init_context_outl();
                if (!otlt->outl)
                    return -1;
            }

            otlt->outl[otlt->outl_count] = entry;
            otlt->outl_count++;

            node = node->next;
            continue;
        }

        if (node->children)
        {

            cdr_parse_list_otlt(
                context,
                otlt,
                node->children);
        }
        node = node->next;
    }

    return 0;
}

int cdr_parse_list_page(CDR_Context *context, CDR_Context_Page *page, CDR_Riff_Node *node)
{
    while (node)
    {
        switch (node->token)
        {
        case CDR_TOKEN_LAYR:
        {
            CDR_Context_Layer *layer = cdr_create_context_layer();

            context->state->current_layer = layer;
            context->state->node_parent = CDR_TOKEN_LAYR;

            cdr_parse_list_layr(context, layer, node->children);

            cdr_add_context_layer(context->state->current_page, layer);

            context->state->node_parent = CDR_TOKEN_PAGE;
            break;
        }

        default:
        {

            if (node->children && node->token != CDR_TOKEN_OBJ)
                cdr_parse_list_page(context, page, node->children);

            break;
        }
        }

        node = node->next;
    }

    return 0;
}

int cdr_parse_list_filc(CDR_Context *context, CDR_Context_Filc *filc, CDR_Riff_Node *node)
{
    // printf("cdr_parse_list_filc\n");

    while (node)
    {
        if (node->token == CDR_TOKEN_FILD)
        {
            cdr_parse_chunk_fild(
                context,
                &filc->fild,
                node);
            node = node->next;
            continue;
        }

        if (node->children)
        {

            cdr_parse_list_filc(
                context,
                filc,

                node->children);
        }

        node = node->next;
    }

    return 0;
}

int cdr_parse_list_filt(CDR_Context *context, CDR_Context_Filt *filt, CDR_Riff_Node *node)
{
    while (node)
    {
        if (node->token == CDR_TOKEN_FILC)
        {
            CDR_Context_Filc entry = {0};

            cdr_parse_list_filc(context, &entry, node->children);

            if (filt->filc_count > 0)
            {
                CDR_Context_Filc *tmp = cdr_realloc_context_filc(
                    filt->filc, filt->filc_count, filt->filc_count + 1);
                if (!tmp)
                    return -1;
                filt->filc = tmp;
            }
            else
            {
                filt->filc = cdr_init_context_filc();
                if (!filt->filc)
                    return -1;
            }

            filt->filc[filt->filc_count] = entry;
            filt->filc_count++;

            node = node->next;
            continue;
        }

        if (node->token == CDR_TOKEN_FILL)
        {

            CDR_Context_Fill entry = {0};

            cdr_parse_chunk_fill(context, &entry, node);

            if (filt->fill_count > 0)
            {
                CDR_Context_Fill *tmp = cdr_realloc_context_fill(
                    filt->fill, filt->fill_count, filt->fill_count + 1);
                if (!tmp)
                    return -1;
                filt->fill = tmp;
            }
            else
            {
                filt->fill = cdr_init_context_fill();
                if (!filt->fill)
                    return -1;
            }

            filt->fill[filt->fill_count] = entry;
            filt->fill_count++;

            node = node->next;
            continue;
        }

        if (node->children)
        {
            cdr_parse_list_filt(context, filt, node->children);
        }

        node = node->next;
    }

    return 0;
}

int cdr_parse_list_iccp(CDR_Context *context, CDR_Context_Iccp *iccp, CDR_Riff_Node *node)
{
    while (node)
    {
        if (node->token == CDR_TOKEN_ICCD)
        {
            CDR_Context_Iccd entry = {0};

            cdr_parse_chunk_iccd(context, &entry, node);

            if (iccp->iccd_count > 0)
            {
                CDR_Context_Iccd *tmp = cdr_realloc_context_iccd(
                    iccp->iccd, iccp->iccd_count, iccp->iccd_count + 1);
                if (!tmp)
                    return -1;
                iccp->iccd = tmp;
            }
            else
            {
                iccp->iccd = cdr_init_context_iccd();
                if (!iccp->iccd)
                    return -1;
            }

            iccp->iccd[iccp->iccd_count] = entry;
            iccp->iccd_count++;

            node = node->next;
            continue;
        }

        if (node->children)
        {
            cdr_parse_list_iccp(context, iccp, node->children);
        }

        node = node->next;
    }

    return 0;
}

int cdr_parse_list_bmpt(CDR_Context *context, CDR_Context_Bmpt *bmpt, CDR_Riff_Node *node)
{
 while (node)
    {
        if (node->token == CDR_TOKEN_BMP)
        {
    
            CDR_Context_Bmp entry = {0};

            cdr_parse_chunk_bmp(context, &entry, node);

            if (bmpt->bmp_count > 0)
            {
                CDR_Context_Bmp *tmp = cdr_realloc_context_bmp(
                    bmpt->bmps, bmpt->bmp_count, bmpt->bmp_count + 1);
                if (!tmp)
                    return -1;
                bmpt->bmps = tmp;
            }
            else
            {
                bmpt->bmps = cdr_init_context_bmp();
                if (!bmpt->bmps)
                    return -1;
            }

            bmpt->bmps[bmpt->bmp_count] = entry;
            bmpt->bmp_count++;
            node = node->next;
            continue;
        }

        if (node->children)
        {
            cdr_parse_list_bmpt(context, bmpt, node->children);
        }

        node = node->next;
    }
    return 0;
}

int cdr_parse_list_doc(CDR_Context *context, CDR_Riff_Node *node)
{

    while (node)
    {

        if (node->token == CDR_TOKEN_MCFG)
        {

            cdr_parse_chunk_mcfg(context, &context->root->doc.mcfg, node);
            node = node->next;
            continue;
        }

        else if (node->token == CDR_TOKEN_ICCP)
        {
            cdr_parse_list_iccp(context, &context->root->iccp, node->children);
            node = node->next;
            continue;
        }
         
        else if (node->token == CDR_TOKEN_BMPT)
        {
       
            cdr_parse_list_bmpt(context, &context->root->bmpt, node->children);
            node = node->next;
            continue;
        }

        else if (node->token == CDR_TOKEN_FILT)
        {

            cdr_parse_list_filt(context, &context->root->doc.filt, node);
            node = node->next;
            continue;
        }

        else if (node->token == CDR_TOKEN_OTLT)
        {

            cdr_parse_list_otlt(context, &context->root->doc.otlt, node);
            node = node->next;
            continue;
        }

        else if (node->token == CDR_TOKEN_PAGE)

        {

            CDR_Context_Page *page = cdr_create_context_page();
            context->state->current_page = page;
            context->state->node_parent = CDR_TOKEN_PAGE;

            cdr_parse_list_page(context, page, node->children);
            cdr_add_context_page(context, page);
            node = node->next;
            continue;
        }

        if (node->children && node->token != CDR_TOKEN_OBJ)
            cdr_parse_list_doc(context, node->children);

        node = node->next;
    }

    return 0;
}
