#ifndef VMAR_LV_GLYPH_LAYOUT_H
#define VMAR_LV_GLYPH_LAYOUT_H
#include "vision.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef struct {
    size_t x, y, width, height, ink_pixels, attached_marks;
} vmar_lv_glyph_box;
typedef struct {
    size_t max_mark_area, max_vertical_gap, max_horizontal_gap;
} vmar_lv_glyph_config;
/* Contiguous binary mask of ONE line, 8-connectivity.
   Coordinates relative to crop. NULL boxes with capacity 0 queries count.
   Small components with ambiguous attachment remain separate. */
vmar_lv_status vmar_lv_glyph_segment(
    const uint8_t *mask, size_t capacity, size_t width, size_t height,
    const vmar_lv_glyph_config *config, vmar_lv_glyph_box *boxes,
    size_t boxes_capacity, size_t *out_count);
#ifdef __cplusplus
}
#endif
#endif
