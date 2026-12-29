#include "vmar_lss_vision/bootstrap.h"
#include <stdio.h>
#include <string.h>
#include <math.h>
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL %d\n",__LINE__);return 1;}}while(0)
int main(int argc,char **argv) {
    vmar_lv_document_pair docs[]={
        {{1,14,1,3},{0,14,0,3}},
        {{4,7,2,2},{3,7,1,2}},
        {{0,4,0,1},{1,4,1,1}}
    };
    vmar_lv_bootstrap_result r;
    CHECK(vmar_lv_bootstrap(docs,3,1000,12345,&r)==VMAR_LV_OK);
    CHECK(fabs(r.cer.delta-.04)<1e-12 && r.cer.valid_replicates==1000 &&
          r.wer.valid_replicates==1000 && r.cer.low<=r.cer.high);
    if(argc>1 && !strcmp(argv[1],"--csv"))
        printf("%.17g,%.17g,%.17g,%zu,%.17g,%.17g,%.17g,%zu\n",
            r.cer.delta,r.cer.low,r.cer.high,r.cer.valid_replicates,
            r.wer.delta,r.wer.low,r.wer.high,r.wer.valid_replicates);
    docs[0].lexico.reference_chars++;
    CHECK(vmar_lv_bootstrap(docs,3,1000,12345,&r)==VMAR_LV_ARGUMENT);
    vmar_lv_document_pair empty={0};
    CHECK(vmar_lv_bootstrap(&empty,1,10,1,&r)==VMAR_LV_OK &&
          isnan(r.cer.delta) && isnan(r.cer.low) && r.cer.valid_replicates==0);
    if(argc<2) puts("PASS bootstrap_contract");
    return 0;
}
