#ifndef VMAR_LV_AUTO_LINE_H
#define VMAR_LV_AUTO_LINE_H
#include "pixel_document.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef struct {
    vmar_lv_glyph_config glyph;
    size_t min_word_gap; /* horizontal blank columns between boxes */
} vmar_lv_line_config;
/* One horizontal grayscale line, dark ink on light background. Otsu
   binarization, connected components and gap-based word grouping.
   Touching glyphs are not split. Result owns pixel/document traces. */
vmar_lv_status vmar_lv_recognize_auto_line(const vmar_lv_gray_view *line,
    const vmar_lv_line_config *layout,const vmar_lv_visual_model *model,
    const vmar_lv_lexicon *lex,const vmar_lv_document_engine *engine,
    const char *id,const vmar_lv_beam_config *config,vmar_lv_pixel_document **out);
#ifdef __cplusplus
}
#endif
#endif
