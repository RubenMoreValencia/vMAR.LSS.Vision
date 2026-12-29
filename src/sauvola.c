#include "vmar_lss_vision/sauvola.h"
#include <math.h>
#include <stdlib.h>
#include <stdint.h>

vmar_lv_status vmar_lv_sauvola(const vmar_lv_gray_view *v,
    unsigned window, double k, double R, uint8_t *mask, size_t cap) {
    if (!v || v->struct_size < sizeof(*v) || !v->data || !mask ||
        !v->width || !v->height || v->stride < v->width ||
        window < 3 || window > 255 || !(window & 1u) ||
        !isfinite(k) || k < 0 || k > 1 || !isfinite(R) || R <= 0)
        return VMAR_LV_ARGUMENT;
    size_t w=v->width, h=v->height;
    if (h > SIZE_MAX/w || h-1 > (SIZE_MAX-w)/v->stride ||
        w==SIZE_MAX || h==SIZE_MAX) return VMAR_LV_DOMAIN;
    if ((h-1)*v->stride+w > v->capacity || cap < w*h)
        return VMAR_LV_CAPACITY;
    size_t pitch=w+1, rows=h+1;
    if (rows > SIZE_MAX/pitch || rows*pitch > SIZE_MAX/sizeof(double))
        return VMAR_LV_DOMAIN;
    size_t n=rows*pitch;
    double *sum=calloc(n,sizeof(*sum)), *sq=calloc(n,sizeof(*sq));
    if (!sum || !sq) { free(sum); free(sq); return VMAR_LV_MEMORY; }
    for (size_t y=0;y<h;y++) {
        double a=0,b=0;
        for (size_t x=0;x<w;x++) {
            double z=v->data[y*v->stride+x];
            a+=z; b+=z*z;
            sum[(y+1)*pitch+x+1]=sum[y*pitch+x+1]+a;
            sq[(y+1)*pitch+x+1]=sq[y*pitch+x+1]+b;
        }
    }
    size_t r=window/2;
    for (size_t y=0;y<h;y++) for (size_t x=0;x<w;x++) {
        size_t x0=x>r?x-r:0, y0=y>r?y-r:0;
        size_t x1=(w-1-x<r)?w:x+r+1;
        size_t y1=(h-1-y<r)?h:y+r+1;
        double count=(double)(x1-x0)*(double)(y1-y0);
        double a=sum[y1*pitch+x1]-sum[y0*pitch+x1]
                -sum[y1*pitch+x0]+sum[y0*pitch+x0];
        double b=sq[y1*pitch+x1]-sq[y0*pitch+x1]
                -sq[y1*pitch+x0]+sq[y0*pitch+x0];
        double mean=a/count, variance=fmax(0,b/count-mean*mean);
        double threshold=mean*(1+k*(sqrt(variance)/R-1));
        if (!isfinite(threshold)) { free(sum); free(sq); return VMAR_LV_DOMAIN; }
        mask[y*w+x]=(uint8_t)(v->data[y*v->stride+x]<=threshold);
    }
    free(sum); free(sq);
    return VMAR_LV_OK;
}
