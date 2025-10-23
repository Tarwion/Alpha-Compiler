#include "avm.h"

static char* read_string(FILE* file) {
    unsigned len;
    if (fread(&len, sizeof(unsigned), 1, file) != 1) {
        return NULL;
    }
    
    char* str = (char*)malloc(len);
    if (!str) {
        return NULL;
    }
    
    if (fread(str, sizeof(char), len, file) != len) {
        free(str);
        return NULL;
    }
    
    return str;
}

static int load_strings(FILE* file) {
    if (fread(&totalStringConsts, sizeof(unsigned), 1, file) != 1) {
        fprintf(stderr, "Failed to read string constants count\n");
        return 0;
    }
    
    printf("Loading %u string constants\n", totalStringConsts);
    
    if (totalStringConsts > 0) {
        stringConsts = (char**)malloc(totalStringConsts * sizeof(char*));
        if (!stringConsts) {
            fprintf(stderr, "Failed to allocate string constants array\n");
            return 0;
        }
        
        for (unsigned i = 0; i < totalStringConsts; i++) {
            stringConsts[i] = read_string(file);
            if (!stringConsts[i]) {
                fprintf(stderr, "Failed to read string constant %u\n", i);
                return 0;
            }
            printf("String[%u]: \"%s\"\n", i, stringConsts[i]);
        }
    }
    
    return 1;
}

static int load_numbers(FILE* file) {
    if (fread(&totalNumConsts, sizeof(unsigned), 1, file) != 1) {
        fprintf(stderr, "Failed to read number constants count\n");
        return 0;
    }
    
    printf("Loading %u number constants\n", totalNumConsts);
    
    if (totalNumConsts > 0) {
        numConsts = (double*)malloc(totalNumConsts * sizeof(double));
        if (!numConsts) {
            fprintf(stderr, "Failed to allocate number constants array\n");
            return 0;
        }
        
        if (fread(numConsts, sizeof(double), totalNumConsts, file) != totalNumConsts) {
            fprintf(stderr, "Failed to read number constants\n");
            return 0;
        }
        
        for (unsigned i = 0; i < totalNumConsts; i++) {
            printf("Number[%u]: %g\n", i, numConsts[i]);
        }
    }
    
    return 1;
}

static int load_libfuncs(FILE* file) {
    if (fread(&totalNamedLibfuncs, sizeof(unsigned), 1, file) != 1) {
        fprintf(stderr, "Failed to read library functions count\n");
        return 0;
    }
    
    printf("Loading %u library functions\n", totalNamedLibfuncs);
    
    if (totalNamedLibfuncs > 0) {
        namedLibfuncs = (char**)malloc(totalNamedLibfuncs * sizeof(char*));
        if (!namedLibfuncs) {
            fprintf(stderr, "Failed to allocate library functions array\n");
            return 0;
        }
        
        for (unsigned i = 0; i < totalNamedLibfuncs; i++) {
            namedLibfuncs[i] = read_string(file);
            if (!namedLibfuncs[i]) {
                fprintf(stderr, "Failed to read library function %u\n", i);
                return 0;
            }
            printf("LibFunc[%u]: %s\n", i, namedLibfuncs[i]);
        }
    }
    
    return 1;
}

static int load_userfuncs(FILE* file) {
    if (fread(&totalUserFuncs, sizeof(unsigned), 1, file) != 1) {
        fprintf(stderr, "Failed to read user functions count\n");
        return 0;
    }
    
    printf("Loading %u user functions\n", totalUserFuncs);
    
    if (totalUserFuncs > 0) {
        userFuncs = (userfunc*)malloc(totalUserFuncs * sizeof(userfunc));
        if (!userFuncs) {
            fprintf(stderr, "Failed to allocate user functions array\n");
            return 0;
        }
        
        for (unsigned i = 0; i < totalUserFuncs; i++) {
            // Read address and localSize
            if (fread(&userFuncs[i].address, sizeof(unsigned), 1, file) != 1 ||
                fread(&userFuncs[i].localSize, sizeof(unsigned), 1, file) != 1) {
                fprintf(stderr, "Failed to read user function %u metadata\n", i);
                return 0;
            }
            
            // Read function name
            userFuncs[i].id = read_string(file);
            if (!userFuncs[i].id) {
                fprintf(stderr, "Failed to read user function %u name\n", i);
                return 0;
            }
            
            printf("UserFunc[%u]: %s (address: %u, locals: %u)\n", 
                   i, userFuncs[i].id, userFuncs[i].address, userFuncs[i].localSize);
        }
    }
    
    return 1;
}

static int load_instructions(FILE* file) {
    if (fread(&codeSize, sizeof(unsigned), 1, file) != 1) {
        fprintf(stderr, "Failed to read instructions count\n");
        return 0;
    }
    
    printf("Loading %u instructions\n", codeSize);
    
    if (codeSize > 0) {
        code = (instruction*)malloc(codeSize * sizeof(instruction));
        if (!code) {
            fprintf(stderr, "Failed to allocate instructions array\n");
            return 0;
        }
        
        if (fread(code, sizeof(instruction), codeSize, file) != codeSize) {
            fprintf(stderr, "Failed to read instructions\n");
            return 0;
        }
        
        unsigned maxPrint = codeSize < 10 ? codeSize : 10;
        for (unsigned i = 0; i < maxPrint; i++) {
            printf("Instr[%u]: opcode=%d\n", i, code[i].opcode);
        }
        if (codeSize > 10) {
            printf("... (%u more instructions)\n", codeSize - 10);
        }
    }
    
    return 1;
}

int avm_loadbinary(const char* filename) {
    printf("Loading binary file: %s\n", filename);
    
    FILE* file = fopen(filename, "rb");
    if (!file) {
        fprintf(stderr, "Cannot open file: %s\n", filename);
        return 0;
    }
    
    // Read and verify magic number
    unsigned magic;
    if (fread(&magic, sizeof(unsigned), 1, file) != 1) {
        fprintf(stderr, "Failed to read magic number\n");
        fclose(file);
        return 0;
    }
    
    // Verify magic number
    if (magic != AVM_MAGIC_NUMBER) {
        fprintf(stderr, "Invalid magic number: %u (expected %u)\n", 
                magic, AVM_MAGIC_NUMBER);
        fclose(file);
        return 0;
    }
    
    printf("Valid binary file detected (magic: %u)\n", magic);
    
    // Load each section individually (matching your Phase 4 format)
    if (!load_strings(file)) {
        fclose(file);
        return 0;
    }
    
    if (!load_numbers(file)) {
        fclose(file);
        return 0;
    }
    
    if (!load_libfuncs(file)) {
        fclose(file);
        return 0;
    }
    
    if (!load_userfuncs(file)) {
        fclose(file);
        return 0;
    }
    
    if (!load_instructions(file)) {
        fclose(file);
        return 0;
    }
    
    fclose(file);
    printf("Binary file loaded successfully\n");
    return 1;
}

void avm_cleanup(void) {
    // Free string constants
    if (stringConsts) {
        for (unsigned i = 0; i < totalStringConsts; i++) {
            if (stringConsts[i]) {
                free(stringConsts[i]);
            }
        }
        free(stringConsts);
        stringConsts = NULL;
    }
    
    // Free number constants
    if (numConsts) {
        free(numConsts);
        numConsts = NULL;
    }
    
    // Free library function names
    if (namedLibfuncs) {
        for (unsigned i = 0; i < totalNamedLibfuncs; i++) {
            if (namedLibfuncs[i]) {
                free(namedLibfuncs[i]);
            }
        }
        free(namedLibfuncs);
        namedLibfuncs = NULL;
    }
    
    // Free user functions
    if (userFuncs) {
        for (unsigned i = 0; i < totalUserFuncs; i++) {
            if (userFuncs[i].id) {
                free(userFuncs[i].id);
            }
        }
        free(userFuncs);
        userFuncs = NULL;
    }
    
    // Free instructions
    if (code) {
        free(code);
        code = NULL;
    }
    
    // Clear stack
    if (stack) {
        for (unsigned i = 0; i < AVM_STACKSIZE; i++) {
            avm_clear(&stack[i]);
        }
        free(stack);
        stack = NULL;
    }
    
    // Free library functions table
    if (libraryFuncs) {
        free(libraryFuncs);
        libraryFuncs = NULL;
    }
    
    printf("AVM cleanup completed\n");
}