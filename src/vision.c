#include "vmar_lss_vision/vision.h"
#include <math.h>
#include <stdint.h>
static vmar_lv_status check_view(const vmar_lv_gray_view *v) {
    if (!v || v->struct_size < sizeof(*v) || !v->data ||
        !v->width || !v->height || v->stride < v->width)
        return VMAR_LV_ARGUMENT;
    if (v->height > SIZE_MAX / v->width ||
        v->height-1 > (SIZE_MAX-v->width)/v->stride)
        return VMAR_LV_DOMAIN;
    if ((v->height-1)*v->stride+v->width > v->capacity)
        return VMAR_LV_CAPACITY;
    return VMAR_LV_OK;
}
unsigned vmar_lv_abi_version(void) { return VMAR_LV_ABI_VERSION; }
vmar_lv_status vmar_lv_otsu(const vmar_lv_gray_view *v, uint8_t *out) {
    if (!out) return VMAR_LV_ARGUMENT;
    vmar_lv_status st=check_view(v);
    if (st) return st;
    double hist[256]={0}, total=0, sum=0;
    for(size_t y=0;y<v->height;y++)
        for(size_t x=0;x<v->width;x++) {
            unsigned z=v->data[y*v->stride+x];
            hist[z]++; total++; sum+=z;
        }
    double w=0, s=0, best=-1;
    unsigned tbest=0;
    for(unsigned t=0;t<255;t++) {
        w+=hist[t]; s+=t*hist[t];
        if(w==0 || w==total) continue;
        double delta=s/w-(sum-s)/(total-w);
        double score=(w/total)*((total-w)/total)*delta*delta;
        if(score>best) { best=score; tbest=t; }
    }
    if(best<0) return VMAR_LV_DOMAIN;
    *out=(uint8_t)tbest;
    return VMAR_LV_OK;
}
vmar_lv_status vmar_lv_binarize(const vmar_lv_gray_view *v,
        uint8_t threshold, uint8_t *mask, size_t cap) {
    if(!mask) return VMAR_LV_ARGUMENT;
    vmar_lv_status st=check_view(v);
    if(st) return st;
    if(cap < v->width*v->height) return VMAR_LV_CAPACITY;
    for(size_t y=0;y<v->height;y++)
        for(size_t x=0;x<v->width;x++)
            mask[y*v->width+x]=(uint8_t)(v->data[y*v->stride+x]<=threshold);
    return VMAR_LV_OK;
}
vmar_lv_status vmar_lv_margin(double d1,double d2,double *out) {
    if(!out) return VMAR_LV_ARGUMENT;
    if(!isfinite(d1)||!isfinite(d2)||d1<0||d2<d1) return VMAR_LV_DOMAIN;
    *out=d2==0 ? 0 : (d2-d1)/d2;
    return VMAR_LV_OK;
}
