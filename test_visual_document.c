#include "vmar_lss_vision/visual_document.h"
#include <stdio.h>
#include <string.h>
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL %d\n",__LINE__);return 1;}}while(0)
int main(int argc,char **argv) {
    if(argc<2) return 2;
    vmar_lv_lexicon *lex=NULL;
    vmar_lv_document_engine *engine=NULL;
    CHECK(vmar_lv_lex_open(argv[1],&lex)==VMAR_LV_OK);
    CHECK(vmar_lv_document_open(argv[1],&engine)==VMAR_LV_OK);
    const char *strings[]={"El","sistema","mejoraba","el","agux"};
    vmar_lv_visual_result glyphs[5][16]={0};
    vmar_lv_word_lattice words[5];
    for(size_t i=0;i<5;i++) {
        size_t n=strlen(strings[i]);
        for(size_t j=0;j<n;j++) {
            glyphs[i][j].count=1;
            glyphs[i][j].top[0]=(vmar_lv_visual_candidate){(unsigned char)strings[i][j],0};
        }
        words[i]=(vmar_lv_word_lattice){glyphs[i],n};
    }
    glyphs[4][3].count=2;
    glyphs[4][3].top[1]=(vmar_lv_visual_candidate){'a',.4};
    vmar_lv_beam_config cfg={2,1,1,.1};
    vmar_lv_visual_document *r=NULL;
    CHECK(vmar_lv_decode_document(lex,engine,"vd1",words,5,&cfg,&r)==VMAR_LV_OK);
    CHECK(!strcmp(vmar_lss_document_text(r->document),"El sistema mejoraba el agua"));
    CHECK(r->word_count==5 && r->words[4].decoding.lexical.corrected);
    CHECK(!strcmp(r->words[4].decoding.lexical.raw,"agux"));
    CHECK(r->words[4].start==23 && r->words[4].end==27);
    CHECK(vmar_lss_relation_count(r->document)==1);
    vmar_lss_relation rel;
    CHECK(vmar_lss_relation_get(r->document,0,&rel)==VMAR_LSS_OK);
    CHECK(!strcmp(rel.type,"mejora") && rel.evidence.start==3 && rel.evidence.end==27);
    if(argc>2 && !strcmp(argv[2],"--csv"))
        printf("%s,%s,%zu,%zu,%zu,%zu\n",r->words[4].decoding.lexical.raw,
            r->words[4].decoding.lexical.resolved,r->words[4].start,r->words[4].end,
            vmar_lss_relation_count(r->document),rel.evidence.end);
    vmar_lv_visual_document_free(r);r=NULL;
    words[0].count=0;
    CHECK(vmar_lv_decode_document(lex,engine,"bad",words,5,&cfg,&r)!=VMAR_LV_OK && !r);
    vmar_lv_document_close(engine);vmar_lv_lex_close(lex);
    if(argc<3) puts("PASS visual_document_contract");
    return 0;
}
