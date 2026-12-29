#include "vmar_lss_vision/typography.h"
#include <stdio.h>
#include <string.h>
#include <math.h>
#define CHECK(x) do {if(!(x)){fprintf(stderr,"FAIL %d\n",__LINE__);return 1;}} while(0)
int main(int argc,char **argv) {
    uint8_t m[11*4]={0};
    vmar_lv_glyph_box b[3]={0};
    for(size_t i=0;i<3;i++) {
        b[i].x=i*4; b[i].width=3; b[i].height=4;
        for(size_t y=0;y<4;y++) for(size_t x=0;x<3;x++)
            m[y*11+i*4+x]=(y==0 || y==3 || x==1);
    }
    vmar_lv_typo_features f;
    CHECK(vmar_lv_typo_extract(m,sizeof(m),11,4,b,3,&f)==VMAR_LV_OK);
    CHECK(fabs(f.value[0]-.75)<1e-12 && fabs(f.value[1])<1e-12);
    CHECK(fabs(f.value[2]-3)<1e-12 && fabs(f.value[3]-2.0/3)<1e-12);
    vmar_lv_typo_prototype p[3]={
      {VMAR_LV_FONT_SANS,{{.75,.4,1,.5}}},
      {VMAR_LV_FONT_SERIF,{{.75,.2,2,.6}}},
      {VMAR_LV_FONT_MONO,{{.75,0,3,2.0/3}}}
    };
    vmar_lv_typo_config cfg={{1,1,1,1},4,.05};
    vmar_lv_typo_result r;
    CHECK(vmar_lv_typo_classify(&f,p,&cfg,&r)==VMAR_LV_OK && r.family==VMAR_LV_FONT_MONO);
    p[0].center=f;
    CHECK(vmar_lv_typo_classify(&f,p,&cfg,&r)==VMAR_LV_OK && r.family==VMAR_LV_FONT_UNKNOWN);
    p[0].center=(vmar_lv_typo_features){{.75,.4,1,.5}};
    cfg.max_distance=0; p[2].center.value[0]=1;
    CHECK(vmar_lv_typo_classify(&f,p,&cfg,&r)==VMAR_LV_OK && r.family==VMAR_LV_FONT_UNKNOWN);
    CHECK(vmar_lv_typo_extract(m,sizeof(m),11,4,b,2,&f)==VMAR_LV_ARGUMENT);
    if(argc>1 && strcmp(argv[1],"--csv")==0) {
        printf("%.17g,%.17g,%.17g,%.17g\n",f.value[0],f.value[1],f.value[2],f.value[3]);
    } else puts("PASS typography_contract");
    return 0;
}
