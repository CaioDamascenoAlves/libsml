#include "../include/vme_properties.h"
#include <stdlib.h>

void vme_props_init(VmeBatchProperties* props, int capacity) {
    if (!props) return;
    props->logp = (float*)malloc(capacity * sizeof(float));
    props->tpsa = (float*)malloc(capacity * sizeof(float));
    props->mw = (float*)malloc(capacity * sizeof(float));
    props->count = 0;
    props->capacity = capacity;
}

void vme_props_free(VmeBatchProperties* props) {
    if (!props) return;
    if (props->logp) free(props->logp);
    if (props->tpsa) free(props->tpsa);
    if (props->mw) free(props->mw);
    props->logp = NULL;
    props->tpsa = NULL;
    props->mw = NULL;
    props->count = 0;
    props->capacity = 0;
}
