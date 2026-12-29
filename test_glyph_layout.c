#include "vmar_lss_vision/glyph_layout.h"
#include <stdio.h>
#include <string.h>
#define CHECK(x) do {if(!(x)){fprintf(stderr,"FAIL %d\n",__LINE__);return 1;}} while(0)
int main(int argc,char **argv) {
    uint8_t m[12*8]={0};
    m[0*12+2]=1;
    m[2*12+1]=m[2*12+2]=m[3*12+1]=m[3*12+2]=1;
    m[1*12+7]=m[1*12+8]=1;
    m[3*12+7]=m[3*12+8]=m[4*12+7]=m[4*12+8]=1;
    vmar_lv_glyph_config cfg={2,1,0};
    vmar_lv_glyph_box boxes[8];
    size_t n=0;
    CHECK(vmar_lv_glyph_segment(m,sizeof(m),12,8,&cfg,NULL,0,&n)==VMAR_LV_OK && n==2);
    CHECK(vmar_lv_glyph_segment(m,sizeof(m),12,8,&cfg,boxes,1,&n)==VMAR_LV_CAPACITY && n==2);
    CHECK(vmar_lv_glyph_segment(m,sizeof(m),12,8,&cfg,boxes,8,&n)==VMAR_LV_OK);
    CHECK(boxes[0].x==1 && boxes[0].y==0 && boxes[0].width==2 &&
          boxes[0].height==4 && boxes[0].ink_pixels==5 && boxes[0].attached_marks==1);
    CHECK(boxes[1].x==7 && boxes[1].y==1 && boxes[1].width==2 &&
          boxes[1].height==4 && boxes[1].ink_pixels==6 && boxes[1].attached_marks==1);
    if(argc>1 && strcmp(argv[1],"--csv")==0) {
        for(size_t i=0;i<n;i++) printf("%zu,%zu,%zu,%zu,%zu,%zu\n",
          boxes[i].x,boxes[i].y,boxes[i].width,boxes[i].height,
          boxes[i].ink_pixels,boxes[i].attached_marks);
    } else puts("PASS glyph_layout_contract");
    return 0;
}
