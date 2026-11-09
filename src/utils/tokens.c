
#include "tokens.h"

CDR_TokenType cdr_get_chunk_token(const uint8_t id[4])
{
    /* ================= CORE ================= */
    if (CDR_MATCH4(id, CDR_CHUNK_LIST))
        return CDR_TOKEN_LIST;

    /* ================= GLOBAL ================= */
    if (CDR_MATCH4(id, CDR_CHUNK_FVER))
        return CDR_TOKEN_FVER;
    if (CDR_MATCH4(id, CDR_CHUNK_VRSN))
        return CDR_TOKEN_VRSN;
    if (CDR_MATCH4(id, CDR_CHUNK_DISP))
        return CDR_TOKEN_DISP;
    if (CDR_MATCH4(id, CDR_CHUNK_SUMI))
        return CDR_TOKEN_SUMI;
    if (CDR_MATCH4(id, CDR_CHUNK_CCMM))
        return CDR_TOKEN_CCMM;
    if (CDR_MATCH4(id, CDR_CHUNK_CLOA))
        return CDR_TOKEN_CLOA;
    if (CDR_MATCH4(id, CDR_CHUNK_CLOF))
        return CDR_TOKEN_CLOF;
    if (CDR_MATCH4(id, CDR_CHUNK_CLOO))
        return CDR_TOKEN_CLOO;

    /* ================= CONFIG ================= */

    if (CDR_MATCH4(id, CDR_CHUNK_MCFG))
        return CDR_TOKEN_MCFG;
    if (CDR_MATCH4(id, CDR_CHUNK_PREF))
        return CDR_TOKEN_PREF;
    if (CDR_MATCH4(id, CDR_CHUNK_PTRT))
        return CDR_TOKEN_PTRT;
    if (CDR_MATCH4(id, CDR_CHUNK_FONT))
        return CDR_TOKEN_FONT;

    /* ================= STYLE ================= */
    if (CDR_MATCH4(id, CDR_CHUNK_FILD))
        return CDR_TOKEN_FILD;
    if (CDR_MATCH4(id, CDR_CHUNK_FILL))
        return CDR_TOKEN_FILL;

    if (CDR_MATCH4(id, CDR_CHUNK_OUTL))
        return CDR_TOKEN_OUTL;

    if (CDR_MATCH4(id, CDR_CHUNK_BMRK))
        return CDR_TOKEN_BMRK;

    if (CDR_MATCH4(id, CDR_CHUNK_BMP))
        return CDR_TOKEN_BMP;

    if (CDR_MATCH4(id, CDR_CHUNK_OSFP))
        return CDR_TOKEN_OSFP;

    /* ================= GEOMETRY / OBJECT ================= */
    if (CDR_MATCH4(id, CDR_CHUNK_LODA))
        return CDR_TOKEN_LODA;
    if (CDR_MATCH4(id, CDR_CHUNK_SPID))
        return CDR_TOKEN_SPID;
    if (CDR_MATCH4(id, CDR_CHUNK_SPND))
        return CDR_TOKEN_SPND;

    if (CDR_MATCH4(id, CDR_CHUNK_FLGS))
        return CDR_TOKEN_FLGS;
    if (CDR_MATCH4(id, CDR_CHUNK_BBOX))
        return CDR_TOKEN_BBOX;
    if (CDR_MATCH4(id, CDR_CHUNK_OBBX))
        return CDR_TOKEN_OBBX;
    if (CDR_MATCH4(id, CDR_CHUNK_USDN))
        return CDR_TOKEN_USDN;
    if (CDR_MATCH4(id, CDR_CHUNK_TXSM))
        return CDR_TOKEN_TXSM;
    if (CDR_MATCH4(id, CDR_CHUNK_TXTJ))
        return CDR_TOKEN_TXTJ;

    if (CDR_MATCH4(id, CDR_CHUNK_VPAT))
        return CDR_TOKEN_VPAT;

    if (CDR_MATCH4(id, CDR_CHUNK_BMPF))
        return CDR_TOKEN_BMPF;
    if (CDR_MATCH4(id, CDR_CHUNK_PPID))
        return CDR_TOKEN_PPID;
    if (CDR_MATCH4(id, CDR_CHUNK_PPDT))
        return CDR_TOKEN_PPDT;

    /* ================= TRANSFORM ================= */
    if (CDR_MATCH4(id, CDR_CHUNK_FTIL))
        return CDR_TOKEN_FTIL;
    if (CDR_MATCH4(id, CDR_CHUNK_TRFD))
        return CDR_TOKEN_TRFD;

    if (CDR_MATCH4(id, CDR_CHUNK_ICCD))
        return CDR_TOKEN_ICCD;

    return CDR_TOKEN_UNKNOWN;
}

CDR_TokenType cdr_get_list_token(const uint8_t name[4])
{

    if (CDR_MATCH(name, CDR_FORMAT, 3))
        return CDR_TOKEN_CDR;

    /* ================= STRUCTURE ================= */
    if (CDR_MATCH4(name, CDR_LIST_DOC))
        return CDR_TOKEN_DOC;
    if (CDR_MATCH4(name, CDR_LIST_PAGE))
        return CDR_TOKEN_PAGE;
    if (CDR_MATCH4(name, CDR_LIST_GOBJ))
        return CDR_TOKEN_GOBJ;
    if (CDR_MATCH4(name, CDR_LIST_LAYR))
        return CDR_TOKEN_LAYR;
    if (CDR_MATCH4(name, CDR_LIST_LGOB))
        return CDR_TOKEN_LGOB;
    if (CDR_MATCH4(name, CDR_LIST_OBJ))
        return CDR_TOKEN_OBJ;
    if (CDR_MATCH4(name, CDR_LIST_GRP))
        return CDR_TOKEN_GRP;
    if (CDR_MATCH4(name, CDR_LIST_UIL))
        return CDR_TOKEN_UIL;
    if (CDR_MATCH4(name, CDR_LIST_CLO))
        return CDR_TOKEN_CLO;
    if (CDR_MATCH4(name, CDR_LIST_BPFT))
        return CDR_TOKEN_BPFT;

    if (CDR_MATCH4(name, CDR_LIST_BMKT))
        return CDR_TOKEN_BMKT;

    if (CDR_MATCH4(name, CDR_LIST_BMPT))
        return CDR_TOKEN_BMPT;

    if (CDR_MATCH4(name, CDR_LIST_NPPS))
        return CDR_TOKEN_NPPS;

    /* ================= CONFIG ================= */
    if (CDR_MATCH4(name, CDR_LIST_CMPR))
        return CDR_TOKEN_CMPR;
    if (CDR_MATCH4(name, CDR_LIST_STLT))
        return CDR_TOKEN_STLT;
    if (CDR_MATCH4(name, CDR_LIST_INFO))
        return CDR_TOKEN_INFO;

    /* ================= FILTER / STYLE ================= */
    if (CDR_MATCH4(name, CDR_LIST_FILT))
        return CDR_TOKEN_FILT;
    if (CDR_MATCH4(name, CDR_LIST_FILC))
        return CDR_TOKEN_FILC;
    if (CDR_MATCH4(name, CDR_LIST_OTLT))
        return CDR_TOKEN_OTLT;
    if (CDR_MATCH4(name, CDR_LIST_TRFL))
        return CDR_TOKEN_TRFL;
    if (CDR_MATCH4(name, CDR_LIST_ICCP))
        return CDR_TOKEN_ICCP;

    return CDR_TOKEN_UNKNOWN;
}

const char *cdr_token_color(CDR_TokenType t)
{
    switch (t)
    {
    /* ================= STRUCTURE ================= */
    case CDR_TOKEN_DOC:
        return CDR_CLR_DOC;
    case CDR_TOKEN_PAGE:
        return CDR_CLR_PAGE;
    case CDR_TOKEN_LAYR:
        return CDR_CLR_LAYER;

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

const char *cdr_token_name(CDR_TokenType t)
{
    switch (t)
    {
    case CDR_TOKEN_UNKNOWN:
        return "UNKNOWN";
    case CDR_TOKEN_RIFF:
        return "RIFF";
    case CDR_TOKEN_LIST:
        return "LIST";
    case CDR_TOKEN_CDR:
        return "CDR";
    case CDR_TOKEN_FVER:
        return "fver";
    case CDR_TOKEN_VRSN:
        return "vrsn";
    case CDR_TOKEN_DISP:
        return "DISP";
    case CDR_TOKEN_BMPT:
        return "BMPT";
    case CDR_TOKEN_SUMI:
        return "sumi";
    case CDR_TOKEN_DOC:
        return "doc ";
    case CDR_TOKEN_PAGE:
        return "page";
    case CDR_TOKEN_GOBJ:
        return "gobj";
    case CDR_TOKEN_LAYR:
        return "layr";
    case CDR_TOKEN_LGOB:
        return "lgob";
    case CDR_TOKEN_OBJ:
        return "obj ";
    case CDR_TOKEN_CMPR:
        return "cmpr";
    case CDR_TOKEN_STLT:
        return "stlt";
    case CDR_TOKEN_INFO:
        return "INFO";
    case CDR_TOKEN_FILT:
        return "filt";
    case CDR_TOKEN_FILC:
        return "filc";
    case CDR_TOKEN_OTLT:
        return "otlt";
    case CDR_TOKEN_TRFL:
        return "trfl";
    case CDR_TOKEN_MCFG:
        return "mcfg";
    case CDR_TOKEN_PREF:
        return "pref";
    case CDR_TOKEN_PTRT:
        return "ptrt";
    case CDR_TOKEN_FONT:
        return "font";
    case CDR_TOKEN_LODA:
        return "loda";
    case CDR_TOKEN_SPID:
        return "spid";
    case CDR_TOKEN_FLGS:
        return "flgs";
    case CDR_TOKEN_BBOX:
        return "bbox";
    case CDR_TOKEN_OBBX:
        return "obbx";
    case CDR_TOKEN_USDN:
        return "usdn";
    case CDR_TOKEN_FTIL:
        return "ftil";
    case CDR_TOKEN_TRFD:
        return "trfd";
    case CDR_TOKEN_TXSM:
        return "txsm";
    case CDR_TOKEN_TXTJ:
        return "txtj";
    case CDR_TOKEN_FILD:
        return "fild";
    case CDR_TOKEN_OUTL:
        return "outl";
    default:
        return "???";
    }
}