#include "vmar_lss_vision/lattice.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

typedef struct { char word[256]; double cost; size_t order; } path;
static size_t utf8(uint32_t c,char out[5]) {
    if(!c || c>0x10ffffu || (c>=0xd800u && c<=0xdfffu)) return 0;
    size_t n;
    if(c<128) {out[0]=(char)c;n=1;}
    else if(c<2048) {out[0]=(char)(0xc0|(c>>6));out[1]=(char)(0x80|(c&63));n=2;}
    else if(c<65536) {out[0]=(char)(0xe0|(c>>12));out[1]=(char)(0x80|((c>>6)&63));
        out[2]=(char)(0x80|(c&63));n=3;}
    else {out[0]=(char)(0xf0|(c>>18));out[1]=(char)(0x80|((c>>12)&63));
        out[2]=(char)(0x80|((c>>6)&63));out[3]=(char)(0x80|(c&63));n=4;}
    out[n]=0;return n;
}
static int compare(const void *a,const void *b) {
    const path *x=a,*y=b;
    if(x->cost<y->cost) return -1;
    if(x->cost>y->cost) return 1;
    return x->order<y->order?-1:x->order>y->order;
}
vmar_lv_status vmar_lv_decode(const vmar_lv_lexicon *lex,
    const vmar_lv_visual_result *nodes,size_t count,
    const vmar_lv_beam_config *cfg,vmar_lv_beam_result *out) {
    if(!lex || !nodes || !cfg || !out || !count || count>VMAR_LV_MAX_GLYPHS ||
       !cfg->beam_width || cfg->beam_width>VMAR_LV_MAX_BEAM ||
       !isfinite(cfg->visual_scale) || cfg->visual_scale<=0 ||
       !isfinite(cfg->unknown_penalty) || cfg->unknown_penalty<0 ||
       !isfinite(cfg->min_gain) || cfg->min_gain<0) return VMAR_LV_ARGUMENT;
    for(size_t i=0;i<count;i++) {
        if(!nodes[i].count || nodes[i].count>VMAR_LV_TOPK) return VMAR_LV_ARGUMENT;
        for(size_t j=0;j<nodes[i].count;j++) {
            char buf[5];
            double d=nodes[i].top[j].distance;
            if(!utf8(nodes[i].top[j].code,buf) || !isfinite(d) || d<0 ||
               (j && d<nodes[i].top[j-1].distance)) return VMAR_LV_ARGUMENT;
        }
    }
    size_t width=cfg->beam_width,n=1;
    path *a=calloc(width,sizeof(*a)),*b=calloc(width*VMAR_LV_TOPK,sizeof(*b));
    if(!a || !b) {free(a);free(b);return VMAR_LV_MEMORY;}
    int pruned=0;
    vmar_lv_status status=VMAR_LV_OK;
    for(size_t i=0;i<count;i++) {
        size_t next=0;
        for(size_t p=0;p<n;p++) for(size_t j=0;j<nodes[i].count;j++) {
            char ch[5];size_t bytes=utf8(nodes[i].top[j].code,ch);
            size_t used=strlen(a[p].word);
            if(used+bytes>=sizeof(b[next].word)) {
                if(p==0 && j==0) {status=VMAR_LV_CAPACITY;goto done;}
                pruned=1;continue;
            }
            double delta=(nodes[i].top[j].distance-nodes[i].top[0].distance)/cfg->visual_scale;
            double cost=a[p].cost+delta;
            if(!isfinite(cost)) {status=VMAR_LV_DOMAIN;goto done;}
            b[next]=a[p];
            memcpy(b[next].word+used,ch,bytes+1);
            b[next].cost=cost;b[next].order=next;next++;
        }
        if(!next) {status=VMAR_LV_CAPACITY;goto done;}
        qsort(b,next,sizeof(*b),compare);
        if(next>width) pruned=1;
        n=next<width?next:width;
        memcpy(a,b,n*sizeof(*a));
    }
    vmar_lv_word_candidate words[VMAR_LV_MAX_BEAM];
    for(size_t i=0;i<n;i++) words[i]=(vmar_lv_word_candidate){a[i].word,a[i].cost};
    vmar_lv_beam_result result={0};
    status=vmar_lv_lex_rank(lex,words,n,cfg->unknown_penalty,cfg->min_gain,&result.lexical);
    if(!status) {result.generated=n;result.pruned=pruned;*out=result;}
done:
    free(a);free(b);return status;
}
