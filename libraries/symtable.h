#ifndef SYMTABLE_H
#define SYMTABLE_H

/*CSD4497 STAVROS GIAKOUMAKIS*/
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>
#include <stddef.h>

typedef struct SymTable_S *SymTable_T;

/*creates a symtable*/
SymTable_T SymTable_new(void);

/*frees all allocated memory*/
void SymTable_free(SymTable_T oSymTable);

/*returns the length of the symtable*/
unsigned int SymTable_getLength(SymTable_T oSymTable);

/*adds a new key to the table*/
int SymTable_put(SymTable_T oSymTable, const char *pcKey, const void *pvValue);

/*removes given key from symtable(if it exists)*/
int SymTable_remove(SymTable_T oSymTable, const char *pcKey);

/*checks if given key exists and returns 1 if it does,0 if it doesn't*/
int SymTable_contains(SymTable_T oSymTable, const char *pcKey);

/*returns the value of given key*/
void *SymTable_get(SymTable_T oSymTable, const char *pcKey);

/*Applies given function  to all keys-values*/
void SymTable_map(SymTable_T oSymTable, void (*pfApply)(const char *pcKey, void *pvValue, void *pvExtra), const void *pvExtra);

typedef struct Variable{
    const char *name;
    unsigned int scope;
    unsigned int line;
    unsigned int offset;      
    unsigned char offset_assigned; 
} Variable;

typedef struct Function{
    const char *name;
    // List of arguments
    unsigned int scope;
    unsigned int line;
    unsigned int totalLocals;
    unsigned int iaddress;
} Function;

enum SymbolType{
    GLOBAL,
    LOCAL,
    FORMAL,
    USERFUNC,
    LIBFUNC
};

typedef struct SymbolTableEntry{
    int isActive;
    union
    {
        Variable *varVal;
        Function *funcVal;
    } value;
    enum SymbolType type;
} tableEntry;

tableEntry* newentry(char* id,int scope,int yylineno,enum SymbolType);

//tableEntry* SymTable_ScopeSearch(SymTable_T oSymTable,int scope);

typedef struct scopelist{
    tableEntry* entry;
    struct scopelist*next;
}scopelist;


tableEntry* scopelookup(scopelist* list[],int scope,char*key);
void scopelistinsert(scopelist**head,tableEntry* entry);
int scopelistsearch(scopelist* list[],int scope,char*key);
int scopelistsearch_global(scopelist* list[],char*key);
int libraryfuncheck(char*name);
void scopeturnon(scopelist* list[],int scope);
void scopeturnoff(scopelist* list[],int scope);
int existsasfunc(scopelist* list[],char*name,int list_capacity);
int existsasvar(scopelist* list[],int scope,char*name);
void free_scopelist(scopelist* list);
void free_entry(tableEntry* entry);


#endif // SYMTABLE_H
