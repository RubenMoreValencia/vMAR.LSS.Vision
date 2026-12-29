#include <vmar_lss_vision/vision.h>
#include <stdio.h>
int main(void) {
    uint8_t pixels[]={10,10,240,240}, t;
    vmar_lv_gray_view v={sizeof(v),pixels,sizeof(pixels),2,2,2};
    if(vmar_lv_otsu(&v,&t)!=VMAR_LV_OK) return 1;
    printf("ABI=%u threshold=%u\n",vmar_lv_abi_version(),(unsigned)t);
    return 0;
}
