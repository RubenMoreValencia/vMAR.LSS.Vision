#include "vmar_lss_vision/split.h"
#include <stdint.h>
#include <stdlib.h>
#include <math.h>

static int compare_candidates(const void *pa,const void *pb) {
    const vmar_lv_split_candidate *a=pa,*b=pb;
    if(a->density!=b->density) return a->density<b->density?-1:1;
    return a->cut<b->cut?-1:a->cut>b->cut;
}

vmar_lv_status vmar_lv_split_candidates(
    const uint8_t *mask,size_t cap,size_t w,size_t h,
    size_t minw,double limit,vmar_lv_split_candidate *out,
    size_t outcap,size_t *outcount) {
    if(!outcount) return VMAR_LV_ARGUMENT;
    *outcount=0;
    if(!mask || !w || !h || !minw || (!out && outcap) ||
       !isfinite(limit) || limit<0 || limit>1) return VMAR_LV_ARGUMENT;
    if(h>SIZE_MAX/w || w>SIZE_MAX/sizeof(size_t)) return VMAR_LV_DOMAIN;
    if(cap<w*h) return VMAR_LV_CAPACITY;
    if(minw>w/2) return VMAR_LV_OK;
    size_t *col=calloc(w,sizeof(*col));
    if(!col) return VMAR_LV_MEMORY;
    size_t total=0, peak=0;
    for(size_t y=0;y<h;y++) for(size_t x=0;x<w;x++) {
        if(mask[y*w+x]) {col[x]++; total++;}
    }
    for(size_t x=0;x<w;x++) if(col[x]>peak) peak=col[x];
    if(!peak) {free(col); return VMAR_LV_OK;}
    size_t required=0,left=0;
    for(size_t x=1;x<w;x++) {
        left+=col[x-1];
        if(x<minw || w-x<minw || !left || left==total) continue;
        double density=((double)col[x-1]+(double)col[x])/(2.0*(double)peak);
        if(density<=limit) required++;
    }
    *outcount=required;
    if(!out) {free(col); return VMAR_LV_OK;}
    if(outcap<required) {free(col); return VMAR_LV_CAPACITY;}
    size_t n=0; left=0;
    for(size_t x=1;x<w;x++) {
        left+=col[x-1];
        if(x<minw || w-x<minw || !left || left==total) continue;
        double density=((double)col[x-1]+(double)col[x])/(2.0*(double)peak);
        if(density<=limit) {
            out[n++]=(vmar_lv_split_candidate){x,left,total-left,density};
        }
    }
    if(n>1) qsort(out,n,sizeof(*out),compare_candidates);
    free(col);
    return VMAR_LV_OK;
}
