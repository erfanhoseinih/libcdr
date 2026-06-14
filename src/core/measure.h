#ifndef CDR_MEASURE_H
#define CDR_MEASURE_H

#include <stddef.h>

#ifdef __cplusplus
extern "C"
{
#endif

    /*
     * Unit Types
     */
    typedef enum
    {
        CDR_UNIT_INTERNAL = 0, /* Corel internal unit */
        CDR_UNIT_PT,           /* Point */
        CDR_UNIT_MM,           /* Millimeter */
        CDR_UNIT_CM,           /* Centimeter */
        CDR_UNIT_IN,           /* Inch */
        CDR_UNIT_PX            /* Pixel (requires DPI) */
    } CDR_UnitType;

    /*
     * Measure Structure
     */
    typedef struct
    {
        double value;
        CDR_UnitType unit;
    } CDR_Measure;

    /*
     * ===== Core Constants (Single Source of Truth) =====
     */

#define CDR_PT_PER_INCH 72.0
#define CDR_MM_PER_INCH 25.4
#define CDR_CM_PER_INCH 2.54

/* Derived constants */
#define CDR_INTERNAL_PER_CM 100000.0
#define CDR_INTERNAL_PER_MM (CDR_INTERNAL_PER_CM / 10.0)
#define CDR_INTERNAL_PER_INCH (CDR_INTERNAL_PER_CM * 2.54)
#define CDR_INTERNAL_PER_PT (CDR_INTERNAL_PER_INCH / 72.0)

    /*
     * ===== Constructors =====
     */

    CDR_Measure cdr_measure(double value, CDR_UnitType unit);

    /*
     * ===== Low-Level Direct Conversions (Fast Path) =====
     * These avoid struct overhead when only numeric conversion is needed.
     */

    double cdr_internal_to_pt(double v);
    double cdr_internal_to_mm(double v);
    double cdr_internal_to_cm(double v);
    double cdr_internal_to_in(double v);

    double cdr_pt_to_internal(double v);
    double cdr_mm_to_internal(double v);
    double cdr_cm_to_internal(double v);
    double cdr_in_to_internal(double v);

    /*
     * ===== High-Level Generic Conversions =====
     */

    double cdr_measure_to_pt(CDR_Measure m);
    double cdr_measure_to_mm(CDR_Measure m);
    double cdr_measure_to_cm(CDR_Measure m);
    double cdr_measure_to_in(CDR_Measure m);
    double cdr_measure_to_px(CDR_Measure m, double dpi);

    /*
     * ===== Utility =====
     */

    const char *cdr_unit_type_name(CDR_UnitType unit);
    int cdr_measure_format(char *buf, size_t size, CDR_Measure m);
    void cdr_measure_print(CDR_Measure m);

#ifdef __cplusplus
}
#endif

#endif /* CDR_MEASURE_H */
