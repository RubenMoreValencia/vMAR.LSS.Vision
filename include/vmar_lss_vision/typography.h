#ifndef VMAR_LV_TYPOGRAPHY_H
#define VMAR_LV_TYPOGRAPHY_H
#include "glyph_layout.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef enum {
    VMAR_LV_FONT_UNKNOWN=0, VMAR_LV_FONT_SANS=1,
    VMAR_LV_FONT_SERIF=2, VMAR_LV_FONT_MONO=3
} vmar_lv_font;
#define VMAR_LV_TYPO_FEATURES 4
typedef struct { double value[VMAR_LV_TYPO_FEATURES]; } vmar_lv_typo_features;
typedef struct {
    vmar_lv_font family;
    vmar_lv_typo_features center;
} vmar_lv_typo_prototype;
typedef struct {
    double scale[VMAR_LV_TYPO_FEATURES];
    double max_distance, min_margin;
} vmar_lv_typo_config;
typedef struct {
    vmar_lv_font family;
    double d1, d2, margin;
} vmar_lv_typo_result;
/* One line; boxes relative to contiguous mask. Features are mean aspect,
   width coefficient of variation (population), mean terminal/middle
   row-span ratio, and mean ink occupancy. At least 3 boxes. */
vmar_lv_status vmar_lv_typo_extract(const uint8_t *mask,size_t capacity,
    size_t width,size_t height,const vmar_lv_glyph_box *boxes,size_t count,
    vmar_lv_typo_features *out);
/* Exactly one prototype for each of SANS, SERIF, MONO.
   Distances are Euclidean after division by scale. Rejection returns UNKNOWN. */
vmar_lv_status vmar_lv_typo_classify(const vmar_lv_typo_features *features,
    const vmar_lv_typo_prototype prototypes[3],
    const vmar_lv_typo_config *config,vmar_lv_typo_result *out);
#ifdef __cplusplus
}
#endif
#endif
