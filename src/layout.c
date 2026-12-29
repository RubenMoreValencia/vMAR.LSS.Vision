#include "vmar_lss_vision/layout.h"
#include <stdint.h>

static int row_has_ink(
    const uint8_t *mask, size_t width, size_t y
) {
    for (size_t x=0; x<width; ++x)
        if (mask[y*width+x]) return 1;
    return 0;
}

static int col_has_ink(
    const uint8_t *mask, size_t width,
    size_t y0, size_t y1, size_t x
) {
    for (size_t y=y0; y<=y1; ++y)
        if (mask[y*width+x]) return 1;
    return 0;
}

static void emit_box(
    const uint8_t *mask, size_t width,
    size_t x0, size_t x1,
    size_t y0, size_t y1,
    size_t line, size_t word,
    vmar_lv_box *out
) {
    size_t top=y1, bottom=y0;

    for (size_t y=y0; y<=y1; ++y) {
        for (size_t x=x0; x<=x1; ++x) {
            if (mask[y*width+x]) {
                if (y<top) top=y;
                if (y>bottom) bottom=y;
            }
        }
    }

    *out=(vmar_lv_box){
        x0, top, x1-x0+1, bottom-top+1,
        line, word
    };
}

static size_t segment_pass(
    const uint8_t *mask,
    size_t width, size_t height,
    const vmar_lv_layout_config *cfg,
    vmar_lv_box *boxes
) {
    size_t y=0, line=0, count=0;

    while (y<height) {
        if (!row_has_ink(mask,width,y)) {
            ++y;
            continue;
        }

        size_t y0=y, y1=y;
        ++y;

        while (y<height) {
            if (row_has_ink(mask,width,y)) {
                if (y-y1-1 > cfg->max_row_gap)
                    break;
                y1=y;
            }
            ++y;
        }

        size_t x=0, word=0;
        size_t x0=0, x1=0;
        int active=0;

        while (x<width) {
            if (col_has_ink(mask,width,y0,y1,x)) {
                if (active &&
                    x-x1-1 >= cfg->min_word_gap) {
                    if (boxes)
                        emit_box(mask,width,x0,x1,
                                 y0,y1,line,word,
                                 &boxes[count]);
                    ++count;
                    ++word;
                    active=0;
                }

                if (!active) {
                    x0=x;
                    active=1;
                }
                x1=x;
            }
            ++x;
        }

        if (active) {
            if (boxes)
                emit_box(mask,width,x0,x1,
                         y0,y1,line,word,
                         &boxes[count]);
            ++count;
        }

        ++line;
    }

    return count;
}

vmar_lv_status vmar_lv_segment(
    const uint8_t *mask,
    size_t mask_capacity,
    size_t width,
    size_t height,
    const vmar_lv_layout_config *config,
    vmar_lv_box *boxes,
    size_t capacity,
    size_t *out_count
) {
    if (!out_count) return VMAR_LV_ARGUMENT;
    *out_count=0;

    if (!mask || !config || !width || !height ||
        !config->min_word_gap ||
        (!boxes && capacity))
        return VMAR_LV_ARGUMENT;

    if (height > SIZE_MAX/width)
        return VMAR_LV_DOMAIN;

    if (mask_capacity < width*height)
        return VMAR_LV_CAPACITY;

    size_t count=segment_pass(
        mask,width,height,config,NULL
    );

    *out_count=count;

    if (!boxes) return VMAR_LV_OK;
    if (capacity<count) return VMAR_LV_CAPACITY;

    segment_pass(mask,width,height,config,boxes);
    return VMAR_LV_OK;
}
