#include "vmar_lss_vision/pixel_document.h"
#include <stdio.h>
#include <string.h>
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL %d\n",__LINE__);return 1;}}while(0)
static void pattern(uint8_t *p,size_t stride,int type) {
    for(size_t y=0;y<16;y++) for(size_t x=0;x<16;x++) {
        int ink=type==0?(x==7 || x==8):type==1?(y==7 || y==8):
                (x==y || x==y+1);
        p[y*stride+x]=ink?0:255;
    }
}
int main(int argc,char **argv) {
    if(argc<2) return 2;
    uint8_t crops[3][256],line[16*80];
    uint32_t ids[]={ 'a','g','u' };
    double features[3*64];
    for(int i=0;i<3;i++) {
        pattern(crops[i],16,i);
        vmar_lv_gray_view v={sizeof(v),crops[i],256,16,16,16};
        CHECK(vmar_lv_feature16(&v,features+i*64,64)==VMAR_LV_OK);
    }
    vmar_lv_visual_model *model=NULL;
    CHECK(vmar_lv_visual_fit(features,ids,3,ids,3,&model)==VMAR_LV_OK);
    memset(line,255,sizeof(line));
    int pattern_ids[]={0,1,2,0};
    vmar_lv_glyph_box boxes[4]={0};
    for(size_t i=0;i<4;i++) {
        pattern(line+i*20,80,pattern_ids[i]);
        boxes[i]=(vmar_lv_glyph_box){i*20,0,16,16,0,0};
    }
    vmar_lv_gray_view view={sizeof(view),line,sizeof(line),80,16,80};
    vmar_lv_pixel_word word={boxes,4};
    vmar_lv_lexicon *lex=NULL;
    vmar_lv_document_engine *engine=NULL;
    CHECK(vmar_lv_lex_open(argv[1],&lex)==VMAR_LV_OK);
    CHECK(vmar_lv_document_open(argv[1],&engine)==VMAR_LV_OK);
    vmar_lv_beam_config cfg={4,1,1,.1};
    vmar_lv_pixel_document *r=NULL;
    CHECK(vmar_lv_recognize_line(&view,&word,1,model,lex,engine,"px1",&cfg,&r)==VMAR_LV_OK);
    CHECK(r->glyph_count==4 && !strcmp(vmar_lss_document_text(r->visual->document),"agua"));
    for(size_t i=0;i<4;i++) CHECK(r->glyphs[i].prediction.top[0].code==ids[pattern_ids[i]]);
    if(argc>2 && !strcmp(argv[2],"--csv"))
        printf("%s,%zu,%u,%u,%u,%u\n",vmar_lss_document_text(r->visual->document),
            r->glyph_count,r->glyphs[0].prediction.top[0].code,r->glyphs[1].prediction.top[0].code,
            r->glyphs[2].prediction.top[0].code,r->glyphs[3].prediction.top[0].code);
    vmar_lv_pixel_document_free(r);r=NULL;
    boxes[0].x=79;
    CHECK(vmar_lv_recognize_line(&view,&word,1,model,lex,engine,"bad",&cfg,&r)==VMAR_LV_DOMAIN && !r);
    vmar_lv_document_close(engine);vmar_lv_lex_close(lex);vmar_lv_visual_free(model);
    if(argc<3) puts("PASS pixel_document_contract");
    return 0;
}
