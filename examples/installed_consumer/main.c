#include <vmar_lss_vision/semantic.h>
#include <vmar_lss_vision/vision.h>
#include <stdio.h>
#include <string.h>

int main(int argc,char **argv) {
    if(argc!=2) return 2;
    if(vmar_lv_abi_version()!=VMAR_LV_ABI_VERSION) return 1;
    vmar_lv_document_engine *engine=NULL;
    vmar_lss_document *doc=NULL;
    if(vmar_lv_document_open(argv[1],&engine)!=VMAR_LV_OK) return 1;
    vmar_lv_status st=vmar_lv_document_semantic(engine,"external",
                            "El sistema mejoraba el agua.",&doc);
    int ok=st==VMAR_LV_OK && doc && vmar_lss_token_count(doc)==5 &&
           vmar_lss_relation_count(doc)==1 &&
           !strcmp(vmar_lss_document_text(doc),"El sistema mejoraba el agua.");
    vmar_lss_document_free(doc);
    vmar_lv_document_close(engine);
    if(!ok) return 1;
    puts("PASS installed_consumer");
    return 0;
}
