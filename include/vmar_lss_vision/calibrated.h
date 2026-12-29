#ifndef VMAR_LV_CALIBRATED_H
#define VMAR_LV_CALIBRATED_H
#include "visual.h"
#include "typography.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef struct vmar_lv_bank vmar_lv_bank;
/* One bank per family. Features must come from vmar_lv_feature16.
   Origin IDs identify source documents and must be disjoint across partitions. */
typedef struct {
    const double *features;
    const uint32_t *labels;
    const uint64_t *origins;
    size_t rows;
} vmar_lv_partition;
typedef struct {
    double score_quantile, margin_quantile, radius_quantile;
    size_t min_correct;
    int allow_cautious;
} vmar_lv_cal_config;
typedef struct {
    size_t correct, total, classes;
    double score_floor, margin_floor;
} vmar_lv_cal_summary;
typedef enum {
    VMAR_LV_ACCEPT=1, VMAR_LV_CAUTIOUS=2, VMAR_LV_REJECT=3,
    VMAR_LV_NOT_OPERATIONAL=4
} vmar_lv_decision_kind;
typedef struct {
    uint32_t candidate;
    vmar_lv_decision_kind kind;
    int provider_reason;
    double score, margin, distance, radius;
} vmar_lv_cal_decision;
vmar_lv_status vmar_lv_bank_fit(vmar_lv_font family,
    const vmar_lv_partition *train,const vmar_lv_partition *cal,
    const uint32_t *ids,size_t classes,const vmar_lv_cal_config *config,
    vmar_lv_bank **out);
void vmar_lv_bank_free(vmar_lv_bank *bank);
/* Radii and IDs follow the supplied catalog order. */
vmar_lv_status vmar_lv_bank_summary(const vmar_lv_bank *bank,
    vmar_lv_cal_summary *summary,double *radii,uint32_t *ids,size_t capacity);
/* lambda=0 uses native policy; lambda>0 also applies native geometric gate. */
vmar_lv_status vmar_lv_bank_decide(const vmar_lv_bank *bank,vmar_lv_font family,
    const double features[64],double lambda,vmar_lv_cal_decision *out);
#ifdef __cplusplus
}
#endif
#endif
