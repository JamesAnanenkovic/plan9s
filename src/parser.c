#define _POSIX_C_SOURCE 200809L
#include "parser.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

Parser* parser_new(Lexer* lexer) {
    Parser* parser = malloc(sizeof(Parser));
    parser->lexer = lexer;
    parser->current = lexer_next_token(lexer);
    parser->peek = lexer_next_token(lexer);
    return parser;
}

void parser_free(Parser* parser) {
    free(parser->current.value);
    free(parser->peek.value);
    free(parser);
}

static Token advance(Parser* parser) {
    Token old = parser->current;
    parser->current = parser->peek;
    parser->peek = lexer_next_token(parser->lexer);
    return old;
}

static Token expect(Parser* parser, TokenType type) {
    if (parser->current.type != type) {
        fprintf(stderr, "Hata: Beklenen %s, bulunan %s (satir: %d, sutun: %d)\n",
                token_type_name(type), token_type_name(parser->current.type),
                parser->current.line, parser->current.col);
        exit(1);
    }
    return advance(parser);
}

static void skip_newlines(Parser* parser) {
    while (parser->current.type == TOKEN_NEWLINE) {
        advance(parser);
    }
}

static ASTNode* parse_expr(Parser* parser);
static ASTNode* parse_stmt(Parser* parser);
static ASTNode* parse_block(Parser* parser);

static ASTNode* parse_primary(Parser* parser) {
    Token tok = parser->current;

    switch (tok.type) {
        case TOKEN_INT_LIT: {
            advance(parser);
            ASTNode* node = ast_node_new(NODE_INT_LIT, tok.line, tok.col);
            node->as.int_lit.value = strdup(tok.value);
            return node;
        }
        case TOKEN_FLOAT_LIT: {
            advance(parser);
            ASTNode* node = ast_node_new(NODE_FLOAT_LIT, tok.line, tok.col);
            node->as.float_lit.value = strdup(tok.value);
            return node;
        }
        case TOKEN_STRING_LIT: {
            advance(parser);
            ASTNode* node = ast_node_new(NODE_STRING_LIT, tok.line, tok.col);
            node->as.string_lit.value = strdup(tok.value);
            return node;
        }
        case TOKEN_BOOL_LIT: {
            advance(parser);
            ASTNode* node = ast_node_new(NODE_BOOL_LIT, tok.line, tok.col);
            node->as.bool_lit.value = strdup(tok.value);
            return node;
        }
        case TOKEN_IDENT: {
            advance(parser);
            if (parser->current.type == TOKEN_LPAREN) {
                ASTNode* node = ast_node_new(NODE_CALL, tok.line, tok.col);
                node->as.call.name = strdup(tok.value);
                node->as.call.args = NULL;
                node->as.call.arg_count = 0;
                expect(parser, TOKEN_LPAREN);
                if (parser->current.type != TOKEN_RPAREN) {
                    node->as.call.args = malloc(sizeof(ASTNode*) * 32);
                    node->as.call.args[node->as.call.arg_count++] = parse_expr(parser);
                    while (parser->current.type == TOKEN_COMMA) {
                        advance(parser);
                        node->as.call.args[node->as.call.arg_count++] = parse_expr(parser);
                    }
                }
                expect(parser, TOKEN_RPAREN);
                return node;
            }
            ASTNode* node = ast_node_new(NODE_IDENT, tok.line, tok.col);
            node->as.ident.value = strdup(tok.value);
            return node;
        }
        case TOKEN_LPAREN: {
            advance(parser);
            ASTNode* expr = parse_expr(parser);
            expect(parser, TOKEN_RPAREN);
            return expr;
        }
        case TOKEN_PRINT: {
            advance(parser);
            ASTNode* node = ast_node_new(NODE_PRINT, tok.line, tok.col);
            node->as.print_stmt.args = NULL;
            node->as.print_stmt.arg_count = 0;
            if (parser->current.type != TOKEN_NEWLINE && parser->current.type != TOKEN_EOF) {
                node->as.print_stmt.args = malloc(sizeof(ASTNode*) * 32);
                node->as.print_stmt.args[node->as.print_stmt.arg_count++] = parse_expr(parser);
                while (parser->current.type == TOKEN_COMMA) {
                    advance(parser);
                    node->as.print_stmt.args[node->as.print_stmt.arg_count++] = parse_expr(parser);
                }
            }
            return node;
        }
        case TOKEN_LEN: {
            advance(parser);
            ASTNode* node = ast_node_new(NODE_LEN, tok.line, tok.col);
            expect(parser, TOKEN_LPAREN);
            node->as.len_expr.expr = parse_expr(parser);
            expect(parser, TOKEN_RPAREN);
            return node;
        }
        default:
            fprintf(stderr, "Hata: Beklenen ifade, bulunan %s (satir: %d, sutun: %d)\n",
                    token_type_name(tok.type), tok.line, tok.col);
            exit(1);
    }
}

static int get_precedence(TokenType type) {
    switch (type) {
        case TOKEN_OR: return 1;
        case TOKEN_AND: return 2;
        case TOKEN_EQ: case TOKEN_NEQ: return 3;
        case TOKEN_LT: case TOKEN_GT: case TOKEN_LTE: case TOKEN_GTE: return 4;
        case TOKEN_PLUS: case TOKEN_MINUS: return 5;
        case TOKEN_STAR: case TOKEN_SLASH: case TOKEN_PERCENT: return 6;
        default: return -1;
    }
}

static ASTNode* parse_expr_prec(Parser* parser, int min_prec) {
    ASTNode* left = parse_primary(parser);

    while (1) {
        int prec = get_precedence(parser->current.type);
        if (prec < min_prec) break;

        Token op = advance(parser);
        ASTNode* right = parse_expr_prec(parser, prec + 1);

        ASTNode* node = ast_node_new(NODE_BINARY_OP, op.line, op.col);
        node->as.binary_op.op = strdup(op.value);
        node->as.binary_op.left = left;
        node->as.binary_op.right = right;
        left = node;
    }

    return left;
}

static ASTNode* parse_expr(Parser* parser) {
    if (parser->current.type == TOKEN_MINUS || parser->current.type == TOKEN_NOT) {
        Token op = advance(parser);
        ASTNode* operand = parse_expr_prec(parser, 7);
        ASTNode* node = ast_node_new(NODE_UNARY_OP, op.line, op.col);
        node->as.unary_op.op = strdup(op.value);
        node->as.unary_op.operand = operand;
        return node;
    }
    return parse_expr_prec(parser, 1);
}

static ASTNode* parse_block(Parser* parser) {
    ASTNode* block = ast_node_new(NODE_BLOCK, parser->current.line, parser->current.col);
    block->as.block.stmts = malloc(sizeof(ASTNode*) * 256);
    block->as.block.count = 0;

    expect(parser, TOKEN_COLON);
    skip_newlines(parser);

    if (parser->current.type == TOKEN_INDENT) {
        advance(parser);
    }

    while (parser->current.type != TOKEN_DEDENT && parser->current.type != TOKEN_EOF) {
        skip_newlines(parser);
        if (parser->current.type == TOKEN_DEDENT || parser->current.type == TOKEN_EOF) break;
        if (parser->current.type == TOKEN_ELSE || parser->current.type == TOKEN_ELIF) break;
        block->as.block.stmts[block->as.block.count++] = parse_stmt(parser);
    }

    if (parser->current.type == TOKEN_DEDENT) {
        advance(parser);
    }

    return block;
}

static ASTNode* parse_if(Parser* parser) {
    Token tok = expect(parser, TOKEN_IF);
    ASTNode* node = ast_node_new(NODE_IF, tok.line, tok.col);
    node->as.if_stmt.cond = parse_expr(parser);
    node->as.if_stmt.body = parse_block(parser);

    skip_newlines(parser);

    if (parser->current.type == TOKEN_ELIF) {
        node->as.if_stmt.else_body = parse_if(parser);
    } else if (parser->current.type == TOKEN_ELSE) {
        advance(parser);
        node->as.if_stmt.else_body = parse_block(parser);
    } else {
        node->as.if_stmt.else_body = NULL;
    }

    return node;
}

static ASTNode* parse_for(Parser* parser) {
    Token tok = expect(parser, TOKEN_FOR);
    ASTNode* node = ast_node_new(NODE_FOR, tok.line, tok.col);
    node->as.for_stmt.var = strdup(expect(parser, TOKEN_IDENT).value);
    expect(parser, TOKEN_IN);
    node->as.for_stmt.start = parse_expr(parser);
    expect(parser, TOKEN_DOT);
    expect(parser, TOKEN_DOT);
    node->as.for_stmt.end = parse_expr(parser);
    node->as.for_stmt.body = parse_block(parser);
    return node;
}

static ASTNode* parse_while(Parser* parser) {
    Token tok = expect(parser, TOKEN_WHILE);
    ASTNode* node = ast_node_new(NODE_WHILE, tok.line, tok.col);
    node->as.while_stmt.cond = parse_expr(parser);
    node->as.while_stmt.body = parse_block(parser);
    return node;
}

static ASTNode* parse_func_def(Parser* parser) {
    Token tok = expect(parser, TOKEN_FN);
    ASTNode* node = ast_node_new(NODE_FUNC_DEF, tok.line, tok.col);
    node->as.func_def.name = strdup(expect(parser, TOKEN_IDENT).value);
    node->as.func_def.params = NULL;
    node->as.func_def.param_types = NULL;
    node->as.func_def.param_count = 0;
    node->as.func_def.return_type = NULL;

    if (parser->current.type == TOKEN_IDENT || parser->current.type == TOKEN_INT || parser->current.type == TOKEN_FLOAT || parser->current.type == TOKEN_STRING || parser->current.type == TOKEN_BOOL) {
        node->as.func_def.params = malloc(sizeof(char*) * 32);
        node->as.func_def.param_types = malloc(sizeof(char*) * 32);

        do {
            if (parser->current.type == TOKEN_COMMA) advance(parser);
            char* pname = strdup(expect(parser, TOKEN_IDENT).value);
            expect(parser, TOKEN_COLON);
            char* ptype = strdup(expect(parser, TOKEN_IDENT).value);
            node->as.func_def.params[node->as.func_def.param_count] = pname;
            node->as.func_def.param_types[node->as.func_def.param_count] = ptype;
            node->as.func_def.param_count++;
        } while (parser->current.type == TOKEN_COMMA);
    }

    if (parser->current.type == TOKEN_ARROW) {
        advance(parser);
        node->as.func_def.return_type = strdup(expect(parser, TOKEN_IDENT).value);
    }

    node->as.func_def.body = parse_block(parser);
    return node;
}

static ASTNode* parse_struct_def(Parser* parser) {
    Token tok = expect(parser, TOKEN_STRUCT);
    ASTNode* node = ast_node_new(NODE_STRUCT_DEF, tok.line, tok.col);
    node->as.struct_def.name = strdup(expect(parser, TOKEN_IDENT).value);
    expect(parser, TOKEN_COLON);
    skip_newlines(parser);

    node->as.struct_def.fields = malloc(sizeof(char*) * 32);
    node->as.struct_def.field_types = malloc(sizeof(char*) * 32);
    node->as.struct_def.field_count = 0;

    while (parser->current.type == TOKEN_IDENT && parser->peek.type == TOKEN_COLON) {
        char* fname = strdup(expect(parser, TOKEN_IDENT).value);
        expect(parser, TOKEN_COLON);
        char* ftype = strdup(expect(parser, TOKEN_IDENT).value);
        node->as.struct_def.fields[node->as.struct_def.field_count] = fname;
        node->as.struct_def.field_types[node->as.struct_def.field_count] = ftype;
        node->as.struct_def.field_count++;
        skip_newlines(parser);
    }

    return node;
}

static ASTNode* parse_return(Parser* parser) {
    Token tok = expect(parser, TOKEN_RETURN);
    ASTNode* node = ast_node_new(NODE_RETURN, tok.line, tok.col);
    if (parser->current.type != TOKEN_NEWLINE && parser->current.type != TOKEN_EOF) {
        node->as.return_stmt.value = parse_expr(parser);
    } else {
        node->as.return_stmt.value = NULL;
    }
    return node;
}

static ASTNode* parse_assign(Parser* parser) {
    char* name = strdup(expect(parser, TOKEN_IDENT).value);
    expect(parser, TOKEN_ASSIGN);
    ASTNode* value = parse_expr(parser);

    ASTNode* node = ast_node_new(NODE_ASSIGN, parser->current.line, parser->current.col);
    node->as.assign.name = name;
    node->as.assign.value = value;
    return node;
}

static ASTNode* parse_stmt(Parser* parser) {
    skip_newlines(parser);

    switch (parser->current.type) {
        case TOKEN_FN: return parse_func_def(parser);
        case TOKEN_STRUCT: return parse_struct_def(parser);
        case TOKEN_IF: return parse_if(parser);
        case TOKEN_FOR: return parse_for(parser);
        case TOKEN_WHILE: return parse_while(parser);
        case TOKEN_RETURN: return parse_return(parser);
        case TOKEN_IDENT:
            if (parser->peek.type == TOKEN_ASSIGN) return parse_assign(parser);
            return parse_expr(parser);
        case TOKEN_PRINT: return parse_expr(parser);
        default: return parse_expr(parser);
    }
}

ASTNode* parser_parse(Parser* parser) {
    ASTNode* program = ast_node_new(NODE_PROGRAM, 1, 1);
    program->as.program.stmts = malloc(sizeof(ASTNode*) * 256);
    program->as.program.count = 0;

    skip_newlines(parser);

    while (parser->current.type != TOKEN_EOF) {
        program->as.program.stmts[program->as.program.count++] = parse_stmt(parser);
        skip_newlines(parser);
    }

    return program;
}
