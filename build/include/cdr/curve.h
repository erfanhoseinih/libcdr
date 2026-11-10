#ifndef CDR_CURVE_H
#define CDR_CURVE_H

#include <stddef.h>

typedef struct CDR_Layer CDR_Layer;
typedef struct CDR_Object CDR_Object;

typedef enum
{
    CDR_NODE_NONE = 0x00,               // وسط ضلع‌ها در common shape

    CDR_NODE_START = 0x04,

    CDR_NODE_START_CLOSE_FLAG = 0x08,   // شروع مسیر با فلگ بستن (common shape)

    CDR_NODE_START_CLOSE_DIRECT = 0x0C,

    CDR_NODE_START_CLOSE_DUPLICATE = 0x0D,

    CDR_NODE_START_CLOSE_CUSP = 0x1C,

    CDR_NODE_LINE = 0x40,               // قطعهٔ خطی (common shape)

    CDR_NODE_SMOOTH = 0x44,

    CDR_NODE_END_CLOSE_DIRECT = 0x48,

    CDR_NODE_END_CLOSE_DUPLICATE = 0x49,

    CDR_NODE_CUSP_DIRECT = 0x54,

    CDR_NODE_BEZIER_ANCHOR = 0x64,

    CDR_NODE_ANCHOR_WITH_HANDLE = 0x84,

    CDR_NODE_ANCHOR_WITH_HANDLE_DUP = 0x85,

    CDR_NODE_END_CLOSE_ANCHOR = 0x88,

    CDR_NODE_CUSP_WITH_HANDLE = 0x94,

    CDR_NODE_END_CLOSE_CUSP = 0x98,

    CDR_NODE_BEZIER_SEGMENT = 0xA4,

    CDR_NODE_HANDLE = 0xC0,

    CDR_NODE_HANDLE_DUP = 0xC5

} CDR_Node_Type;

typedef struct
{
    float x;
    float y;
    CDR_Node_Type type;
} CDR_Node;

typedef struct
{
    int start_node;
    int end_node;
} CDR_Segment;

typedef struct
{
    size_t node_count;
    CDR_Node *nodes;
    size_t segment_count;
    CDR_Segment *segments;
    int closed;
} CDR_Curve;

CDR_Object *cdr_curve(CDR_Layer *layer);
int cdr_curve_add_node(CDR_Object *obj, float x, float y, int type);

#endif