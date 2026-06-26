#include "measure.h"
#include <stdio.h>

CDR_Measure cdr_measure(double value, CDR_UnitType unit)
{
    CDR_Measure m;
    m.value = value;
    m.unit = unit;
    return m;
}

double cdr_internal_to_pt(double v)
{
    return v / CDR_INTERNAL_PER_PT;
}

double cdr_internal_to_in(double v)
{
    return v / CDR_INTERNAL_PER_INCH;
}

double cdr_internal_to_mm(double v)
{
    return v / CDR_INTERNAL_PER_MM;
}

double cdr_internal_to_cm(double v)
{
    return v / CDR_INTERNAL_PER_CM;
}

double cdr_pt_to_internal(double v)
{
    return v * CDR_INTERNAL_PER_PT;
}

double cdr_in_to_internal(double v)
{
    return v * CDR_INTERNAL_PER_INCH;
}

double cdr_mm_to_internal(double v)
{
    return v * CDR_INTERNAL_PER_MM;
}

double cdr_cm_to_internal(double v)
{
    return v * CDR_INTERNAL_PER_CM;
}

static double measure_to_inch(CDR_Measure m)
{
    switch (m.unit)
    {
    case CDR_UNIT_INTERNAL:
        return cdr_internal_to_in(m.value);

    case CDR_UNIT_PT:
        return m.value / CDR_PT_PER_INCH;

    case CDR_UNIT_MM:
        return m.value / CDR_MM_PER_INCH;

    case CDR_UNIT_CM:
        return m.value / CDR_CM_PER_INCH;

    case CDR_UNIT_IN:
        return m.value;

    default:
        return 0.0;
    }
}

double cdr_measure_to_in(CDR_Measure m)
{
    return measure_to_inch(m);
}

double cdr_measure_to_pt(CDR_Measure m)
{
    return measure_to_inch(m) * CDR_PT_PER_INCH;
}

double cdr_measure_to_mm(CDR_Measure m)
{
    return measure_to_inch(m) * CDR_MM_PER_INCH;
}

double cdr_measure_to_cm(CDR_Measure m)
{
    return measure_to_inch(m) * CDR_CM_PER_INCH;
}

double cdr_measure_to_px(CDR_Measure m, double dpi)
{
    /* px = inch * dpi */
    return measure_to_inch(m) * dpi;
}

const char *cdr_unit_type_name(CDR_UnitType unit)
{
    switch (unit)
    {
    case CDR_UNIT_INTERNAL:
        return "internal";
    case CDR_UNIT_PT:
        return "pt";
    case CDR_UNIT_MM:
        return "mm";
    case CDR_UNIT_CM:
        return "cm";
    case CDR_UNIT_IN:
        return "in";
    case CDR_UNIT_PX:
        return "px";
    default:
        return "unknown";
    }
}

int cdr_measure_format(char *buf, size_t size, CDR_Measure m)
{
    return snprintf(buf, size, "%.4f %s",
                    m.value,
                    cdr_unit_type_name(m.unit));
}

void cdr_measure_print(CDR_Measure m)
{
    printf("%.4f %s",
           m.value,
           cdr_unit_type_name(m.unit));
}
