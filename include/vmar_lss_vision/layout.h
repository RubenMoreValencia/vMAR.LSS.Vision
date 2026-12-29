#ifndef VMAR_LSS_VISION_LAYOUT_H
#define VMAR_LSS_VISION_LAYOUT_H

#include "vision.h"

typedef struct {
    size_t x, y, width, height;
    size_t line_id, word_id;
} vmar_lv_box;

typedef struct {
    size_t max_row_gap;
    size_t min_word_gap;
} vmar_lv_layout_config;

/* Máscara contigua con tinta=1 y fondo=0.
   out_count recibe el número requerido de cajas.
   Con boxes=NULL y capacity=0 se consulta el tamaño. */
vmar_lv_status vmar_lv_segment(
    const uint8_t *mask,
    size_t mask_capacity,
    size_t width,
    size_t height,
    const vmar_lv_layout_config *config,
    vmar_lv_box *boxes,
    size_t capacity,
    size_t *out_count
);

#endif
