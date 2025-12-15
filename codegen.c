#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "codegen.h"

// Helper function to get opcode name
static const char* get_opcode_name(Opcode op) {
    switch(op) {
        case INSTR_LDC: return "ldc";
        case INSTR_LDO: return "ldo";
        case INSTR_SRO: return "sro";
        case INSTR_IND: return "ind";
        case INSTR_STO: return "sto";
        case INSTR_ADD: return "add";
        case INSTR_SUB: return "sub";
        case INSTR_MUL: return "mul";
        case INSTR_DIV: return "div";
        case INSTR_NEG: return "neg";
        case INSTR_EQU: return "equ";
        case INSTR_NEQ: return "neq";
        case INSTR_GRT: return "grt";
        case INSTR_LES: return "les";
        case INSTR_GEQ: return "geq";
        case INSTR_LEQ: return "leq";
        case INSTR_AND: return "and";
        case INSTR_OR: return "or";
        case INSTR_NOT: return "not";
        case INSTR_UJP: return "ujp";
        case INSTR_FJP: return "fjp";
        case INSTR_LABEL: return "LABEL";
        case INSTR_IN: return "in";
        case INSTR_OUT: return "out";
        case INSTR_STP: return "stp";
        default: return "UNKNOWN";
    }
}

CodeGenerator* create_codegen() {
    CodeGenerator *cg = (CodeGenerator*)malloc(sizeof(CodeGenerator));

    cg->code_capacity = 100;
    cg->code_size = 0;
    cg->code = (Instruction*)malloc(sizeof(Instruction) * cg->code_capacity);

    cg->symbol_capacity = 50;
    cg->symbol_count = 0;
    cg->symbols = (Symbol*)malloc(sizeof(Symbol) * cg->symbol_capacity);

    cg->next_address = 0;
    cg->label_counter = 0;

    return cg;
}

void free_codegen(CodeGenerator *cg) {
    if (!cg) return;

    // Free instructions with string operands
    for (int i = 0; i < cg->code_size; i++) {
        if (cg->code[i].opcode == INSTR_LABEL ||
            cg->code[i].opcode == INSTR_UJP ||
            cg->code[i].opcode == INSTR_FJP) {
            if (cg->code[i].operand.sval) {
                free(cg->code[i].operand.sval);
            }
        }
    }
    free(cg->code);

    // Free symbol table
    for (int i = 0; i < cg->symbol_count; i++) {
        free(cg->symbols[i].name);
    }
    free(cg->symbols);

    free(cg);
}

void emit(CodeGenerator *cg, Opcode opcode) {
    if (cg->code_size >= cg->code_capacity) {
        cg->code_capacity *= 2;
        cg->code = (Instruction*)realloc(cg->code, sizeof(Instruction) * cg->code_capacity);
    }

    cg->code[cg->code_size].opcode = opcode;
    cg->code_size++;
}

void emit_int(CodeGenerator *cg, Opcode opcode, int operand) {
    if (cg->code_size >= cg->code_capacity) {
        cg->code_capacity *= 2;
        cg->code = (Instruction*)realloc(cg->code, sizeof(Instruction) * cg->code_capacity);
    }

    cg->code[cg->code_size].opcode = opcode;
    cg->code[cg->code_size].operand.ival = operand;
    cg->code_size++;
}

void emit_real(CodeGenerator *cg, Opcode opcode, double operand) {
    if (cg->code_size >= cg->code_capacity) {
        cg->code_capacity *= 2;
        cg->code = (Instruction*)realloc(cg->code, sizeof(Instruction) * cg->code_capacity);
    }

    cg->code[cg->code_size].opcode = opcode;
    cg->code[cg->code_size].operand.rval = operand;
    cg->code_size++;
}

void emit_str(CodeGenerator *cg, Opcode opcode, char *operand) {
    if (cg->code_size >= cg->code_capacity) {
        cg->code_capacity *= 2;
        cg->code = (Instruction*)realloc(cg->code, sizeof(Instruction) * cg->code_capacity);
    }

    cg->code[cg->code_size].opcode = opcode;
    cg->code[cg->code_size].operand.sval = strdup(operand);
    cg->code_size++;
}

int add_symbol(CodeGenerator *cg, char *name, NodeKind type) {
    // Check if symbol already exists
    for (int i = 0; i < cg->symbol_count; i++) {
        if (strcmp(cg->symbols[i].name, name) == 0) {
            return i;  // Already exists
        }
    }

    if (cg->symbol_count >= cg->symbol_capacity) {
        cg->symbol_capacity *= 2;
        cg->symbols = (Symbol*)realloc(cg->symbols, sizeof(Symbol) * cg->symbol_capacity);
    }

    cg->symbols[cg->symbol_count].name = strdup(name);
    cg->symbols[cg->symbol_count].type = type;
    cg->symbols[cg->symbol_count].address = cg->next_address++;

    return cg->symbol_count++;
}

int lookup_symbol(CodeGenerator *cg, char *name) {
    for (int i = 0; i < cg->symbol_count; i++) {
        if (strcmp(cg->symbols[i].name, name) == 0) {
            return i;
        }
    }
    return -1;  // Not found
}

Symbol* get_symbol(CodeGenerator *cg, int index) {
    if (index < 0 || index >= cg->symbol_count) {
        return NULL;
    }
    return &cg->symbols[index];
}

int generate_label(CodeGenerator *cg) {
    return cg->label_counter++;
}

// Forward declarations for recursive code generation
static void gen_stmt(CodeGenerator *cg, ASTNode *node);
static void codeR(CodeGenerator *cg, ASTNode *node);  // Expression (rvalue)
static void codeL(CodeGenerator *cg, ASTNode *node);  // Variable (lvalue)
static void gen_var_decl(CodeGenerator *cg, ASTNode *node);

static void gen_var_decl(CodeGenerator *cg, ASTNode *node) {
    if (!node) return;

    if (node->kind == NODE_VAR_DECL) {
        // Add all variables in this declaration to symbol table
        for (int i = 0; i < node->data.var_decl.name_count; i++) {
            add_symbol(cg, node->data.var_decl.names[i], node->data.var_decl.type->kind);
        }

        // Process next declaration
        if (node->data.var_decl.next) {
            gen_var_decl(cg, node->data.var_decl.next);
        }
    }
}

// codeL(x) ≡ ldc ρ(x)
// Generates code to push the address of variable x onto stack
static void codeL(CodeGenerator *cg, ASTNode *node) {
    if (!node) return;

    if (node->kind == NODE_IDENTIFIER) {
        int sym_idx = lookup_symbol(cg, node->data.identifier.name);
        if (sym_idx >= 0) {
            // Push address of variable onto stack
            emit_int(cg, INSTR_LDC, cg->symbols[sym_idx].address);
        } else {
            fprintf(stderr, "Error: Undefined variable '%s'\n", node->data.identifier.name);
        }
    }
}

// codeR(x) ≡ codeL(x); ind
// codeR(c) ≡ ldc c
// codeR(e1 + e2) ≡ codeR(e1); codeR(e2); add
static void codeR(CodeGenerator *cg, ASTNode *node) {
    if (!node) return;

    switch(node->kind) {
        case NODE_CONST_INT:
            emit_int(cg, INSTR_LDC, node->data.const_int.value);
            break;

        case NODE_CONST_REAL:
            emit_real(cg, INSTR_LDC, node->data.const_real.value);
            break;

        case NODE_CONST_BOOL:
            emit_int(cg, INSTR_LDC, node->data.const_bool.value);
            break;

        case NODE_IDENTIFIER: {
            // codeR(x) = codeL(x); ind
            codeL(cg, node);
            emit(cg, INSTR_IND);
            break;
        }

        case NODE_OP: {
            if (node->data.op.op == OP_UMINUS) {
                // codeR(-e) = codeR(e); neg
                codeR(cg, node->data.op.left);
                emit(cg, INSTR_NEG);
            } else {
                // Binary operation: codeR(e1); codeR(e2); op
                codeR(cg, node->data.op.left);
                codeR(cg, node->data.op.right);

                // Emit operation based on OpKind from ast.h
                switch(node->data.op.op) {
                    case OP_PLUS: emit(cg, INSTR_ADD); break;
                    case OP_MINUS: emit(cg, INSTR_SUB); break;
                    case OP_MULT: emit(cg, INSTR_MUL); break;
                    case OP_DIV: emit(cg, INSTR_DIV); break;
                    case OP_EQ: emit(cg, INSTR_EQU); break;
                    case OP_NEQ: emit(cg, INSTR_NEQ); break;
                    case OP_LT: emit(cg, INSTR_LES); break;
                    case OP_LE: emit(cg, INSTR_LEQ); break;
                    case OP_GT: emit(cg, INSTR_GRT); break;
                    case OP_GE: emit(cg, INSTR_GEQ); break;
                    default: break;
                }
            }
            break;
        }

        default:
            break;
    }
}

// code(x = e) ≡ codeL(x); codeR(e); sto
static void gen_stmt(CodeGenerator *cg, ASTNode *node) {
    if (!node) return;

    switch(node->kind) {
        case NODE_COMPOUND_STMT:
            // code(st1; st2) = code(st1); code(st2)
            for (int i = 0; i < node->data.compound.stmt_count; i++) {
                gen_stmt(cg, node->data.compound.stmts[i]);
            }
            break;

        case NODE_ASSIGN_STMT: {
            // code(x = e) = codeL(x); codeR(e); sto
            ASTNode id_node;
            id_node.kind = NODE_IDENTIFIER;
            id_node.data.identifier.name = node->data.assign.name;

            codeL(cg, &id_node);
            codeR(cg, node->data.assign.expr);
            emit(cg, INSTR_STO);
            break;
        }

        case NODE_IF_STMT: {
            // code(if e then st) = codeR(e); fjp l; code(st); l:
            // code(if e then st1 else st2) = codeR(e); fjp l1; code(st1); ujp l2; l1: code(st2); l2:
            int else_label = generate_label(cg);
            int end_label = generate_label(cg);
            char label_buf[32];

            // Generate condition
            codeR(cg, node->data.if_stmt.cond);

            // Jump to else if false
            sprintf(label_buf, "L%d", else_label);
            emit_str(cg, INSTR_FJP, label_buf);

            // Then branch
            gen_stmt(cg, node->data.if_stmt.then_stmt);

            if (node->data.if_stmt.else_stmt) {
                // Jump to end after then
                sprintf(label_buf, "L%d", end_label);
                emit_str(cg, INSTR_UJP, label_buf);

                // Else label
                sprintf(label_buf, "L%d", else_label);
                emit_str(cg, INSTR_LABEL, label_buf);

                // Else branch
                gen_stmt(cg, node->data.if_stmt.else_stmt);

                // End label
                sprintf(label_buf, "L%d", end_label);
                emit_str(cg, INSTR_LABEL, label_buf);
            } else {
                // No else, just end label
                sprintf(label_buf, "L%d", else_label);
                emit_str(cg, INSTR_LABEL, label_buf);
            }
            break;
        }

        case NODE_WHILE_STMT: {
            // code(while e do st) = l1: codeR(e); fjp l2; code(st); ujp l1; l2:
            int start_label = generate_label(cg);
            int end_label = generate_label(cg);
            char label_buf[32];

            // Start label
            sprintf(label_buf, "L%d", start_label);
            emit_str(cg, INSTR_LABEL, label_buf);

            // Generate condition
            codeR(cg, node->data.while_stmt.cond);

            // Jump to end if false
            sprintf(label_buf, "L%d", end_label);
            emit_str(cg, INSTR_FJP, label_buf);

            // Loop body
            gen_stmt(cg, node->data.while_stmt.body);

            // Jump back to start
            sprintf(label_buf, "L%d", start_label);
            emit_str(cg, INSTR_UJP, label_buf);

            // End label
            sprintf(label_buf, "L%d", end_label);
            emit_str(cg, INSTR_LABEL, label_buf);
            break;
        }

        case NODE_READ_STMT:
            // For each variable: in; codeL(x); sto
            for (int i = 0; i < node->data.read_stmt.name_count; i++) {
                ASTNode id_node;
                id_node.kind = NODE_IDENTIFIER;
                id_node.data.identifier.name = node->data.read_stmt.names[i];

                emit(cg, INSTR_IN);
                codeL(cg, &id_node);
                emit(cg, INSTR_STO);
            }
            break;

        case NODE_WRITE_STMT:
            // For each expression: codeR(e); out
            for (int i = 0; i < node->data.write_stmt.expr_count; i++) {
                codeR(cg, node->data.write_stmt.exprs[i]);
                emit(cg, INSTR_OUT);
            }
            break;

        default:
            break;
    }
}

void generate_code(CodeGenerator *cg, ASTNode *root) {
    if (!root || root->kind != NODE_PROGRAM) {
        fprintf(stderr, "Error: Invalid program node\n");
        return;
    }

    // Process variable declarations
    if (root->data.program.var_decl) {
        gen_var_decl(cg, root->data.program.var_decl);
    }

    // Generate code for main statement
    gen_stmt(cg, root->data.program.stmt);

    // Emit stop instruction
    emit(cg, INSTR_STP);
}

void print_code(CodeGenerator *cg) {
    printf("\n========================================\n");
    printf("Generated Target Code\n");
    printf("========================================\n\n");

    printf("Symbol Table:\n");
    printf("----------------------------------------\n");
    printf("%-15s %-10s %s\n", "Name", "Type", "Address");
    printf("----------------------------------------\n");
    for (int i = 0; i < cg->symbol_count; i++) {
        const char *type_name = "UNKNOWN";
        switch(cg->symbols[i].type) {
            case NODE_TYPE_INT: type_name = "INT"; break;
            case NODE_TYPE_REAL: type_name = "REAL"; break;
            case NODE_TYPE_BOOL: type_name = "BOOL"; break;
            default: break;
        }
        printf("%-15s %-10s %d\n", cg->symbols[i].name, type_name, cg->symbols[i].address);
    }
    printf("\n");

    printf("Instructions:\n");
    printf("----------------------------------------\n");
    printf("%-5s %-10s %s\n", "Addr", "Opcode", "Operand");
    printf("----------------------------------------\n");

    for (int i = 0; i < cg->code_size; i++) {
        printf("%-5d %-10s ", i, get_opcode_name(cg->code[i].opcode));

        switch(cg->code[i].opcode) {
            case INSTR_LDC:
            case INSTR_LDO:
            case INSTR_SRO:
                printf("%d", cg->code[i].operand.ival);
                break;
            case INSTR_UJP:
            case INSTR_FJP:
            case INSTR_LABEL:
                printf("%s", cg->code[i].operand.sval);
                break;
            default:
                break;
        }
        printf("\n");
    }
    printf("----------------------------------------\n");
}

void save_code(CodeGenerator *cg, const char *filename) {
    FILE *fp = fopen(filename, "w");
    if (!fp) {
        fprintf(stderr, "Error: Cannot open file '%s' for writing\n", filename);
        return;
    }

    fprintf(fp, "# Symbol Table\n");
    for (int i = 0; i < cg->symbol_count; i++) {
        const char *type_name = "UNKNOWN";
        switch(cg->symbols[i].type) {
            case NODE_TYPE_INT: type_name = "INT"; break;
            case NODE_TYPE_REAL: type_name = "REAL"; break;
            case NODE_TYPE_BOOL: type_name = "BOOL"; break;
            default: break;
        }
        fprintf(fp, "# %s : %s @ %d\n", cg->symbols[i].name, type_name, cg->symbols[i].address);
    }
    fprintf(fp, "\n");

    fprintf(fp, "# Instructions\n");
    for (int i = 0; i < cg->code_size; i++) {
        fprintf(fp, "%s", get_opcode_name(cg->code[i].opcode));

        switch(cg->code[i].opcode) {
            case INSTR_LDC:
            case INSTR_LDO:
            case INSTR_SRO:
                fprintf(fp, " %d", cg->code[i].operand.ival);
                break;
            case INSTR_UJP:
            case INSTR_FJP:
            case INSTR_LABEL:
                fprintf(fp, " %s", cg->code[i].operand.sval);
                break;
            default:
                break;
        }
        fprintf(fp, "\n");
    }

    fclose(fp);
    printf("\nTarget code saved to '%s'\n", filename);
}
