#include "avm.h"
#include <math.h>
#include "avm_tables.h" 
void avm_callsaveenvironment(void) {
        
    unsigned oldTop = top;
    

    stack[top].type = number_m;
    stack[top].data.numVal = totalActuals;

    
    // Save at position that will become topsp-1 (saved PC)
    stack[top - 1].type = number_m;
    stack[top - 1].data.numVal = pc + 1;

    
    // Save at position that will become topsp-2 (saved TOP)
    stack[top - 2].type = number_m;
    stack[top - 2].data.numVal = oldTop;
    
    // Save at position that will become topsp-3 (saved TOPSP)
    stack[top - 3].type = number_m;
    stack[top - 3].data.numVal = topsp;
    
    // Adjust top to point below all saved values
    top = top - 4;
    
}


userfunc* avm_getfuncinfo(unsigned address) {
    for (unsigned i = 0; i < totalUserFuncs; i++) {
        if (userFuncs[i].address == address) {
            return &userFuncs[i];
        }
    }
    return NULL;
}

static void avm_call_userfunc(unsigned funcIndex) {
    if (funcIndex >= totalUserFuncs) {
        avm_error("Invalid user function index: %u", funcIndex);
        return;
    }
    
    userfunc* func = &userFuncs[funcIndex];
    

    
    avm_callsaveenvironment();
    

    topsp = top + 4;
        
    pc = func->address;
}

static void avm_call_functor(avm_table* table) {
    if (!table) {
        avm_error("Cannot call NULL table as functor");
        return;
    }
    
    // Look for the special "()" key in the table
    avm_memcell indexKey;
    indexKey.type = string_m;
    indexKey.data.strVal = "()";
    
    avm_memcell* func = avm_table_getelem(table, &indexKey);
    
    if (!func) {
        avm_error("in calling table: no '()' element found!");
        return;
    }
    
    // The function found at "()" key
    if (func->type == table_m) {
        // If the function is also a table, recursively call it as functor
        avm_call_functor(func->data.tableVal);
    } else if (func->type == userfunc_m) {
        // Push the table itself as the first argument
        if (top == 0) {
            avm_error("Stack overflow during functor call");
            return;
        }
        
        // Push table as first argument
        stack[top].type = table_m;
        stack[top].data.tableVal = table;
        avm_table_incref(table);  // Increment reference count
        top--;
        totalActuals++;
        
        // Save environment and call the user function
        avm_callsaveenvironment();
        
        // Set topsp to point to where totalActuals was saved
        topsp = top + 4;
        
        // Jump to the user function
        pc = userFuncs[func->data.userfuncVal].address;
        
    } else if (func->type == libfunc_m) {
        // Push the table itself as the first argument
        if (top == 0) {
            avm_error("Stack overflow during functor call");
            return;
        }
        
        // Push table as first argument
        stack[top].type = table_m;
        stack[top].data.tableVal = table;
        avm_table_incref(table);  // Increment reference count
        top--;
        totalActuals++;
        
        // Call the library function
        avm_call_libfunc(func->data.libfuncVal);
        
    } else {
        avm_error("in calling table: illegal '()' element value!");
    }
}


static int avm_compare(avm_memcell* rv1, avm_memcell* rv2, const char* opname) {
    // Handle number comparisons (including boolean to number conversion)
    if ((rv1->type == number_m || rv1->type == bool_m) && 
        (rv2->type == number_m || rv2->type == bool_m)) {
        double num1 = avm_tonumber(rv1);
        double num2 = avm_tonumber(rv2);
        return num1 == num2 ? 1 : 0;
    }
    
    // String comparisons
    if (rv1->type == string_m && rv2->type == string_m) {
        if (!rv1->data.strVal && !rv2->data.strVal) return 1;
        if (!rv1->data.strVal || !rv2->data.strVal) return 0;
        return strcmp(rv1->data.strVal, rv2->data.strVal) == 0 ? 1 : 0;
    }
    
    // Nil comparisons
    if (rv1->type == nil_m && rv2->type == nil_m) {
        return 1;
    }
    
    if (rv1->type == bool_m || rv2->type == bool_m) {
        unsigned char bool1 = avm_tobool(rv1);
        unsigned char bool2 = avm_tobool(rv2);
        return bool1 == bool2 ? 1 : 0;
    }

    // Different types are not equal
    if (rv1->type != rv2->type) {
        return 0;
    }
    
    if (rv1->type == table_m) {
        return rv1->data.tableVal == rv2->data.tableVal ? 1 : 0;
    }
    
    if (rv1->type == userfunc_m) {
        return rv1->data.userfuncVal == rv2->data.userfuncVal ? 1 : 0;
    }
    
    if (rv1->type == libfunc_m) {
        if (!rv1->data.libfuncVal && !rv2->data.libfuncVal) return 1;
        if (!rv1->data.libfuncVal || !rv2->data.libfuncVal) return 0;
        return strcmp(rv1->data.libfuncVal, rv2->data.libfuncVal) == 0 ? 1 : 0;
    }
    
    return 0;
}

static void avm_conditional_jump(instruction* instr, int condition) {
    if (condition) {
        if (instr->result.type != label_a) {
            avm_error("Invalid jump target type");
            return;
        }
        pc = instr->result.val;
    }
}


void avm_execute_assign(instruction* instr) {
    avm_memcell aux;
    avm_memcell* lv = avm_translate_operand(&instr->result, NULL);
    avm_memcell* rv = avm_translate_operand(&instr->arg1, &aux);
    
    if (!lv || !rv) {
        return; 
    }
    

    
    avm_assign(lv, rv);
    

}

void avm_execute_add(instruction* instr) {
    avm_memcell aux1, aux2;
    
    avm_memcell* lv = avm_translate_operand(&instr->result, NULL);
    avm_memcell* rv1 = avm_translate_operand(&instr->arg1, &aux1);
    avm_memcell* rv2 = avm_translate_operand(&instr->arg2, &aux2);
    
    if (!lv || !rv1 || !rv2) {
        return; 
    }
    
    if (rv1->type != number_m) {
        avm_error("Arithmetic operation on non-number (left operand is %s)", 
                  avm_typetostring(rv1));
        return;
    }
    
    if (rv2->type != number_m) {
        avm_error("Arithmetic operation on non-number (right operand is %s)", 
                  avm_typetostring(rv2));
        return;
    }
    
    double result = rv1->data.numVal + rv2->data.numVal;
    
    lv->type = number_m;
    lv->data.numVal = result;

}

void avm_execute_sub(instruction* instr) {
     avm_memcell aux1, aux2;
    
    avm_memcell* lv = avm_translate_operand(&instr->result, NULL);
    avm_memcell* rv1 = avm_translate_operand(&instr->arg1, &aux1);
    avm_memcell* rv2 = avm_translate_operand(&instr->arg2, &aux2);
    
    if (!lv || !rv1 || !rv2) {
        return; 
    }
    
    if (rv1->type != number_m) {
        avm_error("Arithmetic operation on non-number (left operand is %s)", 
                  avm_typetostring(rv1));
        return;
    }
    
    if (rv2->type != number_m) {
        avm_error("Arithmetic operation on non-number (right operand is %s)", 
                  avm_typetostring(rv2));
        return;
    }
    
    double result = rv1->data.numVal - rv2->data.numVal;
    lv->type = number_m;
    lv->data.numVal = result;
}

void avm_execute_mul(instruction* instr) {
     avm_memcell aux1, aux2;
    
    avm_memcell* lv = avm_translate_operand(&instr->result, NULL);
    avm_memcell* rv1 = avm_translate_operand(&instr->arg1, &aux1);
    avm_memcell* rv2 = avm_translate_operand(&instr->arg2, &aux2);
    
    if (!lv || !rv1 || !rv2) {
        return; 
    }
    
    if (rv1->type != number_m) {
        avm_error("Arithmetic operation on non-number (left operand is %s)", 
                  avm_typetostring(rv1));
        return;
    }
    
    if (rv2->type != number_m) {
        avm_error("Arithmetic operation on non-number (right operand is %s)", 
                  avm_typetostring(rv2));
        return;
    }
    
    double result = rv1->data.numVal * rv2->data.numVal;
    
    lv->type = number_m;
    lv->data.numVal = result;
}

void avm_execute_div(instruction* instr) {
     avm_memcell aux1, aux2;
    
    avm_memcell* lv = avm_translate_operand(&instr->result, NULL);
    avm_memcell* rv1 = avm_translate_operand(&instr->arg1, &aux1);
    avm_memcell* rv2 = avm_translate_operand(&instr->arg2, &aux2);
    
    if (!lv || !rv1 || !rv2) {
        return; 
    }
    
    if (rv1->type != number_m) {
        avm_error("Arithmetic operation on non-number (left operand is %s)", 
                  avm_typetostring(rv1));
        return;
    }
    
    if (rv2->type != number_m) {
        avm_error("Arithmetic operation on non-number (right operand is %s)", 
                  avm_typetostring(rv2));
        return;
    }
    
    if (rv2->data.numVal == 0.0) {
        avm_error("Division by zero");
        return;
    }
    
    double result = rv1->data.numVal / rv2->data.numVal;
    
    lv->type = number_m;
    lv->data.numVal = result;
}

void avm_execute_mod(instruction* instr) {
     avm_memcell aux1, aux2;
    
    avm_memcell* lv = avm_translate_operand(&instr->result, NULL);
    avm_memcell* rv1 = avm_translate_operand(&instr->arg1, &aux1);
    avm_memcell* rv2 = avm_translate_operand(&instr->arg2, &aux2);
    
    if (!lv || !rv1 || !rv2) {
        return; 
    }
    
    if (rv1->type != number_m) {
        avm_error("Arithmetic operation on non-number (left operand is %s)", 
                  avm_typetostring(rv1));
        return;
    }
    
    if (rv2->type != number_m) {
        avm_error("Arithmetic operation on non-number (right operand is %s)", 
                  avm_typetostring(rv2));
        return;
    }
    
    if (rv2->data.numVal == 0.0) {
        avm_error("Modulo by zero");
        return;
    }
    
    double result = fmod(rv1->data.numVal, rv2->data.numVal);
    
    lv->type = number_m;
    lv->data.numVal = result;
}

void avm_execute_not(instruction* instr) {
    avm_memcell aux1;
    avm_memcell* rv1 = avm_translate_operand(&instr->arg1, &aux1);
    avm_memcell* lv = avm_translate_operand(&instr->result, NULL);

    if (rv1->type == undef_m) {
        avm_error("Logical 'not' on 'undefined' operand");
        return;
    }

    
    if (!lv || !rv1) {
        return;
    }
    
    unsigned char boolVal = avm_tobool(rv1);
    unsigned char result = !boolVal;
    
    avm_clear(lv);
    lv->type = bool_m;
    lv->data.boolVal = result;
}

void avm_execute_or(instruction* instr) {
    avm_memcell aux1, aux2;
    avm_memcell* rv1 = avm_translate_operand(&instr->arg1, &aux1);
    avm_memcell* rv2 = avm_translate_operand(&instr->arg2, &aux2);
    avm_memcell* lv = avm_translate_operand(&instr->result, NULL);

    if (rv1->type == undef_m || rv2->type == undef_m) {
        avm_error("Logical 'or' with 'undefined' operand");
        return;
    }
    
    if (!lv || !rv1 || !rv2) {
        return;
    }
    
    unsigned char bool1 = avm_tobool(rv1);
    unsigned char bool2 = avm_tobool(rv2);
    unsigned char result = bool1 || bool2;
    

    
    avm_clear(lv);
    lv->type = bool_m;
    lv->data.boolVal = result;
}

void avm_execute_and(instruction* instr) {
    avm_memcell aux1, aux2;
    avm_memcell* rv1 = avm_translate_operand(&instr->arg1, &aux1);
    avm_memcell* rv2 = avm_translate_operand(&instr->arg2, &aux2);
    avm_memcell* lv = avm_translate_operand(&instr->result, NULL);

    if (rv1->type == undef_m || rv2->type == undef_m) {
        avm_error("Logical 'and' with 'undefined' operand");
    return;
}
    
    if (!lv || !rv1 || !rv2) {
        return;
    }
    
    unsigned char bool1 = avm_tobool(rv1);
    unsigned char bool2 = avm_tobool(rv2);
    unsigned char result = bool1 && bool2;
    
    avm_clear(lv);
    lv->type = bool_m;
    lv->data.boolVal = result;
}

void avm_execute_jump(instruction* instr) {
    if (instr->result.type != label_a) {
        avm_error("Invalid jump target type");
        return;
    }
    
    pc = instr->result.val;
}

void avm_execute_if_less(instruction* instr) {
    avm_memcell aux1, aux2;
    avm_memcell* rv1 = avm_translate_operand(&instr->arg1, &aux1);
    avm_memcell* rv2 = avm_translate_operand(&instr->arg2, &aux2);
    
    if (!rv1 || !rv2) {
        return; 
    }
    
    double num1 = avm_tonumber(rv1);
    double num2 = avm_tonumber(rv2);
    
    if (num1 < num2) {
        if (instr->result.type != label_a) {
            avm_error("Invalid jump target type");
            return;
        }
        pc = instr->result.val;
    }
}

void avm_execute_if_greater(instruction* instr) {
    avm_memcell aux1, aux2;
    avm_memcell* rv1 = avm_translate_operand(&instr->arg1, &aux1);
    avm_memcell* rv2 = avm_translate_operand(&instr->arg2, &aux2);
    
    if (!rv1 || !rv2) {
        return; 
    }
    
    double num1 = avm_tonumber(rv1);
    double num2 = avm_tonumber(rv2);
    
    if (num1 > num2) {
        if (instr->result.type != label_a) {
            avm_error("Invalid jump target type");
            return;
        }
        pc = instr->result.val;
    }
}

void avm_execute_if_greatereq(instruction* instr) {
    avm_memcell aux1, aux2;
    avm_memcell* rv1 = avm_translate_operand(&instr->arg1, &aux1);
    avm_memcell* rv2 = avm_translate_operand(&instr->arg2, &aux2);
    
    if (!rv1 || !rv2) {
        return; 
    }
    
    double num1 = avm_tonumber(rv1);
    double num2 = avm_tonumber(rv2);
    

    
    if (num1 >= num2) {
        if (instr->result.type != label_a) {
            avm_error("Invalid jump target type");
            return;
        }

        pc = instr->result.val;
    }
}

void avm_execute_if_lesseq(instruction* instr) {
    avm_memcell aux1, aux2;
    avm_memcell* rv1 = avm_translate_operand(&instr->arg1, &aux1);
    avm_memcell* rv2 = avm_translate_operand(&instr->arg2, &aux2);
    
    if (!rv1 || !rv2) {
        return; 
    }
    
    double num1 = avm_tonumber(rv1);
    double num2 = avm_tonumber(rv2);
    
    if (num1 <= num2) {
        if (instr->result.type != label_a) {
            avm_error("Invalid jump target type");
            return;
        }
        pc = instr->result.val;
    }
}

void avm_execute_if_eq(instruction* instr) {
    avm_memcell aux1, aux2;
    avm_memcell* rv1 = avm_translate_operand(&instr->arg1, &aux1);
    avm_memcell* rv2 = avm_translate_operand(&instr->arg2, &aux2);
    
    if (!rv1 || !rv2) {
        return; 
    }

    if (rv1->type == undef_m || rv2->type == undef_m) {
        avm_error("Invalid comparison '==' with 'undefined' value");
        return;
    }



    int result = avm_compare(rv1, rv2, "==");

    
    if (result == 1) {
        if (instr->result.type != label_a) {
            avm_error("Invalid jump target type");
            return;
        }
        pc = instr->result.val;
    }
}

void avm_execute_if_noteq(instruction* instr) {
    avm_memcell aux1, aux2;
    avm_memcell* rv1 = avm_translate_operand(&instr->arg1, &aux1);
    avm_memcell* rv2 = avm_translate_operand(&instr->arg2, &aux2);

        if (rv1->type == undef_m || rv2->type == undef_m) {
            avm_error("Invalid comparison '!=' with 'undefined' value");
        return;
    }
    
    if (!rv1 || !rv2) {
        return; 
    }
    
    int result = avm_compare(rv1, rv2, "!=");
    if (result == 0) {  // Not equal means comparison returned 0
        if (instr->result.type != label_a) {
            avm_error("Invalid jump target type");
            return;
        }
        pc = instr->result.val;
    }
}

void avm_execute_call(instruction* instr) {
    avm_memcell aux;
    avm_memcell* func = avm_translate_operand(&instr->arg1, &aux);
    
    if (!func) {
        return; 
    }
    
    switch (func->type) {
        case userfunc_m:
            avm_call_userfunc(func->data.userfuncVal);
            break;
            
        case libfunc_m:
            avm_call_libfunc(func->data.libfuncVal);
            break;
            
        case string_m:
            avm_call_libfunc(func->data.strVal);
            break;
            
        case table_m:  
            avm_call_functor(func->data.tableVal);
            break;
            
        default:{
            char *s = avm_tostring(func);
            avm_error("call: cannot bind %s to function!\n", s);
            break;}
    }
}



void avm_execute_param(instruction* instr) {
    avm_memcell aux;
    avm_memcell* param = avm_translate_operand(&instr->arg1, &aux);
    if (!param) {
        return; 
    }


    // Increment the count of arguments for the upcoming call
    totalActuals++;
    
    if (top == 0) {
        avm_error("Stack overflow during parameter push");
        return;
    }
    
    // Push the argument onto the stack
    avm_assign(&stack[top], param);
    
    
    top--; 
}

void avm_execute_ret(instruction* instr) {
    
    if (instr->arg1.type != nil_a) {
        avm_memcell aux;
        avm_memcell* retValue = avm_translate_operand(&instr->arg1, &aux);
        if (retValue) {
            avm_assign(&retval, retValue);
        }
    } else {
        retval.type = nil_m;
        memset(&retval.data, 0, sizeof(retval.data));
    }
    
    // Check if we're at the top level
    /* if (topsp == AVM_STACKSIZE - 1) {
        executionFinished = 1;
        return;
    } */
    

    
    if (topsp < 3) {
        avm_error("Invalid activation record during return - topsp too low");
        return;
    }
    
    unsigned savedPC = 0, savedTop = 0, savedTopsp = 0;
    
    unsigned savedPCPos = topsp + AVM_SAVEDPC_OFFSET;  // topsp - 1
    if (savedPCPos < AVM_STACKSIZE && stack[savedPCPos].type == number_m) {
        savedPC = (unsigned)stack[savedPCPos].data.numVal;
    } else {
        avm_error("Invalid saved PC in activation record");
        return;
    }
    
    unsigned savedTopPos = topsp + AVM_SAVEDTOP_OFFSET;  // topsp - 2
    if (savedTopPos < AVM_STACKSIZE && stack[savedTopPos].type == number_m) {
        savedTop = (unsigned)stack[savedTopPos].data.numVal;
    } else {
        avm_error("Invalid saved top in activation record");
        return;
    }
    
    unsigned savedTopspPos = topsp + AVM_SAVEDTOPSP_OFFSET;  // topsp - 3
    if (savedTopspPos < AVM_STACKSIZE && stack[savedTopspPos].type == number_m) {
        savedTopsp = (unsigned)stack[savedTopspPos].data.numVal;
    } else {
        avm_error("Invalid saved topsp in activation record");
        return;
    }
    

    
    pc = savedPC;
    top = savedTop;
    topsp = savedTopsp;
    totalActuals = 0;
    
}

void avm_execute_getretval(instruction* instr) {
    avm_memcell* lv = avm_translate_operand(&instr->result, NULL);
    
    if (!lv) {
        return; 
    }
    

    
    avm_assign(lv, &retval);
    
}

void avm_execute_funcstart(instruction* instr) {
    userfunc* funcInfo = avm_getfuncinfo(pc);
    if (!funcInfo) {
        avm_error("Cannot find function info for address %u", pc);
        return;
    }
    

    stack[topsp + AVM_NUMACTUALS_OFFSET].type = number_m;
    stack[topsp + AVM_NUMACTUALS_OFFSET].data.numVal = totalActuals;
    

    
    unsigned reservedSpace = 4;  
    if (funcInfo->localSize > 0) {
        reservedSpace += funcInfo->localSize;
    }
    reservedSpace += 10;  
    
    if (topsp < reservedSpace) {
        avm_error("Stack overflow - not enough space for function");
        return;
    }
    
    top = topsp - reservedSpace;
    

    // Initialize local variables if any (they go right below the activation record)
    if (funcInfo->localSize > 0) {
        for (unsigned i = 1; i <= funcInfo->localSize; i++) {

            unsigned localPos = topsp - 3 - i;  // Below the activation record

            if (localPos >= AVM_STACKSIZE) {
                avm_error("Invalid local variable position during initialization");
                return;
            }
            
            stack[localPos].type = undef_m;
            memset(&stack[localPos].data, 0, sizeof(stack[localPos].data));
        }
    }
    
    totalActuals = 0;
    

}

void avm_execute_funcend(instruction* instr) {
    
    if (retval.type == undef_m) {
        avm_clear(&retval);
        retval.type = nil_m;
        memset(&retval.data, 0, sizeof(retval.data));
    } 
    
    // IMPORTANT: funcend should trigger an implicit return if we're still in the function
    // Check if we're at the top level
   /*  if (topsp == AVM_STACKSIZE - 1) {
        executionFinished = 1;
        return;
    } */
    
    
    instruction dummyRet;
    dummyRet.opcode = ret_v;
    dummyRet.arg1.type = nil_a;  // Return nil by default
    
    avm_execute_ret(&dummyRet);
}

void avm_execute_tablecreate(instruction* instr) {
    avm_memcell* lv = avm_translate_operand(&instr->result, NULL);
    
    if (!lv) {
        return; 
    }
    
    lv->type = table_m;
    lv->data.tableVal = avm_table_new();
    
    if (!lv->data.tableVal) {
        avm_error("Failed to create table");
        return;
    }
}


void avm_execute_tablegetelem(instruction* instr) {
    avm_memcell aux1, aux2;
    avm_memcell* lv = avm_translate_operand(&instr->result, NULL);
    avm_memcell* table = avm_translate_operand(&instr->arg1, &aux1);
    avm_memcell* index = avm_translate_operand(&instr->arg2, &aux2);
    
    if (!lv || !table || !index) {
        return; 
    }



    if (table->type != table_m) {
        avm_error("Table access on non-table value (%s)", avm_typetostring(table));
        return;
    }
    
    if (index->type == undef_m) {
        avm_error("Table access with 'undefined' as index");
        return;
    }
    
    avm_memcell* elem = avm_table_getelem(table->data.tableVal, index);    
    if (elem) {
        avm_assign(lv, elem);
        return;
    }
    
    if (index->type == string_m && index->data.strVal) {
        
        for (unsigned i = 0; i < 100; i++) {
            avm_memcell numIndex;
            numIndex.type = number_m;
            numIndex.data.numVal = (double)i;
            
            avm_memcell* arrayElement = avm_table_getelem(table->data.tableVal, &numIndex);
            
            if (!arrayElement) {
                break;
            }
            

            
            if (arrayElement->type == table_m && arrayElement->data.tableVal) {
                avm_memcell* property = avm_table_getelem(arrayElement->data.tableVal, index);
                if (property) {
                    avm_assign(lv, property);
                    return;
                }
            }
        }
        
    }
    
    avm_clear(lv);
    lv->type = nil_m;
}

void avm_execute_tablesetelem(instruction* instr) {
    avm_memcell aux1, aux2;
    avm_memcell* table = avm_translate_operand(&instr->result, &aux1);
    avm_memcell* value = avm_translate_operand(&instr->arg1, NULL);     
    avm_memcell* index = avm_translate_operand(&instr->arg2, &aux2);    
    
    if (!table || !index || !value) {
        return;
    }
    
    if (table->type != table_m) {
        avm_error("Table assignment on non-table value (%s)", avm_typetostring(table));
        return;
    }
    
    
    
    avm_table_setelem(table->data.tableVal, index, value);
    
}

void avm_execute_nop(instruction* instr) {
}