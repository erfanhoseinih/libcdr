#ifndef CDR_TOKENS_H
#define CDR_TOKENS_H

#include <stdint.h>
#include <string.h>

/* =========================================================
   FILE MAGIC / HEADER
   ========================================================= */

static const uint8_t CDR_MAGIC_RIFF[4] = {'R', 'I', 'F', 'F'};
static const uint8_t CDR_MAGIC_ZIP[2] = {'P', 'K'};
static const uint8_t CDR_MAGIC_WL[2] = {'W', 'L'};
static const uint8_t CDR_MAGIC_DEFLATED[1] = {0x78};

static const uint8_t CDR_FORMAT[3] = {'C', 'D', 'R'};

/* =========================================================
   RIFF CORE CHUNKS
   ========================================================= */

static const uint8_t CDR_CHUNK_LIST[4] = {'L', 'I', 'S', 'T'};

/* =========================================================
   ROOT / GLOBAL CHUNKS
   ========================================================= */

static const uint8_t CDR_CHUNK_FVER[4] = {'f', 'v', 'e', 'r'};
static const uint8_t CDR_CHUNK_VRSN[4] = {'v', 'r', 's', 'n'};
static const uint8_t CDR_CHUNK_DISP[4] = {'D', 'I', 'S', 'P'};
static const uint8_t CDR_CHUNK_SUMI[4] = {'s', 'u', 'm', 'i'};
static const uint8_t CDR_CHUNK_CCMM[4] = {'c', 'c', 'm', 'm'};
static const uint8_t CDR_CHUNK_VPAT[4] = {'v', 'p', 'a', 't'};
static const uint8_t CDR_CHUNK_ICCD[4] = {'i', 'c', 'c', 'd'};

/* =========================================================
   DOCUMENT STRUCTURE (LIST TYPES)
   ========================================================= */

static const uint8_t CDR_LIST_DOC[4] = {'d', 'o', 'c', ' '};
static const uint8_t CDR_LIST_PAGE[4] = {'p', 'a', 'g', 'e'};
static const uint8_t CDR_LIST_GOBJ[4] = {'g', 'o', 'b', 'j'};
static const uint8_t CDR_LIST_LAYR[4] = {'l', 'a', 'y', 'r'};
static const uint8_t CDR_LIST_LGOB[4] = {'l', 'g', 'o', 'b'};
static const uint8_t CDR_LIST_OBJ[4] = {'o', 'b', 'j', ' '};
static const uint8_t CDR_LIST_GRP[4] = {'g', 'r', 'p', ' '};
static const uint8_t CDR_LIST_ICCP[4] = {'i', 'c', 'c', 'p'};

/* =========================================================
   CONFIG / SETTINGS LISTS
   ========================================================= */

static const uint8_t CDR_LIST_INFO[4] = {'I', 'N', 'F', 'O'};
static const uint8_t CDR_LIST_CMPR[4] = {'c', 'm', 'p', 'r'};
static const uint8_t CDR_LIST_STLT[4] = {'s', 't', 'l', 't'};

static const uint8_t CDR_LIST_FILT[4] = {'f', 'i', 'l', 't'};
static const uint8_t CDR_LIST_FILC[4] = {'f', 'i', 'l', 'c'};
static const uint8_t CDR_LIST_OTLT[4] = {'o', 't', 'l', 't'};
static const uint8_t CDR_LIST_TRFL[4] = {'t', 'r', 'f', 'l'};
static const uint8_t CDR_LIST_UIL[4] = {'u', 'i', 'l', ' '};
static const uint8_t CDR_LIST_CLO[4] = {'c', 'l', 'o', ' '};

static const uint8_t CDR_LIST_BMKT[4] = {'b', 'm', 'k', 't'};
static const uint8_t CDR_LIST_BMPT[4] = {'b', 'm', 'p', 't'};
static const uint8_t CDR_LIST_BPFT[4] = {'b', 'p', 'f', 't'};
static const uint8_t CDR_LIST_NPPS[4] = {'n', 'p', 'p', 's'};

/* =========================================================
   INTERNAL / DATA CHUNKS
   ========================================================= */

static const uint8_t CDR_CHUNK_MCFG[4] = {'m', 'c', 'f', 'g'};
static const uint8_t CDR_CHUNK_PREF[4] = {'p', 'r', 'e', 'f'};
static const uint8_t CDR_CHUNK_PTRT[4] = {'p', 't', 'r', 't'};
static const uint8_t CDR_CHUNK_FONT[4] = {'f', 'o', 'n', 't'};

/* =========================================================
   GEOMETRY / OBJECT CHUNKS
   ========================================================= */

static const uint8_t CDR_CHUNK_LODA[4] = {'l', 'o', 'd', 'a'};
static const uint8_t CDR_CHUNK_SPID[4] = {'s', 'p', 'i', 'd'};
static const uint8_t CDR_CHUNK_SPND[4] = {'s', 'p', 'n', 'd'};
static const uint8_t CDR_CHUNK_OSFP[4] = {'o', 's', 'f', 'p'};

static const uint8_t CDR_CHUNK_FLGS[4] = {'f', 'l', 'g', 's'};
static const uint8_t CDR_CHUNK_BBOX[4] = {'b', 'b', 'o', 'x'};
static const uint8_t CDR_CHUNK_OBBX[4] = {'o', 'b', 'b', 'x'};
static const uint8_t CDR_CHUNK_USDN[4] = {'u', 's', 'd', 'n'};
static const uint8_t CDR_CHUNK_FTIL[4] = {'f', 't', 'i', 'l'};
static const uint8_t CDR_CHUNK_FILL[4] = {'f', 'i', 'l', 'l'};
static const uint8_t CDR_CHUNK_TRFD[4] = {'t', 'r', 'f', 'd'};
static const uint8_t CDR_CHUNK_TXSM[4] = {'t', 'x', 's', 'm'};
static const uint8_t CDR_CHUNK_TXTJ[4] = {'t', 'x', 't', 'j'};

static const uint8_t CDR_CHUNK_CLOA[4] = {'c', 'l', 'o', 'a'};
static const uint8_t CDR_CHUNK_CLOF[4] = {'c', 'l', 'o', 'f'};
static const uint8_t CDR_CHUNK_CLOO[4] = {'c', 'l', 'o', 'o'};

static const uint8_t CDR_CHUNK_BMRK[4] = {'b', 'm', 'r', 'k'};
static const uint8_t CDR_CHUNK_BMP[4] = {'b', 'm', 'p', ' '};
static const uint8_t CDR_CHUNK_BMPF[4] = {'b', 'm', 'p', 'f'};
static const uint8_t CDR_CHUNK_PPID[4] = {'p', 'p', 'i', 'd'};
static const uint8_t CDR_CHUNK_PPDT[4] = {'p', 'p', 'd', 't'};

/* =========================================================
   STYLE / FILTER CHUNKS
   ========================================================= */

static const uint8_t CDR_CHUNK_FILD[4] = {'f', 'i', 'l', 'd'};
static const uint8_t CDR_CHUNK_OUTL[4] = {'o', 'u', 't', 'l'};

/* =========================================================
   COMPRESSION
   ========================================================= */

static const uint8_t CDR_CMPR_BLOCK[4] = {'C', 'P', 'n', 'g'};

static const uint8_t CDR_CMPR_HEADER[4] = {
    0x01, 0x00, 0x04, 0x00};

/* =========================================================
   CONSTANTS
   ========================================================= */

static const uint8_t CDR_TXSM_ENU[6] = {
    0x45, 0x00, 0x4E, 0x00, 0x55, 0x00};
static const uint8_t CDR_TXSM_OBJ[2] = {0x7B, 0x0A};

#define CDR_RIFF_HEADER_SIZE 12
#define CDR_CHUNK_HEADER_SIZE 8

#define CDR_DISP_PALETTE_SIZE 1024

#define CDR_PALETTE_COLORS 256
#define CDR_PALETTE_STRIDE 4

/* =========================================================
   HELPER MACROS
   ========================================================= */
#define CDR_MATCH(a, b, n) (memcmp((const void *)(a), (const void *)(b), (n)) == 0)

#define CDR_MATCH4(a, b) (memcmp((a), (b), 4) == 0)
#define CDR_MATCH2(a, b) (memcmp((a), (b), 2) == 0)

/* RIFF padding rule */
#define CDR_PAD_EVEN(x) (((x) + 1) & ~1)

/* =========================================================
   COLOR DEFINITIONS
   ========================================================= */

#define CDR_CLR_RESET "\x1b[0m"

/* structure */
#define CDR_CLR_DOC "\x1b[1;36m"   // cyan
#define CDR_CLR_PAGE "\x1b[1;34m"  // blue
#define CDR_CLR_LAYER "\x1b[1;35m" // magenta

/* object */
#define CDR_CLR_OBJECT "\x1b[38;5;208m" // yellow

/* geometry  */
#define CDR_CLR_GEOMETRY "\x1b[1;32m" // green

/* transform / rendering */
#define CDR_CLR_TRANSFORM "\x1b[1;33m" // orange

/* metadata */
#define CDR_CLR_META "\x1b[0;37m" // gray

/* warning / error */
#define CDR_CLR_WARN "\x1b[1;31m" // red

/* =========================================================
   TOKEN TYPES (FOR PARSER)
   ========================================================= */

typedef enum
{
   CDR_TOKEN_UNKNOWN = 0,

   /* core */
   CDR_TOKEN_RIFF,
   CDR_TOKEN_LIST,

   CDR_TOKEN_CDR,

   /* global chunks */
   CDR_TOKEN_FVER,
   CDR_TOKEN_VRSN,
   CDR_TOKEN_DISP,
   CDR_TOKEN_SUMI,
   CDR_TOKEN_CCMM,

   /* document structure */
   CDR_TOKEN_DOC,
   CDR_TOKEN_PAGE,
   CDR_TOKEN_GOBJ,
   CDR_TOKEN_GRP,
   CDR_TOKEN_LAYR,
   CDR_TOKEN_LGOB,
   CDR_TOKEN_OBJ,

   /* config / lists */
   CDR_TOKEN_CMPR,
   CDR_TOKEN_STLT,
   CDR_TOKEN_INFO,
   CDR_TOKEN_FILT,
   CDR_TOKEN_FILC,
   CDR_TOKEN_OTLT,
   CDR_TOKEN_TRFL,
   CDR_TOKEN_UIL,

   /* internal chunks */
   CDR_TOKEN_MCFG,
   CDR_TOKEN_PREF,
   CDR_TOKEN_PTRT,
   CDR_TOKEN_FONT,

   /* geometry / object */
   CDR_TOKEN_LODA,
   CDR_TOKEN_SPID,
   CDR_TOKEN_SPND,
   CDR_TOKEN_FLGS,
   CDR_TOKEN_BBOX,
   CDR_TOKEN_OBBX,
   CDR_TOKEN_USDN,
   CDR_TOKEN_FTIL,
   CDR_TOKEN_FILL,
   CDR_TOKEN_TRFD,
   CDR_TOKEN_TXSM,
   CDR_TOKEN_TXTJ,
   CDR_TOKEN_CLO,

   CDR_TOKEN_CLOA,

   CDR_TOKEN_CLOF,
   CDR_TOKEN_CLOO,

   CDR_TOKEN_BMKT,
   CDR_TOKEN_BMRK,

   CDR_TOKEN_BMPT,

   CDR_TOKEN_BMP,

   CDR_TOKEN_VPAT,

   /* style */
   CDR_TOKEN_FILD,
   CDR_TOKEN_OUTL,
   CDR_TOKEN_OSFP,

   CDR_TOKEN_BPFT,
   CDR_TOKEN_BMPF,

   CDR_TOKEN_NPPS,

   CDR_TOKEN_PPID,
   CDR_TOKEN_PPDT,

   CDR_TOKEN_ICCP,
   CDR_TOKEN_ICCD,

} CDR_TokenType;

CDR_TokenType cdr_get_chunk_token(const uint8_t id[4]);

CDR_TokenType cdr_get_list_token(const uint8_t name[4]);

const char *cdr_token_color(CDR_TokenType t);

/* در cdr_tokens.h، کنار cdr_token_color اعلانش کن */
const char *cdr_token_name(CDR_TokenType t);

#endif /* CDR_TOKENS_H */