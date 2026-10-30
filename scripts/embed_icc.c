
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
    {"sRGB_IEC61966-2-1_black_scaled.icc", "cdr_icc_srgb"},
    {"USWebCoatedSWOP.icc", "cdr_icc_swop"},
    {"Dot_Gain_20.icc", "cdr_icc_dotgain20"},
};

static int embed_profile(FILE *out, const char *directory,
                         const ICC_Profile *profile)
{
    char path[PATH_MAX];

    int n = snprintf(path, sizeof(path), "%s/%s",
                     directory, profile->filename);

    if (n < 0 || (size_t)n >= sizeof(path))
    {
        fprintf(stderr, "ICC path is too long: %s\n",
                profile->filename);
        return 0;
    }

    FILE *in = fopen(path, "rb");

    if (!in)
    {
        fprintf(stderr, "Cannot open ICC profile: %s\n", path);
        return 0;
    }

    if (fseek(in, 0, SEEK_END) != 0)
    {
        fprintf(stderr, "Cannot seek ICC profile: %s\n", path);
        fclose(in);
        return 0;
    }

    long length = ftell(in);

    if (length < 128 || (unsigned long)length > UINT32_MAX ||
        fseek(in, 0, SEEK_SET) != 0)
    {
        fprintf(stderr, "Invalid ICC file size: %s\n", path);
        fclose(in);
        return 0;
    }

    size_t size = (size_t)length;
    uint8_t *data = malloc(size);

    if (!data)
    {
        fprintf(stderr, "Out of memory reading: %s\n", path);
        fclose(in);
        return 0;
    }

    int ok = fread(data, 1, size, in) == size;

    if (fclose(in) != 0)
        ok = 0;

    if (!ok)
    {
        fprintf(stderr, "Failed reading ICC profile: %s\n", path);
        free(data);
        return 0;
    }

    uint32_t declared_size =
        ((uint32_t)data[0] << 24) |
        ((uint32_t)data[1] << 16) |
        ((uint32_t)data[2] << 8) |
        (uint32_t)data[3];

    if (declared_size < 128 || declared_size > size)
    {
        fprintf(stderr, "Invalid ICC header: %s\n", path);
        free(data);
        return 0;
    }

    size = declared_size;

    if (fprintf(out, "const uint8_t %s_data[] = {\n",
                profile->symbol) < 0)
    {
        free(data);
        return 0;
    }

    for (size_t i = 0; i < size; ++i)
    {
        if (i % 12 == 0 && fprintf(out, "    ") < 0)
        {
            free(data);
            return 0;
        }

        if (fprintf(out, "0x%02X", data[i]) < 0)
        {
            free(data);
            return 0;
        }

        if (i + 1 < size && fprintf(out, ",") < 0)
        {
            free(data);
            return 0;
        }

        if (i % 12 == 11 || i + 1 == size)
        {
            if (fprintf(out, "\n") < 0)
            {
                free(data);
                return 0;
            }
        }
        else if (fprintf(out, " ") < 0)
        {
            free(data);
            return 0;
        }
    }

    int write_ok = fprintf(
        out,
        "};\nconst size_t %s_size = sizeof(%s_data);\n\n",
        profile->symbol, profile->symbol) >= 0;

    free(data);
    return write_ok && !ferror(out);
}

int main(int argc, char **argv)
{
    if (argc != 4)
    {
        fprintf(stderr,
                "Usage: %s <icc-directory> <output.c> <output.h>\n",
                argv[0]);
        return EXIT_FAILURE;
    }

    const char *icc_directory = argv[1];
    const char *source_path = argv[2];
    const char *header_path = argv[3];

    FILE *header = fopen(header_path, "w");

    if (!header)
    {
        perror(header_path);
        return EXIT_FAILURE;
    }

    FILE *source = fopen(source_path, "w");

    if (!source)
    {
        perror(source_path);
        fclose(header);
        remove(header_path);
        return EXIT_FAILURE;
    }

    int ok = 1;

    if (fprintf(header,
                "#ifndef CDR_ICC_PROFILES_H\n"
                "#define CDR_ICC_PROFILES_H\n\n"
                "#include <stddef.h>\n"
                "#include <stdint.h>\n\n") < 0 ||
        fprintf(source, "#include \"icc_profiles.h\"\n\n") < 0)
    {
        ok = 0;
    }

    size_t count = sizeof(profiles) / sizeof(profiles[0]);

    for (size_t i = 0; ok && i < count; ++i)
    {
        if (fprintf(header,
                    "extern const uint8_t %s_data[];\n"
                    "extern const size_t %s_size;\n\n",
                    profiles[i].symbol, profiles[i].symbol) < 0)
        {
            ok = 0;
            break;
        }

        if (!embed_profile(source, icc_directory, &profiles[i]))
            ok = 0;
    }

    if (ok && fprintf(header, "#endif\n") < 0)
        ok = 0;

    if (ferror(header) || ferror(source))
        ok = 0;

    if (fclose(header) != 0)
        ok = 0;

    if (fclose(source) != 0)
        ok = 0;

    if (!ok)
    {
        fprintf(stderr, "Failed to generate ICC profile files.\n");
        remove(header_path);
        remove(source_path);
        return EXIT_FAILURE;
    }

    printf("ICC profiles embedded successfully.\n");
    printf("Source: %s\nHeader: %s\n", source_path, header_path);

    return EXIT_SUCCESS;
}
