#ifndef VMAR_LV_BOOTSTRAP_H
#define VMAR_LV_BOOTSTRAP_H
#include "evaluation.h"
#ifdef __cplusplus
extern "C" {
#endif
/* One pair per independent source document, pooled across its units.
   Reference denominators must agree within each pair. */
typedef struct {vmar_lv_edit_counts visual,lexico;} vmar_lv_document_pair;
typedef struct {
    double delta,low,high; /* visual rate minus lexical rate */
    size_t valid_replicates;
} vmar_lv_interval;
typedef struct {vmar_lv_interval cer,wer;} vmar_lv_bootstrap_result;
/* Paired document bootstrap, nearest-rank percentile 2.5% and 97.5%.
   Park-Miller seed 1..2147483646, 2..100000 replicates. Undefined rates
   (zero sampled denominator) are omitted per metric; all undefined -> NAN.
   Input order affects the seeded draw sequence. */
vmar_lv_status vmar_lv_bootstrap(const vmar_lv_document_pair *docs,size_t count,
    size_t replicates,uint32_t seed,vmar_lv_bootstrap_result *out);
#ifdef __cplusplus
}
#endif
#endif
