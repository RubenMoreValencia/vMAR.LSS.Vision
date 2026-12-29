#include "vmar_lss_vision/comparison.h"
#include <stdio.h>
#include <string.h>
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL %d\n",__LINE__);return 1;}}while(0)
int main(int argc,char **argv) {
    double x[4*64]={0},y[2*64]={0};
    x[0]=.1;x[64]=.2;x[128]=.8;x[192]=.9;
    y[0]=.15;y[64]=.85;
    uint32_t ids[]={65,66},lt[]={65,65,66,66},le[]={65,66};
    uint64_t ot[]={1,2,3,4},oe[]={5,6};
    vmar_lv_partition train={x,lt,ot,4},test={y,le,oe,2};
    vmar_lv_projection_config cfg={42,40,.1,1};
    vmar_lv_comparison r;
    oe[0]=1;
    CHECK(vmar_lv_compare(VMAR_LV_FONT_SANS,&train,&test,ids,2,&cfg,&r)==VMAR_LV_DOMAIN);
    oe[0]=5;
    CHECK(vmar_lv_compare(VMAR_LV_FONT_SANS,&train,&test,ids,2,&cfg,&r)==VMAR_LV_OK);
    CHECK(r.samples==2 && r.baseline_correct==2);
    CHECK(r.both_correct+r.baseline_only+r.projected_only+r.neither_correct==r.samples);
    CHECK(r.baseline_correct==r.both_correct+r.baseline_only);
    CHECK(r.projected_correct==r.both_correct+r.projected_only);
    if(argc>1 && !strcmp(argv[1],"--csv"))
      printf("%zu,%zu,%zu,%zu,%zu,%zu,%zu\n",r.samples,r.baseline_correct,
        r.projected_correct,r.both_correct,r.baseline_only,r.projected_only,r.neither_correct);
    else puts("PASS comparison_contract");
    return 0;
}
