#ifndef VMAR_LV_SEMANTIC_H
#define VMAR_LV_SEMANTIC_H
#include "vmar_lss_vision/document.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Project qualified Spanish relation candidates. Ambiguous/abstained
   candidates are omitted. No relation is asserted as factual.
   Caller frees the returned document with vmar_lss_document_free. */
vmar_lv_status vmar_lv_document_semantic(const vmar_lv_document_engine *engine,
    const char *id,const char *text,vmar_lss_document **out);
#ifdef __cplusplus
}
#endif
#endif
