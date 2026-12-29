#include "vmar_lss_vision/touching.h"
#include <stdio.h>
#include <string.h>
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL %d\n",__LINE__);return 1;}}while(0)
int main(int argc,char **argv) {
    if(argc<2) return 2;
    uint8_t vertical[24],horizontal[24],joined[8*12];
    memset(vertical,0,sizeof(vertical));memset(horizontal,0,sizeof(horizontal));
    memset(joined,255,sizeof(joined));
    vmar_lv_gray_view a={sizeof(a),vertical,24,2,12,2},
                      b={sizeof(b),horizontal,24,12,2,12},
                      c={sizeof(c),joined,sizeof(joined),8,12,8};
    double f[128];
    CHECK(vmar_lv_feature16(&a,f,64)==VMAR_LV_OK);
    CHECK(vmar_lv_feature16(&b,f+64,64)==VMAR_LV_OK);
    uint32_t ids[]={'a','g'};
    vmar_lv_visual_model *model=NULL;
    CHECK(vmar_lv_visual_fit(f,ids,2,ids,2,&model)==VMAR_LV_OK);
    for(size_t y=0;y<12;y++) for(size_t x=0;x<8;x++)
        if(x<2 || x>=6 || y==6) joined[y*8+x]=0;
    vmar_lv_touch_config cfg={2,.5,0,0,0};
    vmar_lv_touch_result r;
    CHECK(vmar_lv_split_visual(&c,0,model,&cfg,&r)==VMAR_LV_OK);
    CHECK(r.split && r.original_cost>r.split_cost && r.cut>=2 && r.cut<=6);
    if(argc>2 && !strcmp(argv[2],"--csv"))
        printf("%d,%zu,%.17g,%.17g,%.17g\n",r.split,r.cut,r.original_cost,r.split_cost,r.density);
    cfg.min_gain=1e9;
    CHECK(vmar_lv_split_visual(&c,0,model,&cfg,&r)==VMAR_LV_OK && !r.split);
    cfg.min_gain=0;
    vmar_lv_lexicon *lex=NULL;
    vmar_lv_document_engine *engine=NULL;
    CHECK(vmar_lv_lex_open(argv[1],&lex)==VMAR_LV_OK);
    CHECK(vmar_lv_document_open(argv[1],&engine)==VMAR_LV_OK);
    vmar_lv_line_config layout={{0,0,0},4};
    vmar_lv_beam_config beam={2,1,1,.1};
    vmar_lv_pixel_document *doc=NULL;
    size_t splits=0;
    CHECK(vmar_lv_recognize_touching_line(&c,&layout,&cfg,model,lex,engine,
                                          "touch1",&beam,&doc,&splits)==VMAR_LV_OK);
    CHECK(splits==1 && doc->glyph_count==2);
    vmar_lv_pixel_document_free(doc);
    vmar_lv_document_close(engine);vmar_lv_lex_close(lex);
    vmar_lv_visual_free(model);
    if(argc<3) puts("PASS touching_contract");
    return 0;
}
