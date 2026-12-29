#include "vmar_lss_vision/document.h"
#include <vmar_lss_pln/pln.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

struct vmar_lv_document_engine {
    lss_es_bundle *es;
    lss_lex_engine *lex;
    lss_pln_engine *pln;
};
void vmar_lv_document_close(vmar_lv_document_engine *e) {
    if(e) {lss_pln_free(e->pln);lss_lex_free(e->lex);lss_es_free(e->es);free(e);}
}
vmar_lv_status vmar_lv_document_open(const char *path,vmar_lv_document_engine **out) {
    if(!out) return VMAR_LV_ARGUMENT;
    *out=NULL;
    if(!path || !*path) return VMAR_LV_ARGUMENT;
    vmar_lv_document_engine *e=calloc(1,sizeof(*e));
    if(!e) return VMAR_LV_MEMORY;
    lss_es_error err;
    lss_es_status es=lss_es_load(path,&e->es,&err);
    if(es!=LSS_ES_OK) {vmar_lv_document_close(e);return es==LSS_ES_MEMORY?VMAR_LV_MEMORY:VMAR_LV_DOMAIN;}
    lss_lex_status ls=lss_lex_create(e->es,LSS_LEX_PRESERVE_ES,&e->lex);
    if(ls!=LSS_LEX_OK) {vmar_lv_document_close(e);return ls==LSS_LEX_MEMORY?VMAR_LV_MEMORY:VMAR_LV_DOMAIN;}
    lss_pln_status ps=lss_pln_create(e->lex,e->es,&e->pln);
    if(ps!=LSS_PLN_OK) {vmar_lv_document_close(e);return ps==LSS_PLN_MEMORY?VMAR_LV_MEMORY:VMAR_LV_DOMAIN;}
    *out=e;return VMAR_LV_OK;
}
static const char *str(const char *s) {return s?s:"";}
static vmar_lv_status map_lss(vmar_lss_status s) {
    if(s==VMAR_LSS_OK) return VMAR_LV_OK;
    if(s==VMAR_LSS_MEMORY) return VMAR_LV_MEMORY;
    if(s==VMAR_LSS_ARGUMENT) return VMAR_LV_ARGUMENT;
    return VMAR_LV_DOMAIN;
}
vmar_lv_status vmar_lv_document_analyze(const vmar_lv_document_engine *e,
    const char *id,const char *text,vmar_lss_document **out) {
    if(!out) return VMAR_LV_ARGUMENT;
    *out=NULL;
    if(!e || !id || !*id || !text) return VMAR_LV_ARGUMENT;
    vmar_lss_document *doc=NULL;
    vmar_lv_status status=map_lss(vmar_lss_document_create(id,"es",text,&doc));
    if(status!=VMAR_LV_OK) return status;
    lss_pln_analysis *a=NULL;
    lss_pln_status ps=lss_pln_analyze(e->pln,text,"",&a);
    if(ps!=LSS_PLN_OK) {
        status=ps==LSS_PLN_MEMORY?VMAR_LV_MEMORY:VMAR_LV_DOMAIN;
        goto done;
    }
    size_t n=a->lexical->count;
    if(n>4096) {status=VMAR_LV_CAPACITY;goto done;}
    for(size_t i=0;i<n;i++) {
        const lss_lex_result *v=&a->lexical->items[i];
        char tid[32];snprintf(tid,sizeof(tid),"t%zu",i+1);
        vmar_lss_token t={tid,v->lemma?v->lemma:str(v->normalized),
            str(v->category),"",v->method&&*v->method?v->method:"unknown",
            "vMAR.LSS.PLN",(vmar_lss_span){v->start,v->end}};
        status=map_lss(vmar_lss_token_add(doc,&t));
        if(status!=VMAR_LV_OK) goto done;
    }
    for(size_t i=0;i<a->edge_count;i++) {
        const lss_pln_edge *v=&a->edges[i];
        if(v->head>=n || v->dependent>=n) {status=VMAR_LV_DOMAIN;goto done;}
        char did[32],head[32],dep[32];
        snprintf(did,sizeof(did),"d%zu",i+1);
        snprintf(head,sizeof(head),"t%zu",v->head+1);
        snprintf(dep,sizeof(dep),"t%zu",v->dependent+1);
        vmar_lss_dependency d={did,head,dep,str(v->type),"vMAR.LSS.PLN:candidate",
            (vmar_lss_span){v->start,v->end}};
        status=map_lss(vmar_lss_dependency_add(doc,&d));
        if(status!=VMAR_LV_OK) goto done;
    }
done:
    lss_pln_analysis_free(a);
    if(status!=VMAR_LV_OK) {vmar_lss_document_free(doc);return status;}
    *out=doc;return VMAR_LV_OK;
}

#include "semantic.inc"
