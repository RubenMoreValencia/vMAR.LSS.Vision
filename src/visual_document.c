#include "vmar_lss_vision/visual_document.h"
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

void vmar_lv_visual_document_free(vmar_lv_visual_document *r) {
    if(r) {vmar_lss_document_free(r->document);free(r->words);free(r);}
}
vmar_lv_status vmar_lv_decode_document(const vmar_lv_lexicon *lex,
    const vmar_lv_document_engine *engine,const char *id,
    const vmar_lv_word_lattice *words,size_t count,
    const vmar_lv_beam_config *config,vmar_lv_visual_document **out) {
    if(!out) return VMAR_LV_ARGUMENT;
    *out=NULL;
    if(!lex || !engine || !id || !*id || !words || !count || !config)
        return VMAR_LV_ARGUMENT;
    if(count>256) return VMAR_LV_CAPACITY;
    vmar_lv_visual_document *r=calloc(1,sizeof(*r));
    if(!r) return VMAR_LV_MEMORY;
    r->words=calloc(count,sizeof(*r->words));
    /* Each lexical result holds at most 255 UTF-8 bytes. */
    char *text=malloc(count*256+1);
    if(!r->words || !text) {free(text);vmar_lv_visual_document_free(r);return VMAR_LV_MEMORY;}
    r->word_count=count;
    size_t used=0;
    vmar_lv_status status=VMAR_LV_OK;
    for(size_t i=0;i<count;i++) {
        status=vmar_lv_decode(lex,words[i].glyphs,words[i].count,config,
                              &r->words[i].decoding);
        if(status!=VMAR_LV_OK) goto done;
        const char *s=r->words[i].decoding.lexical.resolved;
        size_t n=strlen(s);
        if(i) text[used++]=' ';
        r->words[i].start=used;
        memcpy(text+used,s,n);used+=n;
        r->words[i].end=used;
    }
    text[used]=0;
    status=vmar_lv_document_semantic(engine,id,text,&r->document);
done:
    free(text);
    if(status!=VMAR_LV_OK) {vmar_lv_visual_document_free(r);return status;}
    *out=r;return VMAR_LV_OK;
}
