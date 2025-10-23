#ifndef EXPR_H
#define EXPR_H

#include "quad.h"      
#include "symtable.h"  

expr* newexpr(expr_t type);
expr* newexpr_constnum(double n);
expr* newexpr_conststring(char* s);
expr* newexpr_constbool(unsigned char b);
expr* newtemp();
void resettemp();
char* newtempname();


#endif