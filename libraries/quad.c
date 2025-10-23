#include "quad.h"

//global variables
quad* quads = NULL; //dymamiko pinaka twn quads
unsigned int total = 0; 
unsigned int currQuad = 0;



void emit(iopcode op, expr* arg1, expr* arg2, expr* result, unsigned label, unsigned int line) {
    if (currQuad == total) {
        total += EXPAND_SIZE;
        quads = realloc(quads, total * sizeof(quad));
        if (!quads) {
            fprintf(stderr, "Memory allocation failed in emit()\n");
            exit(1);
        }
    }

/*     if (op == tablegetelem) {
        assert(arg1 && "arg1 is NULL in tablegetelem");
        assert(arg2 && "arg2 is NULL in tablegetelem");
        assert(result && "result is NULL in tablegetelem");
    } */


        // DEBUG checks
/*     if (!result) fprintf(stderr, "WARN: emit got NULL result\n");

    if (op == tablegetelem) {
        if (!arg1) fprintf(stderr, "WARN: tablegetelem arg1 is NULL\n");
        if (!arg2) fprintf(stderr, "WARN: tablegetelem arg2 is NULL\n");
    }
 */

    quads[currQuad].op = op;
    quads[currQuad].arg1 = arg1;
    quads[currQuad].arg2 = arg2;
    quads[currQuad].result = result;
    quads[currQuad].label = label;
    quads[currQuad].line = line;
    
    char* arg1_str = expr_to_string(arg1);
    char* arg2_str = expr_to_string(arg2);
    char* result_str = expr_to_string(result);

    /*printf("EMIT [%u]: %s | arg1=%s | arg2=%s | result=%s | label=%u\n",
        currQuad,
        iopcode_to_string(op),
        strdup(arg1_str),
        arg2_str,
        result_str,
        label
    );*/

    free(arg1_str);
    free(arg2_str);
    free(result_str);    
    currQuad++;
}


int tempcounter = 0;

char* newtempname() {
    char* temp = (char*)malloc(10);
    sprintf(temp, "_t%d", tempcounter++);
    return temp;
}

void resettemp() {
    tempcounter = 0;
}

expr* newexpr(expr_t expr_){
    expr* e = malloc(sizeof(expr));
    if (!e) {
        fprintf(stderr, "Memory allocation failed\n");
        exit(1);
    }
    
    // INITIALIZE ALL FIELDS TO PREVENT SEGFAULTS
    memset(e, 0, sizeof(expr));  // Zero out everything
    
    e->type = expr_;
    e->sym = NULL;
    e->index = NULL;
    e->next = NULL;
    e->numConst = 0;
    e->strConst = NULL;
    e->boolConst = 0;
    return e;
}


tableEntry* newtemp_symboltable() {
    static unsigned temp_counter = 0;  // Make sure this increments properly
    
    char temp_name[32];
    snprintf(temp_name, sizeof(temp_name), "_t%u", temp_counter++);
    
    // Create new symbol entry
    tableEntry* temp = newentry(temp_name, scope, yylineno, GLOBAL);
    
    
    // Insert into symbol table
    SymTable_put(table, temp_name, temp);
    scopelistinsert(&list[scope], temp);
    
    return temp;
}

const char* iopcode_to_string(iopcode op) {
    switch (op) {
        case assign:        return "assign";
        case add:           return "add";
        case sub:           return "sub";
        case mul:           return "mul";
        case divi:          return "div";
        case mod:           return "mod";
        case uminus:        return "uminus";
        case and:           return "and";
        case or:            return "or";
        case not:           return "not";
        case if_eq:         return "if_eq";
        case if_noteq:      return "if_noteq";
        case if_lesseq:     return "if_lesseq";
        case if_greatereq:  return "if_greatereq";
        case if_less:       return "if_less";
        case if_greater:    return "if_greater";
        case call:          return "call";
        case param:         return "param";
        case ret:           return "return";
        case getretval:     return "getretval";
        case funcstart:     return "funcstart";
        case funcend:       return "funcend";
        case tablecreate:   return "tablecreate";
        case tablegetelem:  return "tablegetelem";
        case tablesetelem:  return "tablesetelem";
        case jump:          return "jump";
        default:            return "unknown_iopcode";
    }
}

const char* get_sym_name(struct SymbolTableEntry* sym) {
    if (!sym) return "";

    switch (sym->type) {
        case GLOBAL:
        case LOCAL:
            return sym->value.varVal ? sym->value.varVal->name : "anon_var";
        case FORMAL:
            return sym->value.varVal ? sym->value.varVal->name : "anon_var";
        case USERFUNC:
        case LIBFUNC:
            return sym->value.funcVal ? sym->value.funcVal->name : "anon_func";
        default:
            return "unknown_sym";
    }
}

char* expr_to_string(expr* e) {//deite an den sas aresei to malloc na xrhsimopoihsoyme ena megalo ari8mo gia to result san buffer px[1024]
    if (!e) return strdup(" ");

    char* result = malloc(1024);
    if (!result) {
        fprintf(stderr, "Memory allocation failed in expr_to_string()\n");
        exit(1);
    }

    const char* symname = get_sym_name(e->sym);
    switch (e->type) {
        case var_e:
            snprintf(result, 1024, "%s", symname); break;
        case tableitem_e:
        snprintf(result, 1024, "%s", symname); break;
            /* snprintf(result, 1024, "%s[%s]", 
                    symname ? symname : "<?>",
                    e->index ? expr_to_string(e->index) : "<?>");
            break; */
        case programfunc_e:
            snprintf(result, 1024, "func(%s)", symname); break;
        case libraryfunc_e:
            snprintf(result, 1024, "lib(%s)", symname); break;
        case constnum_e:
            snprintf(result, 1024, "%.2f", e->numConst); break;
        case constbool_e:
            snprintf(result, 1024, "%s", e->boolConst ? "true" : "false"); break;
        case conststring_e:
            snprintf(result, 1024, "\"%s\"", e->strConst); break;
        case nil_e:
            snprintf(result, 1024, "nil"); break;
        default:
            snprintf(result, 1024, "%s", symname); break; 
    }

    return result;
}
unsigned int nextquad() {
    return currQuad;
}

void patchlabel(unsigned int quad, unsigned int label) {
    if (quad >= currQuad) {
        fprintf(stderr, "Error: Attempt to patch a future quad (quad %u)\n", quad);
        return;
    }
    printf("PATCH: quad[%u] -> %u\n", quad, label);
    quads[quad].label = label;
}



void print_quads(const char* filename) {
    FILE* file = fopen(filename, "w");
    if (!file) {
        fprintf(stderr, "Could not open file %s for writing\n", filename);
        return;
    }

    fprintf(file, "%-6s %-12s %-12s %-12s %-12s %-6s\n",
            "quad#", "opcode", "result", "arg1", "arg2", "label");
    fprintf(file, "-------------------------------------------------------------\n");

    for (unsigned int i = 0; i < currQuad; ++i) {
        quad q = quads[i];

        char* res_str  = expr_to_string(q.result);
        char* arg1_str = expr_to_string(q.arg1);
        char* arg2_str = expr_to_string(q.arg2);
/*         char* res_str  = q.result ? expr_to_string(q.result) : strdup("");
        char* arg1_str = q.arg1   ? expr_to_string(q.arg1)   : strdup("");
        char* arg2_str = q.arg2   ? expr_to_string(q.arg2)   : strdup(""); */


        fprintf(file, "%-6u %-12s %-12s %-12s %-12s",
                i ,
                iopcode_to_string(q.op),
                res_str? res_str:" ",
                arg1_str? arg1_str:" ",
                arg2_str?arg2_str:" ");

        if (q.label != 0)
            fprintf(file, " %-6u", q.label);
        else
            fprintf(file, " %-6s", "");

        fprintf(file, "\n");

        free(res_str);
        free(arg1_str);
        free(arg2_str);
    }

    fclose(file);
}
 

expr* newexpr_constnum(double n) {
    expr* e = newexpr(constnum_e);
    e->numConst = n;
    return e;
}

expr* newexpr_conststring(char* s) {
    expr* e = newexpr(conststring_e);
    e->strConst = strdup(s); 
    e->sym=NULL;
    return e;
}

expr* newexpr_constbool(unsigned char b) {
    expr* e = newexpr(constbool_e);
    e->boolConst = !!b; // Ensure it's 0 or 1
    return e;
}

void make_stmt(stmt_t* s) {
    s->breaklist = NULL;
    s->contlist = NULL;
}

unsigned* newlist(unsigned i) {
    unsigned* list = malloc(sizeof(unsigned) * 2);
    list[0] = i;
    list[1] = ENDLIST;
    return list;
}

unsigned* mergelist(unsigned* l1, unsigned* l2) {
    if (!l1) return l2;
    if (!l2) return l1;

    int size1 = 0;
    while (l1[size1] != ENDLIST) ++size1;
    int size2 = 0;
    while (l2[size2] != ENDLIST) ++size2;

    unsigned* newlist = malloc(sizeof(unsigned) * (size1 + size2 + 1));
    for (int i = 0; i < size1; ++i) newlist[i] = l1[i];
    for (int i = 0; i < size2; ++i) newlist[size1 + i] = l2[i];
    newlist[size1 + size2] = ENDLIST;

    free(l1);
    free(l2);
    return newlist;
}

void patchlist(unsigned* list, unsigned label) {
    int i = 0;
    while (list[i] != ENDLIST) {
        patchlabel(list[i], label);
        i++;
    }
}


expr* emit_iftableitem(expr* e) {
    if (e->type != tableitem_e)
        return e;

    expr* result = newexpr(var_e);
    result->sym = newtemp_symboltable();

   // printf("11DEBUG: emit_iftableitem: e->sym = %s\n", e->sym ? e->sym->value.varVal->name
 //: "NULL");
    //printf("11DEBUG: emit_iftableitem: index = %s\n", e->index ? expr_to_string(e->index) : "NULL");


    emit(tablegetelem, e, e->index, result, 0, yylineno);

    return result;
}

expr* member_item(expr* owner, const char* name) {
    if (!owner) {
        fprintf(stderr, "ERROR: member_item got NULL owner\n");
        exit(1);
    }

    expr* item = newexpr(tableitem_e);
    item->sym = owner->sym;
    
    expr* index = newexpr(conststring_e);
    index->strConst = strdup(name);
    index->sym = NULL;
    item->index = index;
    
    return item;
}


expr* reverse_expr_list(expr* list) {
    expr* prev = NULL;
    expr* current = list;
    expr* next = NULL;
    
    while (current != NULL) {
        next = current->next;
        current->next = prev;
        prev = current;
        current = next;
    }
    
    return prev;
}

expr* make_call(expr* lv, expr* elist) {
    expr* func = emit_iftableitem(lv);

    // Reverse the parameter list to get correct emission order
    expr* reversed_elist = reverse_expr_list(elist);

    expr* arg = reversed_elist;
    while (arg) {
        emit(param, arg, NULL, NULL, 0, yylineno);
        arg = arg->next;
    }

    emit(call, func, NULL, NULL, 0, yylineno);

    expr* result = newexpr(var_e);
    result->sym = newtemp_symboltable();

    emit(getretval, NULL, NULL, result, 0, yylineno);

    return result;
}

unsigned int istempname(const char* name) {
    return name && name[0] == '_' && name[1] == 't';
}
unsigned int isfunctempname(const char* name) {
    return name && name[0] == '$';
}
unsigned int istempexpr(expr* e) {
    return e && e->sym && istempname(get_sym_name(e->sym));
}
