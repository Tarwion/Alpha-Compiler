#include "avm_tables.h"


void avm_table_incref(avm_table* table) {
    if (table) {
        table->refCounter++;
    }
}

// Hash function for different key types
static unsigned avm_hash_key(avm_memcell* key) {
    switch (key->type) {
        case number_m: {
            // Hash a double by treating it as bytes
            union { double d; unsigned long ul; } u;
            u.d = key->data.numVal;
            return u.ul % AVM_TABLE_HASHSIZE;
        }
        
        case string_m: {
            // Simple string hash
            unsigned hash = 0;
            char* str = key->data.strVal;
            if (str) {
                while (*str) {
                    hash = hash * 31 + *str;
                    str++;
                }
            }
            return hash % AVM_TABLE_HASHSIZE;
        }
        
        case bool_m:
            return key->data.boolVal ? 1 : 0;
            
        case nil_m:
            return 0;
            
        case userfunc_m:
            return key->data.userfuncVal % AVM_TABLE_HASHSIZE;
            
        case libfunc_m: {
            // Hash library function name
            unsigned hash = 0;
            char* str = key->data.libfuncVal;
            if (str) {
                while (*str) {
                    hash = hash * 31 + *str;
                    str++;
                }
            }
            return hash % AVM_TABLE_HASHSIZE;
        }
        
        case table_m: {
            // Hash table pointer directly
            return ((unsigned long)key->data.tableVal) % AVM_TABLE_HASHSIZE;
        }
        
        default:
            // For other types, use their address
            return ((unsigned long)key) % AVM_TABLE_HASHSIZE;
    }
}

static int avm_keys_equal(avm_memcell* key1, avm_memcell* key2) {
    if (key1->type != key2->type) {
        return 0;
    }
    
    switch (key1->type) {
        case number_m: {
            return (key1->data.numVal == key2->data.numVal);
        }
        case string_m:
            if (!key1->data.strVal && !key2->data.strVal) {
                return 1;
            }
            if (!key1->data.strVal || !key2->data.strVal) {
                return 0;
            }
            return strcmp(key1->data.strVal, key2->data.strVal) == 0;
            
        case bool_m:
            return key1->data.boolVal == key2->data.boolVal;
            
        case nil_m:
            return 1; // All nil values are equal
            
        case userfunc_m:
            return key1->data.userfuncVal == key2->data.userfuncVal;
            
        case libfunc_m:
            if (!key1->data.libfuncVal && !key2->data.libfuncVal) return 1;
            if (!key1->data.libfuncVal || !key2->data.libfuncVal) return 0;
            return strcmp(key1->data.libfuncVal, key2->data.libfuncVal) == 0;
            
        case table_m:
            // Tables are equal if they point to the same table
            return key1->data.tableVal == key2->data.tableVal;
            
        default:
            return 0;
    }
}

// Copy a memory cell (for storing keys and values)
void avm_memcell_copy(avm_memcell* dest, avm_memcell* src) {
    if (!dest || !src) {
        return;
    }
    

    
    // Clear destination first to avoid memory leaks
    avm_clear(dest);
    
    dest->type = src->type;
    
    switch (src->type) {
        case table_m:
            dest->data.tableVal = src->data.tableVal;
            if (dest->data.tableVal) {
                avm_table_incref(dest->data.tableVal);
            }
            break;
            
        case string_m:
            dest->data.strVal = src->data.strVal ? strdup(src->data.strVal) : NULL;
            break;
            
        case number_m:
            dest->data.numVal = src->data.numVal;
            break;
            
        case bool_m:
            dest->data.boolVal = src->data.boolVal;
            break;
            
        case userfunc_m:
            dest->data.userfuncVal = src->data.userfuncVal;
            break;
            
        case libfunc_m:
            dest->data.libfuncVal = src->data.libfuncVal ? strdup(src->data.libfuncVal) : NULL;
            break;
            
        case nil_m:
        case undef_m:
            memset(&dest->data, 0, sizeof(dest->data));
            break;
            
        default:
            memcpy(&dest->data, &src->data, sizeof(src->data));
            break;
    }
}

avm_table* avm_table_new(void) {
    avm_table* table = (avm_table*)malloc(sizeof(avm_table));
    if (!table) {
        return NULL;
    }
    
    // Initialize hash table buckets
    for (unsigned i = 0; i < AVM_TABLE_HASHSIZE; i++) {
        table->buckets[i] = NULL;
    }
    
    table->refCounter = 1;
    table->total = 0;
    
    return table;
}

void avm_table_destroy(avm_table* table) {
    if (!table) {
        return;
    }
    

    
    // Decrement reference counter
    if (table->refCounter > 0) {
        table->refCounter--;
    }
    
    // Only actually free the table when refCounter reaches 0
    if (table->refCounter > 0) {
        return; // Still referenced elsewhere
    }
    
    
    // Free all buckets
    for (unsigned i = 0; i < AVM_TABLE_HASHSIZE; i++) {
        avm_table_bucket* bucket = table->buckets[i];
        while (bucket) {
            avm_table_bucket* next = bucket->next;
            
            
            // Clear key and value
            avm_clear(&bucket->key);
            avm_clear(&bucket->value);
            
            free(bucket);
            bucket = next;
        }
    }}

avm_memcell* avm_table_getelem(avm_table* table, avm_memcell* index) {
    if (!table || !index) {
        return NULL;
    }
    

    
    unsigned hash = avm_hash_key(index);
    
    avm_table_bucket* bucket = table->buckets[hash];

    // Search for the key in the bucket chain
    int bucket_count = 0;
    while (bucket) {
        
        if (avm_keys_equal(&bucket->key, index)) {
            return &bucket->value;
        }
        bucket = bucket->next;
        bucket_count++;
    }
    
    return NULL;
}

void avm_table_setelem(avm_table* table, avm_memcell* index, avm_memcell* value) {
    if (!table || !index || !value) {
        avm_error("NULL pointer in table assignment");
        return;
    }
    

    
    unsigned hash = avm_hash_key(index);
    avm_table_bucket* bucket = table->buckets[hash];
    
    // Search for existing key
    while (bucket) {
        if (avm_keys_equal(&bucket->key, index)) {
            avm_clear(&bucket->value);
            avm_memcell_copy(&bucket->value, value);
            return;
        }
        bucket = bucket->next;
    }
    
    avm_table_bucket* newBucket = (avm_table_bucket*)malloc(sizeof(avm_table_bucket));
    if (!newBucket) {
        avm_error("Failed to allocate table bucket");
        return;
    }
    
    memset(&newBucket->key, 0, sizeof(newBucket->key));
    memset(&newBucket->value, 0, sizeof(newBucket->value));
    
    avm_memcell_copy(&newBucket->key, index);
    avm_memcell_copy(&newBucket->value, value);
    
    
    newBucket->next = table->buckets[hash];
    table->buckets[hash] = newBucket;
    
    table->total++;
}

static void print_memcell_with_depth(avm_memcell* cell, int depth) {
    if (cell->type == table_m) {
        if (cell->data.tableVal) {
            avm_table_print_contents(cell->data.tableVal, depth);
        } else {
            printf("[ ]");
        }
    } else {
        print_memcell(cell);  // Use your existing function
    }
}

static void print_key_value(avm_memcell* key) {
    switch (key->type) {
        case string_m:
            // Always quote string keys for clarity
            if (key->data.strVal) {
                printf("\"%s\"", key->data.strVal);
            } else {
                printf("\"\"");
            }
            break;
        case table_m:
            printf("table");  // Don't print full table as key
            break;
        default:
            // For other types, use existing print function
            print_memcell(key);
            break;
    }
}

void avm_table_print_contents(avm_table* table, int depth) {
    if (!table) {
        printf("[ ]");
        return;
    }
    
    if (depth > 5) {  // Prevent infinite recursion
        printf("[...]");
        return;
    }
    
    if (table->total == 0) {
        printf("[ ]");
        return;
    }
    
    printf("[ ");
    
    // Check if this is a pure array (consecutive numeric indices starting from 0)
    int isArray = 1;
    unsigned maxIndex = 0;
    unsigned elementsFound = 0;
    
    // First pass: determine if it's an array and find max index
    for (unsigned i = 0; i < AVM_TABLE_HASHSIZE; i++) {
        avm_table_bucket* bucket = table->buckets[i];
        while (bucket) {
            if (bucket->key.type != number_m) {
                isArray = 0;
                break;
            } else {
                double indexVal = bucket->key.data.numVal;
                // Check if it's a non-negative integer
                if (indexVal != (int)indexVal || indexVal < 0) {
                    isArray = 0;
                    break;
                }
                unsigned index = (unsigned)indexVal;
                if (index > maxIndex) {
                    maxIndex = index;
                }
                elementsFound++;
            }
            bucket = bucket->next;
        }
        if (!isArray) break;
    }
    
    // For arrays, check if indices are consecutive (0, 1, 2, ...)
    if (isArray && elementsFound > 0) {
        // If we don't have exactly maxIndex+1 elements, it's not a proper array
        if (elementsFound != maxIndex + 1) {
            isArray = 0;
        }
    }
    
    if (isArray && table->total > 0) {
        // Print as array: [ value1, value2, value3 ]
        for (unsigned idx = 0; idx <= maxIndex; idx++) {
            avm_memcell indexKey;
            indexKey.type = number_m;
            indexKey.data.numVal = idx;
            
            avm_memcell* elem = avm_table_getelem(table, &indexKey);
            
            if (elem) {
                print_memcell_with_depth(elem, depth + 1);
            } else {
                printf("nil");  // Missing array element
            }
            
            if (idx < maxIndex) {
                printf(", ");
            }
        }
    } else {
        // Print as object/mixed table
        int first = 1;
        
        for (unsigned i = 0; i < AVM_TABLE_HASHSIZE; i++) {
            avm_table_bucket* bucket = table->buckets[i];
            while (bucket) {
                if (!first) {
                    printf(", ");
                }
                first = 0;
                
                // Print key
                print_key_value(&bucket->key);
                printf(":");
                
                // Print value
                print_memcell_with_depth(&bucket->value, depth + 1);
                
                bucket = bucket->next;
            }
        }
    }
    
    printf(" ]");
}


static void print_memcell_value(avm_memcell* cell, int depth) {
    switch (cell->type) {
        case number_m:
            if (cell->data.numVal == (int)cell->data.numVal) {
                printf("%d", (int)cell->data.numVal);
            } else {
                printf("%.3f", cell->data.numVal);
            }
            break;
            
        case string_m:
            if (cell->data.strVal) {
                printf("\"%s\"", cell->data.strVal);
            } else {
                printf("\"\"");
            }
            break;
            
        case bool_m:
            printf("%s", cell->data.boolVal ? "true" : "false");
            break;
            
        case nil_m:
            printf("nil");
            break;
            
        case table_m:
            if (cell->data.tableVal) {
                avm_table_print_contents(cell->data.tableVal, depth);
            } else {
                printf("[ ]");
            }
            break;
            
        case userfunc_m:
            if (cell->data.userfuncVal < totalUserFuncs) {
                printf("function %s", userFuncs[cell->data.userfuncVal].id);
            } else {
                printf("function");
            }
            break;
            
        case libfunc_m:
            if (cell->data.libfuncVal) {
                printf("function %s", cell->data.libfuncVal);
            } else {
                printf("function");
            }
            break;
            
        default:
            printf("(unknown)");
            break;
    }
}

