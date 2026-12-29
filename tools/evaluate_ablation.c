#include "vmar_lss_vision/evaluation.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
/* TSV, no quoting. Fields: documento estrato aceptado referencia visual lexico. */
#define LINE_CAP 262144
static int fields(char *line,char **f,size_t n) {
    size_t k=0;f[k++]=line;
    for(char *p=line;*p;p++) if(*p=='\t') {
        *p=0;if(k==n) return 0;f[k++]=p+1;
    }
    return k==n;
}
int main(int argc,char **argv) {
    if(argc!=2) {fprintf(stderr,"Uso: evaluate_ablation archivo.tsv\n");return 2;}
    FILE *f=fopen(argv[1],"rb");
    if(!f) {perror("archivo");return 2;}
    char *line=malloc(LINE_CAP);
    if(!line) {fclose(f);return 2;}
    size_t row=0;int rc=0;
    const char *header="documento\testrato\taceptado\treferencia\tvisual\tlexico";
    while(fgets(line,LINE_CAP,f)) {
        row++;
        size_t len=strlen(line);
        if(!len || (line[len-1]!='\n' && !feof(f))) {rc=1;break;}
        while(len && (line[len-1]=='\n' || line[len-1]=='\r')) line[--len]=0;
        if(row==1) {
            if(strcmp(line,header)) {rc=1;break;}
            puts("documento\testrato\taceptado\tvc\tcr\tvw\twr\tlc\tlw");
            continue;
        }
        char *v[6];
        if(!fields(line,v,6) || !*v[0] || !*v[1] ||
           (strcmp(v[2],"0") && strcmp(v[2],"1")) ||
           (!strcmp(v[2],"0") && (*v[4] || *v[5]))) {rc=1;break;}
        vmar_lv_edit_counts visual,lex;
        if(vmar_lv_evaluate_text(v[3],v[4],&visual)!=VMAR_LV_OK ||
           vmar_lv_evaluate_text(v[3],v[5],&lex)!=VMAR_LV_OK) {rc=1;break;}
        printf("%s\t%s\t%s\t%zu\t%zu\t%zu\t%zu\t%zu\t%zu\n",
            v[0],v[1],v[2],visual.char_edits,visual.reference_chars,
            visual.word_edits,visual.reference_words,lex.char_edits,lex.word_edits);
    }
    if(ferror(f) || row<2) rc=1;
    if(rc) fprintf(stderr,"Entrada invalida o limite excedido, fila %zu\n",row);
    free(line);fclose(f);return rc;
}
