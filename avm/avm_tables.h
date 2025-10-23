// avm_table_internal.h
#ifndef AVM_TABLE_INTERNAL_H
#define AVM_TABLE_INTERNAL_H

#include "avm.h"

#define AVM_TABLE_HASHSIZE 211

typedef struct avm_table_bucket {
    avm_memcell key;
    avm_memcell value;
    struct avm_table_bucket* next;
} avm_table_bucket;

typedef struct avm_table {
    avm_table_bucket* buckets[AVM_TABLE_HASHSIZE];
    unsigned refCounter;
    unsigned total;
} avm_table;

#endif
