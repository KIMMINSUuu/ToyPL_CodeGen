%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"
#include "codegen.h"
#include "parser_types.h"

extern int yylex();
extern int yyparse();
extern FILE *yyin;
extern int line_num;

void yyerror(const char *s);

ASTNode *ast_root = NULL;

StrList* create_str_list() {
    StrList *list = (StrList*)malloc(sizeof(StrList));
    list->capacity = 10;
    list->count = 0;
    list->items = (char**)malloc(sizeof(char*) * list->capacity);
    return list;
}

void add_to_str_list(StrList *list, char *item) {
    if (list->count >= list->capacity) {
        list->capacity *= 2;
        list->items = (char**)realloc(list->items, sizeof(char*) * list->capacity);
    }
    list->items[list->count++] = item;
}

NodeList* create_node_list() {
    NodeList *list = (NodeList*)malloc(sizeof(NodeList));
    list->capacity = 10;
    list->count = 0;
    list->items = (ASTNode**)malloc(sizeof(ASTNode*) * list->capacity);
    return list;
}

void add_to_node_list(NodeList *list, ASTNode *item) {
    if (list->count >= list->capacity) {
        list->capacity *= 2;
        list->items = (ASTNode**)realloc(list->items, sizeof(ASTNode*) * list->capacity);
    }
    list->items[list->count++] = item;
}

%}

%union {
    int intval;
    double realval;
    char *strval;
    ASTNode *node;
    StrList *str_list;
    NodeList *node_list;
    OpKind opkind;
}

%token PROGRAM VAR BEGIN_KW END IF THEN ELSE WHILE DO READ WRITE
%token INT REAL BOOL TRUE FALSE
%token ASSIGN PLUS MINUS MULT DIV
%token EQ NEQ LT LE GT GE
%token LPAREN RPAREN SEMICOLON COLON COMMA DOT

%token <strval> IDENTIFIER
%token <intval> NUM
%token <realval> REALNUM

%type <node> program var_section var_declaration type
%type <node> compound_stmt statement assignment_stmt if_stmt while_stmt
%type <node> read_stmt write_stmt expression simple_expression term factor
%type <str_list> identifier_list
%type <node_list> var_declarations statement_list expression_list
%type <opkind> relop

%left EQ NEQ LT LE GT GE
%left PLUS MINUS
%left MULT DIV
%right UMINUS

%%

program:
    PROGRAM IDENTIFIER SEMICOLON var_section compound_stmt DOT
    {
        ast_root = create_program_node($2, $4, $5);
        $$ = ast_root;
    }
    ;

var_section:
    /* empty */
    {
        $$ = NULL;
    }
    | VAR var_declarations
    {
        if ($2->count == 0) {
            $$ = NULL;
            free($2->items);
            free($2);
        } else {
            $$ = $2->items[0];
            for (int i = 1; i < $2->count; i++) {
                link_var_decl($$, $2->items[i]);
            }
            free($2->items);
            free($2);
        }
    }
    ;

var_declarations:
    var_declaration
    {
        $$ = create_node_list();
        if ($1 != NULL) {
            add_to_node_list($$, $1);
        }
    }
    | var_declarations var_declaration
    {
        $$ = $1;
        if ($2 != NULL) {
            add_to_node_list($$, $2);
        }
    }
    ;

var_declaration:
    identifier_list COLON type SEMICOLON
    {
        char **names = (char**)malloc(sizeof(char*) * $1->count);
        for (int i = 0; i < $1->count; i++) {
            names[i] = $1->items[i];
        }
        $$ = create_var_decl_node(names, $1->count, $3);
        free($1->items);
        free($1);
    }
    ;

identifier_list:
    IDENTIFIER
    {
        $$ = create_str_list();
        add_to_str_list($$, $1);
    }
    | identifier_list COMMA IDENTIFIER
    {
        $$ = $1;
        add_to_str_list($$, $3);
    }
    ;

type:
    INT
    {
        $$ = create_type_node(NODE_TYPE_INT);
    }
    | REAL
    {
        $$ = create_type_node(NODE_TYPE_REAL);
    }
    | BOOL
    {
        $$ = create_type_node(NODE_TYPE_BOOL);
    }
    ;

compound_stmt:
    BEGIN_KW statement_list END
    {
        ASTNode **stmts = (ASTNode**)malloc(sizeof(ASTNode*) * $2->count);
        for (int i = 0; i < $2->count; i++) {
            stmts[i] = $2->items[i];
        }
        $$ = create_compound_node(stmts, $2->count);
        free($2->items);
        free($2);
    }
    ;

statement_list:
    statement
    {
        $$ = create_node_list();
        if ($1 != NULL) {
            add_to_node_list($$, $1);
        }
    }
    | statement_list SEMICOLON statement
    {
        $$ = $1;
        if ($3 != NULL) {
            add_to_node_list($$, $3);
        }
    }
    ;

statement:
    /* empty */
    {
        $$ = NULL;
    }
    | assignment_stmt
    {
        $$ = $1;
    }
    | compound_stmt
    {
        $$ = $1;
    }
    | if_stmt
    {
        $$ = $1;
    }
    | while_stmt
    {
        $$ = $1;
    }
    | read_stmt
    {
        $$ = $1;
    }
    | write_stmt
    {
        $$ = $1;
    }
    ;

assignment_stmt:
    IDENTIFIER ASSIGN expression
    {
        $$ = create_assign_node($1, $3);
    }
    ;

if_stmt:
    IF expression THEN statement
    {
        $$ = create_if_node($2, $4, NULL);
    }
    | IF expression THEN statement ELSE statement
    {
        $$ = create_if_node($2, $4, $6);
    }
    ;

while_stmt:
    WHILE expression DO statement
    {
        $$ = create_while_node($2, $4);
    }
    ;

read_stmt:
    READ LPAREN identifier_list RPAREN
    {
        char **names = (char**)malloc(sizeof(char*) * $3->count);
        for (int i = 0; i < $3->count; i++) {
            names[i] = $3->items[i];
        }
        $$ = create_read_node(names, $3->count);
        free($3->items);
        free($3);
    }
    ;

write_stmt:
    WRITE LPAREN expression_list RPAREN
    {
        ASTNode **exprs = (ASTNode**)malloc(sizeof(ASTNode*) * $3->count);
        for (int i = 0; i < $3->count; i++) {
            exprs[i] = $3->items[i];
        }
        $$ = create_write_node(exprs, $3->count);
        free($3->items);
        free($3);
    }
    ;

expression_list:
    expression
    {
        $$ = create_node_list();
        add_to_node_list($$, $1);
    }
    | expression_list COMMA expression
    {
        $$ = $1;
        add_to_node_list($$, $3);
    }
    ;

expression:
    simple_expression
    {
        $$ = $1;
    }
    | simple_expression relop simple_expression
    {
        $$ = create_op_node($2, $1, $3);
    }
    ;

simple_expression:
    term
    {
        $$ = $1;
    }
    | simple_expression PLUS term
    {
        $$ = create_op_node(OP_PLUS, $1, $3);
    }
    | simple_expression MINUS term
    {
        $$ = create_op_node(OP_MINUS, $1, $3);
    }
    ;

term:
    factor
    {
        $$ = $1;
    }
    | term MULT factor
    {
        $$ = create_op_node(OP_MULT, $1, $3);
    }
    | term DIV factor
    {
        $$ = create_op_node(OP_DIV, $1, $3);
    }
    ;

factor:
    IDENTIFIER
    {
        $$ = create_identifier_node($1);
    }
    | NUM
    {
        $$ = create_const_int_node($1);
    }
    | REALNUM
    {
        $$ = create_const_real_node($1);
    }
    | TRUE
    {
        $$ = create_const_bool_node(1);
    }
    | FALSE
    {
        $$ = create_const_bool_node(0);
    }
    | LPAREN expression RPAREN
    {
        $$ = $2;
    }
    | MINUS factor %prec UMINUS
    {
        $$ = create_op_node(OP_UMINUS, $2, NULL);
    }
    ;

relop:
    EQ { $$ = OP_EQ; }
    | NEQ { $$ = OP_NEQ; }
    | LT { $$ = OP_LT; }
    | LE { $$ = OP_LE; }
    | GT { $$ = OP_GT; }
    | GE { $$ = OP_GE; }
    ;

%%

void yyerror(const char *s) {
    fprintf(stderr, "Syntax error at line %d: %s\n", line_num, s);
}

int main(int argc, char **argv) {
    if (argc > 1) {
        FILE *file = fopen(argv[1], "r");
        if (!file) {
            fprintf(stderr, "Error: Cannot open file '%s'\n", argv[1]);
            return 1;
        }
        yyin = file;
    }

    printf("ToyPL Compiler - Code Generator\n");
    printf("=================================\n\n");

    int result = yyparse();

    if (result == 0) {
        printf("Parsing successful!\n");
        printf("\nAbstract Syntax Tree (Preorder):\n");
        printf("--------------------------------\n");
        print_ast_preorder(ast_root);

        // Create code generator and generate target code
        CodeGenerator *cg = create_codegen();
        generate_code(cg, ast_root);

        // Print generated code
        print_code(cg);

        // Save to file
        char output_file[256];
        if (argc > 1) {
            snprintf(output_file, sizeof(output_file), "%s.code", argv[1]);
        } else {
            snprintf(output_file, sizeof(output_file), "output.code");
        }
        save_code(cg, output_file);

        // Cleanup
        free_codegen(cg);
        free_ast(ast_root);
    } else {
        printf("\nSyntax error detected!\n");
    }

    if (argc > 1) {
        fclose(yyin);
    }

    return result;
}
