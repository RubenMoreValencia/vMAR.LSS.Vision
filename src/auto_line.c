#include "vmar_lss_vision/auto_line.h"
#include <stdlib.h>
#include <stdint.h>

vmar_lv_status vmar_lv_recognize_auto_line(const vmar_lv_gray_view *line,
    const vmar_lv_line_config *layout,const vmar_lv_visual_model *model,
    const vmar_lv_lexicon *lex,const vmar_lv_document_engine *engine,
    const char *id,const vmar_lv_beam_config *config,vmar_lv_pixel_document **out) {
    if(!out) return VMAR_LV_ARGUMENT;
    *out=NULL;
    if(!line || !layout || !layout->min_word_gap || !model || !lex || !engine ||
       !id || !config || !line->width || !line->height) return VMAR_LV_ARGUMENT;
    if(line->height>SIZE_MAX/line->width) return VMAR_LV_DOMAIN;
    size_t pixels=line->width*line->height;
    uint8_t threshold=0,*mask=NULL;
    vmar_lv_glyph_box *boxes=NULL;
    vmar_lv_pixel_word *words=NULL;
    vmar_lv_status status=vmar_lv_otsu(line,&threshold);
    if(status!=VMAR_LV_OK) return status;
    mask=malloc(pixels);
    if(!mask) return VMAR_LV_MEMORY;
    status=vmar_lv_binarize(line,threshold,mask,pixels);
    if(status!=VMAR_LV_OK) goto done;
    size_t n=0;
    status=vmar_lv_glyph_segment(mask,pixels,line->width,line->height,&layout->glyph,NULL,0,&n);
    if(status!=VMAR_LV_OK) goto done;
    if(!n) {status=VMAR_LV_DOMAIN;goto done;}
    if(n>256*VMAR_LV_MAX_GLYPHS || n>SIZE_MAX/sizeof(*boxes)) {
        status=VMAR_LV_CAPACITY;goto done;
    }
    boxes=calloc(n,sizeof(*boxes));
    words=calloc(n,sizeof(*words));
    if(!boxes || !words) {status=VMAR_LV_MEMORY;goto done;}
    size_t actual=0;
    status=vmar_lv_glyph_segment(mask,pixels,line->width,line->height,&layout->glyph,boxes,n,&actual);
    if(status!=VMAR_LV_OK) goto done;
    if(actual!=n) {status=VMAR_LV_DOMAIN;goto done;}
    size_t nw=1,start=0;
    for(size_t i=1;i<n;i++) {
        size_t right=boxes[i-1].x+boxes[i-1].width;
        size_t gap=boxes[i].x>right?boxes[i].x-right:0;
        if(gap>=layout->min_word_gap) {
            if(nw>=256) {status=VMAR_LV_CAPACITY;goto done;}
            words[nw-1]=(vmar_lv_pixel_word){boxes+start,i-start};
            start=i;nw++;
        }
    }
    words[nw-1]=(vmar_lv_pixel_word){boxes+start,n-start};
    status=vmar_lv_recognize_line(line,words,nw,model,lex,engine,id,config,out);
done:
    free(words);free(boxes);free(mask);
    return status;
}
