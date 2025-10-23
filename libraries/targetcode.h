#ifndef TARGETCODE_H
#define TARGETCODE_H

#include "quad.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Target instruction array
extern instruction* instructions;
extern unsigned int totalInstructions;
extern unsigned int currInstruction;

// Constants arrays
extern double* numConsts;
extern unsigned int totalNumConsts;

extern char** stringConsts;
extern unsigned int totalStringConsts;

extern char** namedLibfuncs;
extern unsigned int totalNamedLibfuncs;

extern userfunc* userFuncs;
extern unsigned int totalUserFuncs;

// Incomplete jump structure
typedef struct incomplete_jump {
    unsigned instrNo;       // The jump instruction number
    unsigned iaddress;      // The i-code jump-target address
    struct incomplete_jump* next;
} incomplete_jump;

extern incomplete_jump* ij_head;
extern unsigned ij_total;

// Function declarations
void generate(void);
void generate_ASSIGN(quad* q);
void generate_ADD(quad* q);
void generate_SUB(quad* q);
void generate_MUL(quad* q);
void generate_DIV(quad* q);
void generate_MOD(quad* q);
void generate_NEWTABLE(quad* q);
void generate_TABLEGETELEM(quad* q);
void generate_TABLESETELEM(quad* q);
void generate_ASSIGN(quad* q);
void generate_JUMP(quad* q);
void generate_IF_EQ(quad* q);
void generate_IF_NOTEQ(quad* q);
void generate_IF_GREATER(quad* q);
void generate_IF_GREATEREQ(quad* q);
void generate_IF_LESS(quad* q);
void generate_IF_LESSEQ(quad* q);
void generate_NOT(quad* q);
void generate_OR(quad* q);
void generate_AND(quad* q);
void generate_PARAM(quad* q);
void generate_CALL(quad* q);
void generate_GETRETVAL(quad* q);
void generate_FUNCSTART(quad* q);
void generate_RETURN(quad* q);
void generate_FUNCEND(quad* q);
void generate_UMINUS(quad* q);
// Operand generation
vmarg make_operand(expr* e);
vmarg make_numberoperand(double val);
vmarg make_booloperand(unsigned char val);
vmarg make_stringoperand(char* val);

// Utility functions
void expand_instruction_array(void);
void emit_instruction(instruction* instr);
unsigned int consts_newnumber(double n);
unsigned int consts_newstring(char* s);
unsigned int libfuncs_newused(char* s);
unsigned int userfuncs_newfunc(tableEntry* sym);

// Incomplete jumps
void add_incomplete_jump(unsigned instrNo, unsigned iaddress);
void patch_incomplete_jumps(void);

// Binary output
void write_binary_file(const char* filename);
void write_text_file(const char* filename);

typedef void (*generator_func_t)(quad*);

#endif // TARGETCODE_H