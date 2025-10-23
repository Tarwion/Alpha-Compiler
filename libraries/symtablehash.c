#include "symtable.h"
#define HASH_MULTIPLIER 65599
#define BUCKETS 15
/*list of keys and values*/
struct pairs{
    char *key;
    void *value;
    struct pairs *next;

};
/*array of pairs structs,my hash table*/
struct SymTable_S{
    struct pairs **head;
    unsigned int length;
};
/* Return a hash code for pcKey. */
static unsigned int SymTable_hash(const char *pcKey){
	size_t ui;
	unsigned int uiHash = 0U;
	for (ui = 0U; pcKey[ui] != '\0'; ui++)
		uiHash = uiHash * HASH_MULTIPLIER + pcKey[ui];
	return (uiHash%BUCKETS);

}
/*creates a symtable*/
SymTable_T SymTable_new(void){
    SymTable_T new = malloc(sizeof(struct SymTable_S));
    new->head = calloc(BUCKETS, sizeof(struct pairs*)); // <-- zero-initialize!
    new->length = 0;
    return new;
}
/*returns the length of the symtable*/
unsigned int SymTable_getLength(SymTable_T oSymTable){
    assert(oSymTable);
    return oSymTable->length;
}
/*adds a new key to the table*/
int SymTable_put(SymTable_T oSymTable, const char *pcKey, const void *pvValue){
    struct pairs *new;
    char *keytmp;
    assert(pcKey && pvValue);
    int index=SymTable_hash(pcKey);
    if(SymTable_contains(oSymTable,pcKey)){
        return 0;
    }
    keytmp=malloc(strlen(pcKey)+1);
    strcpy(keytmp,pcKey);
    new=malloc(sizeof(struct pairs));
    new->key=keytmp;
    new->value=(void*)pvValue;
    new->next=oSymTable->head[index];
    oSymTable->head[index]=new;
    oSymTable->length++;
    return 1;
} 

/*checks if given key exists and returns 1 if it does,0 if it doesn't*/

int SymTable_contains(SymTable_T oSymTable, const char *pcKey){
    struct pairs *current=oSymTable->head[SymTable_hash(pcKey)];
    assert(oSymTable && pcKey);
    while (current!=NULL){
        if(!strcmp(current->key,pcKey)){
            return 1;
        }
        current=current->next;
    }
    return 0;
} 
/*returns the value of given key*/
void *SymTable_get(SymTable_T oSymTable, const char *pcKey){
    int index=SymTable_hash(pcKey);
    struct pairs*current=oSymTable->head[index];
    assert(oSymTable && pcKey);
    while(current!=NULL){
        if(!strcmp(current->key,pcKey)){
            return current->value;
        }
        current=current->next;
    }
    return NULL;
}
/*removes given key from symtable(if it exists)*/
int SymTable_remove(SymTable_T oSymTable, const char *pcKey){
    int index=SymTable_hash(pcKey);
    struct pairs*current=oSymTable->head[index];
    struct pairs*beforecurrent=NULL;
    assert(pcKey);
    while(current!=NULL){
        if(!strcmp(current->key,pcKey)){
            if(beforecurrent==NULL){
                oSymTable->head[index]=current->next;
            }else{
                beforecurrent->next=current->next;
            }
            oSymTable->length--;
            free(current->key);
            free(current);
            return 1;
        }
        beforecurrent=current;
        current=current->next;
    }
    return 0;
}



tableEntry* SymTable_ScopeSearch(SymTable_T oSymTable,int scope){

}



tableEntry* newentry(char* id,int scope,int yylineno,enum SymbolType lol){
    tableEntry*entry=malloc(sizeof(tableEntry));
    entry->isActive=1;
    entry->type=lol;
    if(lol==USERFUNC){
        entry->value.funcVal=malloc(sizeof(Function));
        entry->value.funcVal->line=yylineno;
        entry->value.funcVal->name=strdup(id);
        entry->value.funcVal->scope=scope;
    }else if(lol==LIBFUNC){
        entry->value.funcVal=malloc(sizeof(Function));
        entry->value.funcVal->line=yylineno;
        entry->value.funcVal->name=strdup(id);
        entry->value.funcVal->scope=0;
    }else{
        entry->value.funcVal=malloc(sizeof(Variable));
        entry->value.varVal->line=yylineno;
        entry->value.varVal->name=strdup(id);
        entry->value.varVal->scope=scope;
        entry->value.varVal->offset_assigned=0;
        entry->value.varVal->offset=0;
    }
    return entry;
}

void free_entry(tableEntry* entry) {
    if (!entry) return;
    if (entry->type == USERFUNC || entry->type == LIBFUNC) {
        if (entry->value.funcVal) {
            free((void*)entry->value.funcVal->name); // cast away const
            free(entry->value.funcVal);
        }
    } else {
        if (entry->value.varVal) {
            free((void*)entry->value.varVal->name); // cast away const
            free(entry->value.varVal);
        }
    }
    free(entry);
}

void free_scopelist(scopelist* list) {
    while (list) {
        scopelist* next = list->next;
        if (list->entry) free_entry(list->entry);
        free(list);
        list = next;
    }
}

void scopelistinsert(scopelist** head, tableEntry* entry) {
    scopelist *node = malloc(sizeof(scopelist));
    node->entry = entry;
    node->next = *head;
    *head = node;;
}

int scopelistsearch(scopelist* list[], int scope, char* key) {
    scopelist* temp = list[scope];
    while (temp) {
        if (temp->entry) {
            if ((temp->entry->type == USERFUNC || temp->entry->type == LIBFUNC) && temp->entry->isActive == 1) {
                if (!strcmp(temp->entry->value.funcVal->name, key)) {
                    return 1;
                }
            } else {
                if (!strcmp(temp->entry->value.varVal->name, key) && temp->entry->isActive == 1) {
                    return 1;
                }
            }
        }
        temp = temp->next;
    }
    return 0;
}

int scopelistsearch_global(scopelist* list[], char* key) {
    scopelist* temp = list[0];
    while (temp) {
        if (temp->entry) {
            if ((temp->entry->type == USERFUNC || temp->entry->type == LIBFUNC)) {
                if (!strcmp(temp->entry->value.funcVal->name, key)) {
                    return 1;
                }
            } else {
                if (!strcmp(temp->entry->value.varVal->name, key)) {
                    return 1;
                }
            }
        }
        temp = temp->next;
    }
    return 0;
}



int libraryfuncheck(char*name){
    char arr[12][30]={"print","input","objectmemberkeys","objecttotalmembers","objectcopy","argument","typeof","strtonum","sqrt","cos","sin","totalarguments"};
    for(int i=0;i<12;i++){
        if(!strcmp(arr[i],name)){
            return 1;
        }
    }
    return 0;
}

void scopeturnoff(scopelist* list[], int scope) {
    scopelist* temp = list[scope];
    while (temp) {
        if (temp->entry) temp->entry->isActive = 0;
        temp = temp->next;
    }
}

void scopeturnon(scopelist* list[], int scope) {
    scopelist* temp = list[scope];
    while (temp) {
        if (temp->entry) temp->entry->isActive = 1;
        temp = temp->next;
    }
}

int existsasfunc(scopelist* list[], char* name, int list_capacity) {
    for (int i = 0; i < list_capacity; i++) {
        scopelist* temp = list[i];
        while (temp) {
            if (temp->entry) {
                if ((temp->entry->type == USERFUNC) && temp->entry->isActive == 1) {
                    if (!strcmp(temp->entry->value.funcVal->name, name)) {
                        return 1;
                    }
                }
            }
            temp = temp->next;
        }
    }
    return 0;
}

tableEntry* scopelookup(scopelist* list[], int scope, char* key) {
    if (!list) return NULL;
    for (int i = scope; i >= 0; i--) {
        scopelist* temp = list[i];
        while (temp) { // Only enter if temp is not NULL
            if (temp->entry) {
                if ((temp->entry->type == USERFUNC || temp->entry->type == LIBFUNC) && temp->entry->isActive == 1) {
                    if (!strcmp(temp->entry->value.funcVal->name, key)) {
                        return temp->entry;
                    }
                } else {
                    if (!strcmp(temp->entry->value.varVal->name, key) && temp->entry->isActive == 1) {
                        return temp->entry;
                    }
                }
            }
            temp = temp->next;
        }
    }
    return NULL;
}

int existsasvar(scopelist* list[], int scope, char* name) {
    for (int i = scope; i >= 0; i--) {
        scopelist* temp = list[i];
        while (temp) {
            if (temp->entry) {
                if ((temp->entry->type == GLOBAL || temp->entry->type == LOCAL || temp->entry->type == FORMAL) && temp->entry->isActive == 1) {
                    if (!strcmp(temp->entry->value.varVal->name, name)) {
                        return 1;
                    }
                }
            }
            temp = temp->next;
        }
    }
    return 0;
}