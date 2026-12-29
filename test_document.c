#include "vmar_lss_vision/document.h"
#include <stdio.h>
#include <string.h>
#define CHECK(x) do {if(!(x)){fprintf(stderr,"FAIL %d\n",__LINE__);return 1;}} while(0)
int main(int argc,char **argv) {
    if(argc<2) return 2;
    vmar_lv_document_engine *e=NULL;
    vmar_lss_document *d=NULL;
    CHECK(vmar_lv_document_open(argv[1],&e)==VMAR_LV_OK);
    CHECK(vmar_lv_document_analyze(e,"doc1","El agua produce energia.",&d)==VMAR_LV_OK);
    CHECK(vmar_lss_token_count(d)==4);
    const size_t starts[]={0,3,8,16}, ends[]={2,7,15,23};
    for(size_t i=0;i<4;i++) {
        vmar_lss_token t;
        CHECK(vmar_lss_token_get(d,i,&t)==VMAR_LSS_OK);
        CHECK(t.span.start==starts[i] && t.span.end==ends[i]);
    }
    size_t nd=vmar_lss_dependency_count(d);
    CHECK(nd>0);
    for(size_t i=0;i<nd;i++) {
        vmar_lss_dependency dep;
        CHECK(vmar_lss_dependency_get(d,i,&dep)==VMAR_LSS_OK);
        CHECK(vmar_lss_span_validate(d,dep.evidence)==VMAR_LSS_OK);
        CHECK(!strcmp(dep.producer,"vMAR.LSS.PLN:candidate"));
    }
    CHECK(vmar_lss_relation_count(d)==0);
    if(argc>2 && !strcmp(argv[2],"--csv"))
        printf("%zu,%zu,%zu\n",vmar_lss_token_count(d),nd,vmar_lss_relation_count(d));
    vmar_lss_document_free(d);d=NULL;
    CHECK(vmar_lv_document_analyze(e,"bad","\xff",&d)!=VMAR_LV_OK && !d);
    vmar_lv_document_close(e);
    if(argc<3) puts("PASS document_contract");
    return 0;
}
