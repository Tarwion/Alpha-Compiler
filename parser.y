%{
        #include <stdio.h>
        #include <stdlib.h>
        #include "libraries/symtable.h"
        #include "libraries/quad.h"
        #include "libraries/scope.h"
        #include "libraries/targetcode.h"

        extern FILE *yyin;
        extern int yylex();
        extern int yylineno;
        void print(char *);
        char* get_expr_name(expr* e);
        int yyerror(char*);
        void increase_scope_capacity(void);
        void push_scopeoffset(int offset);
        int pop_scopeoffset(void);
        int top_scopeoffset(void);
        SymTable_T table;
        int scope=0;
        scopelist** list = NULL;
        int list_capacity = 0;
        int orisma_flag=0;
        int nn_fun=0;
        int in_func=0;
        int in_loop=0;
        int member=0;
        int scopeoffsetStack[SCOPEOFFSETSTACK_SIZE];
        int scopeoffsetStackTop = -1;
        int current_function_param_count = 0;
        unsigned jump_to_exit;
        // Return jumps management
        typedef struct returnlist {
                unsigned quad_number;
                struct returnlist* next;
        } returnlist_t;

        returnlist_t* current_function_returns = NULL;

        // Function declarations for return jumps
        void add_return_jump(unsigned quad_num);
        void patch_return_jumps(unsigned target_label);
        void clear_return_list(void);


%}      


%union {
        char*strVal;
        int intVal;
        float floatVal;
        tableEntry* tableEntryVal;
        expr* ExprVal;
        unsigned quadlabel;
        stmt_t stmtval;
        struct for_stmt forVal;
        callinfo* callval;
};

%token <strVal> T_STRING "string" ;
%token <intVal> T_INT "int" ;
%token <floatVal> T_DECIMAL "float" ;
%token<strVal> T_ID;


%token T_LEFTBRACKET "{" ;
%token T_RIGHTBRACKET "}" ;
%token T_LEFTBRACE "[";
%token T_RIGHTBRACE "]";
%token T_LEFTPARENTHESIS "(";
%token T_RIGHTPARENTHESIS ")";

%token T_SEMICOLON ";";
%token T_COMMA ",";
%token T_COLON ":";
%token T_2COLON "::";
%token T_DOT ".";
%token T_2DOT "..";

%token T_IF "if";
%token T_ELSE "else";
%token T_WHILE "while";
%token T_FOR "for";
%token T_FUNCTION "function" ;
%token T_RETURN "return";
%token T_BREAK "break";
%token T_CONTINUE "continue";
%token T_AND "and";
%token T_NOT "not";
%token T_OR "or";
%token T_LOCAL "local" ;
%token T_TRUE "true";
%token T_FALSE "false";
%token T_NIL "nil";

%token T_SET "=";
%token T_PLUS "+";
%token T_MINUS "-";
%token T_MULTIPLICATION "*";
%token T_DIVISION "/";
%token T_MOD "%";
%token T_EQUALS "==" ;
%token T_UNEQUAL "!=";
%token T_PLUS1 "++";
%token T_MINUS1 "--";
%token T_MORETHAN ">";
%token T_LESSTHAN "<";
%token T_MORETHANEQUAL ">=" ;
%token T_LESSTHANEQUAL "<=";

%token T_MULTI_LINE_COMMENT "/**/" ;
%token T_NESTERD_MULTI_LINE_COMMENT "/* /**/ */" ;
%token T_SINGLE_LINE_COMMENT "//";
%token T_EOF 0;

/*orismos proteraiothtwn kai prosetairistikothtas */

%right  T_SET;
%left  T_OR;
%left  T_AND;
%nonassoc  T_EQUALS  T_UNEQUAL;
%nonassoc  T_MORETHAN  T_MORETHANEQUAL  T_LESSTHAN  T_LESSTHANEQUAL;
%right  T_MINUS;
%left  T_PLUS;
%left  T_MULTIPLICATION  T_DIVISION  T_MOD;
%right  T_NOT  T_PLUS1  T_MINUS1 ;
%nonassoc UMINUS;
%left  T_DOT  T_2DOT;
%left  T_LEFTBRACE T_RIGHTBRACE;
%left  T_LEFTPARENTHESIS T_RIGHTPARENTHESIS ;


%type<ExprVal> lvalue;
%type<ExprVal> expr
%type<ExprVal> term
%type<ExprVal> assignexpr
%type<ExprVal> primary
%type<ExprVal> member // expr
%type<ExprVal> call   // expr
%type<callval> callsuffix
%type<callval> normcall
%type<callval> methodcall
%type<ExprVal> elist    //expr
%type<ExprVal> objectdef //expr
%type<ExprVal> indexed   //expr
%type<ExprVal> indexedelem //expr??
%type block
%type<ExprVal> const
%type returnstmt
%type<strVal> funcname
%type<tableEntryVal>  funcdef funcprefix 
%type<intVal> funcbody
%type<intVal> funcargs
%type<intVal> idlist 
%type <quadlabel> ifprefix
%type <quadlabel> elseprefix
%type <stmtval> stmt statements
%type<stmtval> whilestmt
%type<intVal> whilestart whilecond
%type<intVal> M N
%type<stmtval> forstmt
%type<forVal> forprefix
%type <stmtval> block



/*%token <strval> T_EOF 0             "end of file"*/
%start program

%%
program: {print("program: empty");}
        | statements{print("program: statements");} ;

statements : statements stmt {
                resettemp();
                print("statements: statements stmt");
                make_stmt(&$$);
                $$ . breaklist = mergelist($1.breaklist, $2.breaklist);
                $$ . contlist  = mergelist($1.contlist, $2.contlist);
                }
        | stmt {
                print("statements: stmt");
                $$ = $1;
                }

stmt: expr T_SEMICOLON {
        print("stmt: expr;");
        make_stmt(&$$);
        
    }
    | whilestmt {
        print("stmt: whilestmt");
        $$ = $1; 
    }
| ifprefix stmt {
    patchlabel($1, nextquad());
    $$ = $2;
}
| ifprefix stmt elseprefix stmt {
    patchlabel($1, $3 + 1);
    patchlabel($3, nextquad());
    make_stmt(&$$);
    $$.breaklist = mergelist($2.breaklist, $4.breaklist);
    $$.contlist  = mergelist($2.contlist,  $4.contlist);
}
    | forstmt {
        print("stmt: forstmt");
        make_stmt(&$$); 
    }
    | returnstmt {
        print("stmt: returnstmt");
        make_stmt(&$$);
    }
    | T_BREAK T_SEMICOLON {
        print("stmt: break");
        make_stmt(&$$);
        $$ . breaklist = newlist(nextquad());
        $$ . contlist = NULL;
        emit(jump, NULL, NULL, NULL, 0, yylineno);
    }
    | T_CONTINUE T_SEMICOLON {
        print("stmt: continue");
        make_stmt(&$$);
        $$.breaklist = NULL;
        $$.contlist = newlist(nextquad());
        emit(jump, NULL, NULL, NULL, 0, yylineno);
    }
    | block {
        
        print("stmt: block");
        make_stmt(&$$);
        $$.breaklist = $1.breaklist;
        $$.contlist  = $1.contlist; 
         

    }
    | funcdef {
        print("stmt: funcdef");
        make_stmt(&$$);
    }
    | T_SEMICOLON {
        print("stmt: ;");
        make_stmt(&$$);
    }
;

expr : assignexpr  {
        print("expr: assignexpr");
    
    
    if($1->type == tableitem_e){
        expr* tmp = newexpr(var_e);
        tmp->sym = newtemp_symboltable();

        
        // Pass the table symbol and index separately
        expr* table_expr = newexpr(var_e);
        table_expr->sym = $1->sym;  // Get the table symbol from tableitem
        
        emit(tablegetelem, table_expr, $1->index, tmp, 0, yylineno);
        $$ = tmp;
    }else{
        expr* tmp = newexpr(var_e);
        tmp->sym = newtemp_symboltable();
        
        emit(assign, $1, NULL, tmp, 0, yylineno);
        $$ = tmp;
    }
    
}
        |term {
                print("expr: term");
                if ($1->type == tableitem_e) {
                        expr* tmp = newexpr(var_e);
                        tmp->sym = newtemp_symboltable();
                        emit(tablegetelem, $1, $1->index, tmp,0, yylineno);
                        $$ = tmp;
                } else {
                        $$ = $1;
                }
                }
        | expr T_PLUS expr {
                print("expr: expr + expr");
                $$=newexpr(arithexpr_e);
                $$->sym=newtemp_symboltable();
                emit(add,$1,$3,$$,0,yylineno);
                }
        | expr T_MINUS expr {
                print("expr: expr - expr");
                $$=newexpr(arithexpr_e);
                $$->sym=newtemp_symboltable();
                emit(sub,$1,$3,$$,0,yylineno);
                }
        | expr T_MULTIPLICATION expr {
                print("expr: expr * expr");
                $$=newexpr(arithexpr_e);
                $$->sym=newtemp_symboltable();
                emit(mul,$1,$3,$$,0,yylineno);                
                }
        | expr T_DIVISION expr {print("expr: expr / expr");
                $$=newexpr(arithexpr_e);
                $$->sym=newtemp_symboltable();
                emit(divi,$1,$3,$$,0,yylineno);
                }
        | expr T_MOD expr {
                print("expr: expr \% expr");
                $$=newexpr(arithexpr_e);
                $$->sym=newtemp_symboltable();
                emit(mod,$1,$3,$$,0,yylineno);
                }
        | expr T_MORETHAN expr {
                $$ = newexpr(boolexpr_e);
                $$->sym = newtemp_symboltable();
                
                emit(if_greater, $1, $3, NULL, nextquad() + 2, yylineno);  
                emit(jump, NULL, NULL, NULL, nextquad() + 3, yylineno);    
                emit(assign, newexpr_constbool(1), NULL, $$, 0, yylineno); 
                emit(jump, NULL, NULL, NULL, nextquad() + 2, yylineno);    
                emit(assign, newexpr_constbool(0), NULL, $$, 0, yylineno); 
        }

        | expr T_MORETHANEQUAL expr {
                print("expr: expr >= expr");
                $$ = newexpr(boolexpr_e);
                $$->sym = newtemp_symboltable();
                
                emit(if_greatereq, $1, $3, NULL, nextquad() + 2, yylineno);  
                emit(jump, NULL, NULL, NULL, nextquad() + 3, yylineno);       
                emit(assign, newexpr_constbool(1), NULL, $$, 0, yylineno);    
                emit(jump, NULL, NULL, NULL, nextquad() + 2, yylineno);       
                emit(assign, newexpr_constbool(0), NULL, $$, 0, yylineno);    
                }
        | expr T_LESSTHAN expr {
                print("expr: expr < expr");
                $$ = newexpr(boolexpr_e);
                $$->sym = newtemp_symboltable();

                emit(if_less, $1, $3, NULL, nextquad() + 2, yylineno);     
                emit(jump, NULL, NULL, NULL, nextquad() + 3, yylineno);    
                emit(assign, newexpr_constbool(1), NULL, $$, 0, yylineno); 
                emit(jump, NULL, NULL, NULL, nextquad() + 2, yylineno);    
                emit(assign, newexpr_constbool(0), NULL, $$, 0, yylineno); 
        }
        | expr T_LESSTHANEQUAL expr {
                print("expr: expr <= expr");
                $$ = newexpr(boolexpr_e);
                $$->sym = newtemp_symboltable();

                emit(if_lesseq, $1, $3, NULL, nextquad() + 2, yylineno);     
                emit(jump, NULL, NULL, NULL, nextquad() + 3, yylineno);       
                emit(assign, newexpr_constbool(1), NULL, $$, 0, yylineno);    
                emit(jump, NULL, NULL, NULL, nextquad() + 2, yylineno);       
                emit(assign, newexpr_constbool(0), NULL, $$, 0, yylineno);    
                }
        | expr T_EQUALS expr {
                print("expr: expr == expr");
                $$ = newexpr(boolexpr_e);
                $$->sym = newtemp_symboltable();

                emit(if_eq, $1, $3, NULL, nextquad() + 2, yylineno);      
                emit(jump, NULL, NULL, NULL, nextquad() + 3, yylineno);    
                emit(assign, newexpr_constbool(1), NULL, $$, 0, yylineno); 
                emit(jump, NULL, NULL, NULL, nextquad() + 2, yylineno);    
                emit(assign, newexpr_constbool(0), NULL, $$, 0, yylineno); 
        }
        | expr T_UNEQUAL expr {
                print("expr: expr != expr");
                $$ = newexpr(boolexpr_e);
                $$->sym = newtemp_symboltable();

                emit(if_noteq, $1, $3, NULL, nextquad() + 2, yylineno);    
                emit(jump, NULL, NULL, NULL, nextquad() + 3, yylineno);     
                emit(assign, newexpr_constbool(1), NULL, $$, 0, yylineno);  
                emit(jump, NULL, NULL, NULL, nextquad() + 2, yylineno);     
                emit(assign, newexpr_constbool(0), NULL, $$, 0, yylineno);  
        }
        | expr T_AND expr {
                print("expr: expr && expr");
                $$ = newexpr(boolexpr_e);
                $$->sym = newtemp_symboltable();
                emit(and, $1, $3, $$, 0, yylineno);  
        }

        | expr T_OR expr {
                print("expr: expr || expr");
                $$ = newexpr(boolexpr_e);
                $$->sym = newtemp_symboltable();
                emit(or, $1, $3, $$, 0, yylineno);   
        }
        ;
term : T_LEFTPARENTHESIS expr T_RIGHTPARENTHESIS {print("term: (expr)");$$ = $2;}
        |T_MINUS expr %prec UMINUS{
                print("term: -expr");
                $$=newexpr(arithexpr_e);
                $$->sym=newtemp_symboltable();
                emit(uminus,$2,NULL,$$,0,yylineno);
                }
        | T_NOT expr {
                print("term: !expr");
                $$=newexpr(boolexpr_e);
                $$->sym=newtemp_symboltable();
                $$->is_not_result = 1;
                emit(not,$2,NULL,$$,0,yylineno);

        }
// ΑΝΤΙΚΑΤΑΣΤΗΣΤΕ ΤΟ lvalue++ RULE:

| lvalue T_PLUS1 {
    if (libraryfuncheck(get_expr_name($1)) || existsasfunc(list, get_expr_name($1), list_capacity)) {
        char msg[100] = "Functions cannot be used as lvalue: ";
        strcat(msg, get_expr_name($1));
        yyerror(msg);
    }

    print("term: lvalue++");

    expr* one = newexpr(constnum_e);
    one->numConst = 1;
    one->sym = NULL;

    expr* temp = newexpr(var_e);
    temp->sym = newtemp_symboltable();

    // **ΚΡΙΣΙΜΟΣ ΕΛΕΓΧΟΣ ΠΟΥ ΛΕΙΠΕΙ:**
    if ($1->type == tableitem_e) {
        // Για table elements όπως self.next++
        expr* val = emit_iftableitem($1);               // Get current value από self.next
        emit(assign, val, NULL, temp, 0, yylineno);     // Store old value
        emit(add, val, one, val, 0, yylineno);          // Increment the value
        emit(tablesetelem, val, $1->index, $1, 0, yylineno); // Update self.next = new_value
    } else {
        // Για απλές μεταβλητές
        emit(assign, $1, NULL, temp, 0, yylineno);      // temp = a (old)
        emit(add, $1, one, $1, 0, yylineno);            // a = a + 1
    }

    $$ = temp;  // Return old value
}

// ΑΝΤΙΚΑΤΑΣΤΗΣΤΕ ΤΟ ++lvalue RULE:

| T_PLUS1 lvalue {
    if (libraryfuncheck(get_expr_name($2)) || existsasfunc(list, get_expr_name($2), list_capacity)) {
        char msg[100] = "Functions cannot be used as lvalue: ";
        strcat(msg, get_expr_name($2));
        yyerror(msg);
    }

    print("term: ++lvalue");

    expr* one = newexpr(constnum_e);
    one->numConst = 1;
    one->sym = NULL;

    // **ΚΡΙΣΙΜΟΣ ΕΛΕΓΧΟΣ ΠΟΥ ΛΕΙΠΕΙ:**
    if ($2->type == tableitem_e) {
        // Για table elements όπως ++self.next  
        expr* val = emit_iftableitem($2);               // Get current value από self.next
        emit(add, val, one, val, 0, yylineno);          // Increment the value
        emit(tablesetelem, val, $2->index, $2, 0, yylineno); // Update self.next = new_value
        
        $$ = val;  // Return new value
    } else {
        // Για απλές μεταβλητές
        emit(add, $2, one, $2, 0, yylineno);            // a = a + 1
        
        $$ = newexpr(var_e);
        $$->sym = newtemp_symboltable();
        emit(assign, $2, NULL, $$, 0, yylineno);        // temp = a (new)
    }
}

// ΑΝΤΙΚΑΤΑΣΤΗΣΤΕ ΤΟ --lvalue RULE:

| T_MINUS1 lvalue {
    if (libraryfuncheck(get_expr_name($2)) || existsasfunc(list, get_expr_name($2), list_capacity)) {
        char msg[100] = "Functions cannot be used as lvalue: ";
        strcat(msg, get_expr_name($2));
        yyerror(msg);
    }

    print("term: --lvalue");

    expr* one = newexpr(constnum_e);
    one->numConst = 1;
    one->sym = NULL;

    // **ΚΡΙΣΙΜΟΣ ΕΛΕΓΧΟΣ ΠΟΥ ΛΕΙΠΕΙ:**
    if ($2->type == tableitem_e) {
        // Για table elements όπως --self.next
        expr* val = emit_iftableitem($2);               // Get current value από self.next
        emit(sub, val, one, val, 0, yylineno);          // Decrement the value
        emit(tablesetelem, val, $2->index, $2, 0, yylineno); // Update self.next = new_value
        
        $$ = val;  // Return new value
    } else {
        // Για απλές μεταβλητές
        emit(sub, $2, one, $2, 0, yylineno);            // a = a - 1
        
        $$ = newexpr(var_e);
        $$->sym = newtemp_symboltable();
        emit(assign, $2, NULL, $$, 0, yylineno);        // temp = a (new)
    }
}

// ΑΝΤΙΚΑΤΑΣΤΗΣΤΕ ΤΟ lvalue-- RULE:

| lvalue T_MINUS1 {
    if (libraryfuncheck(get_expr_name($1)) || existsasfunc(list, get_expr_name($1), list_capacity)) {
        char msg[100] = "Functions cannot be used as lvalue: ";
        strcat(msg, get_expr_name($1));
        yyerror(msg);
    }

    print("term: lvalue--");

    expr* one = newexpr(constnum_e);
    one->numConst = 1;
    one->sym = NULL;

    expr* temp = newexpr(var_e);
    temp->sym = newtemp_symboltable();

    // **ΚΡΙΣΙΜΟΣ ΕΛΕΓΧΟΣ ΠΟΥ ΛΕΙΠΕΙ:**
    if ($1->type == tableitem_e) {
        // Για table elements όπως self.next--
        expr* val = emit_iftableitem($1);               // Get current value από self.next
        emit(assign, val, NULL, temp, 0, yylineno);     // Store old value
        emit(sub, val, one, val, 0, yylineno);          // Decrement the value
        emit(tablesetelem, val, $1->index, $1, 0, yylineno); // Update self.next = new_value
    } else {
        // Για απλές μεταβλητές
        emit(assign, $1, NULL, temp, 0, yylineno);      // temp = a (old)
        emit(sub, $1, one, $1, 0, yylineno);            // a = a - 1
    }

    $$ = temp;  // Return old value
}



        | primary {print("term: primary");
                if ($1->type == tableitem_e) {
                        expr* tmp = newexpr(var_e);
                        tmp->sym = newtemp_symboltable();
                        expr* table = newexpr(var_e);
                        table->sym = $1->sym;
                        emit(tablegetelem, table, $1->index, tmp, 0, yylineno);
                        $$ = tmp;
                } else {
                $$ = $1;
                }}
        ;

assignexpr : lvalue T_SET expr {
        print("assignexpr: lvalue = expr");
        if ( member ) member=0;         
        if($1->type==tableitem_e){
                 emit(tablesetelem, $3, $1->index, $1, 0, yylineno);
                 $$ = $1;
        }else{
                emit(assign, $3, NULL, $1,0, yylineno);  
                $$ = $1;
        }

}
        ;

primary : lvalue {print("primary: lvalue");$$=$1;}
        | call {print("primary: call");$$ = $1;}
        | objectdef {print("primary: objectdef");$$ = $1;}
        | T_LEFTPARENTHESIS funcdef T_RIGHTPARENTHESIS {print("primary: (funcdef)");$$ = newexpr(programfunc_e);
    $$->sym = $2;}
        | const {print("primary: const");$$=$1;}
        ;
lvalue : T_ID { print("lvalue: ID"); 

        tableEntry *temp = scopelookup(list,scope,$1);
        
        if ( !temp  ){
                if(scope==0){
                        temp=newentry($1,scope,yylineno,GLOBAL);
                }else{
                        temp=newentry($1,scope,yylineno,LOCAL); 
                }
                scopelistinsert(&list[scope],temp);
                SymTable_put(table,$1,temp);
        } 
        $$ = newexpr(var_e);
        $$->sym = temp;
                               
        }
        | T_LOCAL T_ID { 
        print("lvalue:local id"); 
        tableEntry *temp = scopelookup(list,scope,$2);

        if(libraryfuncheck($2)){
                //tolower case
                char msg[50] ="Name already exists as a library function: "; 
                char*error=strcat(msg,$2);
                yyerror(error);
        }else if ( !temp  ){
                if(scope==0){
                        temp=newentry($2,scope,yylineno,GLOBAL);
                }else{
                        temp=newentry($2,scope,yylineno,LOCAL); 
                }
                scopelistinsert(&list[scope],temp);
                SymTable_put(table,$2,temp);
                $$ = newexpr(var_e);
                $$->sym = temp;
        }else{
                if(scope==0){
                        temp=newentry($2,scope,yylineno,GLOBAL);
                }else{
                        temp=newentry($2,scope,yylineno,LOCAL); 
                }
                SymTable_put(table,$2,temp);
                scopelistinsert(&list[scope],temp);
                $$ = newexpr(var_e);
                $$->sym = temp;
        }
        }

        | T_2COLON T_ID {
        print("lvalue: ::id");

        tableEntry* temp = scopelookup(list, 0, $2); 

        if (!temp) {
                char msg[128];
                snprintf(msg, sizeof(msg), "No global variable or function named '%s' exists", $2);
                yyerror(msg);
                YYABORT;  
        }


        $$ = newexpr(var_e);
        $$->sym = temp;
        }

        | member {
                print("lvalue: member");
        }
        ;
member : lvalue T_DOT T_ID {
               member=1;
    print("member: lvalue.id");
    
    // For dot access, we need to resolve the base if it's a tableitem
    expr* base = $1;
    if (base->type == tableitem_e) {
        // This means we have something like (table[key]).property
        // We need to first get the value from table[key]
        expr* temp = newexpr(var_e);
        temp->sym = newtemp_symboltable();
        emit(tablegetelem, base, base->index, temp, 0, yylineno);
        base = temp;
    }
    
    // Create string index
    expr* index = newexpr(conststring_e);
    index->strConst = strdup($3);
    index->sym = NULL;
    
    // Create new tableitem
    expr* t = newexpr(tableitem_e);
    t->sym = base->sym;
    t->index = index;
    
    $$ = t;
        }
        | lvalue T_LEFTBRACE expr T_RIGHTBRACE {
          member=1;
    print("member: lvalue[expr]");
    
    // For array access, we need to resolve the base if it's a tableitem
    expr* base = $1;
    if (base->type == tableitem_e) {
        // This means we have something like (obj.property)[index]
        // We need to first get the value from obj.property
        expr* temp = newexpr(var_e);
        temp->sym = newtemp_symboltable();
        emit(tablegetelem, base, base->index, temp, 0, yylineno);
        base = temp;
    }
    
    // Create new tableitem for array access
    expr* t = newexpr(tableitem_e);
    t->sym = base->sym;
    t->index = $3;
    
    $$ = t;
        }
        | call T_DOT T_ID {member=1;
                member=1;
    print("member: call.id");
    
    // Create the string index expression
    expr* index = newexpr(conststring_e);
    index->strConst = strdup($3);
    index->sym = NULL;
    
    // For call.id, we need to get the result of the call first
    expr* t = newexpr(tableitem_e);
    t->sym = $1->sym;  // Result of the call
    t->index = index;
    
    $$ = t;
        }
        | call T_LEFTBRACE expr T_RIGHTBRACE {
             member=1;
    print("member: call[expr]");
    
    expr* t = newexpr(tableitem_e);
    t->sym = $1->sym;  // Result of the call
    t->index = $3;
    
    $$ = t;
        }
        ;
call : call T_LEFTPARENTHESIS elist T_RIGHTPARENTHESIS {
                print("call: call(elist)");
                $$ = newexpr(var_e);
                $$->sym = newtemp_symboltable();
                
                expr* arg = $3;
                
                $$ = make_call($1, $3);
        }
| lvalue callsuffix {
    print("call: lvalue callsuffix");

    expr* lv = $1;

    if (!lv->sym) {
        yyerror("Undefined function");
        $$ = newexpr(var_e);
        $$->sym = newtemp_symboltable();
    } else {
        if ($2->method) {
            // For method calls: obj.method(args) becomes method(obj, args)
            
            // First, get the object (resolve if it's a tableitem)
            expr* obj = emit_iftableitem(lv);
            
            // Then get the method from the object
            expr* method = member_item(obj, $2->name);
            method = emit_iftableitem(method);

            // Create new parameter list with object as SECOND parameter
            // The first parameter should be the method arguments
            expr* obj_param = newexpr(var_e);
            obj_param->sym = obj->sym;
            obj_param->index = obj->index;
            obj_param->numConst = obj->numConst;
            obj_param->strConst = obj->strConst ? strdup(obj->strConst) : NULL;
            obj_param->boolConst = obj->boolConst;
            obj_param->next = NULL;
            
            // Append object to the end of parameter list
            if ($2->elist) {
        obj_param->next = $2->elist;  // Object goes FIRST
        $$ = make_call(method, obj_param);
    } else {
        obj_param->next = NULL;
        $$ = make_call(method, obj_param);
    }
        } else {
            // Normal function call
            $$ = make_call(lv, $2->elist);
        }
    }
}





        | T_LEFTPARENTHESIS  funcdef T_RIGHTPARENTHESIS T_LEFTPARENTHESIS elist T_RIGHTPARENTHESIS {
                print("call: (funcdef)(elist)");
                $$ = newexpr(var_e);
                $$->sym = newtemp_symboltable();
                
                expr* arg = $5;
                
                expr* func_expr = newexpr(programfunc_e);
                func_expr->sym = $2;  

                $$ = make_call(func_expr, $5);
                }
        ;
callsuffix : normcall {print("callsuffix: normcall");$$ = $1;}
        | methodcall {print("callsuffix: methodcall");$$ = $1;}
        ;
normcall : T_LEFTPARENTHESIS elist T_RIGHTPARENTHESIS {print("normcall: (elist)");        
        $$ = malloc(sizeof(callinfo));
        $$->elist = $2;
        $$->method = 0;
        $$->name = NULL;}
        ;
methodcall :T_2DOT T_ID T_LEFTPARENTHESIS elist T_RIGHTPARENTHESIS  {print("methodcall: .id(elist)");
        $$ = malloc(sizeof(callinfo));
        $$->elist = $4;
        $$->method = 1;
        $$->name = strdup($2);;}
        ;

elist : /* empty */ { $$ = NULL; }
      | elist T_COMMA expr {
            if ($1 == NULL) {
                $$ = $3;
                $$->next = NULL;
            } else {
                expr* last = $1;
                while (last && last->next) {
                    last = last->next;
                }
                if (last) {
                    last->next = $3;
                }
                $3->next = NULL;  
                $$ = $1;
        
            }
        
        }
        |expr {
                print("elist: expr");
            $$ = $1; 
            $$->next = NULL;
                }
        ;



objectdef : T_LEFTBRACE elist T_RIGHTBRACE  {
        print("objectdef: {elist}");
    $$ = newexpr(newtable_e);  // CHANGED: was var_e, now newtable_e
    $$->sym = newtemp_symboltable();
   

   
    emit(tablecreate, NULL, NULL, $$, 0, yylineno);
    expr* curr = $2;
    int i = 0;
    while (curr) {

       
        expr* index = newexpr(constnum_e);
        index->numConst = i++;
        index->sym = NULL;
       
        emit(tablesetelem, curr, index, $$, 0, yylineno);
        curr = curr->next;
    
    }
        }|T_LEFTBRACE indexed T_RIGHTBRACE  {
                print("objectdef: [indexed]");
                $$ = newexpr(var_e);
                $$->sym = newtemp_symboltable();
                emit(tablecreate, NULL, NULL, $$, 0, yylineno);

                expr* curr = $2;
                while (curr) {
                        expr* value_expr = NULL;
            if (curr->type == constnum_e) {
                value_expr = newexpr(constnum_e);
                value_expr->numConst = curr->numConst;
                value_expr->sym = NULL;
            } else if (curr->type == conststring_e) {
                value_expr = newexpr(conststring_e);
                value_expr->strConst = strdup(curr->strConst);
                value_expr->sym = NULL;
            } else if (curr->type == constbool_e) {
                value_expr = newexpr(constbool_e);
                value_expr->boolConst = curr->boolConst;
                value_expr->sym = NULL;
            } else if (curr->sym) {
                value_expr = newexpr(var_e);
                value_expr->sym = curr->sym;
            } else {
                // Handle case where we have a complex expression
                value_expr = curr;  // Use the expression directly
            }
            
            if (value_expr) {
                 emit(tablesetelem, value_expr, curr->index, $$, 0, yylineno);
            }
                        curr = curr->next;
                }
                }
        ;
indexed :indexed  T_COMMA indexedelem {
        print("indexed: indexed, indexedelem");
        if ($1 == NULL) {
            $$ = $3;
        } else {
            expr* curr = $1;
            while (curr && curr->next) {
                curr = curr->next;
            }
            if (curr) {
                curr->next = $3;
            }
            $$ = $1;
        }
        if ($3) {
            $3->next = NULL;  // IMPORTANT: Initialize next
        }
        }
        |indexedelem  {
        print("indexed: indexedelem");
        $$ = $1;
            if ($$) {
                $$->next = NULL;  // IMPORTANT: Initialize next
            }
        }
 
        ;
indexedelem : T_LEFTBRACKET expr T_COLON expr T_RIGHTBRACKET { 
        print("indexedelem: {expr: expr}");
    
   
    // Create a new indexed item that preserves the key-value relationship
    expr* item = newexpr(tableitem_e);
    item->index = $2;   // key
    item->sym = $4->sym;  // Keep the actual value symbol
    item->next = NULL;
   

   
    // Store the value expression properly
    switch ($4->type) {
        case constnum_e:
            item->type = constnum_e;
            item->numConst = $4->numConst;
            break;
        case conststring_e:
            item->type = conststring_e;
            item->strConst = $4->strConst ? strdup($4->strConst) : NULL;
            break;
        case constbool_e:
            item->type = constbool_e;
            item->boolConst = $4->boolConst;
            break;
        case nil_e:
            item->type = nil_e;
            break;
        case newtable_e:
        case var_e:
            // For table expressions (like []) or variables, preserve the table properly
            item->type = $4->type;
            item->sym = $4->sym;
            break;
        default:
            // For other expression types, preserve them as-is
            item->type = $4->type;
            item->sym = $4->sym;
            break;
    }
   
    $$ = item;

}
        ;

block :
    T_LEFTBRACKET { if (!orisma_flag) { scope++; increase_scope_capacity(); } orisma_flag = 0; }
    statements
    T_RIGHTBRACKET {
        scopeturnoff(list, scope);
        scope--;
        print("block: {statements}");
        $$ = $3;
    }
  | T_LEFTBRACKET { if (!orisma_flag) { scope++; increase_scope_capacity(); } orisma_flag = 0; }
    T_RIGHTBRACKET {
        scopeturnoff(list, scope);
        scope--;
        print("block: {}");
        make_stmt(&$$);
        $$.breaklist = NULL;
        $$.contlist  = NULL;
    }
;



funcname: T_ID {
        $$ = $1;
};
funcname: {
        char* str=malloc(100*sizeof(char));
        sprintf(str, "$%d", nn_fun++);
        $$ = str;
}
funcprefix: T_FUNCTION funcname {
        clear_return_list();
        
        current_function_param_count = 0;
        in_func++;
        tableEntry *temp;
        temp = newentry($2,scope,yylineno,USERFUNC); 
        scopelistinsert(&list[scope],temp); 
        SymTable_put(table,$2,temp);
        $$ = scopelookup(list,scope,$2);
        
        expr *tmp_expr;
        emit(jump,NULL,NULL,NULL,0,yylineno);
        $$->value.funcVal->iaddress=nextquad();
        tmp_expr = newexpr(programfunc_e);
        tmp_expr->sym = $$;
        emit(funcstart, tmp_expr ,NULL, NULL,nextquad(),yylineno);
        push_scopeoffset(currscopeoffset()); 
        increase_scope_capacity();
        enterscopespace(); 
        resetformalargsoffset(); 

};
funcargs:   T_LEFTPARENTHESIS idlist T_RIGHTPARENTHESIS {
        $$ = $2;
        enterscopespace();
        resetfunctionlocaloffset();

};
funcbody : block{
        in_func--;
        $$ = currscopeoffset();
        exitscopespace();
};

funcdef: funcprefix funcargs funcbody {
        exitscopespace();
        $1->value.funcVal->totalLocals = $3;
        int offset = pop_scopeoffset();
        restorecurrscopeoffset(offset);
        $$ = $1;
        
        patch_return_jumps(nextquad());
        
        expr *tmp_expr2;
        tmp_expr2 = newexpr(programfunc_e);
        tmp_expr2->sym = $1;
        emit(funcend, tmp_expr2, NULL, NULL,nextquad(), yylineno);
        patchlabel($1->value.funcVal->iaddress-1, nextquad());
        
        clear_return_list();
}; 


const : T_INT  {
                print("int");
                $$=newexpr(constnum_e);
                $$->numConst=$1;
                $$->sym=NULL;
        } 
        | T_STRING  {
                print("string");
                $$=newexpr(conststring_e);
                $$->strConst=strdup($1);
                free($1);
                $$->sym=NULL;
                }
        | T_NIL  {
                print("nil");
                $$=newexpr(nil_e);
                $$->sym=NULL;
                }
        | T_TRUE  {
                print("true");
                $$=newexpr(constbool_e);
                $$->boolConst=1;
                $$->sym=NULL;
                } 
        | T_FALSE {
                print("false");
                $$=newexpr(constbool_e);
                $$->boolConst=0;
                $$->sym=NULL;
                }
        | T_DECIMAL{
                print("decimal");
                $$=newexpr(constnum_e);
                $$->numConst=$1;
                $$->sym=NULL;
                }
        ;
idlist : {}
        |idlist T_COMMA T_ID {
                print("idlist: idlist , id");
                tableEntry *temp = scopelookup(list,scope,$3);
                if(libraryfuncheck($3)){
                        char msg[50] ="Name already exists as a library function: ";
                        char*error=strcat(msg,$3);
                        yyerror(error);
                }else if (!scopelistsearch(list,scope,$3) ) {
                        temp=newentry($3,scope,yylineno,FORMAL);
                        temp->value.varVal->offset = current_function_param_count++;
                        temp->value.varVal->offset_assigned = 1;
                        scopelistinsert(&list[scope],temp); 
                        SymTable_put(table,$3,temp);       
                } else {
                        char msg[50] ="Variable already defined: ";
                        char*error=strcat(msg,$3);
                        yyerror(error);
                }

                }   
        |T_ID {
                print("idlist: id");
                orisma_flag=1;scope++;
                increase_scope_capacity();
                tableEntry *temp = scopelookup(list,scope,$1);
                if(libraryfuncheck($1)){
                        char msg[50] ="Name already exists as a library function: ";
                        char*error=strcat(msg,$1);
                        yyerror(error);
                }else if (!scopelistsearch(list,scope,$1) ) {
                        temp=newentry($1,scope,yylineno,FORMAL);
                        temp->value.varVal->offset = current_function_param_count++;
                        temp->value.varVal->offset_assigned = 1;
                        scopelistinsert(&list[scope],temp); 
                        SymTable_put(table,$1,temp);       
                } else {
                        char msg[50] ="Variable already defined: ";
                        char*error=strcat(msg,$1);
                        yyerror(error);
                }
                } 
        ;


ifprefix:
    T_IF T_LEFTPARENTHESIS expr T_RIGHTPARENTHESIS {
        emit(if_eq, $3, newexpr_constbool(1), NULL, nextquad() + 2, yylineno);
        $$ = nextquad(); 
        emit(jump, NULL, NULL, NULL, 0, yylineno);
    }
;
elseprefix:
    T_ELSE {
        $$ = nextquad();
        emit(jump, NULL, NULL, NULL, 0, yylineno);
    }
;

whilestart : T_WHILE {
        in_loop++;
        $$ = nextquad();
}
whilecond : T_LEFTPARENTHESIS expr T_RIGHTPARENTHESIS{in_loop++;} {
    if ($2->is_not_result == 1) {
        // Ειδικός χειρισμός για NOT expressions - παράγουμε boolean logic
        expr* result = newexpr(boolexpr_e);
        result->sym = newtemp_symboltable();
        
        emit(if_eq, $2, newexpr_constbool(1), NULL, nextquad() + 2, yylineno);  
        emit(jump, NULL, NULL, NULL, nextquad() + 3, yylineno);    
        emit(assign, newexpr_constbool(1), NULL, result, 0, yylineno); 
        emit(jump, NULL, NULL, NULL, nextquad() + 2, yylineno);    
        emit(assign, newexpr_constbool(0), NULL, result, 0, yylineno);
        
        $$ = nextquad();
        emit(if_eq, result, newexpr_constbool(1), NULL, nextquad() + 2, yylineno);
        emit(jump, NULL, NULL, NULL, 0, yylineno);
    } else {
        // Κανονικός χειρισμός για όλες τις άλλες εκφράσεις
        $$ = nextquad();  
        expr* cond_true = newexpr_constbool(1);
        emit(if_eq, $2, cond_true, NULL, nextquad() + 2, yylineno);  
        emit(jump, NULL, NULL, NULL, 0, yylineno);                   
    }
}
whilestmt : whilestart whilecond stmt {
    in_loop--;

    emit(jump, NULL, NULL, NULL, $1, yylineno);      
    patchlabel($2 + 1, nextquad());                  

    if ($3.breaklist)
        patchlist($3.breaklist, nextquad());

    if ($3.contlist)
        patchlist($3.contlist, $1);

    make_stmt(&$$);
    $$.breaklist = NULL;
    $$.contlist = NULL;

    in_loop++;
}

forprefix: T_FOR T_LEFTPARENTHESIS elist T_SEMICOLON M expr T_SEMICOLON{
        for_stmt *temp = malloc(sizeof(for_stmt));
        $$ = *temp;
        $$.test = $5;
        $$.enter = nextquad();
        expr* true_bool = newexpr_constbool(1);
        emit(if_eq,true_bool,$6,NULL,0,yylineno);
}
forstmt: forprefix N elist T_RIGHTPARENTHESIS N stmt N {
        
        patchlabel($1.enter, $5+1);
        patchlabel($2, nextquad());
        patchlabel($5, $1.test);
        patchlabel($7, $2+1);
        if ( $6.breaklist != NULL) {
          printf("Patching breaklist...\n");
          patchlist($6.breaklist, nextquad());
        }
        if ( $6.contlist != NULL) {
          printf("Patching contlist...\n");
          patchlist($6.contlist, $2+1);
        }
        make_stmt(&$$);
        $$.breaklist = NULL;
        $$.contlist  = NULL;
}
N: {    
        in_loop--;
        $$=nextquad();
        emit(jump,NULL,NULL,NULL,0,yylineno);
        }
M: {
        $$ = nextquad();
        in_loop++;
}

//forstmt : T_FOR T_LEFTPARENTHESIS{} elist T_SEMICOLON expr T_SEMICOLON elist T_RIGHTPARENTHESIS {in_loop++;}stmt {in_loop--;print("forstmt: for (elist; expr; elist) stmt");}
   //     ; 
returnstmt
  : T_RETURN expr T_SEMICOLON {
        if (!in_func) yyerror("return statement outside of function");
        print("returnstmt: return expr");
        emit(ret, $2, NULL, NULL, 0, yylineno);
        // Εκπομπή jump εκτός της συνάρτησης
        unsigned jump_quad = nextquad();
        emit(jump, NULL, NULL, NULL, 0, yylineno);
        add_return_jump(jump_quad);
    }
  | T_RETURN T_SEMICOLON {
        if (!in_func) yyerror("return statement outside of function");
        print("returnstmt: return;");
        emit(ret, NULL, NULL, NULL, 0, yylineno);
        // Εκπομπή jump εκτός της συνάρτησης
        unsigned jump_quad = nextquad();
        emit(jump, NULL, NULL, NULL, 0, yylineno);
        add_return_jump(jump_quad);
    }



%%
int yyerror (char* msg){
        printf("\n\033[31mERROR\033[37m::Line %d - %s",yylineno,msg);
        return 0;
}
int main(int argc, char *argv[]){
        int token;
        table=SymTable_new();
        list_capacity = 1;
        list = malloc(sizeof(scopelist*) );
        list[0] = NULL;
        if(argc > 1){
                yyin = fopen(argv[1], "r");
                if (yyin == NULL){
                perror ("Error opening file"); 
                return -1;
                }
        }
        char arr[12][30]={"print","input","objectmemberkeys","objecttotalmembers","objectcopy","argument","typeof","strtonum","sqrt","cos","sin","totalarguments"};
        for(int i=0;i<12;i++){
                tableEntry* lol=newentry(arr[i],0,0,LIBFUNC);
                SymTable_put(table,arr[i],lol);
                scopelistinsert(&list[0],lol);
        }
        
        yyparse();

        printf("\n");

        print_quads("quads.txt");   
        generate();
        write_text_file("target_code.txt"); 
        write_binary_file("binary_code.abc"); 
        for (int i = 0; i < list_capacity; i++) {
                if (list[i]) free_scopelist(list[i]);
        }
        free(list);
        fclose(yyin);
        return 0;
}

// Function to add a return jump to the current function's return list
void add_return_jump(unsigned quad_num) {
    returnlist_t* new_node = malloc(sizeof(returnlist_t));
    new_node->quad_number = quad_num;
    new_node->next = current_function_returns;
    current_function_returns = new_node;
}

void patch_return_jumps(unsigned target_label) {
    returnlist_t* current = current_function_returns;
    while (current) {
        patchlabel(current->quad_number, target_label);
        current = current->next;
    }
}

void clear_return_list(void) {
    returnlist_t* current = current_function_returns;
    while (current) {
        returnlist_t* temp = current;
        current = current->next;
        free(temp);
    }
    current_function_returns = NULL;
}

    void push_scopeoffset(int offset) {
        if (scopeoffsetStackTop < SCOPEOFFSETSTACK_SIZE - 1)
            scopeoffsetStack[++scopeoffsetStackTop] = offset;
        else
            fprintf(stderr, "scopeoffsetStack overflow\n");
    }

    int pop_scopeoffset(void) {
        if (scopeoffsetStackTop >= 0)
            return scopeoffsetStack[scopeoffsetStackTop--];
        else {
            fprintf(stderr, "scopeoffsetStack underflow\n");
            return 0;
        }
    }

    int top_scopeoffset(void) {
        if (scopeoffsetStackTop >= 0)
            return scopeoffsetStack[scopeoffsetStackTop];
        else
            return 0;
    }
void increase_scope_capacity(void) {
        if(scope<list_capacity){
                return;
        }
        list_capacity++;
        list = realloc(list, sizeof(scopelist*) * list_capacity);
        list[list_capacity-1] = malloc(sizeof(scopelist));
        list[list_capacity-1]->next = NULL;
        list[list_capacity-1]->entry = NULL;

}
void print(char *s){
        FILE *fp;
        fp = fopen ("grammarTest.txt", "a");
        fprintf(fp, "%s\n", s);
        fclose(fp);
       // printf("token :%s \n", s);
}

char* get_expr_name(expr* e) {
    if (!e || !e->sym) return NULL;

    if (e->sym->type == USERFUNC || e->sym->type == LIBFUNC)
        return e->sym->value.funcVal ? (char*)e->sym->value.funcVal->name : NULL;
    else
        return e->sym->value.varVal ? (char*)e->sym->value.varVal->name : NULL;
}


