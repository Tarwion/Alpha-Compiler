// FIXED VERSION - Replace your avm_memory.c with this corrected version

#include "avm.h"
#include "avm_tables.h" 
// Static auxiliary registers for constant operands
static avm_memcell r1, r2;


avm_memcell* avm_translate_operand(vmarg* arg, avm_memcell* reg) {
    
    switch (arg->type) {
        case global_a: {
    if (arg->val >= 1000) {
        avm_error("Invalid global variable index: %u", arg->val);
        return NULL;
    }
    unsigned globalPos = arg->val;
    
    
    return &stack[globalPos];
}
            
        case formal_a: {
            // Get total actuals from activation record  
            unsigned actualsPos = topsp + AVM_NUMACTUALS_OFFSET;  // topsp + 0
            if (actualsPos >= AVM_STACKSIZE || stack[actualsPos].type != number_m) {
                avm_error("Cannot access actuals count for formal parameter access");
                return NULL;
            }
            
            unsigned functionActuals = (unsigned)stack[actualsPos].data.numVal;
            
            if (arg->val >= functionActuals) {
                avm_error("error: out of stack - ask argument which is not pushed in the argument list\n");
                return NULL;
            }
            
            unsigned paramPos = topsp + 1 + arg->val;
            
            if (paramPos >= AVM_STACKSIZE) {
                avm_error("run time error: Stack overflow!\n");
                return NULL;
            }


            return &stack[paramPos];
        }
        
        case local_a:  {
    // Check if we're inside a function (topsp != stack bottom)
    if (topsp == AVM_STACKSIZE - 1) {
        // Block-local variables at global level
        // Use a simple offset that won't conflict with globals
        // Most programs won't have > 1000 global variables
        unsigned blockLocalPos = 1000 + arg->val;
        
        if (blockLocalPos >= AVM_STACKSIZE) {
            avm_error("Block-local variable position out of bounds: %u", blockLocalPos);
            return NULL;
        }
        return &stack[blockLocalPos];
    }
    
    // Function-local variables (existing logic)
    if (topsp <= 4) {
        avm_error("Invalid function context for local variables");
        return NULL;
    }
    
    unsigned localPos = topsp - 4 - arg->val;
    if (localPos >= AVM_STACKSIZE) {
        avm_error("Invalid local variable position: %u", localPos);
        return NULL;
    }
    return &stack[localPos];
}
        case retval_a:

            return &retval;
            
        case number_a:
            if (arg->val >= totalNumConsts) {
                avm_error("Invalid number constant index: %u", arg->val);
                return NULL;
            }
            
            if (reg) {
                reg->type = number_m;
                reg->data.numVal = numConsts[arg->val];
                return reg;
            } else {
                r1.type = number_m;
                r1.data.numVal = numConsts[arg->val];
                return &r1;
            }
            
        case string_a:
            if (arg->val >= totalStringConsts) {
                avm_error("Invalid string constant index: %u", arg->val);
                return NULL;
            }
            
            if (reg) {
                reg->type = string_m;
                reg->data.strVal = stringConsts[arg->val];
                return reg;
            } else {
                r2.type = string_m;
                r2.data.strVal = stringConsts[arg->val];
                return &r2;
            }
            
        case bool_a:
            if (reg) {
                reg->type = bool_m;
                reg->data.boolVal = arg->val;

                return reg;
            } else {
                r1.type = bool_m;
                r1.data.boolVal = arg->val;
                return &r1;
            }
            
        case nil_a:
            if (reg) {
                reg->type = nil_m;
                return reg;
            } else {
                r2.type = nil_m;
                return &r2;
            }
            
        case userfunc_a:
            if (arg->val >= totalUserFuncs) {
                avm_error("Invalid user function index: %u", arg->val);
                return NULL;
            }
            if (reg) {
                reg->type = userfunc_m;
                reg->data.userfuncVal = arg->val;
                return reg;
            } else {
                r1.type = userfunc_m;
                r1.data.userfuncVal = arg->val;
                return &r1;
            }
            
        case libfunc_a:
            if (arg->val >= totalNamedLibfuncs) {
                avm_error("Invalid library function index: %u", arg->val);
                return NULL;
            }
            if (reg) {
                reg->type = libfunc_m;
                reg->data.libfuncVal = namedLibfuncs[arg->val];
                return reg;
            } else {
                r2.type = libfunc_m;
                r2.data.libfuncVal = namedLibfuncs[arg->val];
                return &r2;
            }
            
        default:
            avm_error("Invalid operand type: %d", arg->type);
            return NULL;
    }
}

// Rest of the functions remain the same...
// Add debugging to your avm_assign function in avm_memory.c:

void avm_assign(avm_memcell* lv, avm_memcell* rv) {
    if (!lv || !rv) {
        avm_error("NULL pointer in assignment");
        return;
    }


    

    avm_clear(lv);
    lv->type = rv->type;
    
    switch (rv->type) {
        case number_m:
            lv->data.numVal = rv->data.numVal;
            break;
        case string_m:
            lv->data.strVal = rv->data.strVal ? strdup(rv->data.strVal) : NULL;
            break;
        case bool_m:
            lv->data.boolVal = rv->data.boolVal;
            break;
        case table_m:

            lv->data.tableVal = rv->data.tableVal;
            if (lv->data.tableVal) {
                avm_table_incref(lv->data.tableVal);
            }
            break;
        case userfunc_m:
            lv->data.userfuncVal = rv->data.userfuncVal;
            break;
        case libfunc_m:
            lv->data.libfuncVal = rv->data.libfuncVal ? strdup(rv->data.libfuncVal) : NULL;
            break;
        case nil_m:
        case undef_m:
            break;
        default:
            avm_error("Cannot assign value of type %s", avm_typetostring(rv));
            break;
    }
    
}

// Add debugging to your avm_clear function in avm_memory.c:

// Add debugging to your avm_clear function in avm_memory.c:

void avm_clear(avm_memcell* m) {
    if (!m) {

        return;
    }
    
    
    // Safety check: don't clear already undefined cells
    if (m->type == undef_m) {
        return;
    }
    
    switch (m->type) {
        case string_m:
            if (m->data.strVal) {
                free(m->data.strVal);
                m->data.strVal = NULL;
            }
            break;
        case libfunc_m:
            if (m->data.libfuncVal) {
                free(m->data.libfuncVal);
                m->data.libfuncVal = NULL;
            }
            break;
        case table_m:
            if (m->data.tableVal) {
                avm_table_destroy(m->data.tableVal);
                m->data.tableVal = NULL;
            }
            break;
        default:
            break;
    }
    
    m->type = undef_m;
    memset(&m->data, 0, sizeof(m->data));

}

// FIXED: avm_getactual function - THE CORE FIX
avm_memcell* avm_getactual(unsigned i) {

    if (i >= totalActuals) {
        
        avm_error("Invalid argument index: %u (total: %u)", i, totalActuals);
        return NULL;
    }
    
    if (topsp == AVM_STACKSIZE - 1) {
        // Top level execution - arguments are pushed on stack in correct order
        // The FIRST argument pushed is at position top+1, second at top+2, etc.
        unsigned argPos = top + 1 + i;


        if (argPos >= AVM_STACKSIZE) {
            avm_error("Argument position out of bounds: %u", argPos);
            return NULL;
        }
        

        return &stack[argPos];
    } else {
        // Inside a function - for library function calls, use current totalActuals
        unsigned argPos = top + 1 + i;

        
        if (argPos >= AVM_STACKSIZE) {
            avm_error("Argument position out of bounds: %u", argPos);
            return NULL;
        }

        return &stack[argPos];
    }
}
unsigned avm_totalactuals(void) {
    if (topsp == AVM_STACKSIZE - 1) {
        return totalActuals;
    }
    
    unsigned actualsPosition = topsp + AVM_NUMACTUALS_OFFSET;
    if (actualsPosition >= AVM_STACKSIZE) {
        avm_error("Cannot access actuals count - stack overflow");
        return 0;
    }
    
    if (stack[actualsPosition].type != number_m) {
        avm_error("Invalid actuals count type: %s", avm_typetostring(&stack[actualsPosition]));
        return 0;
    }
    
    return (unsigned)stack[actualsPosition].data.numVal;
}

void avm_push_envvalue(unsigned val) {
    if (top == 0) {
        avm_error("Stack overflow - cannot push environment value");
        return;
    }
    
    stack[top].type = number_m;
    stack[top].data.numVal = val;
    top--;
}

unsigned avm_pop_envvalue(void) {
    if (top >= AVM_STACKSIZE - 1) {
        avm_error("Stack underflow - cannot pop environment value");
        return 0;
    }
    
    top++;
    
    if (stack[top].type != number_m) {
        avm_error("Invalid environment value type: %s", avm_typetostring(&stack[top]));
        return 0;
    }
    
    unsigned val = (unsigned)stack[top].data.numVal;
    avm_clear(&stack[top]);
    
    return val;
}