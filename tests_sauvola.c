#include "vmar_lss_vision/sauvola.h"
#include <stdio.h>
#include <string.h>
#define CHECK(x) do { if(!(x)) {fprintf(stderr,"FAIL %d\n",__LINE__);return 1;} } while(0)
int main(int argc,char **argv) {
    uint8_t pixels[30]={
        245,245,240,245,245,0,
        245, 20, 25,240,245,0,
        240, 22, 30,235,240,0,
        245,240,235, 18,245,0,
        250,245,240,245,250,0
    }, mask[25];
    vmar_lv_gray_view v={sizeof(v),pixels,sizeof(pixels),5,5,6};
    CHECK(vmar_lv_sauvola(&v,3,0.2,128,mask,25)==VMAR_LV_OK);
    if(argc>1 && strcmp(argv[1],"--csv")==0) {
        for(size_t y=0;y<5;y++) {
            for(size_t x=0;x<5;x++) printf("%s%u",x?",":"",(unsigned)mask[y*5+x]);
            puts("");
        }
        return 0;
    }
    CHECK(vmar_lv_sauvola(&v,4,0.2,128,mask,25)==VMAR_LV_ARGUMENT);
    CHECK(vmar_lv_sauvola(&v,3,0.2,0,mask,25)==VMAR_LV_ARGUMENT);
    CHECK(vmar_lv_sauvola(&v,3,0.2,128,mask,24)==VMAR_LV_CAPACITY);
    v.capacity=20;
    CHECK(vmar_lv_sauvola(&v,3,0.2,128,mask,25)==VMAR_LV_CAPACITY);
    puts("PASS sauvola_contract");
    return 0;
}
