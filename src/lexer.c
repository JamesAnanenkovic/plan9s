#define _POSIX_C_SOURCE 200809L
#include "lexer.h"

Lexer* lexer_new(const char* source) {
    Lexer* lexer = malloc(sizeof(Lexer));
    lexer->source = source;
    lexer->pos = 0;
    lexer->line = 1;
    lexer->col = 1;
    lexer->indent_level = 0;
    lexer->indent_stack = malloc(sizeof(int) * 256);
    lexer->indent_stack[0] = 0;
    lexer->indent_top = 1;
    return lexer;
}

void lexer_free(Lexer* lexer) {
    free(lexer->indent_stack);
    free(lexer);
}

static char current_char(Lexer* lexer) {
    return lexer->source[lexer->pos];
}

static char peek_char(Lexer* lexer) {
    return lexer->source[lexer->pos + 1];
}

static void advance(Lexer* lexer) {
    if (current_char(lexer) == '\n') {
        lexer->line++;
        lexer->col = 1;
    } else {
        lexer->col++;
    }
    lexer->pos++;
}

static int count_indent(Lexer* lexer) {
    int count = 0;
    while (current_char(lexer) == ' ' || current_char(lexer) == '\t') {
        if (current_char(lexer) == ' ') count++;
        else count += 4; // tab = 4 bosluk
        advance(lexer);
    }
    return count;
}

static Token make_token(TokenType type, const char* value, int line, int col) {
    Token token;
    token.type = type;
    token.value = strdup(value);
    token.line = line;
    token.col = col;
    return token;
}

static Token make_error(const char* msg, int line, int col) {
    Token token;
    token.type = TOKEN_ERROR;
    token.value = strdup(msg);
    token.line = line;
    token.col = col;
    return token;
}

static Token read_number(Lexer* lexer) {
    int start_col = lexer->col;
    int start_line = lexer->line;
    char buffer[256];
    int i = 0;

    while (isdigit(current_char(lexer))) {
        buffer[i++] = current_char(lexer);
        advance(lexer);
    }

    if (current_char(lexer) == '.' && isdigit(peek_char(lexer))) {
        buffer[i++] = current_char(lexer);
        advance(lexer);
        while (isdigit(current_char(lexer))) {
            buffer[i++] = current_char(lexer);
            advance(lexer);
        }
        buffer[i] = '\0';
        return make_token(TOKEN_FLOAT_LIT, buffer, start_line, start_col);
    }

    buffer[i] = '\0';
    return make_token(TOKEN_INT_LIT, buffer, start_line, start_col);
}

static Token read_string(Lexer* lexer) {
    int start_col = lexer->col;
    int start_line = lexer->line;
    advance(lexer); // opening quote
    char buffer[1024];
    int i = 0;

    while (current_char(lexer) != '"' && current_char(lexer) != '\0') {
        if (current_char(lexer) == '\\') {
            advance(lexer);
            switch (current_char(lexer)) {
                case 'n': buffer[i++] = '\n'; break;
                case 't': buffer[i++] = '\t'; break;
                case '\\': buffer[i++] = '\\'; break;
                case '"': buffer[i++] = '"'; break;
                default: buffer[i++] = current_char(lexer); break;
            }
        } else {
            buffer[i++] = current_char(lexer);
        }
        advance(lexer);
    }

    if (current_char(lexer) == '\0') {
        return make_error("Unterminated string", start_line, start_col);
    }

    advance(lexer); // closing quote
    buffer[i] = '\0';
    return make_token(TOKEN_STRING_LIT, buffer, start_line, start_col);
}

static TokenType check_keyword(const char* word) {
    if (strcmp(word, "fn") == 0) return TOKEN_FN;
    if (strcmp(word, "if") == 0) return TOKEN_IF;
    if (strcmp(word, "elif") == 0) return TOKEN_ELIF;
    if (strcmp(word, "else") == 0) return TOKEN_ELSE;
    if (strcmp(word, "for") == 0) return TOKEN_FOR;
    if (strcmp(word, "in") == 0) return TOKEN_IN;
    if (strcmp(word, "while") == 0) return TOKEN_WHILE;
    if (strcmp(word, "return") == 0) return TOKEN_RETURN;
    if (strcmp(word, "struct") == 0) return TOKEN_STRUCT;
    if (strcmp(word, "import") == 0) return TOKEN_IMPORT;
    if (strcmp(word, "print") == 0) return TOKEN_PRINT;
    if (strcmp(word, "len") == 0) return TOKEN_LEN;
    if (strcmp(word, "type") == 0) return TOKEN_TYPE;
    if (strcmp(word, "int") == 0) return TOKEN_INT;
    if (strcmp(word, "float") == 0) return TOKEN_FLOAT;
    if (strcmp(word, "string") == 0) return TOKEN_STRING;
    if (strcmp(word, "bool") == 0) return TOKEN_BOOL;
    if (strcmp(word, "void") == 0) return TOKEN_VOID;
    if (strcmp(word, "true") == 0) return TOKEN_BOOL_LIT;
    if (strcmp(word, "false") == 0) return TOKEN_BOOL_LIT;
    return TOKEN_IDENT;
}

static Token read_identifier(Lexer* lexer) {
    int start_col = lexer->col;
    int start_line = lexer->line;
    char buffer[256];
    int i = 0;

    while (isalnum(current_char(lexer)) || current_char(lexer) == '_') {
        buffer[i++] = current_char(lexer);
        advance(lexer);
    }
    buffer[i] = '\0';

    TokenType type = check_keyword(buffer);
    return make_token(type, buffer, start_line, start_col);
}

Token lexer_next_token(Lexer* lexer) {
    int start_col = lexer->col;
    int start_line = lexer->line;
    char c = current_char(lexer);

    if (c == '\0') {
        return make_token(TOKEN_EOF, "EOF", lexer->line, lexer->col);
    }

    if (c == '\n') {
        advance(lexer);
        int indent = count_indent(lexer);

        if (current_char(lexer) == '\n' || current_char(lexer) == '#') {
            while (current_char(lexer) == '\n' || current_char(lexer) == '#') {
                if (current_char(lexer) == '#') {
                    while (current_char(lexer) != '\n' && current_char(lexer) != '\0') {
                        advance(lexer);
                    }
                    if (current_char(lexer) == '\n') advance(lexer);
                } else {
                    advance(lexer);
                }
            }
            indent = count_indent(lexer);
        }

        if (current_char(lexer) == '\0') {
            Token dedents[256];
            int dedent_count = 0;
            while (lexer->indent_top > 1) {
                lexer->indent_top--;
                dedents[dedent_count++] = make_token(TOKEN_DEDENT, "DEDENT", lexer->line, lexer->col);
            }
            if (dedent_count > 0) return dedents[0];
            return make_token(TOKEN_EOF, "EOF", lexer->line, lexer->col);
        }

        if (indent > lexer->indent_stack[lexer->indent_top - 1]) {
            lexer->indent_stack[lexer->indent_top++] = indent;
            return make_token(TOKEN_INDENT, "INDENT", lexer->line, lexer->col);
        }

        if (indent < lexer->indent_stack[lexer->indent_top - 1]) {
            while (lexer->indent_top > 1 && lexer->indent_stack[lexer->indent_top - 1] > indent) {
                lexer->indent_top--;
            }
            if (lexer->indent_stack[lexer->indent_top - 1] != indent) {
                return make_error("Inconsistent indentation", lexer->line, lexer->col);
            }
            return make_token(TOKEN_DEDENT, "DEDENT", lexer->line, lexer->col);
        }

        return lexer_next_token(lexer);
    }

    if (c == '#') {
        while (current_char(lexer) != '\n' && current_char(lexer) != '\0') {
            advance(lexer);
        }
        return lexer_next_token(lexer);
    }

    if (c == ' ' || c == '\t') {
        advance(lexer);
        return lexer_next_token(lexer);
    }

    if (isdigit(c)) return read_number(lexer);
    if (c == '"') return read_string(lexer);
    if (isalpha(c) || c == '_') return read_identifier(lexer);

    advance(lexer);

    switch (c) {
        case '(': return make_token(TOKEN_LPAREN, "(", start_line, start_col);
        case ')': return make_token(TOKEN_RPAREN, ")", start_line, start_col);
        case ',': return make_token(TOKEN_COMMA, ",", start_line, start_col);
        case '+':
            if (current_char(lexer) == '=') { advance(lexer); return make_token(TOKEN_PLUS_ASSIGN, "+=", start_line, start_col); }
            return make_token(TOKEN_PLUS, "+", start_line, start_col);
        case '-':
            if (current_char(lexer) == '=') { advance(lexer); return make_token(TOKEN_MINUS_ASSIGN, "-=", start_line, start_col); }
            if (current_char(lexer) == '>') { advance(lexer); return make_token(TOKEN_ARROW, "->", start_line, start_col); }
            return make_token(TOKEN_MINUS, "-", start_line, start_col);
        case '*':
            if (current_char(lexer) == '=') { advance(lexer); return make_token(TOKEN_STAR_ASSIGN, "*=", start_line, start_col); }
            return make_token(TOKEN_STAR, "*", start_line, start_col);
        case '/':
            if (current_char(lexer) == '=') { advance(lexer); return make_token(TOKEN_SLASH_ASSIGN, "/=", start_line, start_col); }
            return make_token(TOKEN_SLASH, "/", start_line, start_col);
        case '%': return make_token(TOKEN_PERCENT, "%", start_line, start_col);
        case '=':
            if (current_char(lexer) == '=') { advance(lexer); return make_token(TOKEN_EQ, "==", start_line, start_col); }
            return make_token(TOKEN_EQ, "=", start_line, start_col);
        case '!':
            if (current_char(lexer) == '=') { advance(lexer); return make_token(TOKEN_NEQ, "!=", start_line, start_col); }
            return make_token(TOKEN_NOT, "!", start_line, start_col);
        case '<':
            if (current_char(lexer) == '=') { advance(lexer); return make_token(TOKEN_LTE, "<=", start_line, start_col); }
            return make_token(TOKEN_LT, "<", start_line, start_col);
        case '>':
            if (current_char(lexer) == '=') { advance(lexer); return make_token(TOKEN_GTE, ">=", start_line, start_col); }
            return make_token(TOKEN_GT, ">", start_line, start_col);
        case '&':
            if (current_char(lexer) == '&') { advance(lexer); return make_token(TOKEN_AND, "&&", start_line, start_col); }
            return make_error("Invalid character '&'", start_line, start_col);
        case '|':
            if (current_char(lexer) == '|') { advance(lexer); return make_token(TOKEN_OR, "||", start_line, start_col); }
            return make_error("Invalid character '|'", start_line, start_col);
        case ':':
            if (current_char(lexer) == '=') { advance(lexer); return make_token(TOKEN_ASSIGN, ":=", start_line, start_col); }
            return make_token(TOKEN_COLON, ":", start_line, start_col);
        case '.': return make_token(TOKEN_DOT, ".", start_line, start_col);
        default:
            return make_error("Unexpected character", start_line, start_col);
    }
}

const char* token_type_name(TokenType type) {
    switch (type) {
        case TOKEN_LPAREN: return "LPAREN";
        case TOKEN_RPAREN: return "RPAREN";
        case TOKEN_COMMA: return "COMMA";
        case TOKEN_COLON: return "COLON";
        case TOKEN_DOT: return "DOT";
        case TOKEN_PLUS: return "PLUS";
        case TOKEN_MINUS: return "MINUS";
        case TOKEN_STAR: return "STAR";
        case TOKEN_SLASH: return "SLASH";
        case TOKEN_PERCENT: return "PERCENT";
        case TOKEN_EQ: return "EQ";
        case TOKEN_NEQ: return "NEQ";
        case TOKEN_LT: return "LT";
        case TOKEN_GT: return "GT";
        case TOKEN_LTE: return "LTE";
        case TOKEN_GTE: return "GTE";
        case TOKEN_AND: return "AND";
        case TOKEN_OR: return "OR";
        case TOKEN_NOT: return "NOT";
        case TOKEN_ARROW: return "ARROW";
        case TOKEN_ASSIGN: return "ASSIGN";
        case TOKEN_PLUS_ASSIGN: return "PLUS_ASSIGN";
        case TOKEN_MINUS_ASSIGN: return "MINUS_ASSIGN";
        case TOKEN_STAR_ASSIGN: return "STAR_ASSIGN";
        case TOKEN_SLASH_ASSIGN: return "SLASH_ASSIGN";
        case TOKEN_INT_LIT: return "INT_LIT";
        case TOKEN_FLOAT_LIT: return "FLOAT_LIT";
        case TOKEN_STRING_LIT: return "STRING_LIT";
        case TOKEN_BOOL_LIT: return "BOOL_LIT";
        case TOKEN_IDENT: return "IDENT";
        case TOKEN_FN: return "FN";
        case TOKEN_IF: return "IF";
        case TOKEN_ELIF: return "ELIF";
        case TOKEN_ELSE: return "ELSE";
        case TOKEN_FOR: return "FOR";
        case TOKEN_IN: return "IN";
        case TOKEN_WHILE: return "WHILE";
        case TOKEN_RETURN: return "RETURN";
        case TOKEN_STRUCT: return "STRUCT";
        case TOKEN_IMPORT: return "IMPORT";
        case TOKEN_PRINT: return "PRINT";
        case TOKEN_LEN: return "LEN";
        case TOKEN_TYPE: return "TYPE";
        case TOKEN_INT: return "INT";
        case TOKEN_FLOAT: return "FLOAT";
        case TOKEN_STRING: return "STRING";
        case TOKEN_BOOL: return "BOOL";
        case TOKEN_VOID: return "VOID";
        case TOKEN_NEWLINE: return "NEWLINE";
        case TOKEN_INDENT: return "INDENT";
        case TOKEN_DEDENT: return "DEDENT";
        case TOKEN_EOF: return "EOF";
        case TOKEN_ERROR: return "ERROR";
    }
    return "UNKNOWN";
}
