#ifndef VMAR_LV_PROJECTION_H
#define VMAR_LV_PROJECTION_H
#include "visual.h"
#ifdef __cplusplus
extern "C" {
#endif
#define VMAR_LV_LATENT_DIM 16
typedef struct vmar_lv_projection vmar_lv_projection;
typedef struct {
    unsigned long long seed;
    size_t steps;
    double step, eta;
} vmar_lv_projection_config;
/* Experimental supervised 64->16 embedding. Catalog order defines one-hot targets.
   2..16 classes, features are contiguous rows of 64, labels are Unicode IDs.
   Training only. Calibrate a separate 16-dimensional model on disjoint data. */
vmar_lv_status vmar_lv_projection_fit(const double *features,
    const uint32_t *labels,size_t rows,const uint32_t *ids,size_t classes,
    const vmar_lv_projection_config *config,vmar_lv_projection **out,
    double *initial_loss,double *final_loss);
void vmar_lv_projection_free(vmar_lv_projection *model);
vmar_lv_status vmar_lv_projection_apply(const vmar_lv_projection *model,
    const double *features,size_t dimension,double *out,size_t capacity);
#ifdef __cplusplus
}
#endif
#endif
