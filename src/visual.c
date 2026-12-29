#include "vmar_lss_vision/visual.h"
#include <vmar_image/multires.h>
#include <vmar_prototypes/prototypes.h>
#include <stdint.h>
#include <stdlib.h>
#include <math.h>

#define LV_SCHEMA "lv_nn16_img16_natural64_v1"
struct vmar_lv_visual_model { vmar_proto_model *native; size_t classes; };

vmar_lv_status vmar_lv_feature16(const vmar_lv_gray_view *v,
    double *out,size_t cap) {
    if(!v || v->struct_size<sizeof(*v) || !v->data || !out ||
       !v->width || !v->height || v->stride<v->width) return VMAR_LV_ARGUMENT;
    if(v->width>UINT32_MAX || v->height>UINT32_MAX ||
       v->height-1>(SIZE_MAX-v->width)/v->stride) return VMAR_LV_DOMAIN;
    if((v->height-1)*v->stride+v->width>v->capacity || cap<64)
        return VMAR_LV_CAPACITY;
    double rgb[16*16*3];
    for(size_t i=0;i<16*16*3;i++) rgb[i]=1;
    double longest=(double)(v->width>v->height?v->width:v->height);
    size_t nw=(size_t)fmax(1,floor(16.0*v->width/longest+0.5));
    size_t nh=(size_t)fmax(1,floor(16.0*v->height/longest+0.5));
    size_t ox=(16-nw)/2,oy=(16-nh)/2;
    for(size_t y=0;y<nh;y++) for(size_t x=0;x<nw;x++) {
        size_t sy=(size_t)fmin((double)(v->height-1),floor((y+0.5)*v->height/nh));
        size_t sx=(size_t)fmin((double)(v->width-1),floor((x+0.5)*v->width/nw));
        double z=v->data[sy*v->stride+sx]/255.0;
        for(size_t c=0;c<3;c++) rgb[((y+oy)*16+x+ox)*3+c]=z;
    }
    size_t dim=0;
    if(vmar_image_multi_feature_dim(16,VMAR_IMAGE_REP_NATURAL64,&dim)!=VMAR_IMAGE_OK ||
       dim!=64) return VMAR_LV_DOMAIN;
    vmar_image_multires_view image={sizeof(image),rgb,16*16*3,16,
                                    VMAR_IMAGE3232_RGB_INTERLEAVED_ROW_MAJOR};
    return vmar_image_multi_extract(&image,VMAR_IMAGE_REP_NATURAL64,out,cap)==VMAR_IMAGE_OK
        ? VMAR_LV_OK:VMAR_LV_DOMAIN;
}

static int scalar(uint32_t c) {
    return c>0 && c<=0x10ffffu && !(c>=0xd800u && c<=0xdfffu);
}
vmar_lv_status vmar_lv_visual_fit(const double *features,const uint32_t *labels,
    size_t rows,const uint32_t *ids,size_t classes,vmar_lv_visual_model **out) {
    if(!out) return VMAR_LV_ARGUMENT;
    *out=NULL;
    if(!features || !labels || !ids || !rows || classes<2 ||
       rows>SIZE_MAX/64 || classes>SIZE_MAX/sizeof(double)) return VMAR_LV_ARGUMENT;
    for(size_t i=0;i<classes;i++) if(!scalar(ids[i])) return VMAR_LV_ARGUMENT;
    vmar_lv_visual_model *m=calloc(1,sizeof(*m));
    if(!m) return VMAR_LV_MEMORY;
    vmar_proto_config cfg={sizeof(cfg),64,classes,ids,LV_SCHEMA,1.0};
    vmar_proto_dataset_view data={sizeof(data),features,labels,rows,64,64,LV_SCHEMA};
    vmar_proto_status s=vmar_proto_fit_new(&cfg,&data,&m->native);
    if(s!=VMAR_PROTO_OK) {free(m); return s==VMAR_PROTO_ERR_ALLOC?
        VMAR_LV_MEMORY:VMAR_LV_DOMAIN;}
    m->classes=classes; *out=m;
    return VMAR_LV_OK;
}
void vmar_lv_visual_free(vmar_lv_visual_model *m) {
    if(m) {vmar_proto_model_destroy(m->native); free(m);}
}
vmar_lv_status vmar_lv_visual_predict(const vmar_lv_visual_model *m,
    const double *features,size_t dim,vmar_lv_visual_result *out) {
    if(!m || !features || dim!=64 || !out) return VMAR_LV_ARGUMENT;
    size_t k=m->classes, need=0;
    if(k>SIZE_MAX/sizeof(double) ||
       vmar_proto_workspace_required(m->native,1,&need)!=VMAR_PROTO_OK ||
       need>SIZE_MAX/sizeof(double)) return VMAR_LV_DOMAIN;
    double *d=calloc(k,sizeof(*d)),*s=calloc(k,sizeof(*s)),
           *norm=calloc(k,sizeof(*norm)),*work=calloc(need,sizeof(*work));
    if(!d || !s || !norm || !work) {
        free(d);free(s);free(norm);free(work);return VMAR_LV_MEMORY;
    }
    uint32_t id=0; unsigned char tie=0;
    vmar_proto_matrix_view q={sizeof(q),features,1,64,64,LV_SCHEMA};
    vmar_proto_output_view o={sizeof(o),d,s,norm,&id,&tie,k,1};
    vmar_proto_status st=vmar_proto_predict_batch(m->native,&q,&o,work,need);
    vmar_lv_status result=VMAR_LV_OK;
    if(st!=VMAR_PROTO_OK) {result=VMAR_LV_DOMAIN; goto done;}
    vmar_proto_description desc={.struct_size=sizeof(desc)};
    if(vmar_proto_model_describe(m->native,&desc)!=VMAR_PROTO_OK) {
        result=VMAR_LV_DOMAIN; goto done;
    }
    vmar_lv_visual_result r={0};
    for(size_t i=0;i<k;i++) {
        vmar_lv_visual_candidate c={desc.class_ids[i],d[i]};
        size_t j=0;
        while(j<r.count && r.top[j].distance<=c.distance) j++;
        if(j>=VMAR_LV_TOPK) continue;
        if(r.count<VMAR_LV_TOPK) r.count++;
        for(size_t t=r.count-1;t>j;t--) r.top[t]=r.top[t-1];
        r.top[j]=c;
    }
    result=vmar_lv_margin(r.top[0].distance,r.top[1].distance,&r.margin);
    if(result==VMAR_LV_OK) *out=r;
done:
    free(d);free(s);free(norm);free(work);
    return result;
}
