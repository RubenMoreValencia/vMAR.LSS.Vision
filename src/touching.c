#include "vmar_lss_vision/touching.h"
#include <stdlib.h>
#include <stdint.h>
#include <math.h>

static vmar_lv_status predict(const vmar_lv_gray_view *v,
    const vmar_lv_visual_model *m,double *cost) {
    double f[VMAR_LV_DIM];vmar_lv_visual_result r;
    vmar_lv_status st=vmar_lv_feature16(v,f,VMAR_LV_DIM);
    if(st!=VMAR_LV_OK) return st;
    st=vmar_lv_visual_predict(m,f,VMAR_LV_DIM,&r);
    if(st==VMAR_LV_OK) *cost=r.top[0].distance;
    return st;
}
/* Tight bounds from the contiguous binary crop. */
static int bounds(const uint8_t *mask,size_t w,size_t h,size_t lo,size_t hi,
                  vmar_lv_glyph_box *out) {
    size_t x0=hi,y0=h,x1=0,y1=0,ink=0;
    for(size_t y=0;y<h;y++) for(size_t x=lo;x<hi;x++) if(mask[y*w+x]) {
        if(x<x0) x0=x;if(x>x1) x1=x;
        if(y<y0) y0=y;if(y>y1) y1=y;
        ink++;
    }
    if(!ink) return 0;
    *out=(vmar_lv_glyph_box){x0,y0,x1-x0+1,y1-y0+1,ink,0};
    return 1;
}
static vmar_lv_gray_view subview(const vmar_lv_gray_view *v,vmar_lv_glyph_box b) {
    size_t offset=b.y*v->stride+b.x;
    return (vmar_lv_gray_view){sizeof(*v),v->data+offset,v->capacity-offset,
                                b.width,b.height,v->stride};
}
vmar_lv_status vmar_lv_split_visual(const vmar_lv_gray_view *v,uint8_t threshold,
    const vmar_lv_visual_model *model,const vmar_lv_touch_config *cfg,
    vmar_lv_touch_result *out) {
    if(!out) return VMAR_LV_ARGUMENT;
    *out=(vmar_lv_touch_result){0};
    if(!v || !model || !cfg || !cfg->min_width ||
       !isfinite(cfg->max_density) || cfg->max_density<0 || cfg->max_density>1 ||
       !isfinite(cfg->split_penalty) || cfg->split_penalty<0 ||
       !isfinite(cfg->density_weight) || cfg->density_weight<0 ||
       !isfinite(cfg->min_gain) || cfg->min_gain<0) return VMAR_LV_ARGUMENT;
    double original=0;
    vmar_lv_status st=predict(v,model,&original);
    if(st!=VMAR_LV_OK) return st;
    if(v->width>4096 || v->height>4096 || v->height>SIZE_MAX/v->width)
        return VMAR_LV_CAPACITY;
    size_t n=v->width*v->height;
    uint8_t *mask=malloc(n);
    vmar_lv_split_candidate *cuts=NULL;
    if(!mask) return VMAR_LV_MEMORY;
    st=vmar_lv_binarize(v,threshold,mask,n);
    if(st!=VMAR_LV_OK) goto done;
    vmar_lv_touch_result result={0};
    result.original_cost=original;
    result.split_cost=original;
    if(!bounds(mask,v->width,v->height,0,v->width,&result.parts[0])) {
        st=VMAR_LV_DOMAIN;goto done;
    }
    size_t nc=0;
    st=vmar_lv_split_candidates(mask,n,v->width,v->height,cfg->min_width,
                                cfg->max_density,NULL,0,&nc);
    if(st!=VMAR_LV_OK) goto done;
    if(nc) {
        cuts=calloc(nc,sizeof(*cuts));
        if(!cuts) {st=VMAR_LV_MEMORY;goto done;}
        st=vmar_lv_split_candidates(mask,n,v->width,v->height,cfg->min_width,
                                    cfg->max_density,cuts,nc,&nc);
        if(st!=VMAR_LV_OK) goto done;
    }
    double best=INFINITY;
    /* Evaluate the 16 lowest-density candidates at most. */
    for(size_t i=0;i<nc && i<16;i++) {
        vmar_lv_glyph_box l,r;
        if(!bounds(mask,v->width,v->height,0,cuts[i].cut,&l) ||
           !bounds(mask,v->width,v->height,cuts[i].cut,v->width,&r)) continue;
        vmar_lv_gray_view vl=subview(v,l),vr=subview(v,r);
        double a=0,b=0;
        st=predict(&vl,model,&a);if(st!=VMAR_LV_OK) goto done;
        st=predict(&vr,model,&b);if(st!=VMAR_LV_OK) goto done;
        double cost=a+b+cfg->split_penalty+cfg->density_weight*cuts[i].density;
        if(!isfinite(cost)) {st=VMAR_LV_DOMAIN;goto done;}
        if(cost<best) {
            best=cost;
            if(original-cost>cfg->min_gain) {
                result.split=1;result.cut=cuts[i].cut;result.split_cost=cost;
                result.density=cuts[i].density;result.parts[0]=l;result.parts[1]=r;
            }
        }
    }
    *out=result;
done:
    free(cuts);free(mask);return st;
}

vmar_lv_status vmar_lv_recognize_touching_line(const vmar_lv_gray_view *line,
    const vmar_lv_line_config *layout,const vmar_lv_touch_config *touch,
    const vmar_lv_visual_model *model,const vmar_lv_lexicon *lex,
    const vmar_lv_document_engine *engine,const char *id,
    const vmar_lv_beam_config *beam,vmar_lv_pixel_document **out,size_t *split_count) {
    if(!out || !split_count) return VMAR_LV_ARGUMENT;
    *out=NULL;*split_count=0;
    if(!line || !layout || !layout->min_word_gap || !touch || !model ||
       !lex || !engine || !id || !beam || !line->width || !line->height)
        return VMAR_LV_ARGUMENT;
    if(line->height>SIZE_MAX/line->width) return VMAR_LV_DOMAIN;
    size_t pixels=line->width*line->height;
    uint8_t threshold=0,*mask=NULL;
    vmar_lv_glyph_box *boxes=NULL,*expanded=NULL;
    vmar_lv_pixel_word *words=NULL;
    vmar_lv_status st=vmar_lv_otsu(line,&threshold);
    if(st!=VMAR_LV_OK) return st;
    mask=malloc(pixels);
    if(!mask) return VMAR_LV_MEMORY;
    st=vmar_lv_binarize(line,threshold,mask,pixels);
    if(st!=VMAR_LV_OK) goto done;
    size_t n=0;
    st=vmar_lv_glyph_segment(mask,pixels,line->width,line->height,&layout->glyph,NULL,0,&n);
    if(st!=VMAR_LV_OK) goto done;
    if(!n) {st=VMAR_LV_DOMAIN;goto done;}
    if(n>256*VMAR_LV_MAX_GLYPHS || n>SIZE_MAX/(2*sizeof(*expanded))) {
        st=VMAR_LV_CAPACITY;goto done;
    }
    boxes=calloc(n,sizeof(*boxes));expanded=calloc(2*n,sizeof(*expanded));
    words=calloc(2*n,sizeof(*words));
    if(!boxes || !expanded || !words) {st=VMAR_LV_MEMORY;goto done;}
    size_t actual=0;
    st=vmar_lv_glyph_segment(mask,pixels,line->width,line->height,&layout->glyph,boxes,n,&actual);
    if(st!=VMAR_LV_OK) goto done;
    if(actual!=n) {st=VMAR_LV_DOMAIN;goto done;}
    size_t ne=0,ns=0;
    for(size_t i=0;i<n;i++) {
        vmar_lv_gray_view crop=subview(line,boxes[i]);
        vmar_lv_touch_result r;
        st=vmar_lv_split_visual(&crop,threshold,model,touch,&r);
        if(st!=VMAR_LV_OK) goto done;
        if(!r.split) expanded[ne++]=boxes[i];
        else {
            ns++;
            for(size_t j=0;j<2;j++) {
                vmar_lv_glyph_box b=r.parts[j];
                b.x+=boxes[i].x;b.y+=boxes[i].y;
                expanded[ne++]=b;
            }
        }
    }
    size_t nw=1,start=0;
    for(size_t i=1;i<ne;i++) {
        size_t right=expanded[i-1].x+expanded[i-1].width;
        size_t gap=expanded[i].x>right?expanded[i].x-right:0;
        if(gap>=layout->min_word_gap) {
            if(nw>=256) {st=VMAR_LV_CAPACITY;goto done;}
            words[nw-1]=(vmar_lv_pixel_word){expanded+start,i-start};
            start=i;nw++;
        }
    }
    words[nw-1]=(vmar_lv_pixel_word){expanded+start,ne-start};
    st=vmar_lv_recognize_line(line,words,nw,model,lex,engine,id,beam,out);
    if(st==VMAR_LV_OK) *split_count=ns;
done:
    free(mask);free(boxes);free(expanded);free(words);return st;
}
