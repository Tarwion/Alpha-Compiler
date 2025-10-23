#ifndef QUAD_H
#define QUAD_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "symtable.h"

extern int yylineno;
extern int scope;
extern scopelist** list;
extern SymTable_T table;


typedef enum iopcode { //iopcode mas leei ti typoy entolh einai to ka8e quad
    assign,     add,            sub,
    mul,        divi,           mod,
    uminus,     and,            or,
    not,        if_eq,          if_noteq,
    if_lesseq,  if_greatereq,   if_less,
    if_greater, call,           param,
    ret,        getretval,      funcstart,
    funcend,                    tablecreate, 
    tablegetelem,               tablesetelem,
    jump,

    
} iopcode;

typedef enum expr_t { //dhlwnei to eidos ths ekfrashs
    var_e,
    tableitem_e,

    programfunc_e,
    libraryfunc_e,

    arithexpr_e,
    boolexpr_e,
    assignexpr_e,
    newtable_e,

    constnum_e,
    constbool_e,
    conststring_e,

    nil_e
} expr_t;


struct SymbolTableEntry; // forward declaration


typedef struct expr { //periexei to apotelesma mias ekfrasis
    expr_t type;
    struct SymbolTableEntry* sym;  // mas deinxei poia metavlhth/synarthsh einai
    struct expr* index;            
    double numConst;
    char* strConst;
    unsigned char boolConst;
    struct expr* next;  
    int is_not_result; // flag to indicate if this expr is not a result of an operation
/*     struct expr* arg1;
    struct expr* arg2;     */       
} expr;


typedef struct quad { //periexei oloklhrh thn entolh spasmenh se 4 merh 
    iopcode op;
    expr* result;
    expr* arg1;
    expr* arg2;
    unsigned int label;
    unsigned int line;
    unsigned int taddress;
} quad;

#define EXPAND_SIZE 1024

extern quad* quads;
extern unsigned int total;
extern unsigned int currQuad;

expr* newexpr(expr_t expr);
tableEntry* newtemp_symboltable();
void emit(iopcode op, expr* arg1, expr* arg2, expr* result,unsigned label, unsigned int line);
void print_quads(const char* filename);
const char* iopcode_to_string(iopcode op);
const char* get_sym_name(struct SymbolTableEntry* sym);
char* expr_to_string(expr* e);
unsigned int nextquad();
void patchlabel(unsigned int quadNo, unsigned int label);

typedef struct stmt_t {
    unsigned* breaklist;
    unsigned* contlist;
} stmt_t;

typedef struct callinfo {
    expr* elist;
    unsigned char method;
    char* name;
} callinfo;


#define ENDLIST ((unsigned)-1)  // προαιρετικά εδώ, αλλιώς στο .c

unsigned* newlist(unsigned i);
unsigned* mergelist(unsigned* l1, unsigned* l2);

void make_stmt(stmt_t* s);

expr* newexpr_constbool(unsigned char b);

void patchlist(unsigned* list, unsigned label);

typedef struct for_stmt{
    int test;
    int enter;
}for_stmt;
//unsigned jump_to_exit;  // declare globally or inside the rule, above

expr* emit_iftableitem(expr* e);

expr* member_item(expr* owner, const char* name);

expr* make_call(expr* lv, expr* reversed_elist);

expr* get_last(expr* e);

unsigned int istempname(const char* name);
unsigned int istempexpr(expr* e);
expr* newexpr_constnum(double num);
void resettemp();

typedef enum vmopcode {
    assign_v,      // 0
    add_v,         // 1
    sub_v,         // 2
    mul_v,         // 3
    div_v,         // 4
    mod_v,         // 5
    jump_v,        // 6
    and_v,         // 7  
    or_v,          // 8 
    not_v,         // 9 
    if_eq_v,       // 10  
    if_noteq_v,    // 11 
    if_lesseq_v,   // 12   
    if_greatereq_v,// 13   
    if_less_v,     // 14   
    if_greater_v,  // 15   
    call_v,        // 16   
    param_v,       // 17   
    ret_v,         // 18   
    getretval_v,   // 19   
    funcstart_v,   // 20   
    funcend_v,     // 21   
    tablecreate_v, // 22   
    tablegetelem_v,// 23   
    tablesetelem_v,// 24   
    nop_v          // 25   
} vmopcode;

// VM argument types
typedef enum vmarg_t {
    label_a     = 0,
    global_a    = 1,
    formal_a    = 2,
    local_a     = 3,
    number_a    = 4,
    string_a    = 5,
    bool_a      = 6,
    nil_a       = 7,
    userfunc_a  = 8,
    libfunc_a   = 9,
    retval_a    = 10
} vmarg_t;

// VM argument
typedef struct vmarg {
    vmarg_t type;
    unsigned val;
} vmarg;

// VM instruction
typedef struct instruction {
    vmopcode opcode;
    vmarg result;
    vmarg arg1;
    vmarg arg2;
    unsigned srcLine;
} instruction;

typedef struct userfunc {
    unsigned int address;
    unsigned int localSize;
    char* id;
} userfunc;



#endif // QUAD_H
