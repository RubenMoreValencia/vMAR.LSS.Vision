#include "vmar_lss_vision/vision.h"
#include <stdio.h>
int main(void) {
    uint8_t samples[][4]={{10,10,240,240},{0,1,2,255},{42,42,42,42}};
    for(size_t i=0;i<3;i++) {
        vmar_lv_gray_view v={sizeof(v),samples[i],4,2,2,2};
        uint8_t t=0;
        vmar_lv_status st=vmar_lv_otsu(&v,&t);
        printf("%zu,%d,%u\n",i,(int)st,(unsigned)t);
    }
    return 0;
}
