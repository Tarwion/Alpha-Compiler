#include "avm.h"
#include <signal.h>

void print_usage(const char* programName) {
    printf("Usage: %s <binary_file.abc>\n", programName);
    printf("  Run an Alpha Virtual Machine binary file\n");
    printf("\nOptions:\n");
    printf("  -h, --help     Show this help message\n");
    printf("  -v, --verbose  Enable verbose output\n");
    printf("  -s, --stack    Print stack state after execution\n");
}

void print_version(void) {
    printf("Alpha Virtual Machine v1.0\n");
    printf("Built for CS340 Compilers Course\n");
}

int main(int argc, char* argv[]) {
    char* filename = NULL;
    int verbose = 0;
    int printStack = 0;
    
    // Parse command line arguments
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            print_usage(argv[0]);
            return 0;
        }
        else if (strcmp(argv[i], "-v") == 0 || strcmp(argv[i], "--verbose") == 0) {
            verbose = 1;
        }
        else if (strcmp(argv[i], "-s") == 0 || strcmp(argv[i], "--stack") == 0) {
            printStack = 1;
        }
        else if (strcmp(argv[i], "--version") == 0) {
            print_version();
            return 0;
        }
        else if (argv[i][0] == '-') {
            fprintf(stderr, "Unknown option: %s\n", argv[i]);
            print_usage(argv[0]);
            return 1;
        }
        else if (filename == NULL) {
            filename = argv[i];
        }
        else {
            fprintf(stderr, "Multiple files specified. Only one file is allowed.\n");
            print_usage(argv[0]);
            return 1;
        }
    }
    
    // Check if filename was provided
    if (filename == NULL) {
        fprintf(stderr, "Error: No input file specified\n");
        print_usage(argv[0]);
        return 1;
    }
    
    // Print header
    printf("=== Alpha Virtual Machine ===\n");
    if (verbose) {
        printf("Input file: %s\n", filename);
        printf("Verbose mode: enabled\n");
        printf("Stack dump: %s\n", printStack ? "enabled" : "disabled");
        printf("==============================\n");
    }
    
    // Initialize the virtual machine
    printf("Initializing AVM...\n");
    avm_initialize();
    
    if (verbose) {
        printf("AVM initialized successfully\n");
    }
    
    // Load the binary file
    printf("Loading binary file: %s\n", filename);
    if (!avm_loadbinary(filename)) {
        fprintf(stderr, "Failed to load binary file: %s\n", filename);
        avm_cleanup();
        return 1;
    }
    
    if (verbose) {
        printf("Binary file loaded successfully\n");
        printf("Code size: %u instructions\n", codeSize);
        printf("String constants: %u\n", totalStringConsts);
        printf("Number constants: %u\n", totalNumConsts);
        printf("Library functions: %u\n", totalNamedLibfuncs);
        printf("User functions: %u\n", totalUserFuncs);
        printf("==============================\n");
    }
    
    // Verify we have code to execute
    if (codeSize == 0) {
        printf("Warning: No instructions to execute\n");
        avm_cleanup();
        return 0;
    }
    
    // Execute the program
    printf("Starting program execution...\n");
    if (verbose) {
        printf("Initial PC: %u\n", pc);
    }
    
    // Main execution loop
    avm_run();
    
    // Check execution result
    if (executionFinished) {
        if (verbose) {
            printf("==============================\n");
            printf("Program execution completed normally\n");
            printf("Final PC: %u\n", pc);
        } else {
            printf("Program execution finished normally\n");
        }
    } else {
        if (verbose) {
            printf("==============================\n");
            printf("Program execution completed - reached end of code\n");
            printf("Final PC: %u\n", pc);
        } else {
            printf("Program execution finished normally\n");
        }
    }
    
    // Print stack state if requested
    if (printStack) {
        printf("==============================\n");
        avm_print_stack();
    }
    
    // Print final return value
    if (verbose) {
        printf("==============================\n");
        printf("Final return value: ");
        switch (retval.type) {
            case number_m:
                printf("%.3f (number)\n", retval.data.numVal);
                break;
            case string_m:
                printf("\"%s\" (string)\n", retval.data.strVal ? retval.data.strVal : "(null)");
                break;
            case bool_m:
                printf("%s (bool)\n", retval.data.boolVal ? "true" : "false");
                break;
            case nil_m:
                printf("nil\n");
                break;
            case undef_m:
                printf("undefined\n");
                break;
            default:
                printf("(%s)\n", avm_typetostring(&retval));
                break;
        }
    }
    
    // Cleanup and exit
    if (verbose) {
        printf("Cleaning up...\n");
    }
    
    avm_cleanup();
    
    if (verbose) {
        printf("AVM shutdown complete\n");
    }
    
    return 0;
}