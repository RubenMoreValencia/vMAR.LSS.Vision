#include "vmar_lss_vision/pixel_document.h"
#include <stdlib.h>
#include <stdint.h>

void vmar_lv_pixel_document_free(vmar_lv_pixel_document *r) {
    if(r) {vmar_lv_visual_document_free(r->visual);free(r->glyphs);free(r);}
}
vmar_lv_status vmar_lv_recognize_line(const vmar_lv_gray_view *line,
    const vmar_lv_pixel_word *words,size_t count,const vmar_lv_visual_model *model,
    const vmar_lv_lexicon *lex,const vmar_lv_document_engine *engine,
    const char *id,const vmar_lv_beam_config *config,vmar_lv_pixel_document **out) {
    if(!out) return VMAR_LV_ARGUMENT;
    *out=NULL;
    if(!line || line->struct_size<sizeof(*line) || !line->data ||
       !line->width || !line->height || line->stride<line->width ||
       !words || !count || !model || !lex || !engine || !id || !config)
        return VMAR_LV_ARGUMENT;
    if(line->height-1>(SIZE_MAX-line->width)/line->stride ||
       (line->height-1)*line->stride+line->width>line->capacity)
        return VMAR_LV_CAPACITY;
    if(count>256) return VMAR_LV_CAPACITY;
    size_t total=0;
    for(size_t i=0;i<count;i++) {
        if(!words[i].boxes || !words[i].glyph_count) return VMAR_LV_ARGUMENT;
        if(words[i].glyph_count>VMAR_LV_MAX_GLYPHS) return VMAR_LV_CAPACITY;
        total+=words[i].glyph_count;
        for(size_t j=0;j<words[i].glyph_count;j++) {
            const vmar_lv_glyph_box *b=&words[i].boxes[j];
            if(!b->width || !b->height || b->x>=line->width || b->y>=line->height ||
               b->width>line->width-b->x || b->height>line->height-b->y)
                return VMAR_LV_DOMAIN;
        }
    }
    vmar_lv_pixel_document *r=calloc(1,sizeof(*r));
    if(!r) return VMAR_LV_MEMORY;
    r->glyphs=calloc(total,sizeof(*r->glyphs));
    vmar_lv_visual_result *pred=calloc(total,sizeof(*pred));
    vmar_lv_word_lattice *lattices=calloc(count,sizeof(*lattices));
    if(!r->glyphs || !pred || !lattices) {
        free(pred);free(lattices);vmar_lv_pixel_document_free(r);return VMAR_LV_MEMORY;
    }
    r->glyph_count=total;
    vmar_lv_status status=VMAR_LV_OK;
    size_t k=0;
    for(size_t i=0;i<count;i++) {
        lattices[i]=(vmar_lv_word_lattice){pred+k,words[i].glyph_count};
        for(size_t j=0;j<words[i].glyph_count;j++,k++) {
            vmar_lv_glyph_box b=words[i].boxes[j];
            size_t offset=b.y*line->stride+b.x;
            vmar_lv_gray_view crop={sizeof(crop),line->data+offset,
                line->capacity-offset,b.width,b.height,line->stride};
            double features[VMAR_LV_DIM];
            status=vmar_lv_feature16(&crop,features,VMAR_LV_DIM);
            if(status!=VMAR_LV_OK) goto done;
            status=vmar_lv_visual_predict(model,features,VMAR_LV_DIM,&pred[k]);
            if(status!=VMAR_LV_OK) goto done;
            r->glyphs[k]=(vmar_lv_pixel_trace){b,pred[k]};
        }
    }
    status=vmar_lv_decode_document(lex,engine,id,lattices,count,config,&r->visual);
done:
    free(pred);free(lattices);
    if(status!=VMAR_LV_OK) {vmar_lv_pixel_document_free(r);return status;}
    *out=r;return VMAR_LV_OK;
}
