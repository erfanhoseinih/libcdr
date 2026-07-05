#include "icc.h"

#include <lcms2.h>
#include <stdlib.h>
#include <stdio.h>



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

CDR_ColorContext *cdr_icc_init(const unsigned char *icc_data, size_t icc_size)
{
    CDR_ColorContext *ctx = calloc(1, sizeof(CDR_ColorContext));
    if (!ctx)
        return NULL;

    ctx->using_icc = 0;

    if (!icc_data || icc_size == 0)
    {
        /* بدون بافر پروفایل - عمداً در حالت fallback می‌مونیم */
        return ctx;
    }

    /* توجه: cmsOpenProfileFromMem یه کپی داخلی از بافر می‌گیره،
       پس بعد از این تابع می‌تونی icc_data رو آزاد/تغییر بدی */
    ctx->cmyk_profile = cmsOpenProfileFromMem(icc_data, (cmsUInt32Number)icc_size);
    if (!ctx->cmyk_profile)
    {
        fprintf(stderr, "cdr_icc_init: پارس پروفایل از حافظه شکست خورد، به فرمول ساده سقوط می‌کنیم\n");
        return ctx;
    }

    if (cmsGetColorSpace(ctx->cmyk_profile) != cmsSigCmykData)
    {
        fprintf(stderr, "cdr_icc_init: پروفایل ورودی فضای CMYK نیست\n");
        cmsCloseProfile(ctx->cmyk_profile);
        ctx->cmyk_profile = NULL;
        return ctx;
    }

    ctx->rgb_profile = cmsCreate_sRGBProfile();
    if (!ctx->rgb_profile)
    {
        fprintf(stderr, "cdr_icc_init: ساخت پروفایل sRGB شکست خورد\n");
        cmsCloseProfile(ctx->cmyk_profile);
        ctx->cmyk_profile = NULL;
        return ctx;
    }

    ctx->transform = cmsCreateTransform(
        ctx->cmyk_profile, TYPE_CMYK_FLT,
        ctx->rgb_profile, TYPE_RGB_8,
        INTENT_PERCEPTUAL,
        0);

    if (!ctx->transform)
    {
        fprintf(stderr, "cdr_icc_init: ساخت ترنسفورم رنگ شکست خورد\n");
        cmsCloseProfile(ctx->cmyk_profile);
        cmsCloseProfile(ctx->rgb_profile);
        ctx->cmyk_profile = NULL;
        ctx->rgb_profile = NULL;
        return ctx;
    }

    ctx->using_icc = 1;
    return ctx;
}

int cdr_icc_is_using_icc(const CDR_ColorContext *ctx)
{
    return ctx ? ctx->using_icc : 0;
}

void cdr_icc_cmyk_to_rgb(CDR_ColorContext *ctx,
                         float c, float m, float y, float k,
                         unsigned char *r, unsigned char *g, unsigned char *b)
{
    if (!ctx || !ctx->using_icc || !ctx->transform)
    {
        cdr_cmyk_to_rgb_naive(c, m, y, k, r, g, b);
        return;
    }

    cmsFloat32Number cmyk_in[4];
    unsigned char rgb_out[3];

    // TYPE_CMYK_FLT انتظار 0–100 داره، نه 0–1
    cmyk_in[0] = c;
    cmyk_in[1] = m;
    cmyk_in[2] = y;
    cmyk_in[3] = k;

    for (int i = 0; i < 4; i++)
    {
        if (cmyk_in[i] < 0.0f)cmyk_in[i] = 0.0f;
        if (cmyk_in[i] > 100.0f) cmyk_in[i] = 100.0f;  // clamp هم درست شد
    }

    cmsDoTransform(ctx->transform, cmyk_in, rgb_out, 1);

    if (r) *r = rgb_out[0];
    if (g) *g = rgb_out[1];
    if (b) *b = rgb_out[2];
}

void cdr_icc_destroy(CDR_ColorContext *ctx)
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