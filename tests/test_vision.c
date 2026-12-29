#include "vmar_lss_vision/vision.h"
#include <math.h>
#include <stdio.h>
#define CHECK(x) do { if(!(x)) { fprintf(stderr,"FAIL line %d\n",__LINE__); return 1; } } while(0)
int main(void) {
    uint8_t pixels[]={10,10,255,240,240,255}, mask[4], t=0;
    vmar_lv_gray_view v={sizeof(v),pixels,sizeof(pixels),2,2,3};
    double m=0;
    CHECK(vmar_lv_abi_version()==VMAR_LV_ABI_VERSION);
    CHECK(vmar_lv_otsu(&v,&t)==VMAR_LV_OK && t==10);
    CHECK(vmar_lv_binarize(&v,t,mask,sizeof(mask))==VMAR_LV_OK);
    CHECK(mask[0]==1 && mask[1]==1 && mask[2]==0 && mask[3]==0);
    CHECK(vmar_lv_binarize(&v,t,mask,3)==VMAR_LV_CAPACITY);
    v.capacity=4;
    CHECK(vmar_lv_otsu(&v,&t)==VMAR_LV_CAPACITY);
    CHECK(vmar_lv_margin(2,4,&m)==VMAR_LV_OK && fabs(m-.5)<1e-12);
    CHECK(vmar_lv_margin(0,0,&m)==VMAR_LV_OK && m==0);
    CHECK(vmar_lv_margin(4,2,&m)==VMAR_LV_DOMAIN);
    puts("PASS vision_contract");
    return 0;
}
