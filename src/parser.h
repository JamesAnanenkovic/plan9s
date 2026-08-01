#ifndef PARSER_H
#define PARSER_H

#include "ast.h"

typedef struct {
    Lexer* lexer;
    Token current;
    Token peek;
} Parser;

Parser* parser_new(Lexer* lexer);
void parser_free(Parser* parser);
ASTNode* parser_parse(Parser* parser);

#endif
