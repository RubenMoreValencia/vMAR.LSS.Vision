#ifndef VMAR_LV_LEXICAL_H
#define VMAR_LV_LEXICAL_H
#include "vision.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef struct vmar_lv_lexicon vmar_lv_lexicon;
typedef struct { const char *word; double visual_cost; } vmar_lv_word_candidate;
typedef struct {
    char raw[256], resolved[256], lexical_id[96], method[48];
    size_t raw_index, selected_index;
    double raw_cost, selected_cost;
    int corrected, lexical_verified;
} vmar_lv_lex_result;
/* Load ES resources and create a preserve-accent lexical engine. */
vmar_lv_status vmar_lv_lex_open(const char *resources,vmar_lv_lexicon **out);
void vmar_lv_lex_close(vmar_lv_lexicon *lex);
/* Costs must be finite, nonnegative and comparable. Only unique direct or
   variant matches receive lexical credit. Ties retain the visual winner. */
vmar_lv_status vmar_lv_lex_rank(const vmar_lv_lexicon *lex,
    const vmar_lv_word_candidate *candidates,size_t count,
    double unknown_penalty,double min_gain,vmar_lv_lex_result *out);
#ifdef __cplusplus
}
#endif
#endif
