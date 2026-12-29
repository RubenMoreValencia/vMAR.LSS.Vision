#ifndef VMAR_LSS_VISION_H
#define VMAR_LSS_VISION_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define VMAR_LV_ABI_VERSION 1u
typedef enum {
    VMAR_LV_OK=0, VMAR_LV_ARGUMENT=1, VMAR_LV_CAPACITY=2,
    VMAR_LV_DOMAIN=3, VMAR_LV_MEMORY=4
} vmar_lv_status;
/* Grayscale view, borrowed memory. Stride and capacity are in bytes. */
typedef struct {
    size_t struct_size;
    const uint8_t *data;
    size_t capacity, width, height, stride;
} vmar_lv_gray_view;
/* ink=1 for intensity <= threshold; ties select lowest threshold. */
vmar_lv_status vmar_lv_otsu(const vmar_lv_gray_view *view, uint8_t *threshold);
vmar_lv_status vmar_lv_binarize(const vmar_lv_gray_view *view,
    uint8_t threshold, uint8_t *mask, size_t capacity);
vmar_lv_status vmar_lv_margin(double d1, double d2, double *margin);
unsigned vmar_lv_abi_version(void);
#ifdef __cplusplus
}
#endif
#endif
