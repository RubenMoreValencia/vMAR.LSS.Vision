#include "vmar_lss_vision/evaluation.h"
#include <stdio.h>
#include <string.h>
#include <math.h>
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL %d\n",__LINE__);return 1;}}while(0)
int main(int argc,char **argv) {
    const char *ref[]={"agua clara","niño","a b","", "sol"};
    const char *hyp[]={"agua rara","nino","a  b","hola",""};
    vmar_lv_edit_counts total={0},c;
    for(size_t i=0;i<5;i++) {
        CHECK(vmar_lv_evaluate_text(ref[i],hyp[i],&c)==VMAR_LV_OK);
        if(argc>1 && !strcmp(argv[1],"--csv"))
            printf("%zu,%zu,%zu,%zu\n",c.char_edits,c.reference_chars,c.word_edits,c.reference_words);
        CHECK(vmar_lv_add_counts(&total,&c)==VMAR_LV_OK);
        double cer,wer;
        CHECK(vmar_lv_edit_rates(&c,&cer,&wer)==VMAR_LV_OK);
        if(i==3) CHECK(isnan(cer) && isnan(wer));
    }
    CHECK(vmar_lv_evaluate_text("x","\xff",&c)==VMAR_LV_DOMAIN);
    CHECK(vmar_lv_evaluate_text("x","\xc0\x80",&c)==VMAR_LV_DOMAIN);
    CHECK(vmar_lv_evaluate_text("ñ","n",&c)==VMAR_LV_OK && c.char_edits==1 && c.reference_chars==1);
    double cer,wer;
    CHECK(vmar_lv_edit_rates(&total,&cer,&wer)==VMAR_LV_OK && isfinite(cer) && isfinite(wer));
    if(argc<2) puts("PASS evaluation_contract");
    return 0;
}
