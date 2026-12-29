#ifndef VMAR_LV_SPLIT_H
#define VMAR_LV_SPLIT_H
#include "vision.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef struct {
    size_t cut, left_ink, right_ink;
    double density;
} vmar_lv_split_candidate;
/* Cut is the first column of the right part. Coordinates are crop-relative.
   Candidates are ranked by density, then by cut. No cut is applied.
   NULL output with capacity 0 queries the required number. */
vmar_lv_status vmar_lv_split_candidates(
    const uint8_t *mask, size_t capacity, size_t width, size_t height,
    size_t min_width, double max_density,
    vmar_lv_split_candidate *out, size_t out_capacity, size_t *out_count);
#ifdef __cplusplus
}
#endif
#endif
