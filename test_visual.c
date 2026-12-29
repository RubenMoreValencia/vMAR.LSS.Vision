#include "vmar_lss_vision/visual.h"
#include <stdio.h>
#include <string.h>
#include <math.h>
#define CHECK(x) do {if(!(x)){fprintf(stderr,"FAIL %d\n",__LINE__);return 1;}} while(0)
int main(int argc,char **argv) {
    uint8_t a[256],b[256];
    for(size_t y=0;y<16;y++) for(size_t x=0;x<16;x++) {
        a[y*16+x]=(x==7 || x==8)?0:255;
        b[y*16+x]=(y==7 || y==8)?0:255;
    }
    vmar_lv_gray_view va={sizeof(va),a,256,16,16,16},
                      vb={sizeof(vb),b,256,16,16,16};
    double f[128],query[64];
    CHECK(vmar_lv_feature16(&va,f,64)==VMAR_LV_OK);
    CHECK(vmar_lv_feature16(&vb,f+64,64)==VMAR_LV_OK);
    CHECK(vmar_lv_feature16(&va,query,64)==VMAR_LV_OK);
    double diff=0;
    for(size_t j=0;j<64;j++) diff+=fabs(f[j]-f[64+j]);
    CHECK(diff>1e-8);
    uint32_t labels[]={65,66},ids[]={65,66};
    vmar_lv_visual_model *m=NULL;
    CHECK(vmar_lv_visual_fit(f,labels,2,ids,2,&m)==VMAR_LV_OK);
    vmar_lv_visual_result r;
    CHECK(vmar_lv_visual_predict(m,query,64,&r)==VMAR_LV_OK);
    CHECK(r.count==2 && r.top[0].code==65 && r.top[0].distance<1e-12);
    CHECK(vmar_lv_visual_predict(m,f+64,64,&r)==VMAR_LV_OK && r.top[0].code==66);
    if(argc>1 && strcmp(argv[1],"--csv")==0) {
        CHECK(vmar_lv_visual_predict(m,query,64,&r)==VMAR_LV_OK);
        for(size_t j=0;j<128;j++) printf("%.17g,",f[j]);
        printf("%u,%.17g,%.17g,%.17g\n",r.top[0].code,
               r.top[0].distance,r.top[1].distance,r.margin);
    } else puts("PASS visual_contract");
    vmar_lv_visual_free(m);
    return 0;
}
