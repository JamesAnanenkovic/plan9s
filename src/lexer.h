#ifndef LEXER_H
#define LEXER_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

typedef enum {
    // Tek karakter tokenları
    TOKEN_LPAREN,       // (
    TOKEN_RPAREN,       // )
    TOKEN_COMMA,        // ,
    TOKEN_COLON,        // :
    TOKEN_DOT,          // .
    TOKEN_PLUS,         // +
    TOKEN_MINUS,        // -
    TOKEN_STAR,         // *
    TOKEN_SLASH,        // /
    TOKEN_PERCENT,      // %
    TOKEN_EQ,           // =
    TOKEN_NEQ,          // !=
    TOKEN_LT,           // <
    TOKEN_GT,           // >
    TOKEN_LTE,          // <=
    TOKEN_GTE,          // >=
    TOKEN_AND,          // &&
    TOKEN_OR,           // ||
    TOKEN_NOT,          // !
    TOKEN_ARROW,        // ->

    // Çift karakter tokenları
    TOKEN_ASSIGN,       // :=
    TOKEN_PLUS_ASSIGN,  // +=
    TOKEN_MINUS_ASSIGN, // -=
    TOKEN_STAR_ASSIGN,  // *=
    TOKEN_SLASH_ASSIGN, // /=

    // Literal'lar
    TOKEN_INT_LIT,      // 123
    TOKEN_FLOAT_LIT,    // 3.14
    TOKEN_STRING_LIT,   // "hello"
    TOKEN_BOOL_LIT,     // true, false

    // Identifier ve Keywords
    TOKEN_IDENT,        // degisken_adi
    TOKEN_FN,           // fn
    TOKEN_IF,           // if
    TOKEN_ELIF,         // elif
    TOKEN_ELSE,         // else
    TOKEN_FOR,          // for
    TOKEN_IN,           // in
    TOKEN_WHILE,        // while
    TOKEN_RETURN,       // return
    TOKEN_STRUCT,       // struct
    TOKEN_IMPORT,       // import
    TOKEN_PRINT,        // print
    TOKEN_LEN,          // len
    TOKEN_TYPE,         // type
    TOKEN_INT,          // int
    TOKEN_FLOAT,        // float
    TOKEN_STRING,       // string
    TOKEN_BOOL,         // bool
    TOKEN_VOID,         // void

    // Özel tokenlar
    TOKEN_NEWLINE,      // \n
    TOKEN_INDENT,       // girinti
    TOKEN_DEDENT,       // girinti azalması
    TOKEN_EOF,          // dosya sonu
    TOKEN_ERROR,        // hata
} TokenType;

typedef struct {
    TokenType type;
    char* value;
    int line;
    int col;
} Token;

typedef struct {
    const char* source;
    int pos;
    int line;
    int col;
    int indent_level;
    int* indent_stack;
    int indent_top;
} Lexer;

Lexer* lexer_new(const char* source);
void lexer_free(Lexer* lexer);
Token lexer_next_token(Lexer* lexer);
Token lexer_peek_token(Lexer* lexer);
const char* token_type_name(TokenType type);

#endif
