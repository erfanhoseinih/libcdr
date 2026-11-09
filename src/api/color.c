#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cdr/color.h"
#include "icc.h"

/* ------------------------------------------------------------------ */
/* helpers                                                            */
/* ------------------------------------------------------------------ */

static float clampf(float v, float lo, float hi)
{
    return v < lo ? lo : (v > hi ? hi : v);
}

static uint8_t to_u8(float v)
{
    return (uint8_t)(clampf(v, 0.f, 255.f) + 0.5f);
}

static void set_rgb(CDR_Color *c, float r, float g, float b)
{
    c->r = to_u8(r);
    c->g = to_u8(g);
    c->b = to_u8(b);
}

static float lin(float c)
{
    return c <= 0.04045f ? c / 12.92f : powf((c + 0.055f) / 1.055f, 2.4f);
}

static float delin(float c)
{
    return c <= 0.0031308f ? 12.92f * c : 1.055f * powf(c, 1.f / 2.4f) - 0.055f;
}

 

static void cmyk_to_rgb(float c, float m, float y, float k, float out[3])
{
    float kk = 1.f - clampf(k, 0, 100) / 100.f;
    out[0] = 255.f * (1.f - clampf(c, 0, 100) / 100.f) * kk;
    out[1] = 255.f * (1.f - clampf(m, 0, 100) / 100.f) * kk;
    out[2] = 255.f * (1.f - clampf(y, 0, 100) / 100.f) * kk;
}

static void hsb_to_rgb(float h, float s, float v, float out[3])
{
    h = fmodf(h, 360.f);
    if (h < 0) h += 360.f;
    s = clampf(s, 0, 100) / 100.f;
    v = clampf(v, 0, 100) / 100.f;

    float c = v * s;
    float x = c * (1.f - fabsf(fmodf(h / 60.f, 2.f) - 1.f));
    float m = v - c;
    float r = 0, g = 0, b = 0;

    if      (h < 60)  { r = c; g = x; }
    else if (h < 120) { r = x; g = c; }
    else if (h < 180) { g = c; b = x; }
    else if (h < 240) { g = x; b = c; }
    else if (h < 300) { r = x; b = c; }
    else              { r = c; b = x; }

    out[0] = (r + m) * 255.f;
    out[1] = (g + m) * 255.f;
    out[2] = (b + m) * 255.f;
}

static void hls_to_rgb(float h, float l, float s, float out[3])
{
    h = fmodf(h, 360.f);
    if (h < 0) h += 360.f;
    l = clampf(l, 0, 100) / 100.f;
    s = clampf(s, 0, 100) / 100.f;

    float c = (1.f - fabsf(2.f * l - 1.f)) * s;
    float x = c * (1.f - fabsf(fmodf(h / 60.f, 2.f) - 1.f));
    float m = l - c / 2.f;
    float r = 0, g = 0, b = 0;

    if      (h < 60)  { r = c; g = x; }
    else if (h < 120) { r = x; g = c; }
    else if (h < 180) { g = c; b = x; }
    else if (h < 240) { g = x; b = c; }
    else if (h < 300) { r = x; b = c; }
    else              { r = c; b = x; }

    out[0] = (r + m) * 255.f;
    out[1] = (g + m) * 255.f;
    out[2] = (b + m) * 255.f;
}

static void lab_to_rgb(float L, float a, float b, float out[3])
{
    float fy = (L + 16.f) / 116.f;
    float fx = fy + a / 500.f;
    float fz = fy - b / 200.f;

#define FINV(t) ((t) * (t) * (t) > 0.008856f ? (t) * (t) * (t) : ((t) - 16.f / 116.f) / 7.787f)
    float X = FINV(fx) * 0.95047f;
    float Y = FINV(fy);
    float Z = FINV(fz) * 1.08883f;
#undef FINV

    float R =  3.2404542f * X - 1.5371385f * Y - 0.4985314f * Z;
    float G = -0.9692660f * X + 1.8760108f * Y + 0.0415560f * Z;
    float B =  0.0556434f * X - 0.2040259f * Y + 1.0572252f * Z;

    out[0] = delin(clampf(R, 0, 1)) * 255.f;
    out[1] = delin(clampf(G, 0, 1)) * 255.f;
    out[2] = delin(clampf(B, 0, 1)) * 255.f;
}

 
static void yiq_to_rgb(float y, float i, float q, float out[3])
{
    out[0] = clampf(y + 0.956f * i + 0.621f * q, 0, 1) * 255.f;
    out[1] = clampf(y - 0.272f * i - 0.647f * q, 0, 1) * 255.f;
    out[2] = clampf(y - 1.106f * i + 1.703f * q, 0, 1) * 255.f;
}

 

static void rgb_to_cmyk(uint8_t r, uint8_t g, uint8_t b, float out[4])
{
    float rf = r / 255.f, gf = g / 255.f, bf = b / 255.f;
    float k = 1.f - fmaxf(rf, fmaxf(gf, bf));

    if (k >= 1.f)
    {
        out[0] = out[1] = out[2] = 0.f;
        out[3] = 100.f;
        return;
    }
    out[0] = (1.f - rf - k) / (1.f - k) * 100.f;
    out[1] = (1.f - gf - k) / (1.f - k) * 100.f;
    out[2] = (1.f - bf - k) / (1.f - k) * 100.f;
    out[3] = k * 100.f;
}

static void rgb_to_hsb(uint8_t r8, uint8_t g8, uint8_t b8, float out[4])
{
    float r = r8 / 255.f, g = g8 / 255.f, b = b8 / 255.f;
    float mx = fmaxf(r, fmaxf(g, b)), mn = fminf(r, fminf(g, b));
    float d = mx - mn, h = 0.f;

    if (d > 0.f)
    {
        if (mx == r)      h = 60.f * fmodf((g - b) / d, 6.f);
        else if (mx == g) h = 60.f * ((b - r) / d + 2.f);
        else              h = 60.f * ((r - g) / d + 4.f);
        if (h < 0) h += 360.f;
    }
    out[0] = h;
    out[1] = mx > 0.f ? d / mx * 100.f : 0.f;
    out[2] = mx * 100.f;
}

static void rgb_to_hls(uint8_t r8, uint8_t g8, uint8_t b8, float out[4])
{
    float r = r8 / 255.f, g = g8 / 255.f, b = b8 / 255.f;
    float mx = fmaxf(r, fmaxf(g, b)), mn = fminf(r, fminf(g, b));
    float d = mx - mn, l = (mx + mn) / 2.f, h = 0.f, s = 0.f;

    if (d > 0.f)
    {
        s = d / (1.f - fabsf(2.f * l - 1.f));
        if (mx == r)      h = 60.f * fmodf((g - b) / d, 6.f);
        else if (mx == g) h = 60.f * ((b - r) / d + 2.f);
        else              h = 60.f * ((r - g) / d + 4.f);
        if (h < 0) h += 360.f;
    }
    out[0] = h;
    out[1] = l * 100.f;
    out[2] = s * 100.f;
}

static void rgb_to_lab(uint8_t r, uint8_t g, uint8_t b, float out[4])
{
    float R = lin(r / 255.f), G = lin(g / 255.f), B = lin(b / 255.f);
    float X = (0.4124564f * R + 0.3575761f * G + 0.1804375f * B) / 0.95047f;
    float Y = (0.2126729f * R + 0.7151522f * G + 0.0721750f * B);
    float Z = (0.0193339f * R + 0.1191920f * G + 0.9503041f * B) / 1.08883f;

#define F(t) ((t) > 0.008856f ? cbrtf(t) : 7.787f * (t) + 16.f / 116.f)
    float fx = F(X), fy = F(Y), fz = F(Z);
#undef F

    out[0] = 116.f * fy - 16.f;
    out[1] = 500.f * (fx - fy);
    out[2] = 200.f * (fy - fz);
}

static void rgb_to_yiq(uint8_t r8, uint8_t g8, uint8_t b8, float out[4])
{
    float r = r8 / 255.f, g = g8 / 255.f, b = b8 / 255.f;
    out[0] = 0.299f * r + 0.587f * g + 0.114f * b;
    out[1] = 0.596f * r - 0.274f * g - 0.322f * b;
    out[2] = 0.211f * r - 0.523f * g + 0.312f * b;
}

 
CDR_Color cdr_color_none(void)
{
    CDR_Color c;
    memset(&c, 0, sizeof c);
    c.mode = CDR_COLOR_MODE_UNKNOWN;
    c.a = 255;
    c.tint = 1.0f;
    return c;
}

CDR_Color cdr_color_rgb(uint8_t r, uint8_t g, uint8_t b, uint8_t a)
{
    CDR_Color c = cdr_color_none();
    c.mode = CDR_COLOR_MODE_RGB;
    c.src_r = r; c.src_g = g; c.src_b = b;
    c.r = r; c.g = g; c.b = b; c.a = a;
    return c;
}

CDR_Color cdr_color_cmyk(float cc, float m, float y, float k)
{
    CDR_Color c = cdr_color_none();
    float rgb[3];

    c.mode = CDR_COLOR_MODE_CMYK;
    c.c = cc; c.m = m; c.y = y; c.k = k;
    cmyk_to_rgb(cc, m, y, k, rgb);
    set_rgb(&c, rgb[0], rgb[1], rgb[2]);
    return c;
}

CDR_Color cdr_color_cmy(float cc, float m, float y)
{
    CDR_Color c = cdr_color_none();
    float rgb[3];

    c.mode = CDR_COLOR_MODE_CMY;
    c.c = cc; c.m = m; c.y = y;
    cmyk_to_rgb(cc, m, y, 0.f, rgb);
    set_rgb(&c, rgb[0], rgb[1], rgb[2]);
    return c;
}

CDR_Color cdr_color_gray(float gray)
{
    CDR_Color c = cdr_color_none();
    float t = 255.f * (1.f - clampf(gray, 0, 100) / 100.f);

    c.mode = CDR_COLOR_MODE_GRAY;
    c.gray = gray;
    set_rgb(&c, t, t, t);
    return c;
}

CDR_Color cdr_color_hsb(float h, float s, float b)
{
    CDR_Color c = cdr_color_none();
    float rgb[3];

    c.mode = CDR_COLOR_MODE_HSB;
    c.h = h; c.s = s; c.br = b;
    hsb_to_rgb(h, s, b, rgb);
    set_rgb(&c, rgb[0], rgb[1], rgb[2]);
    return c;
}

CDR_Color cdr_color_hls(float h, float l, float s)
{
    CDR_Color c = cdr_color_none();
    float rgb[3];

    c.mode = CDR_COLOR_MODE_HLS;
    c.hls_h = h; c.l = l; c.hls_s = s;
    hls_to_rgb(h, l, s, rgb);
    set_rgb(&c, rgb[0], rgb[1], rgb[2]);
    return c;
}

CDR_Color cdr_color_lab(float L, float a, float b)
{
    CDR_Color c = cdr_color_none();
    float rgb[3];

    c.mode = CDR_COLOR_MODE_LAB;
    c.L = L; c.lab_a = a; c.lab_b = b;
    lab_to_rgb(L, a, b, rgb);
    set_rgb(&c, rgb[0], rgb[1], rgb[2]);
    return c;
}

CDR_Color cdr_color_yiq(float y, float i, float q)
{
    CDR_Color c = cdr_color_none();
    float rgb[3];

    c.mode = CDR_COLOR_MODE_YIQ;
    c.yiq_y = y; c.yiq_i = i; c.yiq_q = q;
    yiq_to_rgb(y, i, q, rgb);
    set_rgb(&c, rgb[0], rgb[1], rgb[2]);
    return c;
}

/* ------------------------------------------------------------------ */
/* parse                                                              */
/* ------------------------------------------------------------------ */

int cdr_color_from_hex(const char *hex, CDR_Color *out)
{
    unsigned r, g, b;

    if (!hex || !out)
        return -1;
    if (hex[0] == '#')
        hex++;
    if (strlen(hex) < 6 || sscanf(hex, "%2x%2x%2x", &r, &g, &b) != 3)
    {
        *out = cdr_color_none();
        return -1;
    }
    *out = cdr_color_rgb((uint8_t)r, (uint8_t)g, (uint8_t)b, 255);
    return 0;
}

 
int cdr_color_parse(const char *s, CDR_Color *out)
{
    char model[16] = {0};
    char source[16] = {0};
    float a, b, c, d;
    int n;

    if (!s || !out)
        return -1;

    if (s[0] == '#')
        return cdr_color_from_hex(s, out);

    n = sscanf(s, "%15[^,],%15[^,],%f,%f,%f,%f", model, source, &a, &b, &c, &d);
    if (n < 3)
    {
        *out = cdr_color_none();
        return -1;
    }

    if (!strcmp(model, "CMYK") && n >= 6)
    {
        float scale = (a > 1.f || b > 1.f || c > 1.f || d > 1.f) ? 1.f : 100.f;
        *out = cdr_color_cmyk(a * scale, b * scale, c * scale, d * scale);
        return 0;
    }
    if (!strcmp(model, "RGB") && n >= 5)
    {
        *out = cdr_color_rgb(to_u8(a), to_u8(b), to_u8(c), 255);
        return 0;
    }
    if (!strcmp(model, "GRAY"))
    {
        *out = cdr_color_gray(a <= 1.f ? a * 100.f : a);
        return 0;
    }

    *out = cdr_color_none();
    return -1;
}

 
CDR_Color cdr_color_to_mode(const CDR_Color *src, CDR_Color_Mode mode)
{
    CDR_Color out;

    if (!src || src->mode == CDR_COLOR_MODE_UNKNOWN || mode == CDR_COLOR_MODE_UNKNOWN)
        return cdr_color_none();

    out = *src;  
    out.mode = mode;
    memset(out.v, 0, sizeof out.v);

    switch (mode)
    {
    case CDR_COLOR_MODE_RGB:
        out.src_r = src->r; out.src_g = src->g; out.src_b = src->b;
        break;
    case CDR_COLOR_MODE_CMYK:
        rgb_to_cmyk(src->r, src->g, src->b, out.v);
        break;
    case CDR_COLOR_MODE_CMY:
        out.c = (255 - src->r) / 2.55f;
        out.m = (255 - src->g) / 2.55f;
        out.y = (255 - src->b) / 2.55f;
        break;
    case CDR_COLOR_MODE_GRAY:
    case CDR_COLOR_MODE_BW:
        out.gray = 100.f - (0.299f * src->r + 0.587f * src->g + 0.114f * src->b) / 2.55f;
        break;
    case CDR_COLOR_MODE_HSB:
        rgb_to_hsb(src->r, src->g, src->b, out.v);
        break;
    case CDR_COLOR_MODE_HLS:
        rgb_to_hls(src->r, src->g, src->b, out.v);
        break;
    case CDR_COLOR_MODE_LAB:
        rgb_to_lab(src->r, src->g, src->b, out.v);
        break;
    case CDR_COLOR_MODE_YIQ:
        rgb_to_yiq(src->r, src->g, src->b, out.v);
        break;
    default:
        return cdr_color_none();
    }
    return out;
}
 
int cdr_color_is_none(const CDR_Color *c)
{
    return !c || c->mode == CDR_COLOR_MODE_UNKNOWN;
}

const char *cdr_color_mode_name(CDR_Color_Mode mode)
{
    switch (mode)
    {
    case CDR_COLOR_MODE_CMYK: return "CMYK";
    case CDR_COLOR_MODE_CMY:  return "CMY";
    case CDR_COLOR_MODE_RGB:  return "RGB";
    case CDR_COLOR_MODE_HSB:  return "HSB";
    case CDR_COLOR_MODE_HLS:  return "HLS";
    case CDR_COLOR_MODE_BW:   return "BW";
    case CDR_COLOR_MODE_GRAY: return "GRAY";
    case CDR_COLOR_MODE_LAB:  return "LAB";
    case CDR_COLOR_MODE_YIQ:  return "YIQ";
    default:                  return "UNKNOWN";
    }
}

void cdr_color_print(const CDR_Color *c)
{
    if (cdr_color_is_none(c))
    {
        printf("color: none\n");
        return;
    }

    printf("color: %s (%.2f, %.2f, %.2f, %.2f) ~#%02X%02X%02X a=%u tint=%.2f\n",
           cdr_color_mode_name(c->mode),
           c->v[0], c->v[1], c->v[2], c->v[3],
           c->r, c->g, c->b, c->a, c->tint);
}

void cdr_color_resolve(CDR_Color *c, CDR_Color_Engine *engine)
{
    if (!c)
        return;

    switch (c->mode)
    {
    case CDR_COLOR_MODE_CMYK:
        cdr_icc_cmyk_to_rgb(engine, c->c, c->m, c->y, c->k,
                            &c->r, &c->g, &c->b);
        break;

    default:
        break;
    }
}