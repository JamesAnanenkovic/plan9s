#ifndef CODEGEN_H
#define CODEGEN_H

#include "ast.h"
#include <stdio.h>

typedef struct {
    FILE* output;
    int indent;
    char* current_func;
} Codegen;

Codegen* codegen_new(FILE* output);
void codegen_free(Codegen* codegen);
void codegen_generate(Codegen* codegen, ASTNode* program);

#endif
