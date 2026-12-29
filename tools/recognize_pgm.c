#include "vmar_lss_vision/auto_line.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdint.h>
#include <errno.h>

typedef struct {uint8_t *data;size_t w,h;} image;
static int token(FILE *f,char *s,size_t cap) {
    int c;
    do {
        c=fgetc(f);
        if(c=='#') {while(c!=EOF && c!='\n') c=fgetc(f);}
    } while(c!=EOF && isspace((unsigned char)c));
    if(c==EOF) return 0;
    size_t n=0;
    while(c!=EOF && !isspace((unsigned char)c)) {
        if(n+1>=cap) return 0;
        s[n++]=(char)c;c=fgetc(f);
    }
    if(c=='\r') {int d=fgetc(f);if(d!='\n' && d!=EOF) ungetc(d,f);}
    s[n]=0;return n>0;
}
static int number(const char *s,size_t *out) {
    if(!s || !*s || *s=='-') return 0;
    errno=0;char *end=NULL;unsigned long long v=strtoull(s,&end,10);
    if(errno || *end || v>SIZE_MAX) return 0;
    *out=(size_t)v;return 1;
}
static int pgm(const char *path,image *out) {
    *out=(image){0};
    FILE *f=fopen(path,"rb");if(!f) return 0;
    char s[64];size_t w,h,max;int ok=0;uint8_t *p=NULL;
    if(!token(f,s,sizeof(s))) goto done;
    int binary=!strcmp(s,"P5");
    if(!binary && strcmp(s,"P2")) goto done;
    if(!token(f,s,sizeof(s)) || !number(s,&w) ||
       !token(f,s,sizeof(s)) || !number(s,&h) ||
       !token(f,s,sizeof(s)) || !number(s,&max) ||
       !w || !h || w>16000000u/h || !max || max>255) goto done;
    size_t n=w*h;
    p=malloc(n);if(!p) goto done;
    for(size_t i=0;i<n;i++) {
        size_t v;
        if(binary) {int c=fgetc(f);if(c==EOF) goto done;v=(size_t)c;}
        else if(!token(f,s,sizeof(s)) || !number(s,&v)) goto done;
        if(v>max) goto done;
        p[i]=(uint8_t)((v*255+max/2)/max);
    }
    *out=(image){p,w,h};p=NULL;ok=1;
done:
    free(p);fclose(f);return ok;
}
static int scalar(size_t c) {
    return c>=33 && c<=0x10ffff && !(c>=0x7f && c<=0x9f) &&
           !(c>=0xd800 && c<=0xdfff);
}
static void emit(uint32_t c) {
    if(c<128) putchar((int)c);
    else if(c<2048) {putchar(0xc0|(c>>6));putchar(0x80|(c&63));}
    else if(c<65536) {putchar(0xe0|(c>>12));putchar(0x80|((c>>6)&63));putchar(0x80|(c&63));}
    else {putchar(0xf0|(c>>18));putchar(0x80|((c>>12)&63));
          putchar(0x80|((c>>6)&63));putchar(0x80|(c&63));}
}
int main(int argc,char **argv) {
    if(argc!=5) {fprintf(stderr,"uso: recognize_pgm entrenamiento.tsv linea.pgm recursos gap\n");return 2;}
    size_t gap;
    if(!number(argv[4],&gap) || !gap) return 2;
    FILE *f=fopen(argv[1],"rb");if(!f) return 2;
    double *features=calloc(4096*64,sizeof(double));
    uint32_t *labels=calloc(4096,sizeof(*labels)),ids[256];
    size_t n=0,k=0;int rc=2;
    if(!features || !labels) goto training_done;
    char line[8192];
    while(fgets(line,sizeof(line),f)) {
        size_t len=strlen(line);
        if(!len || (line[len-1]!='\n' && !feof(f))) goto training_done;
        while(len && (line[len-1]=='\n' || line[len-1]=='\r')) line[--len]=0;
        char *tab=strchr(line,'\t');size_t code;
        if(!tab || strchr(tab+1,'\t') || n>=4096) goto training_done;
        *tab++=0;
        if(!number(line,&code) || !scalar(code)) goto training_done;
        image im;if(!pgm(tab,&im)) goto training_done;
        vmar_lv_gray_view view={sizeof(view),im.data,im.w*im.h,im.w,im.h,im.w};
        vmar_lv_status st=vmar_lv_feature16(&view,features+n*64,64);
        free(im.data);if(st!=VMAR_LV_OK) goto training_done;
        labels[n++]=(uint32_t)code;
        size_t j=0;while(j<k && ids[j]!=code) j++;
        if(j==k) {if(k==256) goto training_done;ids[k++]=(uint32_t)code;}
    }
    if(ferror(f) || !n || k<2) goto training_done;
    {
        vmar_lv_visual_model *model=NULL;vmar_lv_lexicon *lex=NULL;
        vmar_lv_document_engine *engine=NULL;vmar_lv_pixel_document *doc=NULL;
        image im={0};
        if(vmar_lv_visual_fit(features,labels,n,ids,k,&model)!=VMAR_LV_OK ||
           vmar_lv_lex_open(argv[3],&lex)!=VMAR_LV_OK ||
           vmar_lv_document_open(argv[3],&engine)!=VMAR_LV_OK ||
           !pgm(argv[2],&im)) goto infer_done;
        vmar_lv_gray_view view={sizeof(view),im.data,im.w*im.h,im.w,im.h,im.w};
        vmar_lv_line_config layout={{0,0,0},gap};
        vmar_lv_beam_config beam={4,1,1,.1};
        vmar_lv_status st=vmar_lv_recognize_auto_line(&view,&layout,model,lex,engine,
                                                       "line",&beam,&doc);
        if(st!=VMAR_LV_OK) {rc=3;goto infer_done;}
        for(size_t i=0;i<doc->glyph_count;i++) {
            if(i) {
                vmar_lv_glyph_box a=doc->glyphs[i-1].box,b=doc->glyphs[i].box;
                size_t right=a.x+a.width;
                if(b.x>right && b.x-right>=gap) putchar(' ');
            }
            emit(doc->glyphs[i].prediction.top[0].code);
        }
        putchar('\n');puts(vmar_lss_document_text(doc->visual->document));rc=0;
infer_done:
        free(im.data);vmar_lv_pixel_document_free(doc);vmar_lv_document_close(engine);
        vmar_lv_lex_close(lex);vmar_lv_visual_free(model);
    }
training_done:
    free(features);free(labels);fclose(f);
    if(rc) fprintf(stderr,"Error de recurso, formato o reconocimiento (%d)\n",rc);
    return rc;
}
