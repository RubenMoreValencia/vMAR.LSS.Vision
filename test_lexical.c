#include "vmar_lss_vision/lexical.h"
#include <stdio.h>
#include <string.h>
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL %d\n",__LINE__);return 1;}}while(0)
int main(int argc,char **argv) {
    if(argc<2) return 2;
    vmar_lv_lexicon *lex=NULL;
    CHECK(vmar_lv_lex_open(argv[1],&lex)==VMAR_LV_OK);
    vmar_lv_word_candidate c[]={{"zzzzzz",0},{"agua",.4}};
    vmar_lv_lex_result r;
    CHECK(vmar_lv_lex_rank(lex,c,2,1,.1,&r)==VMAR_LV_OK);
    CHECK(r.raw_index==0 && r.selected_index==1 && r.corrected &&
          r.lexical_verified && !strcmp(r.resolved,"agua"));
    if(argc>2 && !strcmp(argv[2],"--csv"))
        printf("%zu,%zu,%.17g,%.17g,%d\n",r.raw_index,r.selected_index,
               r.raw_cost,r.selected_cost,r.corrected);
    CHECK(vmar_lv_lex_rank(lex,c,2,1,.7,&r)==VMAR_LV_OK &&
          r.selected_index==0 && !r.corrected);
    c[0].word="agua";c[1].word="zzzzzz";
    CHECK(vmar_lv_lex_rank(lex,c,2,1,0,&r)==VMAR_LV_OK &&
          r.selected_index==0 && !r.corrected);
    vmar_lv_lex_close(lex);
    if(argc<3) puts("PASS lexical_contract");
    return 0;
}
