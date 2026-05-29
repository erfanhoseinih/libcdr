#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <cdr.h>

int main()
{

    // // drawing functions flow

    // CDR *cdr = cdr_create();

    // CDR_Page *page = cdr_page_add(cdr, 800, 600);

    // CDR_Layer *layer = cdr_layer_add(page, "Layer 1");

    // cdr_rect(layer, 10, 10, 200, 100);

    // cdr_ellipse(layer, 300, 200, 50, 50);

    // cdr_text(layer, "Hello", 400, 300);

    // cdr_print(cdr);

    // cdr_export_svg(cdr, "test.svg");

    // cdr_destroy(cdr);

    // // loading cdr file functions flow

    // CDR *cdr = cdr_create();

    // cdr_load(cdr, "./tests/data/assets/v27/1_base/empty_document/empty_v27.cdr");

    // cdr_debug_print(cdr);

    // cdr_destroy(cdr);

    CDR *cdr = cdr_create();
    cdr_load(cdr, "./tests/data/assets/v27/2_shapes/1_rect/rect_v27.cdr");
    // cdr_debug_print(cdr);
    cdr_print(cdr);
    cdr_destroy(cdr);

    
    cdr = cdr_create();
    cdr_load(cdr, "./tests/data/assets/v27/2_shapes/2_ellipes/ellipse_v27.cdr");
    // cdr_debug_print(cdr);
    cdr_print(cdr);
    cdr_destroy(cdr);


    cdr = cdr_create();
    cdr_load(cdr, "./tests/data/assets/v27/2_shapes/3_curve/curve_27.cdr");
    // cdr_debug_print(cdr);
    cdr_print(cdr);
    cdr_destroy(cdr);


    cdr = cdr_create();
    cdr_load(cdr, "./tests/data/assets/v27/2_shapes/4_text/text_v27.cdr");
    cdr_debug_print(cdr);
    cdr_print(cdr);
    cdr_destroy(cdr);


    cdr = cdr_create();
    cdr_load(cdr, "./tests/data/assets/v27/2_shapes/5_bitmap/bitmap_v27.cdr");
    // cdr_debug_print(cdr);
    cdr_print(cdr);
    cdr_destroy(cdr);

    return 0;
}
