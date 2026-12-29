#ifndef VMAR_LV_DOCUMENT_H
#define VMAR_LV_DOCUMENT_H
#include "vmar_lss_vision/vision.h"
#include <vmar_lss/lss.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct vmar_lv_document_engine vmar_lv_document_engine;
/* Spanish resources directory. Engine owns ES, Lexico and PLN handles. */
vmar_lv_status vmar_lv_document_open(const char *resources,vmar_lv_document_engine **out);
void vmar_lv_document_close(vmar_lv_document_engine *engine);
/* UTF-8 text, already transcribed. Returns owned LSS document.
   Token spans use original UTF-8 byte offsets. Dependencies are candidates
   produced by PLN, not confirmed semantic relations. Free with
   vmar_lss_document_free. On failure *out is NULL. */
vmar_lv_status vmar_lv_document_analyze(const vmar_lv_document_engine *engine,
    const char *id,const char *text,vmar_lss_document **out);
#ifdef __cplusplus
}
#endif
#endif
