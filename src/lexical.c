#include "vmar_lss_vision/lexical.h"
#include <vmar_lss_lexico/lexico.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

struct vmar_lv_lexicon { lss_es_bundle *bundle; lss_lex_engine *engine; };
void vmar_lv_lex_close(vmar_lv_lexicon *l) {
    if(l) {lss_lex_free(l->engine);lss_es_free(l->bundle);free(l);}
}
vmar_lv_status vmar_lv_lex_open(const char *path,vmar_lv_lexicon **out) {
    if(!out) return VMAR_LV_ARGUMENT;
    *out=NULL;
    if(!path || !*path) return VMAR_LV_ARGUMENT;
    vmar_lv_lexicon *l=calloc(1,sizeof(*l));
    if(!l) return VMAR_LV_MEMORY;
    lss_es_error error;
    lss_es_status es=lss_es_load(path,&l->bundle,&error);
    if(es!=LSS_ES_OK) {
        vmar_lv_lex_close(l);
        return es==LSS_ES_MEMORY?VMAR_LV_MEMORY:VMAR_LV_DOMAIN;
    }
    lss_lex_status st=lss_lex_create(l->bundle,LSS_LEX_PRESERVE_ES,&l->engine);
    if(st!=LSS_LEX_OK) {
        vmar_lv_lex_close(l);
        return st==LSS_LEX_MEMORY?VMAR_LV_MEMORY:VMAR_LV_DOMAIN;
    }
    *out=l;return VMAR_LV_OK;
}
static int eligible(const lss_lex_result *r) {
    return r->registered && r->candidates==1 && r->id && r->method &&
           (!strcmp(r->method,"directo") || !strcmp(r->method,"variante"));
}
static int copy_text(char *dst,size_t cap,const char *src) {
    if(!src) {dst[0]=0;return 1;}
    size_t n=strlen(src);
    if(n>=cap) return 0;
    memcpy(dst,src,n+1);return 1;
}
vmar_lv_status vmar_lv_lex_rank(const vmar_lv_lexicon *l,
    const vmar_lv_word_candidate *c,size_t n,double penalty,double gain,
    vmar_lv_lex_result *out) {
    if(!l || !c || !n || n>256 || !out || !isfinite(penalty) || penalty<0 ||
       !isfinite(gain) || gain<0) return VMAR_LV_ARGUMENT;
    size_t raw=0,best=0;
    double bestcost=INFINITY,rawscore=0;
    for(size_t i=0;i<n;i++) {
        if(!c[i].word || !*c[i].word || !isfinite(c[i].visual_cost) ||
           c[i].visual_cost<0) return VMAR_LV_ARGUMENT;
        if(strlen(c[i].word)>=256) return VMAR_LV_CAPACITY;
        if(c[i].visual_cost<c[raw].visual_cost) raw=i;
    }
    for(size_t i=0;i<n;i++) {
        lss_lex_result r={0};
        lss_lex_status st=lss_lex_resolve(l->engine,c[i].word,&r);
        if(st!=LSS_LEX_OK) {
            lss_lex_result_clear(&r);
            return st==LSS_LEX_MEMORY?VMAR_LV_MEMORY:VMAR_LV_DOMAIN;
        }
        double cost=c[i].visual_cost+(eligible(&r)?0:penalty);
        lss_lex_result_clear(&r);
        if(!isfinite(cost)) return VMAR_LV_DOMAIN;
        if(i==raw) rawscore=cost;
        if(cost<bestcost || (cost==bestcost && i==raw)) {best=i;bestcost=cost;}
    }
    if(best!=raw && !(rawscore-bestcost>gain)) {best=raw;bestcost=rawscore;}
    lss_lex_result r={0};
    lss_lex_status st=lss_lex_resolve(l->engine,c[best].word,&r);
    if(st!=LSS_LEX_OK) {lss_lex_result_clear(&r);return VMAR_LV_DOMAIN;}
    vmar_lv_lex_result result={0};
    result.raw_index=raw;result.selected_index=best;
    result.raw_cost=c[raw].visual_cost;result.selected_cost=bestcost;
    result.corrected=strcmp(c[raw].word,c[best].word)!=0;
    result.lexical_verified=eligible(&r);
    int ok=copy_text(result.raw,sizeof(result.raw),c[raw].word) &&
           copy_text(result.resolved,sizeof(result.resolved),c[best].word) &&
           copy_text(result.lexical_id,sizeof(result.lexical_id),result.lexical_verified?r.id:NULL) &&
           copy_text(result.method,sizeof(result.method),r.method);
    lss_lex_result_clear(&r);
    if(!ok) return VMAR_LV_CAPACITY;
    *out=result;return VMAR_LV_OK;
}
