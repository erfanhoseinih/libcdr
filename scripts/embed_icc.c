
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

typedef struct
{
    const char *filename;
    const char *symbol;
} ICC_Profile;

static const ICC_Profile profiles[] = {
    {"data/icc/sRGB.icc", "cdr_icc_srgb"},
    {"data/icc/USWebCoatedSWOP.icc", "cdr_icc_swop"},
    {"color-resources/icc/Dot_Gain_20%.icc", "cdr_icc_dotgain20"},
};

static int embed_profile(FILE *out, const ICC_Profile *profile)
{
    FILE *in = fopen(profile->filename, "rb");

    if (!in)
    {
        fprintf(stderr, "Cannot open: %s\n", profile->filename);
        return 0;
    }

    if (fseek(in, 0, SEEK_END) != 0)
    {
        fclose(in);
        return 0;
    }

    long length = ftell(in);

    if (length < 128 || length > UINT32_MAX ||
        fseek(in, 0, SEEK_SET) != 0)
    {
        fprintf(stderr, "Invalid ICC file: %s\n", profile->filename);
        fclose(in);
        return 0;
    }

    size_t size = (size_t)length;
    uint8_t *data = malloc(size);

    if (!data)
    {
        fclose(in);
        return 0;
    }

    int ok = fread(data, 1, size, in) == size;
    fclose(in);

    if (!ok)
    {
        free(data);
        return 0;
    }

    /* ICC profile size is stored in the first four bytes, big-endian. */
    uint32_t declared_size =
        ((uint32_t)data[0] << 24) |
        ((uint32_t)data[1] << 16) |
        ((uint32_t)data[2] << 8) |
        (uint32_t)data[3];

    if (declared_size < 128 || declared_size > size)
    {
        fprintf(stderr, "Invalid ICC header: %s\n", profile->filename);
        free(data);
        return 0;
    }

    size = declared_size;

    fprintf(out, "const uint8_t %s_data[] = {\n", profile->symbol);

    for (size_t i = 0; i < size; ++i)
    {
        if (i % 12 == 0)
            fprintf(out, "    ");

        fprintf(out, "0x%02X", data[i]);

        if (i + 1 < size)
            fprintf(out, ",");

        if (i % 12 == 11 || i + 1 == size)
            fprintf(out, "\n");
        else
            fprintf(out, " ");
    }

    fprintf(out,
            "};\n"
            "const size_t %s_size = sizeof(%s_data);\n\n",
            profile->symbol, profile->symbol);

    free(data);
    return !ferror(out);
}

int main(void)
{
    FILE *header = fopen("src/icc_profiles.h", "w");
    FILE *source = fopen("src/icc_profiles.c", "w");

    if (!header || !source)
    {
        fprintf(stderr, "Cannot create output files.\n");

        if (header)
            fclose(header);

        if (source)
            fclose(source);

        return EXIT_FAILURE;
    }

    fprintf(header,
            "#ifndef CDR_ICC_PROFILES_H\n"
            "#define CDR_ICC_PROFILES_H\n\n"
            "#include <stddef.h>\n"
            "#include <stdint.h>\n\n");

    fprintf(source, "#include \"icc_profiles.h\"\n\n");

    size_t count = sizeof(profiles) / sizeof(profiles[0]);

    for (size_t i = 0; i < count; ++i)
    {
        fprintf(header,
                "extern const uint8_t %s_data[];\n"
                "extern const size_t %s_size;\n\n",
                profiles[i].symbol, profiles[i].symbol);

        if (!embed_profile(source, &profiles[i]))
        {
            fclose(header);
            fclose(source);
            return EXIT_FAILURE;
        }
    }

    fprintf(header, "#endif\n");

    int failed = ferror(header) || ferror(source);

    if (fclose(header) != 0)
        failed = 1;

    if (fclose(source) != 0)
        failed = 1;

    if (failed)
    {
        fprintf(stderr, "Failed writing ICC source files.\n");
        return EXIT_FAILURE;
    }

    puts("ICC profiles embedded successfully.");
    return EXIT_SUCCESS;
}
