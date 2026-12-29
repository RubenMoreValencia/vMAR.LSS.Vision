#include "vmar_lss_vision/glyph_layout.h"
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

typedef struct {
    vmar_lv_glyph_box box;
    size_t parent;
} component;

static size_t gap(size_t a, size_t aw, size_t b, size_t bw) {
    if (a+aw<=b) return b-(a+aw);
    if (b+bw<=a) return a-(b+bw);
    return 0;
}
static int order_box(const void *pa,const void *pb) {
    const vmar_lv_glyph_box *a=pa,*b=pb;
    if(a->x!=b->x) return a->x<b->x?-1:1;
    if(a->y!=b->y) return a->y<b->y?-1:1;
    return 0;
}

vmar_lv_status vmar_lv_glyph_segment(
    const uint8_t *mask,size_t cap,size_t w,size_t h,
    const vmar_lv_glyph_config *cfg,vmar_lv_glyph_box *boxes,
    size_t boxcap,size_t *out_count) {
    if(!out_count) return VMAR_LV_ARGUMENT;
    *out_count=0;
    if(!mask || !cfg || !w || !h || (!boxes && boxcap))
        return VMAR_LV_ARGUMENT;
    if(h>SIZE_MAX/w) return VMAR_LV_DOMAIN;
    size_t n=w*h;
    if(cap<n) return VMAR_LV_CAPACITY;
    if(n>SIZE_MAX/sizeof(size_t)) return VMAR_LV_DOMAIN;
    uint8_t *seen=calloc(n,1);
    size_t *queue=malloc(n*sizeof(*queue));
    component *cs=NULL;
    size_t count=0, allocated=0;
    vmar_lv_status status=VMAR_LV_OK;
    if(!seen || !queue) {status=VMAR_LV_MEMORY; goto done;}
    for(size_t i=0;i<n;i++) {
        if(seen[i] || !mask[i]) continue;
        if(count==allocated) {
            size_t next=allocated?allocated*2:16;
            if(next<allocated || next>SIZE_MAX/sizeof(*cs)) {
                status=VMAR_LV_DOMAIN; goto done;
            }
            component *p=realloc(cs,next*sizeof(*cs));
            if(!p) {status=VMAR_LV_MEMORY; goto done;}
            cs=p; allocated=next;
        }
        size_t head=0,tail=0,minx=i%w,maxx=minx,miny=i/w,maxy=miny;
        queue[tail++]=i; seen[i]=1;
        while(head<tail) {
            size_t q=queue[head++], x=q%w,y=q/w;
            if(x<minx) minx=x;
            if(x>maxx) maxx=x;
            if(y<miny) miny=y;
            if(y>maxy) maxy=y;
            size_t xa=x?x-1:x, xb=x<w-1?x+1:x;
            size_t ya=y?y-1:y, yb=y<h-1?y+1:y;
            for(size_t yy=ya;yy<=yb;yy++) for(size_t xx=xa;xx<=xb;xx++) {
                size_t j=yy*w+xx;
                if(mask[j] && !seen[j]) {seen[j]=1; queue[tail++]=j;}
            }
        }
        cs[count]=(component){{minx,miny,maxx-minx+1,maxy-miny+1,tail,0},count};
        count++;
    }
    /* Evaluate against original component boxes before any merge. */
    for(size_t i=0;i<count;i++) {
        vmar_lv_glyph_box a=cs[i].box;
        if(a.ink_pixels>cfg->max_mark_area) continue;
        size_t best=SIZE_MAX,bh=SIZE_MAX,bv=SIZE_MAX;
        int tie=0;
        for(size_t j=0;j<count;j++) {
            vmar_lv_glyph_box b=cs[j].box;
            if(b.ink_pixels<=cfg->max_mark_area) continue;
            if(!(a.y+a.height<=b.y || b.y+b.height<=a.y)) continue;
            size_t dx=gap(a.x,a.width,b.x,b.width);
            size_t dy=gap(a.y,a.height,b.y,b.height);
            if(dx>cfg->max_horizontal_gap || dy>cfg->max_vertical_gap) continue;
            if(dx<bh || (dx==bh && dy<bv)) {
                best=j; bh=dx; bv=dy; tie=0;
            } else if(dx==bh && dy==bv) tie=1;
        }
        if(best!=SIZE_MAX && !tie) cs[i].parent=best;
    }
    size_t required=0;
    for(size_t i=0;i<count;i++) if(cs[i].parent==i) required++;
    *out_count=required;
    if(!boxes) goto done;
    if(boxcap<required) {status=VMAR_LV_CAPACITY; goto done;}
    for(size_t i=0;i<count;i++) if(cs[i].parent!=i) {
        vmar_lv_glyph_box a=cs[i].box;
        vmar_lv_glyph_box *b=&cs[cs[i].parent].box;
        size_t right=b->x+b->width, bottom=b->y+b->height;
        if(a.x< b->x) b->x=a.x;
        if(a.y< b->y) b->y=a.y;
        if(a.x+a.width>right) right=a.x+a.width;
        if(a.y+a.height>bottom) bottom=a.y+a.height;
        b->width=right-b->x; b->height=bottom-b->y;
        b->ink_pixels+=a.ink_pixels; b->attached_marks++;
    }
    size_t k=0;
    for(size_t i=0;i<count;i++) if(cs[i].parent==i) boxes[k++]=cs[i].box;
    if(required>1) qsort(boxes,required,sizeof(*boxes),order_box);
done:
    free(cs); free(queue); free(seen);
    return status;
}
