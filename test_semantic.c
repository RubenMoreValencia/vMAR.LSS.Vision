#include "vmar_lss_vision/semantic.h"
#include <stdio.h>
#include <string.h>
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL %d\n",__LINE__);return 1;}}while(0)
int main(int argc,char **argv) {
    if(argc<2) return 2;
    vmar_lv_document_engine *e=NULL;
    vmar_lss_document *d=NULL;
    CHECK(vmar_lv_document_open(argv[1],&e)==VMAR_LV_OK);
    CHECK(vmar_lv_document_semantic(e,"s1","El sistema mejoraba el agua.",&d)==VMAR_LV_OK);
    CHECK(vmar_lss_relation_count(d)==1);
    vmar_lss_relation r;
    CHECK(vmar_lss_relation_get(d,0,&r)==VMAR_LSS_OK);
    CHECK(!strcmp(r.type,"mejora") && !strcmp(r.polarity,"no_marcada"));
    CHECK(r.evidence.start==3 && r.evidence.end==27);
    if(argc>2 && !strcmp(argv[2],"--csv"))
        printf("%zu,%s,%s,%s,%zu,%zu\n",vmar_lss_relation_count(d),
               r.type,r.polarity,r.modality,r.evidence.start,r.evidence.end);
    vmar_lss_document_free(d);d=NULL;
    CHECK(vmar_lv_document_semantic(e,"s2","El sistema no mejoraba el agua.",&d)==VMAR_LV_OK);
    CHECK(vmar_lss_relation_count(d)==1);
    CHECK(vmar_lss_relation_get(d,0,&r)==VMAR_LSS_OK && !strcmp(r.polarity,"negativa"));
    vmar_lss_document_free(d);d=NULL;
    CHECK(vmar_lv_document_semantic(e,"s3","¿El sistema mejoraba el agua?",&d)==VMAR_LV_OK);
    CHECK(vmar_lss_relation_count(d)==0);
    vmar_lss_document_free(d);vmar_lv_document_close(e);
    if(argc<3) puts("PASS semantic_contract");
    return 0;
}
