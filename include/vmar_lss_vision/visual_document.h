#ifndef VMAR_LV_VISUAL_DOCUMENT_H
#define VMAR_LV_VISUAL_DOCUMENT_H
#include "lattice.h"
#include "semantic.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef struct {
    const vmar_lv_visual_result *glyphs;
    size_t count;
} vmar_lv_word_lattice;
typedef struct {
    size_t start,end; /* UTF-8 bytes in the decoded document, half-open */
    vmar_lv_beam_result decoding;
} vmar_lv_word_trace;
typedef struct {
    vmar_lss_document *document;
    size_t word_count;
    vmar_lv_word_trace *words;
} vmar_lv_visual_document;
/* Fixed word and glyph boundaries supplied by caller. Joins decoded words
   with one ASCII space. No punctuation is inserted. Engine handles borrowed
   during call; result owns document and traces. */
vmar_lv_status vmar_lv_decode_document(const vmar_lv_lexicon *lex,
    const vmar_lv_document_engine *engine,const char *id,
    const vmar_lv_word_lattice *words,size_t count,
    const vmar_lv_beam_config *config,vmar_lv_visual_document **out);
void vmar_lv_visual_document_free(vmar_lv_visual_document *result);
#ifdef __cplusplus
}
#endif
#endif
