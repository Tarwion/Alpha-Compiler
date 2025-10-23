#include "assert.h"
#define SCOPEOFFSETSTACK_SIZE 100

typedef enum scopespace_t {
    programvar,
    functionlocal,
    formalarg
}scopespace_t;


typedef enum symbol_t {
    var_s,
    programfunc_s,
    libraryfunc_s,
}symbol_t;

struct symbol {
    symbol_t type;
    char* name;
    unsigned int offset;
    unsigned int scope;
    unsigned int line;
};

scopespace_t currscopespace();

unsigned  currscopeoffset();

void incurrscopeoffset();

void enterscopespace();

void exitscopespace();

void resetformalargsoffset();

void resetfunctionlocaloffset();

void restorecurrscopeoffset();

