#include "vmar_lss_vision/typography.h"
#include <stdint.h>
#include <math.h>

vmar_lv_status vmar_lv_typo_extract(const uint8_t *mask,size_t cap,
    size_t w,size_t h,const vmar_lv_glyph_box *boxes,size_t n,
    vmar_lv_typo_features *out) {
    if(!mask || !boxes || !out || !w || !h || n<3) return VMAR_LV_ARGUMENT;
    if(h>SIZE_MAX/w) return VMAR_LV_DOMAIN;
    if(cap<w*h) return VMAR_LV_CAPACITY;
    double aspect=0, meanw=0, terminal=0, occupancy=0;
    for(size_t i=0;i<n;i++) {
        const vmar_lv_glyph_box *b=&boxes[i];
        if(!b->width || !b->height || b->x>=w || b->y>=h ||
           b->width>w-b->x || b->height>h-b->y) return VMAR_LV_DOMAIN;
        double ends=0,mid=0,ne=0,nm=0,ink=0;
        for(size_t y=0;y<b->height;y++) {
            size_t lo=b->width,hi=0;
            for(size_t x=0;x<b->width;x++) {
                if(mask[(b->y+y)*w+b->x+x]) {
                    if(x<lo) lo=x;
                    if(x>hi) hi=x;
                    ink++;
                }
            }
            double span=lo==b->width?0:(double)(hi-lo+1);
            size_t q=b->height/4;
            if(y<q || y>=b->height-q) {ends+=span;ne++;}
            else {mid+=span;nm++;}
        }
        if(ink==0 || mid==0) return VMAR_LV_DOMAIN;
        aspect+=(double)b->width/(double)b->height;
        meanw+=(double)b->width;
        terminal+=ne>0 ? (ends/ne)/(mid/nm) : 1.0;
        occupancy+=ink/((double)b->width*(double)b->height);
    }
    meanw/=(double)n;
    double variance=0;
    for(size_t i=0;i<n;i++) {
        double d=(double)boxes[i].width-meanw;
        variance+=d*d/(double)n;
    }
    vmar_lv_typo_features f={{aspect/n,sqrt(variance)/meanw,
                               terminal/n,occupancy/n}};
    for(size_t j=0;j<4;j++) if(!isfinite(f.value[j])) return VMAR_LV_DOMAIN;
    *out=f;
    return VMAR_LV_OK;
}

vmar_lv_status vmar_lv_typo_classify(const vmar_lv_typo_features *f,
    const vmar_lv_typo_prototype p[3],const vmar_lv_typo_config *cfg,
    vmar_lv_typo_result *out) {
    if(!f || !p || !cfg || !out || !isfinite(cfg->max_distance) ||
       cfg->max_distance<0 || !isfinite(cfg->min_margin) ||
       cfg->min_margin<0 || cfg->min_margin>1) return VMAR_LV_ARGUMENT;
    unsigned seen=0;
    double d[3];
    for(size_t i=0;i<3;i++) {
        if(p[i].family<VMAR_LV_FONT_SANS || p[i].family>VMAR_LV_FONT_MONO)
            return VMAR_LV_ARGUMENT;
        unsigned bit=1u<<(unsigned)p[i].family;
        if(seen&bit) return VMAR_LV_ARGUMENT;
        seen|=bit;
        double norm=0;
        for(size_t j=0;j<4;j++) {
            if(!isfinite(f->value[j]) || !isfinite(p[i].center.value[j]) ||
               !isfinite(cfg->scale[j]) || cfg->scale[j]<=0)
                return VMAR_LV_ARGUMENT;
            double v=(f->value[j]-p[i].center.value[j])/cfg->scale[j];
            norm=hypot(norm,v);
        }
        if(!isfinite(norm)) return VMAR_LV_DOMAIN;
        d[i]=norm;
    }
    size_t best=0;
    for(size_t i=1;i<3;i++) if(d[i]<d[best]) best=i;
    double second=INFINITY;
    for(size_t i=0;i<3;i++) if(i!=best && d[i]<second) second=d[i];
    double margin=0;
    vmar_lv_status st=vmar_lv_margin(d[best],second,&margin);
    if(st) return st;
    vmar_lv_font family=(d[best]<=cfg->max_distance &&
                         margin>0 && margin>=cfg->min_margin)
                        ? p[best].family : VMAR_LV_FONT_UNKNOWN;
    *out=(vmar_lv_typo_result){family,d[best],second,margin};
    return VMAR_LV_OK;
}
