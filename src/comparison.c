#include "vmar_lss_vision/comparison.h"
#include <vmar_prototypes/prototypes.h>
#include <stdint.h>
#include <stdlib.h>
#include <math.h>

static int valid_part(const vmar_lv_partition *p) {
    return p && p->features && p->labels && p->origins && p->rows &&
           p->rows<=SIZE_MAX/(64*sizeof(double));
}
static vmar_lv_status fit_centers(const double *x,const uint32_t *y,size_t n,
    const uint32_t *ids,size_t k,size_t dim,const char *schema,vmar_proto_model **out) {
    vmar_proto_config c={sizeof(c),dim,k,ids,schema,1};
    vmar_proto_dataset_view d={sizeof(d),x,y,n,dim,dim,schema};
    vmar_proto_status st=vmar_proto_fit_new(&c,&d,out);
    return st==VMAR_PROTO_OK?VMAR_LV_OK:st==VMAR_PROTO_ERR_ALLOC?VMAR_LV_MEMORY:VMAR_LV_DOMAIN;
}
static vmar_lv_status predict(const vmar_proto_model *m,const double *x,
    size_t dim,size_t k,const char *schema,uint32_t *id) {
    double dist[16],score[16],norm[16],work[48];
    unsigned char tie=0;
    vmar_proto_matrix_view q={sizeof(q),x,1,dim,dim,schema};
    vmar_proto_output_view o={sizeof(o),dist,score,norm,id,&tie,k,1};
    return vmar_proto_predict_batch(m,&q,&o,work,3*k)==VMAR_PROTO_OK ?
        VMAR_LV_OK:VMAR_LV_DOMAIN;
}
vmar_lv_status vmar_lv_compare(vmar_lv_font family,
    const vmar_lv_partition *train,const vmar_lv_partition *test,
    const uint32_t *ids,size_t k,const vmar_lv_projection_config *cfg,
    vmar_lv_comparison *out) {
    if(!out || !valid_part(train) || !valid_part(test) || !ids || !cfg ||
       k<2 || k>16 || (family!=VMAR_LV_FONT_SANS && family!=VMAR_LV_FONT_SERIF &&
                       family!=VMAR_LV_FONT_MONO)) return VMAR_LV_ARGUMENT;
    for(size_t i=0;i<train->rows;i++) for(size_t j=0;j<test->rows;j++)
        if(train->origins[i]==test->origins[j]) return VMAR_LV_DOMAIN;
    for(size_t i=0;i<test->rows;i++) {
        size_t j=0;
        while(j<k && ids[j]!=test->labels[i]) j++;
        if(j==k) return VMAR_LV_DOMAIN;
    }
    vmar_lv_projection *p=NULL;
    vmar_proto_model *base=NULL,*latent=NULL;
    double *z=NULL,initial=0,final=0;
    vmar_lv_status st=vmar_lv_projection_fit(train->features,train->labels,
        train->rows,ids,k,cfg,&p,&initial,&final);
    if(st) goto done;
    z=calloc(train->rows*16,sizeof(double));
    if(!z) {st=VMAR_LV_MEMORY;goto done;}
    for(size_t i=0;i<train->rows;i++) {
        st=vmar_lv_projection_apply(p,train->features+i*64,64,z+i*16,16);
        if(st) goto done;
    }
    st=fit_centers(train->features,train->labels,train->rows,ids,k,64,
                   "lv_nn16_img16_natural64_v1",&base);
    if(st) goto done;
    st=fit_centers(z,train->labels,train->rows,ids,k,16,
                   "lv_mlp64_16_16_v1",&latent);
    if(st) goto done;
    vmar_lv_comparison result={0}; result.samples=test->rows;
    for(size_t i=0;i<test->rows;i++) {
        double v[16]; uint32_t a=0,b=0;
        st=vmar_lv_projection_apply(p,test->features+i*64,64,v,16);
        if(st) goto done;
        st=predict(base,test->features+i*64,64,k,"lv_nn16_img16_natural64_v1",&a);
        if(st) goto done;
        st=predict(latent,v,16,k,"lv_mlp64_16_16_v1",&b);
        if(st) goto done;
        int ac=a==test->labels[i],bc=b==test->labels[i];
        result.baseline_correct+=(size_t)ac;
        result.projected_correct+=(size_t)bc;
        if(ac && bc) result.both_correct++;
        else if(ac) result.baseline_only++;
        else if(bc) result.projected_only++;
        else result.neither_correct++;
    }
    *out=result;
done:
    free(z);vmar_proto_model_destroy(base);vmar_proto_model_destroy(latent);
    vmar_lv_projection_free(p);
    return st;
}
