#ifndef AST_H
#define AST_H

#include "lexer.h"

typedef enum {
    NODE_PROGRAM,
    NODE_FUNC_DEF,
    NODE_STRUCT_DEF,
    NODE_IF,
    NODE_FOR,
    NODE_WHILE,
    NODE_RETURN,
    NODE_ASSIGN,
    NODE_BINARY_OP,
    NODE_UNARY_OP,
    NODE_CALL,
    NODE_IDENT,
    NODE_INT_LIT,
    NODE_FLOAT_LIT,
    NODE_STRING_LIT,
    NODE_BOOL_LIT,
    NODE_RANGE,
    NODE_PRINT,
    NODE_LEN,
    NODE_TYPE_OF,
    NODE_BLOCK,
} NodeType;

typedef struct ASTNode {
    NodeType type;
    int line;
    int col;
    union {
        struct { struct ASTNode** stmts; int count; } program;
        struct { char* name; char** params; char** param_types; int param_count; char* return_type; struct ASTNode* body; } func_def;
        struct { char* name; char** fields; char** field_types; int field_count; } struct_def;
        struct { struct ASTNode* cond; struct ASTNode* body; struct ASTNode* else_body; } if_stmt;
        struct { char* var; struct ASTNode* start; struct ASTNode* end; struct ASTNode* body; } for_stmt;
        struct { struct ASTNode* cond; struct ASTNode* body; } while_stmt;
        struct { struct ASTNode* value; } return_stmt;
        struct { char* name; struct ASTNode* value; } assign;
        struct { char* op; struct ASTNode* left; struct ASTNode* right; } binary_op;
        struct { char* op; struct ASTNode* operand; } unary_op;
        struct { char* name; struct ASTNode** args; int arg_count; } call;
        struct { char* value; } ident;
        struct { char* value; } int_lit;
        struct { char* value; } float_lit;
        struct { char* value; } string_lit;
        struct { char* value; } bool_lit;
        struct { struct ASTNode* start; struct ASTNode* end; } range;
        struct { struct ASTNode** args; int arg_count; } print_stmt;
        struct { struct ASTNode* expr; } len_expr;
        struct { struct ASTNode* expr; } type_expr;
        struct { struct ASTNode** stmts; int count; } block;
    } as;
} ASTNode;

ASTNode* ast_node_new(NodeType type, int line, int col);
void ast_node_free(ASTNode* node);

#endif
