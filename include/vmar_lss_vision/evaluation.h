#ifndef VMAR_LV_EVALUATION_H
#define VMAR_LV_EVALUATION_H
#include "vision.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef struct {
    size_t char_edits, reference_chars, word_edits, reference_words;
} vmar_lv_edit_counts;
/* Strict UTF-8, case and punctuation preserved. CER uses Unicode scalar
   values, including whitespace. WER splits on ASCII whitespace only.
   No Unicode normalization is performed. Empty references are permitted.
   Counts can be pooled before computing rates. */
vmar_lv_status vmar_lv_evaluate_text(const char *reference,const char *hypothesis,
                                     vmar_lv_edit_counts *out);
vmar_lv_status vmar_lv_add_counts(vmar_lv_edit_counts *total,
                                  const vmar_lv_edit_counts *part);
/* A rate is undefined for a zero reference denominator (NAN). */
vmar_lv_status vmar_lv_edit_rates(const vmar_lv_edit_counts *counts,
                                  double *cer,double *wer);
#ifdef __cplusplus
}
#endif
#endif
