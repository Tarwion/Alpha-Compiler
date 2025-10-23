#include "avm.h"
#include <stdarg.h>

// Global VM state
unsigned pc = 0;
unsigned top = 0; 
unsigned topsp = 0;
avm_memcell retval;
avm_memcell* stack = NULL;
unsigned char executionFinished = 0;
unsigned totalActuals = 0;

// Code and constants
instruction* code = NULL;
unsigned codeSize = 0;

char** stringConsts = NULL;
unsigned totalStringConsts = 0;

double* numConsts = NULL;
unsigned totalNumConsts = 0;

char** namedLibfuncs = NULL;
unsigned totalNamedLibfuncs = 0;

userfunc* userFuncs = NULL;
unsigned totalUserFuncs = 0;

library_func_t* libraryFuncs = NULL;

// Debug flags (can be set via command line or debugging)
static int debug_mode = 0;
static int trace_calls = 0;

// Execute function pointer table (defined in avm_execute.c)
execute_func_t executeFuncs[] = {
    avm_execute_assign,      // 0
    avm_execute_add,         // 1  
    avm_execute_sub,         // 2
    avm_execute_mul,         // 3
    avm_execute_div,         // 4
    avm_execute_mod,         // 5
    avm_execute_jump,        // 6
    avm_execute_and,         // 7
    avm_execute_or,          // 8  
    avm_execute_not,         // 9
    avm_execute_if_eq,       // 10
    avm_execute_if_noteq,    // 11
    avm_execute_if_lesseq,   // 12
    avm_execute_if_greatereq,// 13
    avm_execute_if_less,     // 14
    avm_execute_if_greater,  // 15
    avm_execute_call,        // 16
    avm_execute_param,       // 17
    avm_execute_ret,         // 18
    avm_execute_getretval,   // 19
    avm_execute_funcstart,   // 20
    avm_execute_funcend,     // 21
    avm_execute_tablecreate, // 22
    avm_execute_tablegetelem,// 23  ADD THIS LINE
    avm_execute_tablesetelem,// 24  ADD THIS LINE
    avm_execute_nop          // 25  ADD THIS LINE
};

void avm_initialize(void) {
    // Initialize stack
    stack = (avm_memcell*)malloc(AVM_STACKSIZE * sizeof(avm_memcell));
    if (!stack) {
        fprintf(stderr, "Failed to allocate stack memory\n");
        exit(1);
    }
    
    // Initialize all stack cells to undefined
    for (unsigned i = 0; i < AVM_STACKSIZE; i++) {
        stack[i].type = undef_m;
        memset(&stack[i].data, 0, sizeof(stack[i].data));
    }
    
    // Initialize registers
    retval.type = nil_m;
    memset(&retval.data, 0, sizeof(retval.data));
    
    // Set up stack pointers - stack grows downward
    top = AVM_STACKSIZE - 1;
    topsp = AVM_STACKSIZE - 1;
    
    // Initialize execution state
    pc = 0;
    executionFinished = 0;
    totalActuals = 0;
    
    printf("AVM initialized: stack size = %d\n", AVM_STACKSIZE);
}

void avm_cycle(void) {
    if (executionFinished) {
        return;
    }
    
    if (pc >= codeSize) {
        avm_error("PC out of bounds: pc=%u, codeSize=%u", pc, codeSize);
        executionFinished = 1;
        return;
    }
    
    instruction* instr = &code[pc];
    
    
    // Save current PC (some instructions modify PC directly)
    unsigned oldPC = pc;
    
    // Execute instruction
    (*executeFuncs[instr->opcode])(instr);
    
    // If PC wasn't modified by instruction (like jump), increment it
    if (!executionFinished && pc == oldPC) {
        pc++;
    }
}

void avm_run(void) {
    printf("Starting AVM execution...\n");
    
    // Print user functions if any exist
    if (totalUserFuncs > 0) {
        printf("User functions loaded:\n");
        for (unsigned i = 0; i < totalUserFuncs; i++) {
            printf("  [%u] %s at address %u (locals: %u)\n", 
                   i, userFuncs[i].id, userFuncs[i].address, userFuncs[i].localSize);
        }
    }
    
    unsigned cycles = 0;
    const unsigned MAX_CYCLES = 1000000; // Prevent infinite loops
    
    while (!executionFinished && pc < codeSize && cycles < MAX_CYCLES) {
        avm_cycle();
        cycles++;
        

    }
    
    if (cycles >= MAX_CYCLES) {
        avm_error("Execution stopped - maximum cycles reached (possible infinite loop)");
    }
    
    if (executionFinished) {
        printf("AVM execution finished after %u cycles\n", cycles);
    } else {
        printf("AVM execution completed - reached end of code after %u cycles\n", cycles);
    }
}

void avm_error(const char* format, ...) {
    va_list args;
    va_start(args, format);
    
    printf("\n\033[1;31mAVM Runtime Error at PC[%u]:\033[0m ", pc);
    vprintf(format, args);
    printf("\n");
    
    va_end(args);

    
    executionFinished = 1;
}

char* avm_typetostring(avm_memcell* m) {
    switch (m->type) {
        case number_m:      return "number";
        case string_m:      return "string";
        case bool_m:        return "bool";
        case table_m:       return "table";
        case userfunc_m:    return "function";
        case libfunc_m:     return "function";
        case nil_m:         return "nil";
        case undef_m:       return "undefined";
        default:            return "unknown";
    }
}

void avm_print_stack(void) {
    printf("=== STACK STATE ===\n");
    printf("PC: %u, TOP: %u, TOPSP: %u\n", pc, top, topsp);
    printf("Total Actuals: %u\n", totalActuals);
    printf("Execution Finished: %s\n", executionFinished ? "true" : "false");
    
    printf("\nReturn value: %s = ", avm_typetostring(&retval));
    switch (retval.type) {
        case number_m:
            printf("%.3f", retval.data.numVal);
            break;
        case string_m:
            printf("\"%s\"", retval.data.strVal ? retval.data.strVal : "(null)");
            break;
        case bool_m:
            printf("%s", retval.data.boolVal ? "true" : "false");
            break;
        case nil_m:
            printf("nil");
            break;
        default:
            printf("(complex value)");
    }
    printf("\n");
    
    printf("\nStack contents (showing non-undefined values):\n");
    
    unsigned count = 0;
    for (unsigned i = 0; i < AVM_STACKSIZE && count < 50; i++) {
        if (stack[i].type != undef_m) {
            printf("[%u]: %s = ", i, avm_typetostring(&stack[i]));
            switch (stack[i].type) {
                case number_m:
                    printf("%.3f", stack[i].data.numVal);
                    break;
                case string_m:
                    printf("\"%s\"", stack[i].data.strVal ? stack[i].data.strVal : "(null)");
                    break;
                case bool_m:
                    printf("%s", stack[i].data.boolVal ? "true" : "false");
                    break;
                case nil_m:
                    printf("nil");
                    break;
                case userfunc_m:
                    if (stack[i].data.userfuncVal < totalUserFuncs) {
                        printf("function %s", userFuncs[stack[i].data.userfuncVal].id);
                    } else {
                        printf("function (invalid index)");
                    }
                    break;
                case libfunc_m:
                    printf("function %s", stack[i].data.libfuncVal ? stack[i].data.libfuncVal : "(null)");
                    break;
                default:
                    printf("(complex value)");
            }
            
            // Mark special stack positions
            if (i == top) printf(" <-- TOP");
            if (i == topsp) printf(" <-- TOPSP");
            
            printf("\n");
            count++;
        }
    }
    
    if (count == 0) {
        printf("(all stack cells are undefined)\n");
    } else if (count == 50) {
        printf("... (showing first 50 non-undefined values)\n");
    }
    
    printf("===================\n");
}

// Debug utility functions (to be called from debugger or conditionally)


void avm_enable_call_tracing(void) {
    trace_calls = 1;
    printf("AVM call tracing enabled\n");
}

void avm_print_activation_record(void) {

    
    if (topsp < AVM_STACKSIZE - 1) {

        
        // Print saved environment values
        unsigned savedTopsp = topsp + AVM_SAVEDTOPSP_OFFSET;
        unsigned savedTop = topsp + AVM_SAVEDTOP_OFFSET;
        unsigned savedPC = topsp + AVM_SAVEDPC_OFFSET;
        unsigned numActuals = topsp + AVM_NUMACTUALS_OFFSET;
        
        
    }

}

void avm_trace_instruction(instruction* instr) {
    static const char* opcode_names[] = {
        "assign", "add", "sub", "mul", "div", "mod", "jump",
        "if_eq", "if_noteq", "if_lesseq", "if_greatereq", "if_less", "if_greater",
        "call", "param", "ret", "getretval", "funcstart", "funcend",
        "tablecreate", "tablegetelem", "tablesetelem", "nop"
    };
    
    const char* opname = (instr->opcode < sizeof(opcode_names)/sizeof(opcode_names[0])) 
                         ? opcode_names[instr->opcode] : "unknown";
    
    printf("PC[%u]: %s", pc, opname);
    
    // Print operand info for function-related instructions
    if (instr->opcode == call_v || instr->opcode == funcstart_v || 
        instr->opcode == param_v || instr->opcode == ret_v) {
        printf(" (func-related)");
    }
    
    printf("\n");
}


// FIXED: avm_tonumber function with proper boolean handling
double avm_tonumber(avm_memcell* m) {
    switch (m->type) {
        case number_m:
            return m->data.numVal;
        
        case bool_m:
            return m->data.boolVal ? 1.0 : 0.0;  // true = 1, false = 0
        
        case string_m: {
            if (!m->data.strVal) {
                return 0.0;
            }
            // Try to convert string to number
            char* endptr;
            double result = strtod(m->data.strVal, &endptr);
            // If conversion failed (non-numeric string), return 0
            if (*endptr != '\0' || endptr == m->data.strVal) {
                return 0.0;
            }
            return result;
        }
        
        case nil_m:
            return 0.0;
        
        case table_m:
        case userfunc_m:
        case libfunc_m:
            // Functions and tables cannot be converted to numbers
            avm_error("Cannot convert %s to number", avm_typetostring(m));
            return 0.0;
        
        default:
            avm_error("Unknown type in avm_tonumber");
            return 0.0;
    }
}


char* avm_tostring(avm_memcell* m) {
    switch (m->type) {
        case number_m: {
            char* buffer = malloc(32);
            // Check if it's a whole number to format nicely
            if (m->data.numVal == (int)m->data.numVal) {
                sprintf(buffer, "%d", (int)m->data.numVal);  // 1, 2, 3 instead of 1.000
            } else {
                sprintf(buffer, "%g", m->data.numVal);  // Use %g for cleaner decimals
            }
            return buffer;
        }
        
        case string_m: {
            char* buffer = malloc(strlen(m->data.strVal) + 1);
            strcpy(buffer, m->data.strVal);
            return buffer;
        }
        
        case bool_m: {
            char* buffer = malloc(6);
            strcpy(buffer, m->data.boolVal ? "true" : "false");
            return buffer;
        }
        
        case nil_m: {
            char* buffer = malloc(4);
            strcpy(buffer, "nil");
            return buffer;
        }
        
        // For now, just handle functions/tables simply
        case table_m: {
            char* buffer = malloc(16);
            strcpy(buffer, "table");
            return buffer;
        }
        
        case userfunc_m: {
            char* buffer = malloc(16);
            strcpy(buffer, "function");
            return buffer;
        }
        
        case libfunc_m: {
            char* buffer = malloc(16);
            strcpy(buffer, "libfunction");
            return buffer;
        }
        
        default: {
            char* buffer = malloc(16);
            strcpy(buffer, "undefined");
            return buffer;
        }
    }
}

unsigned char avm_tobool(avm_memcell* m) {
    switch (m->type) {
        case bool_m:
            return m->data.boolVal;
        case number_m:
            return m->data.numVal != 0.0;
        case string_m:
            return (m->data.strVal != NULL) && (strlen(m->data.strVal) != 0);
        case nil_m:
        case undef_m:
            return 0;
        case table_m:
        case userfunc_m:
        case libfunc_m:
            return 1;  // Non-null objects are truthy ✓
        default:
            return 0;
    }
}
