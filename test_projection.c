#include "vmar_lss_vision/projection.h"
#include <stdio.h>
#include <string.h>
#include <math.h>
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL %d\n",__LINE__);return 1;}}while(0)
int main(int argc,char **argv) {
    double x[4*64]={0},z[4*16],a=0,b=0;
    x[0]=.1;x[64]=.2;x[128]=.8;x[192]=.9;
    uint32_t ids[]={65,66},labels[]={65,65,66,66};
    vmar_lv_projection_config cfg={42,40,.1,1};
    vmar_lv_projection *p=NULL;
    CHECK(vmar_lv_projection_fit(x,labels,4,ids,2,&cfg,&p,&a,&b)==VMAR_LV_OK);
    CHECK(b<a);
    double loss=0;
    for(size_t i=0;i<4;i++) {
        CHECK(vmar_lv_projection_apply(p,x+i*64,64,z+i*16,16)==VMAR_LV_OK);
        for(size_t j=0;j<16;j++) {
            double d=z[i*16+j]-(j==i/2?1.0:0.0);
            loss+=d*d/64;
        }
    }
    CHECK(fabs(loss-b)<1e-10);
    if(argc>1 && !strcmp(argv[1],"--csv")) {
        printf("%.17g,%.17g",a,b);
        for(size_t i=0;i<64;i++) printf(",%.17g",z[i]);
        puts("");
    } else puts("PASS projection_contract");
    vmar_lv_projection_free(p);
    return 0;
}
