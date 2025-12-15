%{
#include <stdio.h>
#include <string.h>
#include "ast.h"
#include "codegen.h"
#include "parser_types.h"
#include "toypl.tab.h"

int line_num = 1;
%}

%option noyywrap

DIGIT    [0-9]
LETTER   [a-zA-Z]
ID       {LETTER}({LETTER}|{DIGIT}|_)*
NUMBER   {DIGIT}+
REAL     {DIGIT}+\.{DIGIT}+

%%

"program"       { return PROGRAM; }
"var"           { return VAR; }
"begin"         { return BEGIN_KW; }
"end"           { return END; }
"if"            { return IF; }
"then"          { return THEN; }
"else"          { return ELSE; }
"while"         { return WHILE; }
"do"            { return DO; }
"read"          { return READ; }
"write"         { return WRITE; }
"int"           { return INT; }
"real"          { return REAL; }
"bool"          { return BOOL; }
"true"          { return TRUE; }
"false"         { return FALSE; }

{ID}            { yylval.strval = strdup(yytext); return IDENTIFIER; }
{NUMBER}        { yylval.intval = atoi(yytext); return NUM; }
{REAL}          { yylval.realval = atof(yytext); return REALNUM; }

":="            { return ASSIGN; }
"+"             { return PLUS; }
"-"             { return MINUS; }
"*"             { return MULT; }
"/"             { return DIV; }
"="             { return EQ; }
"<>"            { return NEQ; }
"<"             { return LT; }
"<="            { return LE; }
">"             { return GT; }
">="            { return GE; }
"("             { return LPAREN; }
")"             { return RPAREN; }
";"             { return SEMICOLON; }
":"             { return COLON; }
","             { return COMMA; }
"."             { return DOT; }

[ \t]+          { /* skip whitespace */ }
\n              { line_num++; }
"//".*          { /* skip single-line comment */ }

.               { printf("Lexical error at line %d: unexpected character '%s'\n", line_num, yytext); }

%%
