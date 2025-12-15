#ifndef PARSER_TYPES_H
#define PARSER_TYPES_H

#include "ast.h"

// Helper structures for building lists
typedef struct {
    char **items;
    int count;
    int capacity;
} StrList;

typedef struct {
    ASTNode **items;
    int count;
    int capacity;
} NodeList;

// Function declarations
StrList* create_str_list();
void add_to_str_list(StrList *list, char *item);
NodeList* create_node_list();
void add_to_node_list(NodeList *list, ASTNode *item);

#endif
