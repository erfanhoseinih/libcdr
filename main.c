#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <cdr/cdr.h>

int main(int argc, char *argv[])
{
  if (argc < 2)
  {
    fprintf(stderr, "Usage: %s <input_file> <output_file>\n", argv[0]);
    return 1;
  }

  char *filename = argv[1];

  CDR *cdr = cdr_create();

  cdr_load(cdr, filename);

  // cdr_debug_print(cdr);

  cdr_export_svg(cdr, "./test.svg");
  cdr_export_pdf(cdr, "./test.pdf");

  // if (cdr->version >= CDR_VER_1400)
  // {
  //   cdr_debug_unzip(cdr->file->path, cdr_path_without_ext(cdr->file->path));
  // }

  // cdr_print(cdr);
  cdr_destroy(cdr);

  return 0;
}
