
#include <lcms2.h>
#include <stdlib.h>
#include <stdio.h>

#include "icc.h"

#if CDR_HAS_EMBEDDED_ICC
#include "icc_profiles.h" /* generated: cdr_icc_swop_data / cdr_icc_swop_size */
#endif

static unsigned char cdr_clamp_u8(float v)
{
    if (v < 0.0f)
        return 0;
    if (v > 255.0f)
        return 255;
    return (unsigned char)(v + 0.5f);
}

static void cdr_cmyk_to_rgb_naive(float c, float m, float y, float k,
                                  unsigned char *r, unsigned char *g, unsigned char *b)
{
    float cn = c / 100.0f;
    float mn = m / 100.0f;
    float yn = y / 100.0f;
    float kn = k / 100.0f;

    if (cn < 0.0f)
        cn = 0.0f;
    if (cn > 1.0f)
        cn = 1.0f;
    if (mn < 0.0f)
        mn = 0.0f;
    if (mn > 1.0f)
        mn = 1.0f;
    if (yn < 0.0f)
        yn = 0.0f;
    if (yn > 1.0f)
        yn = 1.0f;
    if (kn < 0.0f)
        kn = 0.0f;
    if (kn > 1.0f)
        kn = 1.0f;

    float rf = cn + kn;
    if (rf > 1.0f)
        rf = 1.0f;
    float gf = mn + kn;
    if (gf > 1.0f)
        gf = 1.0f;
    float bf = yn + kn;
    if (bf > 1.0f)
        bf = 1.0f;

    rf = 255.0f * (1.0f - rf);
    gf = 255.0f * (1.0f - gf);
    bf = 255.0f * (1.0f - bf);

    if (r)
        *r = cdr_clamp_u8(rf);
    if (g)
        *g = cdr_clamp_u8(gf);
    if (b)
        *b = cdr_clamp_u8(bf);
}

static const char *cdr_icc_color_space_name(
    cmsColorSpaceSignature color_space)
{
    switch (color_space)
    {
    case cmsSigCmykData:
        return "CMYK";
    case cmsSigRgbData:
        return "RGB";
    case cmsSigGrayData:
        return "Gray";
    case cmsSigLabData:
        return "Lab";
    case cmsSigXYZData:
        return "XYZ";
    case cmsSigLuvData:
        return "Luv";
    case cmsSigYCbCrData:
        return "YCbCr";
    case cmsSigYxyData:
        return "Yxy";
    case cmsSigHsvData:
        return "HSV";
    case cmsSigHlsData:
        return "HLS";
    case cmsSigCmyData:
        return "CMY";
    case cmsSigMCH1Data:
        return "MCH1";
    case cmsSigMCH2Data:
        return "MCH2";
    case cmsSigMCH3Data:
        return "MCH3";
    case cmsSigMCH4Data:
        return "MCH4";
    case cmsSigMCH5Data:
        return "MCH5";
    case cmsSigMCH6Data:
        return "MCH6";
    case cmsSigMCH7Data:
        return "MCH7";
    case cmsSigMCH8Data:
        return "MCH8";
    default:
        return "Unknown";
    }
}

static char cdr_icc_profile_dir[512];

void cdr_icc_set_profile_dir(const char *dir)
{
    if (!dir)
    {
        cdr_icc_profile_dir[0] = '\0';
        return;
    }
    snprintf(cdr_icc_profile_dir, sizeof(cdr_icc_profile_dir), "%s", dir);
}

CDR_ColorEngine *cdr_icc_init_default(void)
{
#if CDR_HAS_EMBEDDED_ICC
    return cdr_icc_init(
        cdr_icc_swop_data,
        cdr_icc_swop_size);
#else
    if (cdr_icc_profile_dir[0] == '\0')
        return NULL;

    char path[600];
    snprintf(path, sizeof(path), "%s/USWebCoatedSWOP.icc", cdr_icc_profile_dir);
    return cdr_icc_init_from_file(path);
#endif
}

CDR_ColorEngine *cdr_icc_init(
    const unsigned char *icc_data,
    size_t icc_size)
{
    CDR_ColorEngine *ctx = calloc(1, sizeof(*ctx));
    if (!ctx)
    {
        fprintf(stderr,
                "cdr_icc_init: failed to allocate color engine\n");
        return NULL;
    }

    ctx->using_icc = 0;

    if (!icc_data || icc_size == 0)
    {
        fprintf(stderr,
                "[ICC] No profile data; using fallback conversion\n");
        return ctx;
    }

    if (icc_size > UINT32_MAX)
    {
        fprintf(stderr,
                "[ICC] Profile is too large: %zu bytes\n",
                icc_size);
        return ctx;
    }

    // printf("[ICC] Profile size: %zu bytes\n", icc_size);

    /*
     * Open ICC profile from memory.
     */
    ctx->cmyk_profile = cmsOpenProfileFromMem(
        icc_data,
        (cmsUInt32Number)icc_size);

    if (!ctx->cmyk_profile)
    {
        fprintf(stderr,
                "[ICC] Failed to parse profile from memory; "
                "using fallback conversion\n");
        return ctx;
    }

    /*
     * Print profile color space.
     */
    cmsColorSpaceSignature color_space =
        cmsGetColorSpace(ctx->cmyk_profile);

    const char *color_space_name =
        cdr_icc_color_space_name(color_space);

    // printf("[ICC] Color space: %s (signature: 0x%08X)\n",
    //        color_space_name ? color_space_name : "Unknown",
    //        (unsigned int)color_space);

    /*
     * Print profile device class.
     */
    cmsProfileClassSignature device_class =
        cmsGetDeviceClass(ctx->cmyk_profile);

    const char *device_class_name = "Other";

    switch (device_class)
    {
    case cmsSigInputClass:
        device_class_name = "Input";
        break;

    case cmsSigDisplayClass:
        device_class_name = "Display";
        break;

    case cmsSigOutputClass:
        device_class_name = "Output";
        break;

    case cmsSigLinkClass:
        device_class_name = "DeviceLink";
        break;

    case cmsSigColorSpaceClass:
        device_class_name = "ColorSpace";
        break;

    case cmsSigAbstractClass:
        device_class_name = "Abstract";
        break;

    case cmsSigNamedColorClass:
        device_class_name = "NamedColor";
        break;

    default:
        break;
    }

    // printf("[ICC] Device class: %s\n", device_class_name);

    /*
     * Print profile version.
     */
    // printf("[ICC] Profile version: %.2f\n",
    //        cmsGetProfileVersion(ctx->cmyk_profile));

    /*
     * This transform expects CMYK input.
     * Do not use it if the profile's device color space is different.
     */
    if (color_space != cmsSigCmykData)
    {
        fprintf(stderr,
                "[ICC] Profile is not CMYK; "
                "CMYK-to-sRGB transform will not be created\n");

        cmsCloseProfile(ctx->cmyk_profile);
        ctx->cmyk_profile = NULL;

        return ctx;
    }

    /*
     * Create sRGB destination profile.
     */
    ctx->rgb_profile = cmsCreate_sRGBProfile();

    if (!ctx->rgb_profile)
    {
        fprintf(stderr,
                "[ICC] Failed to create sRGB profile\n");

        cmsCloseProfile(ctx->cmyk_profile);
        ctx->cmyk_profile = NULL;

        return ctx;
    }

    /*
     * Create CMYK -> RGB transform.
     */
    ctx->transform = cmsCreateTransform(
        ctx->cmyk_profile,
        TYPE_CMYK_FLT,
        ctx->rgb_profile,
        TYPE_RGB_8,
        INTENT_PERCEPTUAL,
        0);

    if (!ctx->transform)
    {
        fprintf(stderr,
                "[ICC] Failed to create CMYK-to-sRGB transform\n");

        cmsCloseProfile(ctx->rgb_profile);
        cmsCloseProfile(ctx->cmyk_profile);

        ctx->rgb_profile = NULL;
        ctx->cmyk_profile = NULL;

        return ctx;
    }

    ctx->using_icc = 1;

    // printf("[ICC] CMYK-to-sRGB transform initialized successfully\n");

    return ctx;
}

// CDR_ColorEngine *cdr_icc_init(const unsigned char *icc_data, size_t icc_size)
// {
//     CDR_ColorEngine *ctx = calloc(1, sizeof(CDR_ColorEngine));
//     if (!ctx)
//         return NULL;

//     ctx->using_icc = 0;

//     if (!icc_data || icc_size == 0)
//     {
//         /* No profile buffer - intentionally stay in fallback mode */
//         return ctx;
//     }

//     /* Note: cmsOpenProfileFromMem makes its own internal copy of the buffer,
//        so icc_data can be freed or modified after this call. */
//     ctx->cmyk_profile = cmsOpenProfileFromMem(icc_data, (cmsUInt32Number)icc_size);
//     if (!ctx->cmyk_profile)
//     {
//         fprintf(stderr, "cdr_icc_init: failed to parse ICC profile from memory, falling back to simple conversion\n");
//         return ctx;
//     }

//     if (cmsGetColorSpace(ctx->cmyk_profile) != cmsSigCmykData)
//     {
//         fprintf(stderr, "cdr_icc_init: input profile is not a CMYK color space\n");
//         cmsCloseProfile(ctx->cmyk_profile);
//         ctx->cmyk_profile = NULL;
//         return ctx;
//     }

//     ctx->rgb_profile = cmsCreate_sRGBProfile();
//     if (!ctx->rgb_profile)
//     {
//         fprintf(stderr, "cdr_icc_init: failed to create sRGB profile\n");
//         cmsCloseProfile(ctx->cmyk_profile);
//         ctx->cmyk_profile = NULL;
//         return ctx;
//     }

//     ctx->transform = cmsCreateTransform(
//         ctx->cmyk_profile, TYPE_CMYK_FLT,
//         ctx->rgb_profile, TYPE_RGB_8,
//         INTENT_PERCEPTUAL,
//         0);

//     if (!ctx->transform)
//     {
//         fprintf(stderr, "cdr_icc_init: failed to create color transform\n");
//         cmsCloseProfile(ctx->cmyk_profile);
//         cmsCloseProfile(ctx->rgb_profile);
//         ctx->cmyk_profile = NULL;
//         ctx->rgb_profile = NULL;
//         return ctx;
//     }

//     ctx->using_icc = 1;
//     return ctx;
// }

int cdr_icc_is_using_icc(const CDR_ColorEngine *ctx)
{
    return ctx ? ctx->using_icc : 0;
}

void cdr_icc_cmyk_to_rgb(CDR_ColorEngine *ctx,
                         float c, float m, float y, float k,
                         unsigned char *r, unsigned char *g, unsigned char *b)
{
    if (!ctx || !ctx->using_icc || !ctx->transform)
    {
        fprintf(stderr, "CMYK: naive fallback (ctx=%p)\n", (void *)ctx);
        cdr_cmyk_to_rgb_naive(c, m, y, k, r, g, b);
        return;
    }

    cmsFloat32Number cmyk_in[4];
    unsigned char rgb_out[3];

    cmyk_in[0] = c;
    cmyk_in[1] = m;
    cmyk_in[2] = y;
    cmyk_in[3] = k;

    for (int i = 0; i < 4; i++)
    {
        if (cmyk_in[i] < 0.0f)
            cmyk_in[i] = 0.0f;
        if (cmyk_in[i] > 100.0f)
            cmyk_in[i] = 100.0f;
    }

    cmsDoTransform(ctx->transform, cmyk_in, rgb_out, 1);

    if (r)
        *r = rgb_out[0];
    if (g)
        *g = rgb_out[1];
    if (b)
        *b = rgb_out[2];
}

void cdr_icc_destroy(CDR_ColorEngine *ctx)
{
    if (!ctx)
        return;

    if (ctx->transform)
        cmsDeleteTransform(ctx->transform);
    if (ctx->cmyk_profile)
        cmsCloseProfile(ctx->cmyk_profile);
    if (ctx->rgb_profile)
        cmsCloseProfile(ctx->rgb_profile);

    free(ctx);
}

void cdr_icc_cmyk_to_cmyk(
    CDR_ColorEngine *engine,
    float c, float m, float y, float k,
    float *out_c, float *out_m,
    float *out_y, float *out_k)
{
    if (!out_c || !out_m || !out_y || !out_k)
        return;

    if (!engine || !engine->using_icc || !engine->cmyk_profile)
    {
        *out_c = c;
        *out_m = m;
        *out_y = y;
        *out_k = k;
        return;
    }

    cmsHTRANSFORM transform = cmsCreateTransform(
        engine->cmyk_profile,
        TYPE_CMYK_FLT,
        engine->cmyk_profile,
        TYPE_CMYK_FLT,
        INTENT_PERCEPTUAL,
        0);

    if (!transform)
    {
        *out_c = c;
        *out_m = m;
        *out_y = y;
        *out_k = k;
        return;
    }

    cmsFloat32Number input[4] = {c, m, y, k};
    cmsFloat32Number output[4];

    for (int i = 0; i < 4; ++i)
    {
        if (input[i] < 0.0f)
            input[i] = 0.0f;
        else if (input[i] > 100.0f)
            input[i] = 100.0f;
    }

    cmsDoTransform(transform, input, output, 1);

    *out_c = output[0];
    *out_m = output[1];
    *out_y = output[2];
    *out_k = output[3];

    cmsDeleteTransform(transform);
}

CDR_ColorEngine *cdr_icc_init_from_file(const char *path)
{
    if (!path)
    {
        fprintf(stderr, "[ICC] Profile path is NULL\n");
        return NULL;
    }

    FILE *file = fopen(path, "rb");

    if (!file)
    {
        perror("[ICC] Failed to open profile");
        fprintf(stderr, "[ICC] Path: %s\n", path);
        return NULL;
    }

    if (fseek(file, 0, SEEK_END) != 0)
    {
        fclose(file);
        return NULL;
    }

    long file_size = ftell(file);

    if (file_size <= 0 || fseek(file, 0, SEEK_SET) != 0)
    {
        fprintf(stderr, "[ICC] Invalid profile file size\n");
        fclose(file);
        return NULL;
    }

    unsigned char *data = malloc((size_t)file_size);

    if (!data)
    {
        fprintf(stderr, "[ICC] Failed to allocate profile buffer\n");
        fclose(file);
        return NULL;
    }

    size_t bytes_read = fread(data, 1, (size_t)file_size, file);
    fclose(file);

    if (bytes_read != (size_t)file_size)
    {
        fprintf(stderr, "[ICC] Failed to read complete profile\n");
        free(data);
        return NULL;
    }

    CDR_ColorEngine *engine =
        cdr_icc_init(data, (size_t)file_size);

    free(data);

    if (!engine)
    {
        fprintf(stderr, "[ICC] Failed to initialize color engine\n");
        return NULL;
    }

    if (!engine->cmyk_profile ||
        cmsGetColorSpace(engine->cmyk_profile) != cmsSigCmykData)
    {
        fprintf(stderr,
                "[ICC] Profile is not a usable CMYK profile: %s\n",
                path);

        cdr_icc_destroy(engine);
        return NULL;
    }

    printf("[ICC] Loaded CMYK profile: %s\n", path);

    return engine;
}
