#include "vmar_lss_vision/split.h"
#include <stdio.h>
#include <string.h>
#define CHECK(x) do {if(!(x)){fprintf(stderr,"FAIL %d\n",__LINE__);return 1;}} while(0)
int main(int argc,char **argv) {
    uint8_t m[]={1,1,0,0,1,1, 1,1,1,1,1,1,
                 1,1,0,0,1,1, 1,1,0,0,1,1};
    vmar_lv_split_candidate a[6];
    size_t n=0;
    CHECK(vmar_lv_split_candidates(m,24,6,4,2,0.7,NULL,0,&n)==VMAR_LV_OK && n==3);
    CHECK(vmar_lv_split_candidates(m,24,6,4,2,0.7,a,2,&n)==VMAR_LV_CAPACITY && n==3);
    CHECK(vmar_lv_split_candidates(m,24,6,4,2,0.7,a,6,&n)==VMAR_LV_OK && n==3);
    CHECK(a[0].cut==3 && a[0].left_ink==9 && a[0].right_ink==9 && a[0].density==0.25);
    CHECK(a[1].cut==2 && a[2].cut==4);
    CHECK(vmar_lv_split_candidates(m,23,6,4,2,0.7,a,6,&n)==VMAR_LV_CAPACITY);
    CHECK(vmar_lv_split_candidates(m,24,6,4,0,0.7,a,6,&n)==VMAR_LV_ARGUMENT);
    CHECK(vmar_lv_split_candidates(m,24,6,4,2,0,a,6,&n)==VMAR_LV_OK && n==0);
    if(argc>1 && strcmp(argv[1],"--csv")==0) {
        CHECK(vmar_lv_split_candidates(m,24,6,4,2,0.7,a,6,&n)==VMAR_LV_OK);
        for(size_t i=0;i<n;i++) printf("%zu,%zu,%zu,%.17g\n",
            a[i].cut,a[i].left_ink,a[i].right_ink,a[i].density);
    } else puts("PASS split_contract");
    return 0;
}
