#include "scope.h"

unsigned programVarOffset = 0;
unsigned functionLocalOffset = 0;
unsigned formalArgOffset = 0;
unsigned scopeSpaceCounter =1 ;

scopespace_t currscopespace(){
    if (scopeSpaceCounter == 1) {
        return programvar;
    } else if (scopeSpaceCounter == 2) {
        return functionlocal;
    } else {
        return formalarg;
    }
};

unsigned  currscopeoffset(){
    switch(currscopespace())
    {
        case programvar:
            return programVarOffset;
        case functionlocal:
            return functionLocalOffset;
        case formalarg:
            return formalArgOffset;
        default:
             assert(0); 
    }
};

void incurrscopeoffset(){
    switch(currscopespace())
    {
        case programvar:
            programVarOffset++;
            break;
        case functionlocal:
            functionLocalOffset++;
            break;
        case formalarg:
            formalArgOffset++;
            break;
        default:
            assert(0); 
    }
};



void enterscopespace(){
    ++scopeSpaceCounter;
};

void exitscopespace(){
    --scopeSpaceCounter;
};

void resetformalargsoffset() {
    formalArgOffset = 0;
}
void resetfunctionlocaloffset() {
    functionLocalOffset = 0;
}

void restorecurrscopeoffset() {
    switch(currscopespace())
    {
        case programvar:
            programVarOffset = 0;
            break;
        case functionlocal:
            functionLocalOffset = 0;
            break;
        case formalarg:
            formalArgOffset = 0;
            break;
        default:
            assert(0); 
    }
};


