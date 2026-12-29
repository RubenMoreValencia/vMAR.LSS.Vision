#include "vmar_lss_vision/bootstrap.h"
#include <stdlib.h>
#include <stdint.h>
#include <math.h>

static uint32_t draw(uint32_t *state,uint32_t n) {
    const uint32_t range=2147483646u;
    uint32_t limit=range-range%n,x;
    do {
        *state=(uint32_t)(((uint64_t)*state*16807u)%2147483647u);
        x=*state-1u;
    } while(x>=limit);
    return x%n;
}
static int cmp(const void *a,const void *b) {
    double x=*(const double *)a,y=*(const double *)b;
    return x<y?-1:x>y;
}
static void interval(vmar_lv_interval *r,double delta,double *v,size_t n) {
    r->delta=delta;r->valid_replicates=n;r->low=NAN;r->high=NAN;
    if(!n) return;
    qsort(v,n,sizeof(*v),cmp);
    /* ceil(0.025*n), ceil(0.975*n), one-based, integer arithmetic */
    r->low=v[(n+39)/40-1];
    r->high=v[(39*n+39)/40-1];
}
vmar_lv_status vmar_lv_bootstrap(const vmar_lv_document_pair *docs,size_t n,
    size_t reps,uint32_t seed,vmar_lv_bootstrap_result *out) {
    if(!out) return VMAR_LV_ARGUMENT;
    *out=(vmar_lv_bootstrap_result){0};
    if(!docs || !n || n>1000000 || reps<2 || reps>100000 ||
       !seed || seed>=2147483647u) return VMAR_LV_ARGUMENT;
    /* Bound total draw work. */
    if(n>16000000u/reps) return VMAR_LV_CAPACITY;
    vmar_lv_edit_counts v={0},l={0};
    for(size_t i=0;i<n;i++) {
        if(docs[i].visual.reference_chars!=docs[i].lexico.reference_chars ||
           docs[i].visual.reference_words!=docs[i].lexico.reference_words)
            return VMAR_LV_ARGUMENT;
        if(vmar_lv_add_counts(&v,&docs[i].visual)!=VMAR_LV_OK ||
           vmar_lv_add_counts(&l,&docs[i].lexico)!=VMAR_LV_OK) return VMAR_LV_CAPACITY;
    }
    double *c=calloc(reps,sizeof(*c)),*w=calloc(reps,sizeof(*w));
    if(!c || !w) {free(c);free(w);return VMAR_LV_MEMORY;}
    size_t nc=0,nw=0;
    for(size_t b=0;b<reps;b++) {
        long double vc=0,lc=0,rc=0,vw=0,lw=0,rw=0;
        for(size_t j=0;j<n;j++) {
            const vmar_lv_document_pair *p=&docs[draw(&seed,(uint32_t)n)];
            vc+=p->visual.char_edits;lc+=p->lexico.char_edits;rc+=p->visual.reference_chars;
            vw+=p->visual.word_edits;lw+=p->lexico.word_edits;rw+=p->visual.reference_words;
        }
        if(rc>0) c[nc++]=(double)((vc-lc)/rc);
        if(rw>0) w[nw++]=(double)((vw-lw)/rw);
    }
    double dc=v.reference_chars?(double)(((long double)v.char_edits-l.char_edits)/v.reference_chars):NAN;
    double dw=v.reference_words?(double)(((long double)v.word_edits-l.word_edits)/v.reference_words):NAN;
    interval(&out->cer,dc,c,nc);interval(&out->wer,dw,w,nw);
    free(c);free(w);return VMAR_LV_OK;
}
