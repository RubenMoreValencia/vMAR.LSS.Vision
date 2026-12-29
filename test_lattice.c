#include "vmar_lss_vision/lattice.h"
#include <stdio.h>
#include <string.h>
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL %d\n",__LINE__);return 1;}}while(0)
int main(int argc,char **argv) {
    if(argc<2) return 2;
    vmar_lv_lexicon *lex=NULL;
    CHECK(vmar_lv_lex_open(argv[1],&lex)==VMAR_LV_OK);
    vmar_lv_visual_result nodes[4]={0};
    uint32_t chars[]={'a','g','u','x'};
    for(size_t i=0;i<4;i++) {
        nodes[i].count=1;
        nodes[i].top[0]=(vmar_lv_visual_candidate){chars[i],.1};
    }
    nodes[3].count=2;
    nodes[3].top[1]=(vmar_lv_visual_candidate){'a',.5};
    vmar_lv_beam_config cfg={2,1,1,.1};
    vmar_lv_beam_result r;
    CHECK(vmar_lv_decode(lex,nodes,4,&cfg,&r)==VMAR_LV_OK);
    CHECK(!strcmp(r.lexical.raw,"agux") && !strcmp(r.lexical.resolved,"agua"));
    CHECK(r.generated==2 && r.lexical.corrected && !r.pruned);
    if(argc>2 && !strcmp(argv[2],"--csv"))
      printf("%s,%s,%.17g,%zu,%d\n",r.lexical.raw,r.lexical.resolved,
          r.lexical.selected_cost,r.generated,r.pruned);
    cfg.beam_width=1;
    CHECK(vmar_lv_decode(lex,nodes,4,&cfg,&r)==VMAR_LV_OK &&
          !strcmp(r.lexical.resolved,"agux") && r.pruned);
    nodes[3].top[1].distance=0;
    CHECK(vmar_lv_decode(lex,nodes,4,&cfg,&r)==VMAR_LV_ARGUMENT);
    vmar_lv_lex_close(lex);
    if(argc<3) puts("PASS lattice_contract");
    return 0;
}
