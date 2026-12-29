#include "vmar_lss_vision/projection.h"
#include <vmar_mlp/mlp.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
struct vmar_lv_projection { vmar_mlp_model *native; };
void vmar_lv_projection_free(vmar_lv_projection *p) {
    if(p) {vmar_mlp_free(p->native);free(p);}
}
vmar_lv_status vmar_lv_projection_fit(const double *x,const uint32_t *labels,
    size_t n,const uint32_t *ids,size_t k,const vmar_lv_projection_config *cfg,
    vmar_lv_projection **out,double *initial,double *final) {
    if(!out) return VMAR_LV_ARGUMENT;
    *out=NULL;
    if(!x || !labels || !ids || !cfg || !initial || !final || !n || k<2 || k>16 ||
       n>SIZE_MAX/(64*sizeof(double)) || !cfg->steps || cfg->steps>1000 ||
       !isfinite(cfg->step) || cfg->step<=0 || !isfinite(cfg->eta) || cfg->eta<=0)
        return VMAR_LV_ARGUMENT;
    for(size_t i=0;i<k;i++) {
        if(!ids[i] || ids[i]>0x10ffffu || (ids[i]>=0xd800u && ids[i]<=0xdfffu))
            return VMAR_LV_ARGUMENT;
        for(size_t j=0;j<i;j++) if(ids[i]==ids[j]) return VMAR_LV_ARGUMENT;
    }
    double *target=calloc(n*16,sizeof(double));
    vmar_lv_projection *p=calloc(1,sizeof(*p));
    if(!target || !p) {free(target);free(p);return VMAR_LV_MEMORY;}
    vmar_lv_status st=VMAR_LV_DOMAIN;
    for(size_t i=0;i<n;i++) {
        size_t j=0;
        while(j<k && ids[j]!=labels[i]) j++;
        if(j==k) goto done;
        target[i*16+j]=1;
    }
    const size_t widths[]={64,16,16};
    const vmar_activation acts[]={VMAR_ACT_TANH,VMAR_ACT_IDENTITY};
    p->native=vmar_mlp_create(widths,3,acts,cfg->seed);
    if(!p->native) {st=VMAR_LV_MEMORY;goto done;}
    size_t count=vmar_mlp_parameter_count(p->native);
    double *grad=calloc(count,sizeof(double));
    if(!grad) {st=VMAR_LV_MEMORY;goto done;}
    double a=0,b=0;
    if(vmar_mlp_loss_gradient(p->native,x,target,n,&a,grad)!=VMAR_OK) {
        free(grad);goto done;
    }
    for(size_t i=0;i<cfg->steps;i++) {
        if(vmar_mlp_step(p->native,x,target,n,VMAR_EULER,
                         (double)i*cfg->step,cfg->step,cfg->eta)!=VMAR_OK) {
            free(grad);goto done;
        }
    }
    if(vmar_mlp_loss_gradient(p->native,x,target,n,&b,grad)!=VMAR_OK ||
       !isfinite(a) || !isfinite(b)) {free(grad);goto done;}
    free(grad);free(target);
    *initial=a;*final=b;*out=p;
    return VMAR_LV_OK;
done:
    free(target);vmar_lv_projection_free(p);return st;
}
vmar_lv_status vmar_lv_projection_apply(const vmar_lv_projection *p,
    const double *x,size_t dim,double *out,size_t cap) {
    if(!p || !x || !out || dim!=64) return VMAR_LV_ARGUMENT;
    if(cap<16) return VMAR_LV_CAPACITY;
    double tmp[16];
    if(vmar_mlp_predict(p->native,x,tmp)!=VMAR_OK) return VMAR_LV_DOMAIN;
    for(size_t i=0;i<16;i++) if(!isfinite(tmp[i])) return VMAR_LV_DOMAIN;
    for(size_t i=0;i<16;i++) out[i]=tmp[i];
    return VMAR_LV_OK;
}
