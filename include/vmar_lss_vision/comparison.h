#ifndef VMAR_LV_COMPARISON_H
#define VMAR_LV_COMPARISON_H
#include "projection.h"
#include "calibrated.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef struct {
    size_t samples, baseline_correct, projected_correct;
    size_t both_correct, baseline_only, projected_only, neither_correct;
} vmar_lv_comparison;
/* Train and test must be disjoint by source document (origins).
   Evaluates nearest centroids, without rejection, on the same test rows.
   Projection is trained only on train. 2..16 classes. */
vmar_lv_status vmar_lv_compare(vmar_lv_font family,
    const vmar_lv_partition *train,const vmar_lv_partition *test,
    const uint32_t *ids,size_t classes,const vmar_lv_projection_config *config,
    vmar_lv_comparison *out);
#ifdef __cplusplus
}
#endif
#endif
