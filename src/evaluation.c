#include "vmar_lss_vision/evaluation.h"
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#define LV_MAX_UNITS 65536u
#define LV_MAX_CELLS 16000000u
typedef struct {uint32_t cp;size_t start,end;} unit;
typedef struct {unit *u;size_t n;} sequence;
static int space_cp(uint32_t c) {return c==32 || (c>=9 && c<=13);}
static int next_cp(const unsigned char *s,size_t len,size_t *i,uint32_t *out) {
    unsigned c=s[(*i)++],n=0;uint32_t v=0;
    if(c<128) { *out=c;return 1; }
    if(c>=0xc2 && c<=0xdf) {n=1;v=c&31;}
    else if(c>=0xe0 && c<=0xef) {n=2;v=c&15;}
    else if(c>=0xf0 && c<=0xf4) {n=3;v=c&7;}
    else return 0;
    if(len-*i<n) return 0;
    for(unsigned j=0;j<n;j++) {
        unsigned d=s[(*i)++];if((d&0xc0)!=0x80) return 0;
        v=(v<<6)|(d&63);
    }
    if((n==2 && v<0x800) || (n==3 && v<0x10000) ||
       v>0x10ffff || (v>=0xd800 && v<=0xdfff)) return 0;
    *out=v;return 1;
}
static vmar_lv_status tokenize(const char *s,int words,sequence *out) {
    size_t len=strlen(s),i=0,n=0;
    if(len>LV_MAX_UNITS*4u) return VMAR_LV_CAPACITY;
    unit *u=calloc(len?len:1,sizeof(*u));
    if(!u) return VMAR_LV_MEMORY;
    while(i<len) {
        size_t start=i;uint32_t cp;
        if(!next_cp((const unsigned char *)s,len,&i,&cp)) {free(u);return VMAR_LV_DOMAIN;}
        if(words && space_cp(cp)) continue;
        if(words && n && u[n-1].end==start) u[n-1].end=i;
        else {
            if(n==LV_MAX_UNITS) {free(u);return VMAR_LV_CAPACITY;}
            u[n++]=(unit){cp,start,i};
        }
    }
    out->u=u;out->n=n;return VMAR_LV_OK;
}
static int equal(unit a,unit b,const char *sa,const char *sb,int words) {
    if(!words) return a.cp==b.cp;
    size_t n=a.end-a.start;
    return n==b.end-b.start && !memcmp(sa+a.start,sb+b.start,n);
}
static vmar_lv_status edits(const char *a,const char *b,int words,size_t *distance,size_t *denom) {
    sequence x={0},y={0};
    vmar_lv_status st=tokenize(a,words,&x);
    if(st!=VMAR_LV_OK) return st;
    st=tokenize(b,words,&y);
    if(st!=VMAR_LV_OK) goto done;
    if(x.n && y.n>LV_MAX_CELLS/x.n) {st=VMAR_LV_CAPACITY;goto done;}
    size_t *row=calloc(y.n+1,sizeof(*row));
    if(!row) {st=VMAR_LV_MEMORY;goto done;}
    for(size_t j=0;j<=y.n;j++) row[j]=j;
    for(size_t i=0;i<x.n;i++) {
        size_t diagonal=row[0];row[0]=i+1;
        for(size_t j=0;j<y.n;j++) {
            size_t above=row[j+1],del=above+1,ins=row[j]+1;
            size_t sub=diagonal+!equal(x.u[i],y.u[j],a,b,words);
            size_t m=del<ins?del:ins;
            row[j+1]=sub<m?sub:m;diagonal=above;
        }
    }
    *distance=row[y.n];*denom=x.n;free(row);
done:
    free(x.u);free(y.u);return st;
}
vmar_lv_status vmar_lv_evaluate_text(const char *ref,const char *hyp,vmar_lv_edit_counts *out) {
    if(!out) return VMAR_LV_ARGUMENT;
    *out=(vmar_lv_edit_counts){0};
    if(!ref || !hyp) return VMAR_LV_ARGUMENT;
    vmar_lv_edit_counts c={0};
    vmar_lv_status st=edits(ref,hyp,0,&c.char_edits,&c.reference_chars);
    if(st==VMAR_LV_OK) st=edits(ref,hyp,1,&c.word_edits,&c.reference_words);
    if(st==VMAR_LV_OK) *out=c;
    return st;
}
vmar_lv_status vmar_lv_add_counts(vmar_lv_edit_counts *a,const vmar_lv_edit_counts *b) {
    if(!a || !b) return VMAR_LV_ARGUMENT;
    if(a->char_edits>SIZE_MAX-b->char_edits || a->reference_chars>SIZE_MAX-b->reference_chars ||
       a->word_edits>SIZE_MAX-b->word_edits || a->reference_words>SIZE_MAX-b->reference_words)
        return VMAR_LV_CAPACITY;
    a->char_edits+=b->char_edits;a->reference_chars+=b->reference_chars;
    a->word_edits+=b->word_edits;a->reference_words+=b->reference_words;
    return VMAR_LV_OK;
}
vmar_lv_status vmar_lv_edit_rates(const vmar_lv_edit_counts *c,double *cer,double *wer) {
    if(!c || !cer || !wer) return VMAR_LV_ARGUMENT;
    *cer=c->reference_chars?(double)c->char_edits/c->reference_chars:NAN;
    *wer=c->reference_words?(double)c->word_edits/c->reference_words:NAN;
    return VMAR_LV_OK;
}
