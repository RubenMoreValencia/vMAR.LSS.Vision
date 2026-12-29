#ifndef VMAR_LV_SAUVOLA_H
#define VMAR_LV_SAUVOLA_H
#include "vision.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Odd window 3..255, k in [0,1], R > 0.
   Border windows are clipped. Output is contiguous, ink=1 when I<=T.
   Input and output buffers must not overlap. */
vmar_lv_status vmar_lv_sauvola(const vmar_lv_gray_view *view,
    unsigned window, double k, double R, uint8_t *mask, size_t capacity);
#ifdef __cplusplus
}
#endif
#endif
