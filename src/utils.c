#include <zip.h>
#include <sys/stat.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#include "structs.h"
#include "decode.h"
#include "utils.h"
#include "tokens.h"
 
  CDR_TokenType cdr_get_chunk_token(const uint8_t id[4])
{
    /* ================= CORE ================= */
    if (CDR_MATCH4(id, CDR_CHUNK_LIST)) return CDR_TOKEN_LIST;

    /* ================= GLOBAL ================= */
    if (CDR_MATCH4(id, CDR_CHUNK_FVER)) return CDR_TOKEN_FVER;
    if (CDR_MATCH4(id, CDR_CHUNK_VRSN)) return CDR_TOKEN_VRSN;
    if (CDR_MATCH4(id, CDR_CHUNK_DISP)) return CDR_TOKEN_DISP;
    if (CDR_MATCH4(id, CDR_CHUNK_SUMI)) return CDR_TOKEN_SUMI;

    /* ================= CONFIG ================= */
    if (CDR_MATCH4(id, CDR_CHUNK_MCFG)) return CDR_TOKEN_MCFG;
    if (CDR_MATCH4(id, CDR_CHUNK_PREF)) return CDR_TOKEN_PREF;
    if (CDR_MATCH4(id, CDR_CHUNK_PTRT)) return CDR_TOKEN_PTRT;
    if (CDR_MATCH4(id, CDR_CHUNK_FONT)) return CDR_TOKEN_FONT;

    /* ================= STYLE ================= */
    if (CDR_MATCH4(id, CDR_CHUNK_FILD)) return CDR_TOKEN_FILD;
    if (CDR_MATCH4(id, CDR_CHUNK_OUTL)) return CDR_TOKEN_OUTL;

    /* ================= GEOMETRY / OBJECT ================= */
    if (CDR_MATCH4(id, CDR_CHUNK_LODA)) return CDR_TOKEN_LODA;
    if (CDR_MATCH4(id, CDR_CHUNK_SPID)) return CDR_TOKEN_SPID;
    if (CDR_MATCH4(id, CDR_CHUNK_FLGS)) return CDR_TOKEN_FLGS;
    if (CDR_MATCH4(id, CDR_CHUNK_BBOX)) return CDR_TOKEN_BBOX;
    if (CDR_MATCH4(id, CDR_CHUNK_OBBX)) return CDR_TOKEN_OBBX;
    if (CDR_MATCH4(id, CDR_CHUNK_USDN)) return CDR_TOKEN_USDN;

    /* ================= TRANSFORM ================= */
    if (CDR_MATCH4(id, CDR_CHUNK_FTIL)) return CDR_TOKEN_FTIL;
    if (CDR_MATCH4(id, CDR_CHUNK_TRFD)) return CDR_TOKEN_TRFD;

    return CDR_TOKEN_UNKNOWN;
}

  CDR_TokenType cdr_get_list_token(const uint8_t name[4])
{
    /* ================= STRUCTURE ================= */
    if (CDR_MATCH4(name, CDR_LIST_DOC))  return CDR_TOKEN_DOC;
    if (CDR_MATCH4(name, CDR_LIST_PAGE)) return CDR_TOKEN_PAGE;
    if (CDR_MATCH4(name, CDR_LIST_GOBJ)) return CDR_TOKEN_GOBJ;
    if (CDR_MATCH4(name, CDR_LIST_LAYR)) return CDR_TOKEN_LAYR;
    if (CDR_MATCH4(name, CDR_LIST_LGOB)) return CDR_TOKEN_LGOB;
    if (CDR_MATCH4(name, CDR_LIST_OBJ))  return CDR_TOKEN_OBJ;

    /* ================= CONFIG ================= */
    if (CDR_MATCH4(name, CDR_LIST_CMPR)) return CDR_TOKEN_CMPR;
    if (CDR_MATCH4(name, CDR_LIST_STLT)) return CDR_TOKEN_STLT;
    if (CDR_MATCH4(name, CDR_LIST_INFO)) return CDR_TOKEN_INFO;

    /* ================= FILTER / STYLE ================= */
    if (CDR_MATCH4(name, CDR_LIST_FILT)) return CDR_TOKEN_FILT;
    if (CDR_MATCH4(name, CDR_LIST_FILC)) return CDR_TOKEN_FILC;
    if (CDR_MATCH4(name, CDR_LIST_OTLT)) return CDR_TOKEN_OTLT;
    if (CDR_MATCH4(name, CDR_LIST_TRFL)) return CDR_TOKEN_TRFL;

    return CDR_TOKEN_UNKNOWN;
}


 const char* cdr_token_color(CDR_TokenType t)
{
    switch (t)
    {
        /* ================= STRUCTURE ================= */
        case CDR_TOKEN_DOC:   return CDR_CLR_DOC;
        case CDR_TOKEN_PAGE:  return CDR_CLR_PAGE;
        case CDR_TOKEN_LAYR:  return CDR_CLR_LAYER;

        case CDR_TOKEN_GOBJ:
        case CDR_TOKEN_LGOB:
            return CDR_CLR_DOC;

        /* ================= OBJECT ================= */
        case CDR_TOKEN_OBJ:
            return CDR_CLR_OBJECT;

        case CDR_TOKEN_SPID:
        case CDR_TOKEN_FLGS:
            return CDR_CLR_GEOMETRY;

        /* ================= GEOMETRY  ================= */
        case CDR_TOKEN_LODA:
        case CDR_TOKEN_BBOX:
        case CDR_TOKEN_OBBX:
            return CDR_CLR_GEOMETRY;

        /* ================= TRANSFORM ================= */
        case CDR_TOKEN_TRFD:
        case CDR_TOKEN_FTIL:
            return CDR_CLR_TRANSFORM;

        /* ================= METADATA ================= */
        case CDR_TOKEN_VRSN:
        case CDR_TOKEN_FVER:
        case CDR_TOKEN_SUMI:
        case CDR_TOKEN_INFO:
        case CDR_TOKEN_PREF:
        case CDR_TOKEN_MCFG:
            return CDR_CLR_META;

        /* ================= DEFAULT ================= */
        default:
            return CDR_CLR_RESET;
    }
}


void cdr_print(CDR *cdr)
{
    printf("Path: %s\n", cdr->path);
    printf("Version: %d\n", cdr->version);
    struct tm cd = cdr->create_date;
    printf("CreateDate: %d-%d-%dT%d:%d:%d\n", cd.tm_year, cd.tm_mon, cd.tm_mday, cd.tm_hour, cd.tm_min, cd.tm_sec);
    struct tm md = cdr->modify_date;
    printf("ModifyDate: %d-%d-%dT%d:%d:%d\n", md.tm_year, md.tm_mon, md.tm_mday, md.tm_hour, md.tm_min, md.tm_sec);
    printf("Author: %s\n", cdr->author);
    printf("Width: %d\n", cdr->width);
    printf("Height: %d\n", cdr->height);
    printf("NumPages: %ld\n", cdr->page_count);

    // printf("CDR Entries Files: %d\n", cdr->file.num_entries);

    // for (zip_int64_t i = 0; i < cdr->file.num_entries; i++)
    // {
    //     const char *name = zip_get_name(cdr->file.zip, i, 0);
    //     if (name)
    //     {
    //         struct zip_stat st;
    //         zip_stat_init(&st);

    //         if (zip_stat(cdr->file.zip, name, 0, &st) == 0)
    //         {
    //             printf("File: %s, Size: %llu bytes\n", st.name, (unsigned long long)st.size);
    //         }
    //     }
    // }
}

void riff_chunk_print(CDR_Riff_Chunk chunk)
{

    printf("Chunk ID: %.4s\n", chunk.id);
    printf("Chunk Size: %u bytes\n", chunk.size);
    printf("Chunk Offset: %ld bytes\n", chunk.offset);
    printf("Chunk Layer Number: %d \n", chunk.layer_num);
    printf("\n");
}

void riff_list_print(CDR_Riff_List list)
{
    printf("LIST ID: %.4s\n", list.name);
    printf("LIST Size: %u bytes\n", list.size);
    printf("LIST Offset: %ld bytes\n", list.offset);
    printf("LIST Layer Number: %d \n", list.layer_num);
    printf("\n");
}

void cdr_riff_print(CDR cdr)
{
    for (int i = 0; i < cdr.root->chunk_count; i++)
    {
        riff_chunk_print(cdr.root->chunks[i]);
    }
}

int cdr_read_archive_file(CDR *cdr, CDR_File_Buffer *file_buffer, const char *name)
{

    struct zip_stat st;
    zip_t *zip = cdr->archive.zip;

    zip_stat_init(&st);
    
    if (zip_stat(zip, name, 0, &st) != 0)
    {
        return 1;
    }
    
    file_buffer->size = st.size;
    zip_file_t *zf = zip_fopen(zip, name, 0);
    
    if (!zf)
    {
        return 1;
    }

    file_buffer->buffer = (unsigned char *)malloc(file_buffer->size * sizeof(unsigned char));
    if (!file_buffer->buffer)
    {
        zip_fclose(zf);
        return 1;
    }

    size_t read_size = zip_fread(zf, file_buffer->buffer, file_buffer->size);
    zip_fclose(zf);
    
    if (read_size != file_buffer->size)
    {
        free(file_buffer->buffer);
        return 1;
    }

    return 0;
}