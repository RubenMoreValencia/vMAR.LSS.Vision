#ifndef VMAR_LV_LATTICE_H
#define VMAR_LV_LATTICE_H
#include "lexical.h"
#include "visual.h"
#ifdef __cplusplus
extern "C" {
#endif
#define VMAR_LV_MAX_GLYPHS 64
#define VMAR_LV_MAX_BEAM 64
typedef struct {
    size_t beam_width;
    double visual_scale, unknown_penalty, min_gain;
} vmar_lv_beam_config;
typedef struct {
    vmar_lv_lex_result lexical;
    size_t generated;
    int pruned;
} vmar_lv_beam_result;
/* Each node contains 1..4 sorted visual candidates. Costs use distance
   differences from the best candidate, divided by visual_scale.
   Beam search is approximate. Glyph boundaries are fixed. */
vmar_lv_status vmar_lv_decode(const vmar_lv_lexicon *lex,
    const vmar_lv_visual_result *nodes,size_t count,
    const vmar_lv_beam_config *config,vmar_lv_beam_result *out);
#ifdef __cplusplus
}
#endif
#endif
