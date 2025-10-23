#include "avm_tables.h"





char* process_escape_sequences(const char* str) {
    if (!str) return NULL;

    size_t len = strlen(str);
    char* result = (char*)malloc(len + 1);
    if (!result) return NULL;
    
    const char* src = str;
    char* dst = result;
    
    while (*src) {
        if (*src == '\\' && *(src + 1)) {
            src++; 
            switch (*src) {
                case 'n':
                    *dst++ = '\n';
                    break;
                case 't':
                    *dst++ = '\t';
                    break;
                case 'r':
                    *dst++ = '\r';
                    break;
                case '\\':
                    *dst++ = '\\';
                    break;
                case '"':
                    *dst++ = '"';
                    break;
                case '\'':
                    *dst++ = '\'';
                    break;
                case '0':
                    *dst++ = '\0';
                    break;
                default:
                    *dst++ = '\\';
                    *dst++ = *src;
                    break;
            }
            src++;
        } else {
            *dst++ = *src++;
        }
    }
    
    *dst = '\0';
    return result;
}


typedef struct {
    char* name;
    library_func_t func;
} libfunc_mapping;

 void libfunc_print(void);
 void libfunc_typeof(void);
 void libfunc_totalarguments(void);
 void libfunc_argument(void);
 void libfunc_sqrt(void);
 void libfunc_cos(void);
 void libfunc_sin(void);
 void libfunc_strtonum(void);
 void libfunc_objectmemberkeys(void);
 void libfunc_objecttotalmembers(void);
 void libfunc_objectcopy(void);
 void libfunc_input(void);
// Library function table
static libfunc_mapping libfunc_table[] = {
    {"print", libfunc_print},
    {"typeof", libfunc_typeof},
    {"totalarguments", libfunc_totalarguments},
    {"argument", libfunc_argument},
    {"sqrt", libfunc_sqrt},
    {"cos", libfunc_cos},
    {"sin", libfunc_sin},
    {"strtonum", libfunc_strtonum},
    {"objectmemberkeys", libfunc_objectmemberkeys},
    {"objecttotalmembers", libfunc_objecttotalmembers},
    {"objectcopy", libfunc_objectcopy},
    {"input", libfunc_input},
    {NULL, NULL}
};

void avm_call_libfunc(char* funcName) {
    if (!funcName) {
        avm_error("NULL library function name");
        return;
    }
    

    
    unsigned currentCallActuals = totalActuals;
    
    for (int i = 0; libfunc_table[i].name != NULL; i++) {
        if (strcmp(libfunc_table[i].name, funcName) == 0) {
            libfunc_table[i].func();

            totalActuals = 0;
            

            
            return;
        }
    }
    
    avm_error("Unknown library function: %s", funcName);
}

void print_memcell(avm_memcell* cell) {
    switch (cell->type) {
        case number_m: {
            if (cell->data.numVal == (int)cell->data.numVal) {
                printf("%d", (int)cell->data.numVal);
            } else {
                printf("%.3f", cell->data.numVal);
            }
            break;
        }
           
        case string_m: {
            if (cell->data.strVal) {
                // FIXED: Simply print the string as-is, since escape sequences 
                // should already be processed when the string was created
                printf("%s", cell->data.strVal);
            }
            break;
        }
           
        case bool_m:
            printf("%s", cell->data.boolVal ? "true" : "false");
            break;
           
        case nil_m:
            printf("nil");
            break;
           
        case table_m:
            if (cell->data.tableVal) {
                avm_table_print_contents(cell->data.tableVal, 0);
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
            printf("(unknown type %d)", cell->type);
            break;
    }
}
void libfunc_input(void) {
    char buffer[1024];
    avm_clear(&retval);

    if (!fgets(buffer, sizeof(buffer), stdin)) {
        retval.type = nil_m;
        return;
    }

    size_t len = strlen(buffer);
    if (len > 0 && buffer[len - 1] == '\n') buffer[len - 1] = '\0';

    // Handle "quoted string"
    if (buffer[0] == '"' && buffer[strlen(buffer) - 1] == '"') {
        retval.type = string_m;
        buffer[strlen(buffer) - 1] = '\0'; 
        retval.data.strVal = strdup(buffer + 1); 
        return;
    }

    // Handle boolean true/false
    if (strcmp(buffer, "true") == 0) {
        retval.type = bool_m;
        retval.data.boolVal = 1;
        return;
    } else if (strcmp(buffer, "false") == 0) {
        retval.type = bool_m;
        retval.data.boolVal = 0;
        return;
    }

    // Handle nil
    if (strcmp(buffer, "nil") == 0) {
        retval.type = nil_m;
        return;
    }

    // Try parsing as number
    char* endptr;
    double num = strtod(buffer, &endptr);
    if (endptr != buffer && *endptr == '\0') {
        retval.type = number_m;
        retval.data.numVal = num;
        return;
    }

    // Fallback: string
    retval.type = string_m;
    retval.data.strVal = strdup(buffer);
}

void libfunc_objectcopy(void) {
    if (totalActuals != 1) {
        avm_error("objectcopy() expects exactly 1 argument, got %u", totalActuals);
        return;
    }

    avm_memcell* arg = avm_getactual(0);
    if (!arg || arg->type != table_m) {
        avm_error("objectcopy() argument must be a table");
        return;
    }

    avm_table* original = arg->data.tableVal;
    avm_table* copy = avm_table_new();
    if (!copy) {
        avm_error("objectcopy(): failed to allocate copy");
        return;
    }

    for (unsigned i = 0; i < AVM_TABLE_HASHSIZE; ++i) {
        avm_table_bucket* bucket = original->buckets[i];
        while (bucket) {
            avm_memcell keyCopy, valCopy;

            avm_memcell_copy(&keyCopy, &bucket->key);

            avm_memcell_copy(&valCopy, &bucket->value);

            avm_table_setelem(copy, &keyCopy, &valCopy);

            avm_clear(&keyCopy);
            avm_clear(&valCopy);

            bucket = bucket->next;
        }
    }

    avm_clear(&retval);
    retval.type = table_m;
    retval.data.tableVal = copy;
}




void libfunc_objecttotalmembers(void) {

    
    if (totalActuals != 1) {
        avm_error("objecttotalmembers() expects exactly 1 argument, got %u", totalActuals);
        return;
    }
    

    
    avm_memcell* arg = avm_getactual(0);
    

    
    if (!arg) {
        avm_error("objecttotalmembers() got NULL argument");
        return;
    }
    

    
    if (arg->type != table_m) {
        avm_error("objecttotalmembers() argument must be a table, got %s", avm_typetostring(arg));
        return;
    }
    

    
    if (!arg->data.tableVal) {
        avm_error("objecttotalmembers() table pointer is NULL");
        return;
    }
    

    
    unsigned total = arg->data.tableVal->total;
    

    
    retval.type = number_m;
    retval.data.numVal = total;
    

}



void libfunc_objectmemberkeys(void) {
    if (totalActuals != 1) {
        avm_error("objectmemberkeys() expects exactly 1 argument, got %u", totalActuals);
        return;
    }

    avm_memcell* arg = avm_getactual(0);
    if (!arg || arg->type != table_m) {
        avm_error("objectmemberkeys() argument must be a table");
        return;
    }

    avm_table* inputTable = arg->data.tableVal;
    avm_table* resultTable = avm_table_new();
    if (!resultTable) {
        avm_error("objectmemberkeys(): failed to create result table");
        return;
    }

    unsigned index = 0;

    for (unsigned i = 0; i < AVM_TABLE_HASHSIZE; ++i) {
        avm_table_bucket* bucket = inputTable->buckets[i];
        while (bucket) {
            char* keyStr = avm_tostring(&bucket->key);
            if (keyStr) {
                avm_memcell indexCell, valueCell;

                indexCell.type = number_m;
                indexCell.data.numVal = index++;

                valueCell.type = string_m;
                valueCell.data.strVal = keyStr;

                avm_table_setelem(resultTable, &indexCell, &valueCell);

                // Free the string if avm_tostring allocates
                free(keyStr);
            }
            bucket = bucket->next;
        }
    }

    avm_clear(&retval);
    retval.type = table_m;
    retval.data.tableVal = resultTable;
}

void libfunc_print(void) {
    unsigned n = totalActuals;
    
    for (unsigned i = 0; i < n; i++) {
        avm_memcell* arg = avm_getactual(i);
        if (!arg) {
            printf("(error)");
        } else {
            print_memcell(arg);
        }
    }
    
    retval.type = nil_m;
    memset(&retval.data, 0, sizeof(retval.data));
}

void libfunc_typeof(void) {
    unsigned n = totalActuals;
    
    if (n != 1) {
        avm_error("typeof() expects exactly 1 argument, got %u", n);
        return;
    }
    
    avm_memcell* arg = avm_getactual(0);
    if (!arg) {
        return;
    }
    
    char* typeStr = avm_typetostring(arg);
    
    avm_clear(&retval);
    retval.type = string_m;
    retval.data.strVal = strdup(typeStr);
    
    if (!retval.data.strVal) {
        avm_error("Failed to allocate string for typeof result");
        retval.type = nil_m;
    }
}

void libfunc_totalarguments(void) {
    unsigned prevTopsp = topsp + AVM_SAVEDTOPSP_OFFSET;
    if (prevTopsp >= AVM_STACKSIZE) {
        avm_error("totalarguments() called outside a function");
        return;
    }
    
    if (stack[prevTopsp].type != number_m) {
        avm_error("Invalid activation record structure");
        return;
    }
    
    unsigned callerTopsp = (unsigned)stack[prevTopsp].data.numVal;
    unsigned actualsPos = callerTopsp + AVM_NUMACTUALS_OFFSET;
    
    if (actualsPos >= AVM_STACKSIZE || stack[actualsPos].type != number_m) {
        avm_error("Cannot access caller's argument count");
        return;
    }
    
    unsigned callerActuals = (unsigned)stack[actualsPos].data.numVal;
    
    retval.type = number_m;
    retval.data.numVal = callerActuals;
}

void libfunc_argument(void) {
    unsigned n = totalActuals;
    
    if (n != 1) {
        avm_error("argument() expects exactly 1 argument, got %u", n);
        return;
    }
    
    avm_memcell* indexArg = avm_getactual(0);
    if (!indexArg) {
        return;
    }
    
    if (indexArg->type != number_m) {
        avm_error("argument() index must be a number, got %s", avm_typetostring(indexArg));
        return;
    }
    
    unsigned index = (unsigned)indexArg->data.numVal;
    
    unsigned prevTopsp = topsp + AVM_SAVEDTOPSP_OFFSET;
    if (prevTopsp >= AVM_STACKSIZE || stack[prevTopsp].type != number_m) {
        avm_error("argument() called outside a function or invalid activation record");
        return;
    }
    
    unsigned callerTopsp = (unsigned)stack[prevTopsp].data.numVal;
    unsigned actualsPos = callerTopsp + AVM_NUMACTUALS_OFFSET;
    
    if (actualsPos >= AVM_STACKSIZE || stack[actualsPos].type != number_m) {
        avm_error("Cannot access caller's argument count");
        return;
    }
    
    unsigned callerActuals = (unsigned)stack[actualsPos].data.numVal;
    
    if (index >= callerActuals) {
        avm_error("argument() index %u out of range (caller has %u arguments)", index, callerActuals);
        return;
    }
    
    unsigned argPos = callerTopsp + AVM_SAVEDTOPSP_OFFSET + 1 + index;
    if (argPos >= AVM_STACKSIZE) {
        avm_error("Argument position out of bounds");
        return;
    }
    
    avm_assign(&retval, &stack[argPos]);
}

void libfunc_sqrt(void) {
    unsigned n = totalActuals;
    
    if (n != 1) {
        avm_error("sqrt() expects exactly 1 argument, got %u", n);
        return;
    }
    
    avm_memcell* arg = avm_getactual(0);
    if (!arg) {
        return;
    }
    
    if (arg->type != number_m && arg->type != bool_m) {
        avm_error("sqrt() argument must be a number, got %s", avm_typetostring(arg));
        return;
    }
    
    double num = avm_tonumber(arg);
    
    if (num < 0.0) {
        avm_clear(&retval);
        retval.type = nil_m;
        memset(&retval.data, 0, sizeof(retval.data));
    } else {
        // Return square root
        avm_clear(&retval);
        retval.type = number_m;
        retval.data.numVal = sqrt(num);
    }
}


void libfunc_cos(void) {
    unsigned n = totalActuals;
    
    if (n != 1) {
        avm_error("cos() expects exactly 1 argument, got %u", n);
        return;
    }
    
    avm_memcell* arg = avm_getactual(0);
    if (!arg) {
        return;
    }
    
    if (arg->type != number_m && arg->type != bool_m) {
        avm_error("cos() argument must be a number, got %s", avm_typetostring(arg));
        return;
    }
    
    double degrees = avm_tonumber(arg);
    
    double radians = degrees * M_PI / 180.0;
    
    avm_clear(&retval);
    retval.type = number_m;
    retval.data.numVal = cos(radians);
}


void libfunc_sin(void) {
    unsigned n = totalActuals;
    
    if (n != 1) {
        avm_error("sin() expects exactly 1 argument, got %u", n);
        return;
    }
    
    avm_memcell* arg = avm_getactual(0);
    if (!arg) {
        return;
    }
    
    if (arg->type != number_m && arg->type != bool_m) {
        avm_error("sin() argument must be a number, got %s", avm_typetostring(arg));
        return;
    }
    
    double degrees = avm_tonumber(arg);
    
    double radians = degrees * M_PI / 180.0;
    
    avm_clear(&retval);
    retval.type = number_m;
    retval.data.numVal = sin(radians);
}


void libfunc_strtonum(void) {
    unsigned n = totalActuals;
    
    if (n != 1) {
        avm_error("strtonum() expects exactly 1 argument, got %u", n);
        return;
    }
    
    avm_memcell* arg = avm_getactual(0);
    if (!arg) {
        return;
    }
    
    if (arg->type != string_m) {
        avm_error("strtonum() argument must be a string, got %s", avm_typetostring(arg));
        return;
    }
    
    if (!arg->data.strVal || strlen(arg->data.strVal) == 0) {
        avm_clear(&retval);
        retval.type = nil_m;
        memset(&retval.data, 0, sizeof(retval.data));
        return;
    }
    
    char* endptr;
    double result = strtod(arg->data.strVal, &endptr);
    

    const char* str = arg->data.strVal;
    while (*str && (*str == ' ' || *str == '\t' || *str == '\n' || *str == '\r')) {
        str++;
    }
    
    if (*str == '\0') {
        avm_clear(&retval);
        retval.type = nil_m;
        memset(&retval.data, 0, sizeof(retval.data));
        return;
    }
    
    result = strtod(str, &endptr);
    
    while (*endptr && (*endptr == ' ' || *endptr == '\t' || *endptr == '\n' || *endptr == '\r')) {
        endptr++;
    }
    
    // Check if entire string was consumed (successful conversion)
    if (*endptr == '\0' && endptr != str) {
        avm_clear(&retval);
        retval.type = number_m;
        retval.data.numVal = result;
    } else {
        avm_clear(&retval);
        retval.type = nil_m;
        memset(&retval.data, 0, sizeof(retval.data));
    }
}