#ifndef CODEGEN_H
#define CODEGEN_H

#include "ast.h"
#include <stdio.h>

// Instruction opcodes for stack-based virtual machine (based on lecture materials)
typedef enum {
    // Memory operations
    INSTR_LDC,         // ldc v: load constant - SP++; STORE[SP] = v
    INSTR_LDO,         // ldo a: load offset - SP++; STORE[SP] = STORE[a]
    INSTR_SRO,         // sro a: store offset - STORE[a] = STORE[SP]; SP--
    INSTR_IND,         // ind: indirect load - STORE[SP] = STORE[STORE[SP]]
    INSTR_STO,         // sto: indirect store - STORE[STORE[SP-1]] = STORE[SP]; SP -= 2

    // Arithmetic operations
    INSTR_ADD,         // add
    INSTR_SUB,         // sub
    INSTR_MUL,         // mul
    INSTR_DIV,         // div
    INSTR_NEG,         // neg (unary minus)

    // Comparison operations
    INSTR_EQU,         // equ: equal
    INSTR_NEQ,         // neq: not equal
    INSTR_GRT,         // grt: greater than
    INSTR_LES,         // les: less than
    INSTR_GEQ,         // geq: greater or equal
    INSTR_LEQ,         // leq: less or equal

    // Logical operations
    INSTR_AND,         // and
    INSTR_OR,          // or
    INSTR_NOT,         // not

    // Control flow
    INSTR_UJP,         // ujp: unconditional jump - PC = a
    INSTR_FJP,         // fjp: false jump - if STORE[SP] = false then PC = a; SP--
    INSTR_LABEL,       // label (pseudo instruction for code generation)

    // I/O operations
    INSTR_IN,          // in: input - SP++; STORE[SP] = input
    INSTR_OUT,         // out: output - output STORE[SP]; SP--

    // Special
    INSTR_STP          // stp: stop execution
} Opcode;

// Instruction structure
typedef struct {
    Opcode opcode;
    union {
        int ival;       // For integer constants, addresses, labels
        double rval;    // For real constants
        char *sval;     // For labels
    } operand;
} Instruction;

// Symbol table entry
typedef struct {
    char *name;
    NodeKind type;      // NODE_TYPE_INT, NODE_TYPE_REAL, NODE_TYPE_BOOL
    int address;        // Variable address (offset in STORE)
} Symbol;

// Code generator state
typedef struct {
    Instruction *code;      // Generated instructions
    int code_size;          // Number of instructions
    int code_capacity;      // Allocated capacity

    Symbol *symbols;        // Symbol table
    int symbol_count;       // Number of symbols
    int symbol_capacity;    // Allocated capacity

    int next_address;       // Next available address
    int label_counter;      // For generating unique labels
} CodeGenerator;

// Code generator functions
CodeGenerator* create_codegen();
void free_codegen(CodeGenerator *cg);

// Generate code from AST
void generate_code(CodeGenerator *cg, ASTNode *root);

// Emit instructions
void emit(CodeGenerator *cg, Opcode opcode);
void emit_int(CodeGenerator *cg, Opcode opcode, int operand);
void emit_real(CodeGenerator *cg, Opcode opcode, double operand);
void emit_str(CodeGenerator *cg, Opcode opcode, char *operand);

// Symbol table operations
int add_symbol(CodeGenerator *cg, char *name, NodeKind type);
int lookup_symbol(CodeGenerator *cg, char *name);
Symbol* get_symbol(CodeGenerator *cg, int index);

// Label generation
int generate_label(CodeGenerator *cg);

// Print generated code
void print_code(CodeGenerator *cg);

// Save code to file
void save_code(CodeGenerator *cg, const char *filename);

#endif
