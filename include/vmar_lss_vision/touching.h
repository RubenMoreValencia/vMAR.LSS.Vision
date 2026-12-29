#ifndef VMAR_LV_TOUCHING_H
#define VMAR_LV_TOUCHING_H
#include "auto_line.h"
#include "split.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef struct {
    size_t min_width;
    double max_density, split_penalty, density_weight, min_gain;
} vmar_lv_touch_config;
typedef struct {
    int split;
    size_t cut; /* crop-relative first column of right part */
    double original_cost, split_cost, density;
    vmar_lv_glyph_box parts[2]; /* crop-relative tight ink bounds */
} vmar_lv_touch_result;
/* Evaluate vertical cuts in one component. Otsu threshold is supplied by
   caller (normally the line threshold). Cost = best visual distance for
   each part + split_penalty + density_weight*density. Accept only when
   original_cost - split_cost > min_gain. No recursive splitting. */
vmar_lv_status vmar_lv_split_visual(const vmar_lv_gray_view *crop,uint8_t threshold,
    const vmar_lv_visual_model *model,const vmar_lv_touch_config *config,
    vmar_lv_touch_result *out);
/* One line, at most one accepted vertical split per connected component.
   split_count counts accepted splits. Both output pointers required. */
vmar_lv_status vmar_lv_recognize_touching_line(const vmar_lv_gray_view *line,
    const vmar_lv_line_config *layout,const vmar_lv_touch_config *touch,
    const vmar_lv_visual_model *model,const vmar_lv_lexicon *lex,
    const vmar_lv_document_engine *engine,const char *id,
    const vmar_lv_beam_config *beam,vmar_lv_pixel_document **out,size_t *split_count);
#ifdef __cplusplus
}
#endif
#endif
