#include "vmar_lss_vision/calibrated.h"
#include <vmar_prototypes/calibration.h>
#include <math.h>
#include <stdlib.h>
#include <stdint.h>
#define SCHEMA "lv_nn16_img16_natural64_v1"
struct vmar_lv_bank {
    vmar_lv_font family;
    vmar_proto_model *model;
    vmar_proto_calibration *cal;
};
static int valid_family(vmar_lv_font f) {
    return f==VMAR_LV_FONT_SANS || f==VMAR_LV_FONT_SERIF || f==VMAR_LV_FONT_MONO;
}
static vmar_lv_status map_status(vmar_proto_status s) {
    if(s==VMAR_PROTO_OK) return VMAR_LV_OK;
    if(s==VMAR_PROTO_ERR_ALLOC) return VMAR_LV_MEMORY;
    if(s==VMAR_PROTO_ERR_ARGUMENT) return VMAR_LV_ARGUMENT;
    if(s==VMAR_PROTO_ERR_CAPACITY) return VMAR_LV_CAPACITY;
    return VMAR_LV_DOMAIN;
}
static int valid_partition(const vmar_lv_partition *p) {
    return p && p->features && p->labels && p->origins && p->rows &&
           p->rows<=SIZE_MAX/(64*sizeof(double));
}
static vmar_proto_partition_view partition(const vmar_lv_partition *p) {
    vmar_proto_partition_view v={sizeof(v),
        {sizeof(v.data),p->features,p->labels,p->rows,64,64,SCHEMA},p->origins};
    return v;
}
vmar_lv_status vmar_lv_bank_fit(vmar_lv_font family,
    const vmar_lv_partition *train,const vmar_lv_partition *cal,
    const uint32_t *ids,size_t classes,const vmar_lv_cal_config *cfg,
    vmar_lv_bank **out) {
    if(!out) return VMAR_LV_ARGUMENT;
    *out=NULL;
    if(!valid_family(family) || !valid_partition(train) ||
       !valid_partition(cal) || !ids || classes<2 || classes>SIZE_MAX/(64*sizeof(double)) ||
       !cfg) return VMAR_LV_ARGUMENT;
    for(size_t i=0;i<classes;i++)
        if(!ids[i] || ids[i]>0x10ffffu || (ids[i]>=0xd800u && ids[i]<=0xdfffu))
            return VMAR_LV_ARGUMENT;
    vmar_lv_bank *b=calloc(1,sizeof(*b));
    if(!b) return VMAR_LV_MEMORY;
    vmar_proto_partition_view t=partition(train),c=partition(cal);
    vmar_proto_config pc={sizeof(pc),64,classes,ids,SCHEMA,1.0};
    vmar_proto_calibration_config cc={sizeof(cc),cfg->score_quantile,
        cfg->margin_quantile,cfg->radius_quantile,cfg->min_correct,
        (unsigned char)(cfg->allow_cautious!=0)};
    vmar_proto_status st=vmar_proto_fit_new(&pc,&t.data,&b->model);
    if(st==VMAR_PROTO_OK) st=vmar_proto_calibrate_new(b->model,&t,&c,&cc,&b->cal);
    if(st!=VMAR_PROTO_OK) {vmar_lv_bank_free(b); return map_status(st);}
    b->family=family; *out=b;
    return VMAR_LV_OK;
}
void vmar_lv_bank_free(vmar_lv_bank *b) {
    if(b) {
        vmar_proto_calibration_destroy(b->cal);
        vmar_proto_model_destroy(b->model);
        free(b);
    }
}
vmar_lv_status vmar_lv_bank_summary(const vmar_lv_bank *b,
    vmar_lv_cal_summary *out,double *radii,uint32_t *ids,size_t cap) {
    if(!b || !out || !radii || !ids) return VMAR_LV_ARGUMENT;
    vmar_proto_description m={.struct_size=sizeof(m)};
    vmar_proto_calibration_description c={.struct_size=sizeof(c)};
    if(vmar_proto_model_describe(b->model,&m) ||
       vmar_proto_calibration_describe(b->cal,&c)) return VMAR_LV_DOMAIN;
    if(cap<m.class_count) return VMAR_LV_CAPACITY;
    for(size_t i=0;i<m.class_count;i++) {radii[i]=c.class_radii[i]; ids[i]=m.class_ids[i];}
    *out=(vmar_lv_cal_summary){c.correct_calibration_rows,c.calibration_rows,
                              c.class_count,c.score_floor,c.margin_floor};
    return VMAR_LV_OK;
}
vmar_lv_status vmar_lv_bank_decide(const vmar_lv_bank *b,vmar_lv_font family,
    const double features[64],double lambda,vmar_lv_cal_decision *out) {
    if(!b || family!=b->family || !features || !out ||
       !isfinite(lambda) || lambda<0) return VMAR_LV_ARGUMENT;
    vmar_proto_matrix_view q={sizeof(q),features,1,64,64,SCHEMA};
    vmar_proto_decision d={.struct_size=sizeof(d)};
    vmar_proto_status st=lambda>0 ?
        vmar_proto_decide_geometric(b->model,b->cal,&q,lambda,&d):
        vmar_proto_decide(b->model,b->cal,&q,&d);
    if(st!=VMAR_PROTO_OK) return map_status(st);
    vmar_lv_decision_kind kind;
    switch(d.kind) {
      case VMAR_PROTO_ACCEPT: kind=VMAR_LV_ACCEPT; break;
      case VMAR_PROTO_CAUTIOUS_ACCEPT: kind=VMAR_LV_CAUTIOUS; break;
      case VMAR_PROTO_REJECT: kind=VMAR_LV_REJECT; break;
      default: kind=VMAR_LV_NOT_OPERATIONAL; break;
    }
    *out=(vmar_lv_cal_decision){d.predicted_class_id,kind,(int)d.reason,
           d.best_score,d.margin,d.winning_distance,d.winning_radius};
    return VMAR_LV_OK;
}
