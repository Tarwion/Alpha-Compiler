#ifndef AVM_H
#define AVM_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <math.h>

// Magic number for .abc files
#define AVM_MAGIC_NUMBER 340200501

// Stack configuration
#define AVM_STACKSIZE 4096
#define AVM_WIPEOUT_SIZE 4

// Activation record offsets
#define AVM_NUMACTUALS_OFFSET 0     // topsp + 0 ✓ (correct)
#define AVM_SAVEDPC_OFFSET -1       // topsp - 1 (not topsp + 3)
#define AVM_SAVEDTOP_OFFSET -2      // topsp - 2 (not topsp + 2)  
#define AVM_SAVEDTOPSP_OFFSET -3    // topsp - 3 (not topsp + 1)

// Forward declarations
typedef struct avm_table avm_table;
typedef struct avm_table_bucket avm_table_bucket;

// AVM Value types (matches vmarg_t from target code)
typedef enum avm_memcell_t {
    number_m = 0,
    string_m = 1, 
    bool_m = 2,
    table_m = 3,
    userfunc_m = 4,
    libfunc_m = 5,
    nil_m = 6,
    undef_m = 7
} avm_memcell_t;

// Memory cell - can hold any alpha value
typedef struct avm_memcell {
    avm_memcell_t type;
    union {
        double numVal;
        char* strVal;
        unsigned char boolVal;
        avm_table* tableVal;
        unsigned userfuncVal;  // index to userFuncs array
        char* libfuncVal;
    } data;
} avm_memcell;

// Instruction operand types (matches your targetcode.h)
typedef enum vmarg_t {
    label_a = 0,
    global_a = 1,
    formal_a = 2, 
    local_a = 3,
    number_a = 4,
    string_a = 5,
    bool_a = 6,
    nil_a = 7,
    userfunc_a = 8,
    libfunc_a = 9,
    retval_a = 10
} vmarg_t;

// Instruction operand
typedef struct vmarg {
    vmarg_t type;
    unsigned val;
} vmarg;

// Instruction opcodes (matches your targetcode.h)
typedef enum vmopcode {
    assign_v,      // 0
    add_v,         // 1
    sub_v,         // 2
    mul_v,         // 3
    div_v,         // 4
    mod_v,         // 5
    jump_v,        // 6
    and_v,         // 7  ← ADD THIS
    or_v,          // 8  ← ADD THIS  
    not_v,         // 9  ← ADD THIS
    if_eq_v,       // 10 ← MOVED FROM 7
    if_noteq_v,    // 11 ← MOVED FROM 8
    if_lesseq_v,   // 12 ← MOVED FROM 9
    if_greatereq_v,// 13 ← MOVED FROM 10
    if_less_v,     // 14 ← MOVED FROM 11
    if_greater_v,  // 15 ← MOVED FROM 12
    call_v,        // 16 ← MOVED FROM 13
    param_v,       // 17 ← MOVED FROM 14
    ret_v,         // 18 ← MOVED FROM 15
    getretval_v,   // 19 ← MOVED FROM 16
    funcstart_v,   // 20 ← MOVED FROM 17
    funcend_v,     // 21 ← MOVED FROM 18
    tablecreate_v, // 22 ← MOVED FROM 19
    tablegetelem_v,// 23 ← MOVED FROM 20
    tablesetelem_v,// 24 ← MOVED FROM 21
    nop_v          // 25 ← MOVED FROM 22
} vmopcode;

// VM Instruction
typedef struct instruction {
    vmopcode opcode;
    vmarg result;
    vmarg arg1;
    vmarg arg2;
    unsigned srcLine;
} instruction;

// User function info
typedef struct userfunc {
    unsigned address;       // Code address
    unsigned localSize;     // Local variables count
    char* id;              // Function name
} userfunc;

// Binary file header
typedef struct avm_header {
    unsigned magic;
    unsigned totalStrings;
    unsigned totalNumbers; 
    unsigned totalLibfuncs;
    unsigned totalUserfuncs;
    unsigned totalInstructions;
} avm_header;

// Library function type
typedef void (*library_func_t)(void);

// CPU Registers
extern unsigned pc;         // Program Counter
extern unsigned top;        // Stack top
extern unsigned topsp;      // Top stack pointer
extern avm_memcell retval;  // Return value register

// Memory
extern avm_memcell* stack;
extern unsigned AVM_STACKSIZE_ACTUAL;

// Execution control
extern unsigned char executionFinished;
extern unsigned totalActuals;

// Code and constants (loaded from binary file)
extern instruction* code;
extern unsigned codeSize;

extern char** stringConsts;
extern unsigned totalStringConsts;

extern double* numConsts;
extern unsigned totalNumConsts;

extern char** namedLibfuncs;
extern unsigned totalNamedLibfuncs;

extern userfunc* userFuncs;
extern unsigned totalUserFuncs;

// Library functions table
extern library_func_t* libraryFuncs;

// Function declarations from other files
// avm.c
void avm_initialize(void);
void avm_cycle(void);
void avm_run(void);
void avm_error(const char* format, ...);
char* avm_typetostring(avm_memcell* m);
void avm_print_stack(void);

// avm_loader.c  
int avm_loadbinary(const char* filename);
void avm_cleanup(void);

// avm_memory.c
avm_memcell* avm_translate_operand(vmarg* arg, avm_memcell* reg);
void avm_assign(avm_memcell* lv, avm_memcell* rv);
void avm_clear(avm_memcell* m);
avm_memcell* avm_getactual(unsigned i);
unsigned avm_totalactuals(void);
void avm_push_envvalue(unsigned val);
unsigned avm_pop_envvalue(void);

// avm_execute.c
void avm_execute_assign(instruction* instr);
void avm_execute_add(instruction* instr);
void avm_execute_sub(instruction* instr);
void avm_execute_mul(instruction* instr);
void avm_execute_div(instruction* instr);
void avm_execute_mod(instruction* instr);
void avm_execute_jump(instruction* instr);
void avm_execute_not(instruction* instr);
void avm_execute_or(instruction* instr);
void avm_execute_and(instruction* instr);
void avm_execute_if_eq(instruction* instr);
void avm_execute_if_noteq(instruction* instr);
void avm_execute_if_less(instruction* instr);
void avm_execute_if_lesseq(instruction* instr);
void avm_execute_if_greater(instruction* instr);
void avm_execute_if_greatereq(instruction* instr);
void avm_execute_call(instruction* instr);
void avm_execute_param(instruction* instr);
void avm_execute_ret(instruction* instr);
void avm_execute_getretval(instruction* instr);
void avm_execute_funcstart(instruction* instr);
void avm_execute_funcend(instruction* instr);
void avm_execute_tablecreate(instruction* instr);
void avm_execute_tablegetelem(instruction* instr);
void avm_execute_tablesetelem(instruction* instr);
void avm_execute_nop(instruction* instr);

// avm_libfuncs.c
void print_memcell(avm_memcell* cell);
void avm_call_libfunc(char* funcName);
void avm_libfunc_print(void);
void avm_libfunc_typeof(void);
void avm_libfunc_totalarguments(void);
void avm_libfunc_argument(void);
void avm_libfunc_sqrt(void);
void avm_libfunc_cos(void);
void avm_libfunc_sin(void);
void avm_libfunc_strtonum(void);
void avm_memcell_copy(avm_memcell* dest, avm_memcell* src);
void libfunc_objectmemberkeys(void);
void libfunc_objecttotalmembers(void);
void libfunc_objectcopy(void);
void libfunc_input(void);
// avm_tables.c
avm_table* avm_table_new(void);
void avm_table_destroy(avm_table* table);
avm_memcell* avm_table_getelem(avm_table* table, avm_memcell* index);
void avm_table_setelem(avm_table* table, avm_memcell* index, avm_memcell* value);
void avm_table_print_contents(avm_table* table, int depth);  
void avm_table_incref(avm_table* table);
static void print_memcell_with_depth(avm_memcell* cell, int depth);
static void print_key_value(avm_memcell* key);





// Execute function pointer table
typedef void (*execute_func_t)(instruction*);
extern execute_func_t executeFuncs[];

// Utility functions
double avm_tonumber(avm_memcell* m);
char* avm_tostring(avm_memcell* m);
char* avm_typename(avm_memcell_t type);
unsigned char avm_tobool(avm_memcell* m);

#endif // AVM_H