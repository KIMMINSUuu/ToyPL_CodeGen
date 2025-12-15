#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"

static const char* get_node_kind_name(NodeKind kind) {
    switch(kind) {
        case NODE_PROGRAM: return "PROGRAM";
        case NODE_VAR_DECL: return "VAR_DECL";
        case NODE_COMPOUND_STMT: return "COMPOUND_STMT";
        case NODE_ASSIGN_STMT: return "ASSIGN_STMT";
        case NODE_IF_STMT: return "IF_STMT";
        case NODE_WHILE_STMT: return "WHILE_STMT";
        case NODE_READ_STMT: return "READ_STMT";
        case NODE_WRITE_STMT: return "WRITE_STMT";
        case NODE_OP: return "OP";
        case NODE_CONST_INT: return "CONST_INT";
        case NODE_CONST_REAL: return "CONST_REAL";
        case NODE_CONST_BOOL: return "CONST_BOOL";
        case NODE_IDENTIFIER: return "IDENTIFIER";
        case NODE_TYPE_INT: return "TYPE_INT";
        case NODE_TYPE_REAL: return "TYPE_REAL";
        case NODE_TYPE_BOOL: return "TYPE_BOOL";
        default: return "UNKNOWN";
    }
}

static const char* get_op_name(OpKind op) {
    switch(op) {
        case OP_PLUS: return "+";
        case OP_MINUS: return "-";
        case OP_MULT: return "*";
        case OP_DIV: return "/";
        case OP_EQ: return "=";
        case OP_NEQ: return "<>";
        case OP_LT: return "<";
        case OP_LE: return "<=";
        case OP_GT: return ">";
        case OP_GE: return ">=";
        case OP_UMINUS: return "UMINUS";
        default: return "?";
    }
}

ASTNode* create_program_node(char *name, ASTNode *var_decl, ASTNode *stmt) {
    ASTNode *node = (ASTNode*)malloc(sizeof(ASTNode));
    node->kind = NODE_PROGRAM;
    node->data.program.name = name;
    node->data.program.var_decl = var_decl;
    node->data.program.stmt = stmt;
    return node;
}

ASTNode* create_var_decl_node(char **names, int name_count, ASTNode *type) {
    ASTNode *node = (ASTNode*)malloc(sizeof(ASTNode));
    node->kind = NODE_VAR_DECL;
    node->data.var_decl.names = names;
    node->data.var_decl.name_count = name_count;
    node->data.var_decl.type = type;
    node->data.var_decl.next = NULL;
    return node;
}

ASTNode* create_type_node(NodeKind kind) {
    ASTNode *node = (ASTNode*)malloc(sizeof(ASTNode));
    node->kind = kind;
    return node;
}

ASTNode* create_compound_node(ASTNode **stmts, int stmt_count) {
    ASTNode *node = (ASTNode*)malloc(sizeof(ASTNode));
    node->kind = NODE_COMPOUND_STMT;
    node->data.compound.stmts = stmts;
    node->data.compound.stmt_count = stmt_count;
    return node;
}

ASTNode* create_assign_node(char *name, ASTNode *expr) {
    ASTNode *node = (ASTNode*)malloc(sizeof(ASTNode));
    node->kind = NODE_ASSIGN_STMT;
    node->data.assign.name = name;
    node->data.assign.expr = expr;
    return node;
}

ASTNode* create_if_node(ASTNode *cond, ASTNode *then_stmt, ASTNode *else_stmt) {
    ASTNode *node = (ASTNode*)malloc(sizeof(ASTNode));
    node->kind = NODE_IF_STMT;
    node->data.if_stmt.cond = cond;
    node->data.if_stmt.then_stmt = then_stmt;
    node->data.if_stmt.else_stmt = else_stmt;
    return node;
}

ASTNode* create_while_node(ASTNode *cond, ASTNode *body) {
    ASTNode *node = (ASTNode*)malloc(sizeof(ASTNode));
    node->kind = NODE_WHILE_STMT;
    node->data.while_stmt.cond = cond;
    node->data.while_stmt.body = body;
    return node;
}

ASTNode* create_read_node(char **names, int name_count) {
    ASTNode *node = (ASTNode*)malloc(sizeof(ASTNode));
    node->kind = NODE_READ_STMT;
    node->data.read_stmt.names = names;
    node->data.read_stmt.name_count = name_count;
    return node;
}

ASTNode* create_write_node(ASTNode **exprs, int expr_count) {
    ASTNode *node = (ASTNode*)malloc(sizeof(ASTNode));
    node->kind = NODE_WRITE_STMT;
    node->data.write_stmt.exprs = exprs;
    node->data.write_stmt.expr_count = expr_count;
    return node;
}

ASTNode* create_op_node(OpKind op, ASTNode *left, ASTNode *right) {
    ASTNode *node = (ASTNode*)malloc(sizeof(ASTNode));
    node->kind = NODE_OP;
    node->data.op.op = op;
    node->data.op.left = left;
    node->data.op.right = right;
    return node;
}

ASTNode* create_const_int_node(int value) {
    ASTNode *node = (ASTNode*)malloc(sizeof(ASTNode));
    node->kind = NODE_CONST_INT;
    node->data.const_int.value = value;
    return node;
}

ASTNode* create_const_real_node(double value) {
    ASTNode *node = (ASTNode*)malloc(sizeof(ASTNode));
    node->kind = NODE_CONST_REAL;
    node->data.const_real.value = value;
    return node;
}

ASTNode* create_const_bool_node(int value) {
    ASTNode *node = (ASTNode*)malloc(sizeof(ASTNode));
    node->kind = NODE_CONST_BOOL;
    node->data.const_bool.value = value;
    return node;
}

ASTNode* create_identifier_node(char *name) {
    ASTNode *node = (ASTNode*)malloc(sizeof(ASTNode));
    node->kind = NODE_IDENTIFIER;
    node->data.identifier.name = name;
    return node;
}

void link_var_decl(ASTNode *first, ASTNode *next) {
    if (first == NULL) return;
    ASTNode *current = first;
    while (current->data.var_decl.next != NULL) {
        current = current->data.var_decl.next;
    }
    current->data.var_decl.next = next;
}

void print_ast_preorder(ASTNode *node) {
    if (node == NULL) return;

    printf("%s\n", get_node_kind_name(node->kind));

    switch(node->kind) {
        case NODE_PROGRAM:
            print_ast_preorder(node->data.program.var_decl);
            print_ast_preorder(node->data.program.stmt);
            break;

        case NODE_VAR_DECL:
            print_ast_preorder(node->data.var_decl.type);
            if (node->data.var_decl.next) {
                print_ast_preorder(node->data.var_decl.next);
            }
            break;

        case NODE_COMPOUND_STMT:
            for (int i = 0; i < node->data.compound.stmt_count; i++) {
                print_ast_preorder(node->data.compound.stmts[i]);
            }
            break;

        case NODE_ASSIGN_STMT:
            print_ast_preorder(node->data.assign.expr);
            break;

        case NODE_IF_STMT:
            print_ast_preorder(node->data.if_stmt.cond);
            print_ast_preorder(node->data.if_stmt.then_stmt);
            if (node->data.if_stmt.else_stmt) {
                print_ast_preorder(node->data.if_stmt.else_stmt);
            }
            break;

        case NODE_WHILE_STMT:
            print_ast_preorder(node->data.while_stmt.cond);
            print_ast_preorder(node->data.while_stmt.body);
            break;

        case NODE_READ_STMT:
            // Leaf node with identifiers
            break;

        case NODE_WRITE_STMT:
            for (int i = 0; i < node->data.write_stmt.expr_count; i++) {
                print_ast_preorder(node->data.write_stmt.exprs[i]);
            }
            break;

        case NODE_OP:
            print_ast_preorder(node->data.op.left);
            if (node->data.op.right) {
                print_ast_preorder(node->data.op.right);
            }
            break;

        case NODE_CONST_INT:
        case NODE_CONST_REAL:
        case NODE_CONST_BOOL:
        case NODE_IDENTIFIER:
        case NODE_TYPE_INT:
        case NODE_TYPE_REAL:
        case NODE_TYPE_BOOL:
            // Leaf nodes
            break;
    }
}

void free_ast(ASTNode *node) {
    if (node == NULL) return;

    switch(node->kind) {
        case NODE_PROGRAM:
            free(node->data.program.name);
            free_ast(node->data.program.var_decl);
            free_ast(node->data.program.stmt);
            break;

        case NODE_VAR_DECL:
            for (int i = 0; i < node->data.var_decl.name_count; i++) {
                free(node->data.var_decl.names[i]);
            }
            free(node->data.var_decl.names);
            free_ast(node->data.var_decl.type);
            free_ast(node->data.var_decl.next);
            break;

        case NODE_COMPOUND_STMT:
            for (int i = 0; i < node->data.compound.stmt_count; i++) {
                free_ast(node->data.compound.stmts[i]);
            }
            free(node->data.compound.stmts);
            break;

        case NODE_ASSIGN_STMT:
            free(node->data.assign.name);
            free_ast(node->data.assign.expr);
            break;

        case NODE_IF_STMT:
            free_ast(node->data.if_stmt.cond);
            free_ast(node->data.if_stmt.then_stmt);
            free_ast(node->data.if_stmt.else_stmt);
            break;

        case NODE_WHILE_STMT:
            free_ast(node->data.while_stmt.cond);
            free_ast(node->data.while_stmt.body);
            break;

        case NODE_READ_STMT:
            for (int i = 0; i < node->data.read_stmt.name_count; i++) {
                free(node->data.read_stmt.names[i]);
            }
            free(node->data.read_stmt.names);
            break;

        case NODE_WRITE_STMT:
            for (int i = 0; i < node->data.write_stmt.expr_count; i++) {
                free_ast(node->data.write_stmt.exprs[i]);
            }
            free(node->data.write_stmt.exprs);
            break;

        case NODE_OP:
            free_ast(node->data.op.left);
            free_ast(node->data.op.right);
            break;

        case NODE_IDENTIFIER:
            free(node->data.identifier.name);
            break;

        default:
            break;
    }

    free(node);
}
