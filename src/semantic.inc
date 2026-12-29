#include "vmar_lss_vision/semantic.h"
#include <vmar_lss_pln/qualification_h23.h>

static lss_syn_pos semantic_pos(const char *s) {
    if(!s) return LSS_SYN_OTHER;
    if(!strcmp(s,"sustantivo")) return LSS_SYN_NOUN;
    if(!strcmp(s,"pronombre")) return LSS_SYN_PRON;
    if(!strcmp(s,"verbo")) return LSS_SYN_VERB;
    if(!strcmp(s,"articulo") || !strcmp(s,"determinante")) return LSS_SYN_DET;
    if(!strcmp(s,"adjetivo")) return LSS_SYN_ADJ;
    return LSS_SYN_OTHER;
}
static const char *semantic_modal(lss_h15_modality m) {
    switch(m) {
    case LSS_H15_MODAL_NONE:return "no_marcada";
    case LSS_H15_POSSIBLE:return "posible";
    case LSS_H15_OBLIGATION_OR_INFERENCE:return "obligacion_o_inferencia";
    case LSS_H15_APPEARANCE:return "apariencia";
    default:return "desconocida";
    }
}
vmar_lv_status vmar_lv_document_semantic(const vmar_lv_document_engine *e,
    const char *id,const char *text,vmar_lss_document **out) {
    if(!out) return VMAR_LV_ARGUMENT;
    *out=NULL;
    vmar_lss_document *doc=NULL;
    vmar_lv_status st=vmar_lv_document_analyze(e,id,text,&doc);
    if(st!=VMAR_LV_OK) return st;
    lss_pln_analysis *a=NULL;
    lss_syn_token *tokens=NULL;
    size_t *clauses=NULL;
    lss_syn_edge *edges=NULL;
    if(lss_pln_analyze(e->pln,text,"",&a)!=LSS_PLN_OK) {st=VMAR_LV_DOMAIN;goto done;}
    size_t n=a->lexical->count,ne=0,clause=0;
    if(!n) goto success;
    if(n>4096) {st=VMAR_LV_CAPACITY;goto done;}
    tokens=calloc(n,sizeof(*tokens));
    clauses=calloc(n,sizeof(*clauses));
    if(!tokens || !clauses) {st=VMAR_LV_MEMORY;goto done;}
    for(size_t i=0;i<n;i++) {
        const lss_lex_result *v=&a->lexical->items[i];
        if(i) {
            size_t prev=a->lexical->items[i-1].end;
            for(size_t j=prev;j<v->start;j++)
                if(strchr(".!?;\n",text[j])) {clause++;break;}
        }
        clauses[i]=clause;
        tokens[i]=(lss_syn_token){v->start,v->end,semantic_pos(v->category),
                                  LSS_SYN_UNKNOWN,clause};
    }
    if(lss_pln_syntax_candidates(a,clauses,NULL,n,4,NULL,0,&ne)!=LSS_SYN_OK) {
        st=VMAR_LV_DOMAIN;goto done;
    }
    if(ne) {
        edges=calloc(ne,sizeof(*edges));
        if(!edges) {st=VMAR_LV_MEMORY;goto done;}
        size_t actual=0;
        if(lss_pln_syntax_candidates(a,clauses,NULL,n,4,edges,ne,&actual)!=LSS_SYN_OK ||
           actual!=ne) {st=VMAR_LV_DOMAIN;goto done;}
    }
    size_t nr=0;
    for(size_t i=0;i<ne;i++) {
        const lss_syn_edge *sub=&edges[i];
        if(sub->relation!=LSS_SYN_NSUBJ) continue;
        size_t p=sub->head;
        const char *lemma=a->lexical->items[p].lemma;
        if(!lemma) continue;
        for(size_t j=0;j<ne;j++) {
            const lss_syn_edge *obj=&edges[j];
            if(obj->relation!=LSS_SYN_OBJ || obj->head!=p) continue;
            lss_h23_relation rel;
            if(lss_h23_relation_candidate(text,id,tokens,n,sub,obj,lemma,&rel)!=LSS_H23_REL_OK)
                continue;
            lss_h15_result scope;
            /* Conservatively abstain for questions and quoted text. */
            unsigned ctx=0;
            if(strchr(text,'?')) ctx|=LSS_H15_QUESTION;
            if(strchr(text,'"')) ctx|=LSS_H15_QUOTED;
            if(lss_pln_h15_analyze(a,text,id,clauses,n,p,ctx,&scope)!=LSS_H15_OK) continue;
            lss_h23_qualification q;
            if(lss_h23_qualify(text,id,tokens,n,&rel,&scope,&q)!=LSS_H23_QUAL_OK ||
               q.decision==LSS_H15_ABSTAIN) continue;
            char rid[32],s[32],op[32],o[32];
            snprintf(rid,sizeof(rid),"r%zu",++nr);
            snprintf(s,sizeof(s),"t%zu",rel.subject+1);
            snprintf(op,sizeof(op),"t%zu",rel.predicate+1);
            snprintf(o,sizeof(o),"t%zu",rel.object+1);
            const char *pol=q.polarity==LSS_H15_NEGATIVE?"negativa":"no_marcada";
            vmar_lss_relation r={rid,s,op,o,rel.type,pol,semantic_modal(q.modality),
                "vMAR.LSS.PLN:H23:candidate",(vmar_lss_span){q.evidence_start,q.evidence_end}};
            vmar_lss_status rs=vmar_lss_relation_add(doc,&r);
            if(rs!=VMAR_LSS_OK) {st=rs==VMAR_LSS_MEMORY?VMAR_LV_MEMORY:VMAR_LV_DOMAIN;goto done;}
        }
    }
success:
    *out=doc;doc=NULL;st=VMAR_LV_OK;
done:
    free(edges);free(clauses);free(tokens);
    lss_pln_analysis_free(a);vmar_lss_document_free(doc);
    return st;
}
