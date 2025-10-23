%{
#include"libraries/header.h"
#include"libraries/symtable.h"
#include"libraries/quad.h"
#include "parser.h"

char* replaceslash(char**string);
void insert(unsigned int numline,unsigned int numToken,char*content,char*type,char*specific);
int numtoken=0;
int comment_nesting_level = 0;
int comment_start_line = 0;
int comment_start_pos = 0;
int comment_end_line = 0;
int comment_end_pos = 0;
int stringopens=0;
%}

%option noyywrap
%option header-file="scanner.h"
%option yylineno
%x IN_COMMENT
%x SINGLELINECOMMENT

id   [a-zA-Z][a-zA-Z_0-9]*
string \"(\\.|\\\n|[^"\\])*\" 
decimal [0-9]+\.[0-9]*
number [0-9]+
%%

"{" {insert(yylineno,++numtoken,yytext,"PUNCTUATION","LEFTBRACKET");  return T_LEFTBRACKET;}
"}" {insert(yylineno,++numtoken,yytext,"PUNCTUATION","RIGHTBRACKET"); return T_RIGHTBRACKET;}
"[" {insert(yylineno,++numtoken,yytext,"PUNCTUATION","LEFTBRACE");  return T_LEFTBRACE;}
"]" {insert(yylineno,++numtoken,yytext,"PUNCTUATION","RIGHTBRACE"); return T_RIGHTBRACE;}
"(" {insert(yylineno,++numtoken,yytext,"PUNCTUATION","LEFTPARENTHESIS"); return T_LEFTPARENTHESIS;}
")" {insert(yylineno,++numtoken,yytext,"PUNCTUATION","RIGHTPARENTHESIS"); return T_RIGHTPARENTHESIS;}
";" {insert(yylineno,++numtoken,yytext,"PUNCTUATION","SEMICOLON"); return T_SEMICOLON;}
"," {insert(yylineno,++numtoken,yytext,"PUNCTUATION","COMMA"); return T_COMMA;}
":" {insert(yylineno,++numtoken,yytext,"PUNCTUATION","COLON"); return T_COLON;}
"::" {insert(yylineno,++numtoken,yytext,"PUNCTUATION","2COLON"); return T_2COLON;}
"." {insert(yylineno,++numtoken,yytext,"PUNCTUATION","DOT"); return T_DOT;}
".." {insert(yylineno,++numtoken,yytext,"PUNCTUATION","2DOT"); return T_2DOT;}
"if"  { insert(yylineno,++numtoken,yytext,"KEYWORD","IF");yylval.strVal = strdup(yytext); return T_IF; }
"else"  { insert(yylineno,++numtoken,yytext,"KEYWORD","ELSE");yylval.strVal = strdup(yytext); return T_ELSE; }
"while"  { insert(yylineno,++numtoken,yytext,"KEYWORD","WHILE");yylval.strVal = strdup(yytext);return T_WHILE;}
"for"  { insert(yylineno,++numtoken,yytext,"KEYWORD","FOR");yylval.strVal = strdup(yytext); return T_FOR;}
"function"  { insert(yylineno,++numtoken,yytext,"KEYWORD","FUNCTION");yylval.strVal = strdup(yytext); return T_FUNCTION;}
"return"  { insert(yylineno,++numtoken,yytext,"KEYWORD","RETURN");yylval.strVal = strdup(yytext); return T_RETURN; }
"break"  { insert(yylineno,++numtoken,yytext,"KEYWORD","BREAK");yylval.strVal = strdup(yytext); return T_BREAK;}
"continue"  { insert(yylineno,++numtoken,yytext,"KEYWORD","CONTINUE");yylval.strVal = strdup(yytext); return T_CONTINUE;}
"and"  { insert(yylineno,++numtoken,yytext,"KEYWORD","AND");yylval.strVal = strdup(yytext); return T_AND;}
"not"  { insert(yylineno,++numtoken,yytext,"KEYWORD","NOT");yylval.strVal = strdup(yytext); return T_NOT;}
"or"  { insert(yylineno,++numtoken,yytext,"KEYWORD","OR");yylval.strVal = strdup(yytext); return T_OR; }
"local"  { insert(yylineno,++numtoken,yytext,"KEYWORD","LOCAL");yylval.strVal = strdup(yytext); return T_LOCAL; }
"true"  { insert(yylineno,++numtoken,yytext,"KEYWORD","TRUE");yylval.strVal = strdup(yytext); return T_TRUE;}
"false"  { insert(yylineno,++numtoken,yytext,"KEYWORD","FALSE");yylval.strVal = strdup(yytext); return T_FALSE;}
"nil"  { insert(yylineno,++numtoken,yytext,"KEYWORD","NIL");yylval.strVal = strdup(yytext); return T_NIL;}
"=" {insert(yylineno,++numtoken,yytext,"OPERATOR","SET"); return T_SET;}
"+" {insert(yylineno,++numtoken,yytext,"OPERATOR","PLUS"); return T_PLUS;}
"-" {insert(yylineno,++numtoken,yytext,"OPERATOR","MINUS"); return T_MINUS;}
"*" {insert(yylineno,++numtoken,yytext,"OPERATOR","MULTIPLICATION"); return T_MULTIPLICATION;}
"/" {insert(yylineno,++numtoken,yytext,"OPERATOR","DIVISION"); return T_DIVISION;}
"%" {insert(yylineno,++numtoken,yytext,"OPERATOR","MOD"); return T_MOD;}
"==" {insert(yylineno,++numtoken,yytext,"OPERATOR","EQUALS"); return T_EQUALS;}
"!=" {insert(yylineno,++numtoken,yytext,"OPERATOR","UNEQUAL"); return T_UNEQUAL;}
"++" {insert(yylineno,++numtoken,yytext,"OPERATOR","PLUS1"); return T_PLUS1;}
"--" {insert(yylineno,++numtoken,yytext,"OPERATOR","MINUS1"); return T_MINUS1;}
">" {insert(yylineno,++numtoken,yytext,"OPERATOR","MORETHAN"); return T_MORETHAN;}
"<" {insert(yylineno,++numtoken,yytext,"OPERATOR","LESSTHAN"); return T_LESSTHAN;}
">=" {insert(yylineno,++numtoken,yytext,"OPERATOR","MORETHANEQUAL"); return T_MORETHANEQUAL;}
"<=" {insert(yylineno,++numtoken,yytext,"OPERATOR","LESSTHANEQUAL"); return T_LESSTHANEQUAL;}
"//" { BEGIN(SINGLELINECOMMENT);}
<SINGLELINECOMMENT>. {}
<SINGLELINECOMMENT>\n { 
      //  insert(yylval,yylineno-1,++numtoken,yytext,"COMMENT","SINGLELINECOMMENT");
        /* insert(yylval,yylineno-1,++numtoken,yytext,"COMMENT","SINGLELINECOMMENT"); */
        BEGIN(INITIAL);
        /* return T_SINGLE_LINE_COMMENT; */ }

"/*"    {
            comment_start_line = yylineno;
            comment_start_pos = yyleng;
            BEGIN(IN_COMMENT);
        }
<IN_COMMENT>"/*"  { 
        comment_nesting_level++; 
    }

<IN_COMMENT>"*"+"/"    {
          if (comment_nesting_level == 0) {

            comment_end_line = yylineno;
            comment_end_pos = yyleng;
            char text[20]; 
            sprintf(text, "%d", comment_start_line);
           // insert(yylval,yylineno,++numtoken,text,"COMMENT","MULTILINECOMMENT"); 
            BEGIN(INITIAL); 
            /* return T_MULTI_LINE_COMMENT; */
        } else {
            comment_nesting_level--;
            char text[20]; 
            sprintf(text, "%d", comment_start_line);
          //  insert(yylval,yylineno,++numtoken,text,"COMMENT","NESTEDMULTILINECOMMENT"); return 1;
        }
    }

<IN_COMMENT>"*"+     {}
<IN_COMMENT>[^/*\n]+ {}
<IN_COMMENT>[/]      {}
<IN_COMMENT>\n       {}

<IN_COMMENT><<EOF>>    {
    printf("Error:%dsxolia anoixta  sth grammh %d, position %d\n", comment_nesting_level+1, comment_start_line, comment_start_pos);
    /* return -1; */
}


\n {}
{id} {
    insert(yylineno,++numtoken,yytext,"ID",yytext); yylval.strVal = strdup(yytext); return T_ID;}
{string} {
    char* temp = strdup(yytext);
    temp[strlen(temp)-1] = '\0';
    char* content = temp + 1;
    char* replaced = replaceslash(&content);
    insert(yylineno, ++numtoken, replaced, "STRING", content);
    yylval.strVal = strdup(replaced);
    free(replaced);
    free(temp);
    return T_STRING;
}
{decimal} {insert(yylineno,++numtoken,yytext,"DECIMAL",yytext); yylval.floatVal = atof(yytext);  return T_DECIMAL;}
{number} {insert(yylineno,++numtoken,yytext,"INT",yytext); yylval.intVal = atoi(yytext); return T_INT;}
<<EOF>>    {return T_EOF;}
%%

char* replaceslash(char**str){
    char*temp=*str;
    char*new=malloc(strlen(temp)*sizeof(char));
    char*newstart=new;
    int j=0;
    for(int i=0;i<strlen(temp);i++){
        if(temp[i]=='\\'){
            switch(temp[i+1]){
                case 'n':
                    new[j]='\n';
                    i++;
                    break;
                case 't':
                    new[j]='\t';
                    i++;
                    break;
                case '\\':
                    new[j]='\\';
                    i++;
                    break;
            }
        }else{
            new[j]=temp[i];
        }
        new[j+1]='\0';
        j++;
    }
    return new;
}

void insert(unsigned int numline,unsigned int numToken,char*content,char*type,char*specific){
     
   //printf("NUMLINE: %d NUMTOKEN: %d CONTENT: %s TYPE: %s specific: %s\n",numline,numToken,content,type,specific); 
}
