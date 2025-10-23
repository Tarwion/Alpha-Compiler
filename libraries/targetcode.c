#include "targetcode.h" 
#include <assert.h>
#include <string.h>

static unsigned int global_offset = 0;
static unsigned int local_offset = 0;
static unsigned int formal_offset = 0;




instruction* instructions = NULL;
unsigned int totalInstructions = 0;
unsigned int currInstruction = 0;

double* numConsts = NULL;
unsigned int totalNumConsts = 0;

char** stringConsts = NULL;
unsigned int totalStringConsts = 0;

char** namedLibfuncs = NULL;
unsigned int totalNamedLibfuncs = 0;

userfunc* userFuncs = NULL;
unsigned int totalUserFuncs = 0;

incomplete_jump* ij_head = NULL;
unsigned ij_total = 0;

generator_func_t generators[] = {
    generate_ASSIGN,        // assign = 0
    generate_ADD,           // add = 1  
    generate_SUB,           // sub = 2
    generate_MUL,           // mul = 3
    generate_DIV,           // divi = 4
    generate_MOD,           // mod = 5
    generate_UMINUS,           // 
    generate_AND,           // and = 7
    generate_OR,            // or = 8
    generate_NOT,           // not = 9
    generate_IF_EQ,         // if_eq = 10
    generate_IF_NOTEQ,      // if_noteq = 11
    generate_IF_LESSEQ,     // if_lesseq = 12
    generate_IF_GREATEREQ,  // if_greatereq = 13
    generate_IF_LESS,       // if_less = 14
    generate_IF_GREATER,    // if_greater = 15
    generate_CALL,          // call = 16
    generate_PARAM,         // param = 17
    generate_RETURN,        // ret = 18
    generate_GETRETVAL,     // getretval = 19
    generate_FUNCSTART,     // funcstart = 20
    generate_FUNCEND,       // funcend = 21
    generate_NEWTABLE,      // tablecreate = 22
    generate_TABLEGETELEM,  // tablegetelem = 23
    generate_TABLESETELEM,  // tablesetelem = 24
    generate_JUMP           // jump = 25
};

void expand_instruction_array(void) {
    assert(totalInstructions == currInstruction);
    
    unsigned int newSize = totalInstructions + EXPAND_SIZE;
    instruction* p = (instruction*)realloc(instructions, newSize * sizeof(instruction));
    
    if (!p) {
        fprintf(stderr, "FATAL: Memory allocation failed in expand_instruction_array\n");
        fprintf(stderr, "Tried to allocate %u instructions (%zu bytes)\n", newSize, newSize * sizeof(instruction));
        exit(1);
    }
    
    instructions = p;
    
    memset(instructions + totalInstructions, 0, EXPAND_SIZE * sizeof(instruction));
    
    totalInstructions = newSize;
}

void emit_instruction(instruction* instr) {
    if (currInstruction == totalInstructions)
        expand_instruction_array();
    
    instruction* i = instructions + currInstruction++;
    i->opcode = instr->opcode;
    i->result = instr->result;
    i->arg1 = instr->arg1;
    i->arg2 = instr->arg2;
    i->srcLine = instr->srcLine;
}

unsigned int consts_newnumber(double n) {
    for (unsigned int i = 0; i < totalNumConsts; i++) {
        if (numConsts[i] == n)
            return i;
    }
    
    double* newArray = (double*)realloc(numConsts, (totalNumConsts + 1) * sizeof(double));
    if (!newArray) {
        fprintf(stderr, "FATAL: Memory allocation failed in consts_newnumber\n");
        exit(1);
    }
    
    numConsts = newArray;
    numConsts[totalNumConsts] = n;
    return totalNumConsts++;
}

unsigned int consts_newstring(char* s) {
    if (!s) {
        fprintf(stderr, "ERROR: NULL string passed to consts_newstring\n");
        return 0;
    }
    
    for (unsigned int i = 0; i < totalStringConsts; i++) {
        if (stringConsts[i] && strcmp(stringConsts[i], s) == 0) {
            return i;
        }
    }
    
    char** newArray = (char**)realloc(stringConsts, (totalStringConsts + 1) * sizeof(char*));
    if (!newArray) {
        fprintf(stderr, "FATAL: Memory allocation failed in consts_newstring (array)\n");
        fprintf(stderr, "Tried to allocate %u string pointers\n", totalStringConsts + 1);
        exit(1);
    }
    
    stringConsts = newArray;
    
    stringConsts[totalStringConsts] = strdup(s);
    if (!stringConsts[totalStringConsts]) {
        fprintf(stderr, "FATAL: String duplication failed in consts_newstring\n");
        fprintf(stderr, "Failed to duplicate string: \"%s\"\n", s);
        exit(1);
    }
    
    return totalStringConsts++;
}

unsigned int libfuncs_newused(char* s) {
    if (!s) {
        fprintf(stderr, "ERROR: NULL string passed to libfuncs_newused\n");
        return 0;
    }
    
    for (unsigned int i = 0; i < totalNamedLibfuncs; i++) {
        if (namedLibfuncs[i] && strcmp(namedLibfuncs[i], s) == 0)
            return i;
    }
    
    char** newArray = (char**)realloc(namedLibfuncs, (totalNamedLibfuncs + 1) * sizeof(char*));
    if (!newArray) {
        fprintf(stderr, "FATAL: Memory allocation failed in libfuncs_newused\n");
        exit(1);
    }
    
    namedLibfuncs = newArray;
    
    namedLibfuncs[totalNamedLibfuncs] = strdup(s);
    if (!namedLibfuncs[totalNamedLibfuncs]) {
        fprintf(stderr, "FATAL: String duplication failed in libfuncs_newused\n");
        exit(1);
    }
    
    return totalNamedLibfuncs++;
}

unsigned int userfuncs_newfunc(tableEntry* sym) {
    if (!sym || !sym->value.funcVal) {
        fprintf(stderr, "ERROR: NULL symbol passed to userfuncs_newfunc\n");
        return 0;
    }
    
    for (unsigned int i = 0; i < totalUserFuncs; i++) {
        if (userFuncs[i].address == sym->value.funcVal->iaddress)
            return i;
    }
    
    userfunc* newArray = (userfunc*)realloc(userFuncs, (totalUserFuncs + 1) * sizeof(userfunc));
    if (!newArray) {
        fprintf(stderr, "FATAL: Memory allocation failed in userfuncs_newfunc\n");
        exit(1);
    }
    
    userFuncs = newArray;
    
    userFuncs[totalUserFuncs].address = sym->value.funcVal->iaddress;
    userFuncs[totalUserFuncs].localSize = sym->value.funcVal->totalLocals;
    
    if (sym->value.funcVal->name) {
        userFuncs[totalUserFuncs].id = strdup(sym->value.funcVal->name);
        if (!userFuncs[totalUserFuncs].id) {
            fprintf(stderr, "FATAL: String duplication failed in userfuncs_newfunc\n");
            exit(1);
        }
    } else {
        userFuncs[totalUserFuncs].id = strdup("(anonymous)");
    }
    
    return totalUserFuncs++;
}



vmarg make_operand(expr* e) {
    vmarg arg;
    
    if (!e) {

        arg.type = nil_a;
        arg.val = 0;
        return arg;
    }


    switch (e->type) {
        case var_e:
        case tableitem_e:
        case arithexpr_e:
        case boolexpr_e:
        case assignexpr_e:
        case newtable_e:
            if (!e->sym) {

                arg.type = nil_a;
                arg.val = 0;
                break;
            }

            
            switch (e->sym->type) {
                case GLOBAL:
    arg.type = global_a;
    if (!e->sym->value.varVal->offset_assigned) {
        e->sym->value.varVal->offset = global_offset++;
        e->sym->value.varVal->offset_assigned = 1;

    }
    arg.val = e->sym->value.varVal->offset;
    break;
                    
                case LOCAL:
                    arg.type = local_a;
                    if (!e->sym->value.varVal->offset_assigned) {
                        e->sym->value.varVal->offset = local_offset++;
                        e->sym->value.varVal->offset_assigned = 1;
                    }
                    arg.val = e->sym->value.varVal->offset;
                    break;
                case FORMAL: {
                    arg.type = formal_a;
                    
                    // Use the pre-assigned offset from parsing
                    if (!e->sym->value.varVal->offset_assigned) {
                        printf("ERROR: Formal parameter '%s' offset not assigned during parsing!\n", 
                            e->sym->value.varVal->name ? e->sym->value.varVal->name : "(unnamed)");
                        arg.val = 0;  // Default to avoid crash
                    } else {
                        arg.val = e->sym->value.varVal->offset;
                    }

                    
                    break;}
                case USERFUNC:
                    arg.type = userfunc_a;
                    arg.val = userfuncs_newfunc(e->sym);
                    break;
                case LIBFUNC:
                    arg.type = libfunc_a;
                    arg.val = libfuncs_newused((char*)e->sym->value.funcVal->name);
                    break;
                default:
                    arg.type = nil_a;
                    arg.val = 0;
                    break;
            }
            break;

        case constnum_e:
            arg.type = number_a;
            arg.val = consts_newnumber(e->numConst);
            break;

        case conststring_e:
            arg.type = string_a;
            arg.val = consts_newstring(e->strConst);
            break;

        case constbool_e:
            arg.type = bool_a;
            arg.val = e->boolConst;
            break;

        case nil_e:
            arg.type = nil_a;
            arg.val = 0;
            break;

        case programfunc_e:
            if (!e->sym) {
                arg.type = nil_a;
                arg.val = 0;
                break;
            }
            arg.type = userfunc_a;
            arg.val = userfuncs_newfunc(e->sym);
            break;

        case libraryfunc_e:
            if (!e->sym) {
                arg.type = nil_a;
                arg.val = 0;
                break;
            }
            arg.type = libfunc_a;
            arg.val = libfuncs_newused((char*)e->sym->value.funcVal->name);
            break;

        default:
            arg.type = nil_a;
            arg.val = 0;
            break;
    }

    return arg;
}

vmarg make_numberoperand(double val) {
    vmarg arg;
    arg.type = number_a;
    arg.val = consts_newnumber(val);
    return arg;
}

vmarg make_booloperand(unsigned char val) {
    vmarg arg;
    arg.type = bool_a;
    arg.val = val ? 1 : 0;
    return arg;
}

vmarg make_stringoperand(char* val) {
    vmarg arg;
    arg.type = string_a;
    arg.val = consts_newstring(val);
    return arg;
}

void add_incomplete_jump(unsigned instrNo, unsigned iaddress) {
    incomplete_jump* ij = (incomplete_jump*)malloc(sizeof(incomplete_jump));
    if (!ij) {
        fprintf(stderr, "FATAL: Memory allocation failed in add_incomplete_jump\n");
        exit(1);
    }
    
    ij->instrNo = instrNo;
    ij->iaddress = iaddress;
    ij->next = ij_head;
    ij_head = ij;
    ij_total++;
    
}

void patch_incomplete_jumps(void) {
    incomplete_jump* curr = ij_head;
    while (curr) {
        if (curr->iaddress == currQuad) {
            instructions[curr->instrNo].result.val = currInstruction;
        } else {
            instructions[curr->instrNo].result.val = quads[curr->iaddress].taddress;
        }
        curr = curr->next;
    }
}

void generate_ASSIGN(quad* q) {
    instruction instr;
    instr.opcode = assign_v;
    instr.result = make_operand(q->result);
    instr.arg1 = make_operand(q->arg1);
    instr.arg2.type = nil_a; 
    instr.arg2.val = 0;
    instr.srcLine = q->line;
    emit_instruction(&instr);
}

void generate_ADD(quad* q) {
    instruction instr;
    instr.opcode = add_v;
    instr.result = make_operand(q->result);
    instr.arg1 = make_operand(q->arg1);
    instr.arg2 = make_operand(q->arg2);
    instr.srcLine = q->line;
    emit_instruction(&instr);
}

void generate_SUB(quad* q) {
    instruction instr;
    instr.opcode = sub_v;
    instr.result = make_operand(q->result);
    instr.arg1 = make_operand(q->arg1);
    instr.arg2 = make_operand(q->arg2);
    instr.srcLine = q->line;
    emit_instruction(&instr);
}

void generate_MUL(quad* q) {
    instruction instr;
    instr.opcode = mul_v;
    instr.result = make_operand(q->result);
    instr.arg1 = make_operand(q->arg1);
    instr.arg2 = make_operand(q->arg2);
    instr.srcLine = q->line;
    emit_instruction(&instr);
}

void generate_DIV(quad* q) {
    instruction instr;
    instr.opcode = div_v;
    instr.result = make_operand(q->result);
    instr.arg1 = make_operand(q->arg1);
    instr.arg2 = make_operand(q->arg2);
    instr.srcLine = q->line;
    emit_instruction(&instr);
}

void generate_MOD(quad* q) {
    instruction instr;
    instr.opcode = mod_v;
    instr.result = make_operand(q->result);
    instr.arg1 = make_operand(q->arg1);
    instr.arg2 = make_operand(q->arg2);
    instr.srcLine = q->line;
    emit_instruction(&instr);
}

void generate_NEWTABLE(quad* q) {
    instruction instr;
    instr.opcode = tablecreate_v;
    instr.result = make_operand(q->result);
    instr.arg1 = (vmarg){0};
    instr.arg2 = (vmarg){0};
    instr.srcLine = q->line;
    emit_instruction(&instr);
}

void generate_TABLEGETELEM(quad* q) {
    instruction instr;
    instr.opcode = tablegetelem_v;
    instr.result = make_operand(q->result);
    instr.arg1 = make_operand(q->arg1);
    instr.arg2 = make_operand(q->arg2);
    instr.srcLine = q->line;
    emit_instruction(&instr);
}

void generate_TABLESETELEM(quad* q) {
    instruction instr;
    instr.opcode = tablesetelem_v;
    instr.result = make_operand(q->result);
    instr.arg1 = make_operand(q->arg1);
    instr.arg2 = make_operand(q->arg2);
    instr.srcLine = q->line;
    emit_instruction(&instr);
}

void generate_NOP(quad* q) {
    instruction instr;
    instr.opcode = nop_v;
    instr.result = (vmarg){0};
    instr.arg1 = (vmarg){0};
    instr.arg2 = (vmarg){0};
    instr.srcLine = q->line;
    emit_instruction(&instr);
}

void generate_JUMP(quad* q) {
    instruction instr;
    instr.opcode = jump_v;
    instr.result.type = label_a;
    instr.result.val = 0; 
    instr.arg1.type = nil_a;  
    instr.arg1.val = 0;
    instr.arg2.type = nil_a;
    instr.arg2.val = 0;
    instr.srcLine = q->line;
    
    add_incomplete_jump(currInstruction, q->label);
    emit_instruction(&instr);
}

void generate_IF_EQ(quad* q) {
    
    instruction instr;
    instr.opcode = if_eq_v;
    instr.result = (vmarg){label_a, 0};
    instr.arg1 = make_operand(q->arg1);
    instr.arg2 = make_operand(q->arg2);

    
    instr.srcLine = q->line;
    add_incomplete_jump(currInstruction, q->label);
    emit_instruction(&instr);
}

void generate_IF_NOTEQ(quad* q) {
    instruction instr;
    instr.opcode = if_noteq_v;
    instr.result = (vmarg){label_a, 0}; 
    instr.arg1 = make_operand(q->arg1);
    instr.arg2 = make_operand(q->arg2);
    instr.srcLine = q->line;
    
    add_incomplete_jump(currInstruction, q->label);
    emit_instruction(&instr);
}

void generate_IF_GREATER(quad* q) {
    instruction instr;
    instr.opcode = if_greater_v;
    instr.arg1 = make_operand(q->arg1);  
    instr.arg2 = make_operand(q->arg2);  
    instr.result.type = label_a;         
    instr.result.val = 0;                
    instr.srcLine = q->line;
    
    add_incomplete_jump(currInstruction, q->label);
    emit_instruction(&instr);
}

void generate_IF_GREATEREQ(quad* q) {
    instruction instr;
    instr.opcode = if_greatereq_v;
    instr.result = (vmarg){label_a, 0}; 
    instr.arg1 = make_operand(q->arg1);
    instr.arg2 = make_operand(q->arg2);
    instr.srcLine = q->line;
    
    add_incomplete_jump(currInstruction, q->label);
    emit_instruction(&instr);
}

void generate_IF_LESS(quad* q) {
    instruction instr;
    instr.opcode = if_less_v;
    instr.result = (vmarg){label_a, 0}; 
    instr.arg1 = make_operand(q->arg1);
    instr.arg2 = make_operand(q->arg2);
    instr.srcLine = q->line;
    
    add_incomplete_jump(currInstruction, q->label);
    emit_instruction(&instr);
}

void generate_IF_LESSEQ(quad* q) {
    instruction instr;
    instr.opcode = if_lesseq_v;
    instr.result = (vmarg){label_a, 0}; 
    instr.arg1 = make_operand(q->arg1);
    instr.arg2 = make_operand(q->arg2);
    instr.srcLine = q->line;
    
    add_incomplete_jump(currInstruction, q->label);
    emit_instruction(&instr);
}

void generate_NOT(quad* q) {
    instruction instr;
    instr.opcode = not_v;
    instr.result = make_operand(q->result);
    instr.arg1 = make_operand(q->arg1);
    instr.arg2 = (vmarg){nil_a, 0};  // NOT only has one argument
    instr.srcLine = q->line;
    emit_instruction(&instr);
}

void generate_OR(quad* q) {
    instruction instr;
    instr.opcode = or_v;
    instr.result = make_operand(q->result);
    instr.arg1 = make_operand(q->arg1);
    instr.arg2 = make_operand(q->arg2);
    instr.srcLine = q->line;
    emit_instruction(&instr);
}

void generate_AND(quad* q) {
    instruction instr;
    instr.opcode = and_v;  // Just generate a single AND instruction
    instr.result = make_operand(q->result);
    instr.arg1 = make_operand(q->arg1);
    instr.arg2 = make_operand(q->arg2);
    instr.srcLine = q->line;
    emit_instruction(&instr);
}

void generate_PARAM(quad* q) {
    instruction instr;
    instr.opcode = param_v;
    instr.result = (vmarg){0};
    instr.arg1 = make_operand(q->arg1);
    instr.arg2 = (vmarg){0};
    instr.srcLine = q->line;
    emit_instruction(&instr);
}

void generate_CALL(quad* q) {
    instruction instr;
    instr.opcode = call_v;
    instr.result = (vmarg){0};
    instr.arg1 = make_operand(q->arg1);
    instr.arg2 = (vmarg){0};
    instr.srcLine = q->line;
    emit_instruction(&instr);
}

void generate_GETRETVAL(quad* q) {
    instruction instr;
    instr.opcode = getretval_v;
    instr.result = make_operand(q->result);
    instr.arg1 = (vmarg){0};
    instr.arg2 = (vmarg){0};
    instr.srcLine = q->line;
    emit_instruction(&instr);
}

void generate_FUNCSTART(quad* q) {
    instruction instr;
    

    formal_offset = 0;
    local_offset = 0;

    
    instr.opcode = funcstart_v;
    instr.result = make_operand(q->result);
    instr.arg1 = (vmarg){0};
    instr.arg2 = (vmarg){0};
    instr.srcLine = q->line;
    emit_instruction(&instr);
}

void generate_RETURN(quad* q) {
    instruction instr;
    instr.opcode = ret_v;
    instr.result = (vmarg){0};
    instr.arg1 = make_operand(q->arg1);
    instr.arg2 = (vmarg){0};
    instr.srcLine = q->line;
    emit_instruction(&instr);
}

void generate_FUNCEND(quad* q) {
    instruction instr;
    instr.opcode = funcend_v;
    instr.result = make_operand(q->result);
    instr.arg1 = (vmarg){0};
    instr.arg2 = (vmarg){0};
    instr.srcLine = q->line;
    emit_instruction(&instr);
}

void generate_UMINUS(quad* q) {
    instruction instr;
    instr.opcode = mul_v;
    instr.result = make_operand(q->result);
    instr.arg1 = make_operand(q->arg1);
    instr.arg2 = make_numberoperand(-1.0);
    instr.srcLine = q->line;
    emit_instruction(&instr);
}

void generate(void) {
    printf("Starting target code generation...\n");
    printf("Total quads to process: %u\n", currQuad);
    
    for (unsigned int i = 0; i < currQuad; i++) {
        printf("Processing quad %u: opcode=%d\n", i, quads[i].op);
        quads[i].taddress = currInstruction;
        
        if (quads[i].op >= 0 && quads[i].op < sizeof(generators)/sizeof(generators[0])) {
            (*generators[quads[i].op])(&quads[i]);
            printf("Generated instruction %u\n", currInstruction - 1);
        } else {
            printf("Error: Invalid opcode %d in quad %u\n", quads[i].op, i);
        }
    }
    
    printf("Target code generation completed. Total instructions: %u\n", currInstruction);
    patch_incomplete_jumps();
}

void write_text_file(const char* filename) {
    
    FILE* file = fopen(filename, "w");
    if (!file) {
        fprintf(stderr, "Could not open %s for writing\n", filename);
        return;
    }


    // Write magic number with error checking
    if (fprintf(file, "Magic Number: 340200501\n\n") < 0) {
        fprintf(stderr, "Error writing magic number\n");
        fclose(file);
        return;
    }

    // Write string constants safely
    if (fprintf(file, "String Constants [%u]:\n", totalStringConsts) < 0) {
        fprintf(stderr, "Error writing string constants header\n");
        fclose(file);
        return;
    }
    
    for (unsigned int i = 0; i < totalStringConsts; i++) {
        if (stringConsts[i]) {  // Check for NULL
            if (fprintf(file, "%u: \"%s\"\n", i, stringConsts[i]) < 0) {
                fprintf(stderr, "Error writing string constant %u\n", i);
                fclose(file);
                return;
            }
        } else {
            if (fprintf(file, "%u: \"(null)\"\n", i) < 0) {
                fprintf(stderr, "Error writing null string constant %u\n", i);
                fclose(file);
                return;
            }
        }
    }

    // Write number constants
    if (fprintf(file, "\nNumber Constants [%u]:\n", totalNumConsts) < 0) {
        fprintf(stderr, "Error writing number constants header\n");
        fclose(file);
        return;
    }
    
    for (unsigned int i = 0; i < totalNumConsts; i++) {
        if (fprintf(file, "%u: %g\n", i, numConsts[i]) < 0) {
            fprintf(stderr, "Error writing number constant %u\n", i);
            fclose(file);
            return;
        }
    }

    // Write library functions
    if (fprintf(file, "\nLibrary Functions [%u]:\n", totalNamedLibfuncs) < 0) {
        fprintf(stderr, "Error writing library functions header\n");
        fclose(file);
        return;
    }
    
    for (unsigned int i = 0; i < totalNamedLibfuncs; i++) {
        if (namedLibfuncs[i]) {  // Check for NULL
            if (fprintf(file, "%u: %s\n", i, namedLibfuncs[i]) < 0) {
                fprintf(stderr, "Error writing library function %u\n", i);
                fclose(file);
                return;
            }
        }
    }

    // Write user functions
    if (fprintf(file, "\nUser Functions [%u]:\n", totalUserFuncs) < 0) {
        fprintf(stderr, "Error writing user functions header\n");
        fclose(file);
        return;
    }
    
    for (unsigned int i = 0; i < totalUserFuncs; i++) {
        if (userFuncs[i].id) {  // Check for NULL
            if (fprintf(file, "%u: %s (address: %u, locals: %u)\n", 
                       i, userFuncs[i].id, userFuncs[i].address, userFuncs[i].localSize) < 0) {
                fprintf(stderr, "Error writing user function %u\n", i);
                fclose(file);
                return;
            }
        }
    }

    // Write instructions header
    if (fprintf(file, "\nInstructions [%u]:\n", currInstruction) < 0) {
        fprintf(stderr, "Error writing instructions header\n");
        fclose(file);
        return;
    }
    
          const char* vmopcode_strings[] = {
            "assign",       // 0
            "add",          // 1
            "sub",          // 2
            "mul",          // 3
            "div",          // 4
            "mod",          // 5
            "uminus",       // 6
            "jump",         // 7
            "and",          // 8
            "or",           // 9
            "not",          // 10
            "if_eq",        // 11
            "if_noteq",     // 12
            "if_lesseq",    // 13
            "if_greatereq", // 14
            "if_less",      // 15
            "if_greater",   // 16
            "call",         // 17
            "param",        // 18
            "ret",          // 19
            "getretval",    // 20
            "funcstart",    // 21
            "funcend",      // 22
            "tablecreate",  // 23
            "tablegetelem", // 24
            "tablesetelem", // 25
            "nop"           // 26
        };

    const char* vmarg_strings[] = {
        "label", "global", "formal", "local", "number",
        "string", "bool", "nil", "userfunc", "libfunc", "retval"
    };

    for (unsigned int i = 0; i < currInstruction; i++) {
        if (!instructions) {
            fprintf(stderr, "Instructions array is NULL at index %u\n", i);
            break;
        }
        
        instruction* instr = &instructions[i];
        
        // Bounds check for opcode
        if (instr->opcode >= sizeof(vmopcode_strings)/sizeof(vmopcode_strings[0])) {
            fprintf(stderr, "Invalid opcode %d at instruction %u\n", instr->opcode, i);
            continue;
        }
        
        if (fprintf(file, "%u: %s ", i, vmopcode_strings[instr->opcode]) < 0) {
            fprintf(stderr, "Error writing instruction %u\n", i);
            break;
        }
        
        
        fprintf(file, "\n");
    }
    
    fclose(file);
}

void write_binary_file(const char* filename) {
    FILE* file = fopen(filename, "wb");
    if (!file) {
        fprintf(stderr, "Could not open %s for writing\n", filename);
        return;
    }

    unsigned int magic = 340200501;
    fwrite(&magic, sizeof(unsigned int), 1, file);

    // Write string constants
    fwrite(&totalStringConsts, sizeof(unsigned int), 1, file);
    for (unsigned int i = 0; i < totalStringConsts; i++) {
        unsigned int len = strlen(stringConsts[i]) + 1;
        fwrite(&len, sizeof(unsigned int), 1, file);
        fwrite(stringConsts[i], sizeof(char), len, file);
    }

    // Write number constants
    fwrite(&totalNumConsts, sizeof(unsigned int), 1, file);
    fwrite(numConsts, sizeof(double), totalNumConsts, file);

    // Write library functions
    fwrite(&totalNamedLibfuncs, sizeof(unsigned int), 1, file);
    for (unsigned int i = 0; i < totalNamedLibfuncs; i++) {
        unsigned int len = strlen(namedLibfuncs[i]) + 1;
        fwrite(&len, sizeof(unsigned int), 1, file);
        fwrite(namedLibfuncs[i], sizeof(char), len, file);
    }

    // Write user functions
    fwrite(&totalUserFuncs, sizeof(unsigned int), 1, file);
    for (unsigned int i = 0; i < totalUserFuncs; i++) {
        fwrite(&userFuncs[i].address, sizeof(unsigned int), 1, file);
        fwrite(&userFuncs[i].localSize, sizeof(unsigned int), 1, file);
        unsigned int len = strlen(userFuncs[i].id) + 1;
        fwrite(&len, sizeof(unsigned int), 1, file);
        fwrite(userFuncs[i].id, sizeof(char), len, file);
    }

    // Write instructions
    fwrite(&currInstruction, sizeof(unsigned int), 1, file);
    fwrite(instructions, sizeof(instruction), currInstruction, file);

    fclose(file);
}

