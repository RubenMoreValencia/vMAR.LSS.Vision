#include "vmar_lss_vision/calibrated.h"
#include <stdio.h>
#include <math.h>
#include <string.h>
#define CHECK(x) do {if(!(x)){fprintf(stderr,"FAIL %d\n",__LINE__);return 1;}} while(0)
int main(int argc,char **argv) {
    double train[4*64]={0},cal[4*64]={0},q[64]={0};
    double tv[]={0,2,10,12},cv[]={0.5,1.5,10.5,11.5};
    for(size_t i=0;i<4;i++) {train[i*64]=tv[i];cal[i*64]=cv[i];}
    uint32_t labels[]={65,65,66,66},ids[]={65,66},got[2];
    uint64_t ot[]={1,2,3,4},oc[]={5,6,7,8};
    vmar_lv_partition t={train,labels,ot,4},c={cal,labels,oc,4};
    vmar_lv_cal_config cfg={.05,.05,.95,2,1};
    vmar_lv_bank *b=NULL;
    oc[0]=1;
    CHECK(vmar_lv_bank_fit(VMAR_LV_FONT_SANS,&t,&c,ids,2,&cfg,&b)==VMAR_LV_DOMAIN && !b);
    oc[0]=5;
    CHECK(vmar_lv_bank_fit(VMAR_LV_FONT_SANS,&t,&c,ids,2,&cfg,&b)==VMAR_LV_OK);
    vmar_lv_cal_summary s; double radii[2];
    CHECK(vmar_lv_bank_summary(b,&s,radii,got,2)==VMAR_LV_OK);
    CHECK(s.correct==4 && s.total==4 && s.classes==2);
    CHECK(got[0]==65 && got[1]==66 && fabs(radii[0]-1)<1e-12 && fabs(radii[1]-1)<1e-12);
    vmar_lv_cal_decision d;
    q[0]=.5;
    CHECK(vmar_lv_bank_decide(b,VMAR_LV_FONT_SANS,q,1,&d)==VMAR_LV_OK);
    CHECK(d.candidate==65 && d.kind==VMAR_LV_ACCEPT && fabs(d.distance-.5)<1e-12);
    CHECK(vmar_lv_bank_decide(b,VMAR_LV_FONT_SERIF,q,1,&d)==VMAR_LV_ARGUMENT);
    q[0]=100;
    CHECK(vmar_lv_bank_decide(b,VMAR_LV_FONT_SANS,q,1,&d)==VMAR_LV_OK && d.kind==VMAR_LV_REJECT);
    if(argc>1 && !strcmp(argv[1],"--csv"))
        printf("%.17g,%.17g,%.17g,%.17g\n",s.score_floor,s.margin_floor,radii[0],radii[1]);
    else puts("PASS calibrated_contract");
    vmar_lv_bank_free(b);
    return 0;
}
