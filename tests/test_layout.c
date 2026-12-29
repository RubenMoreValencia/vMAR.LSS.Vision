#include "vmar_lss_vision/layout.h"
#include <stdio.h>

#define CHECK(x) do { \
    if (!(x)) { \
        fprintf(stderr,"FAIL linea %d\n",__LINE__); \
        return 1; \
    } \
} while (0)

int main(int argc, char **argv) {
    uint8_t mask[12*8]={0};

    mask[0*12+1]=1;
    mask[2*12+1]=1;
    mask[3*12+2]=1;

    mask[2*12+6]=1;
    mask[3*12+7]=1;

    mask[6*12+3]=1;
    mask[6*12+4]=1;

    vmar_lv_layout_config cfg={1,3};
    vmar_lv_box boxes[8];
    size_t count=0;

    CHECK(vmar_lv_segment(
        mask,sizeof(mask),12,8,
        &cfg,NULL,0,&count
    )==VMAR_LV_OK);

    CHECK(count==3);

    CHECK(vmar_lv_segment(
        mask,sizeof(mask),12,8,
        &cfg,boxes,2,&count
    )==VMAR_LV_CAPACITY);

    CHECK(vmar_lv_segment(
        mask,sizeof(mask),12,8,
        &cfg,boxes,8,&count
    )==VMAR_LV_OK);

    CHECK(boxes[0].x==1);
    CHECK(boxes[0].y==0);
    CHECK(boxes[0].width==2);
    CHECK(boxes[0].height==4);

    CHECK(boxes[1].x==6);
    CHECK(boxes[1].line_id==0);
    CHECK(boxes[2].line_id==1);

    if (argc>1) {
        for (size_t i=0;i<count;++i)
            printf("%zu,%zu,%zu,%zu,%zu,%zu\n",
                boxes[i].x,boxes[i].y,
                boxes[i].width,boxes[i].height,
                boxes[i].line_id,boxes[i].word_id);
    } else {
        puts("PASS layout_contract");
    }

    (void)argv;
    return 0;
}
