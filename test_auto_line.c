#include "vmar_lss_vision/auto_line.h"
#include <stdio.h>
#include <string.h>
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL %d\n",__LINE__);return 1;}}while(0)
/* Distinct synthetic shapes, trained on tight crops. */
static void shape(uint8_t *p,size_t stride,int type) {
    size_t w=type==0?2:12,h=type==1?2:12;
    for(size_t y=0;y<h;y++) for(size_t x=0;x<w;x++)
        p[y*stride+x]=(type!=2 || x==y || x==y+1)?0:255;
}
int main(int argc,char **argv) {
    if(argc<2) return 2;
    uint8_t crop[3][144],pixels[16*80];
    uint32_t ids[]={'a','g','u'};
    double f[3*64];
    memset(crop,255,sizeof(crop));memset(pixels,255,sizeof(pixels));
    for(int i=0;i<3;i++) {
        size_t w=i==0?2:12,h=i==1?2:12;
        shape(crop[i],w,i);
        vmar_lv_gray_view v={sizeof(v),crop[i],sizeof(crop[i]),w,h,w};
        CHECK(vmar_lv_feature16(&v,f+i*64,64)==VMAR_LV_OK);
    }
    vmar_lv_visual_model *model=NULL;
    CHECK(vmar_lv_visual_fit(f,ids,3,ids,3,&model)==VMAR_LV_OK);
    int types[]={0,1,2,0};
    size_t xs[]={1,10,25,41};
    for(size_t i=0;i<4;i++) shape(pixels+2*80+xs[i],80,types[i]);
    vmar_lv_gray_view line={sizeof(line),pixels,sizeof(pixels),80,16,80};
    vmar_lv_line_config layout={{0,0,0},8};
    vmar_lv_beam_config beam={4,1,1,.1};
    vmar_lv_lexicon *lex=NULL;
    vmar_lv_document_engine *engine=NULL;
    CHECK(vmar_lv_lex_open(argv[1],&lex)==VMAR_LV_OK);
    CHECK(vmar_lv_document_open(argv[1],&engine)==VMAR_LV_OK);
    vmar_lv_pixel_document *r=NULL;
    CHECK(vmar_lv_recognize_auto_line(&line,&layout,model,lex,engine,"auto1",&beam,&r)==VMAR_LV_OK);
    CHECK(r->glyph_count==4 && r->visual->word_count==1);
    CHECK(!strcmp(vmar_lss_document_text(r->visual->document),"agua"));
    for(size_t i=0;i<4;i++) CHECK(r->glyphs[i].box.x==xs[i]);
    if(argc>2 && !strcmp(argv[2],"--csv"))
        printf("%s,%zu,%zu,%zu,%zu,%zu\n",vmar_lss_document_text(r->visual->document),
               r->glyph_count,r->visual->word_count,r->glyphs[0].box.x,
               r->glyphs[1].box.x,r->glyphs[2].box.x);
    vmar_lv_pixel_document_free(r);r=NULL;
    layout.min_word_gap=5;
    CHECK(vmar_lv_recognize_auto_line(&line,&layout,model,lex,engine,"auto2",&beam,&r)==VMAR_LV_OK);
    CHECK(r->visual->word_count==2);
    vmar_lv_pixel_document_free(r);r=NULL;
    memset(pixels,255,sizeof(pixels));
    CHECK(vmar_lv_recognize_auto_line(&line,&layout,model,lex,engine,"blank",&beam,&r)!=VMAR_LV_OK && !r);
    vmar_lv_document_close(engine);vmar_lv_lex_close(lex);vmar_lv_visual_free(model);
    if(argc<3) puts("PASS auto_line_contract");
    return 0;
}
