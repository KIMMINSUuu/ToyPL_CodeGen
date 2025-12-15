#ifndef AST_H
#define AST_H

typedef enum {
    // Program structure
    NODE_PROGRAM,
    NODE_VAR_DECL,

    // Statements
    NODE_COMPOUND_STMT,
    NODE_ASSIGN_STMT,
    NODE_IF_STMT,
    NODE_WHILE_STMT,
    NODE_READ_STMT,
    NODE_WRITE_STMT,

    // Expressions
    NODE_OP,           // Binary operations
    NODE_CONST_INT,
    NODE_CONST_REAL,
    NODE_CONST_BOOL,
    NODE_IDENTIFIER,

    // Types
    NODE_TYPE_INT,
    NODE_TYPE_REAL,
    NODE_TYPE_BOOL
} NodeKind;

typedef enum {
    OP_PLUS,
    OP_MINUS,
    OP_MULT,
    OP_DIV,
    OP_EQ,
    OP_NEQ,
    OP_LT,
    OP_LE,
    OP_GT,
    OP_GE,
    OP_UMINUS
} OpKind;

typedef struct ASTNode {
    NodeKind kind;

    union {
        struct {
            char *name;
            struct ASTNode *var_decl;
            struct ASTNode *stmt;
        } program;

        struct {
            char **names;
            int name_count;
            struct ASTNode *type;
            struct ASTNode *next;
        } var_decl;

        struct {
            struct ASTNode **stmts;
            int stmt_count;
        } compound;

        struct {
            char *name;
            struct ASTNode *expr;
        } assign;

        struct {
            struct ASTNode *cond;
            struct ASTNode *then_stmt;
            struct ASTNode *else_stmt;
        } if_stmt;

        struct {
            struct ASTNode *cond;
            struct ASTNode *body;
        } while_stmt;

        struct {
            char **names;
            int name_count;
        } read_stmt;

        struct {
            struct ASTNode **exprs;
            int expr_count;
        } write_stmt;

        struct {
            OpKind op;
            struct ASTNode *left;
            struct ASTNode *right;
        } op;

        struct {
            int value;
        } const_int;

        struct {
            double value;
        } const_real;

        struct {
            int value;
        } const_bool;

        struct {
            char *name;
        } identifier;
    } data;
} ASTNode;

// AST creation functions
ASTNode* create_program_node(char *name, ASTNode *var_decl, ASTNode *stmt);
ASTNode* create_var_decl_node(char **names, int name_count, ASTNode *type);
ASTNode* create_type_node(NodeKind kind);
ASTNode* create_compound_node(ASTNode **stmts, int stmt_count);
ASTNode* create_assign_node(char *name, ASTNode *expr);
ASTNode* create_if_node(ASTNode *cond, ASTNode *then_stmt, ASTNode *else_stmt);
ASTNode* create_while_node(ASTNode *cond, ASTNode *body);
ASTNode* create_read_node(char **names, int name_count);
ASTNode* create_write_node(ASTNode **exprs, int expr_count);
ASTNode* create_op_node(OpKind op, ASTNode *left, ASTNode *right);
ASTNode* create_const_int_node(int value);
ASTNode* create_const_real_node(double value);
ASTNode* create_const_bool_node(int value);
ASTNode* create_identifier_node(char *name);

// AST traversal
void print_ast_preorder(ASTNode *node);

// AST cleanup
void free_ast(ASTNode *node);

// Helper for linking var declarations
void link_var_decl(ASTNode *first, ASTNode *next);

#endif
