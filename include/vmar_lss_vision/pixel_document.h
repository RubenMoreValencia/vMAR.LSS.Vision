#ifndef VMAR_LV_PIXEL_DOCUMENT_H
#define VMAR_LV_PIXEL_DOCUMENT_H
#include "visual_document.h"
#include "glyph_layout.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Boxes are supplied in reading order, relative to the borrowed grayscale
   line. glyph_count entries belong to this word. */
typedef struct {
    const vmar_lv_glyph_box *boxes;
    size_t glyph_count;
} vmar_lv_pixel_word;
typedef struct {
    vmar_lv_glyph_box box;
    vmar_lv_visual_result prediction;
} vmar_lv_pixel_trace;
typedef struct {
    vmar_lv_visual_document *visual;
    size_t glyph_count;
    vmar_lv_pixel_trace *glyphs; /* flattened in word order */
} vmar_lv_pixel_document;
/* Recognize crops from one grayscale line. Word and glyph boundaries are
   supplied by caller. Result owns its traces and visual document. */
vmar_lv_status vmar_lv_recognize_line(const vmar_lv_gray_view *line,
    const vmar_lv_pixel_word *words,size_t count,const vmar_lv_visual_model *model,
    const vmar_lv_lexicon *lex,const vmar_lv_document_engine *engine,
    const char *id,const vmar_lv_beam_config *config,vmar_lv_pixel_document **out);
void vmar_lv_pixel_document_free(vmar_lv_pixel_document *result);
#ifdef __cplusplus
}
#endif
#endif
