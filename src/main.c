#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lexer.h"
#include "parser.h"
#include "codegen.h"

char* read_file(const char* path) {
    FILE* file = fopen(path, "r");
    if (!file) {
        fprintf(stderr, "Hata: '%s' dosyasi acilamadi\n", path);
        exit(1);
    }

    fseek(file, 0, SEEK_END);
    long size = ftell(file);
    fseek(file, 0, SEEK_SET);

    char* source = malloc(size + 1);
    fread(source, 1, size, file);
    source[size] = '\0';
    fclose(file);

    return source;
}

void write_file(const char* path, const char* content) {
    FILE* file = fopen(path, "w");
    if (!file) {
        fprintf(stderr, "Hata: '%s' dosyasi yazilamadi\n", path);
        exit(1);
    }
    fprintf(file, "%s", content);
    fclose(file);
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        printf("Kullanim: plan8s <dosya.p8>\n");
        return 1;
    }

    char* source = read_file(argv[1]);

    Lexer* lexer = lexer_new(source);
    Parser* parser = parser_new(lexer);
    ASTNode* program = parser_parse(parser);

    char output_path[256];
    snprintf(output_path, sizeof(output_path), "/tmp/plan8s_output.c");

    FILE* output = fopen(output_path, "w");
    if (!output) {
        fprintf(stderr, "Hata: C cikti dosyasi yazilamadi\n");
        return 1;
    }

    Codegen* codegen = codegen_new(output);
    codegen_generate(codegen, program);
    fclose(output);

    char compile_cmd[512];
    snprintf(compile_cmd, sizeof(compile_cmd), "gcc -o /tmp/plan8s_program %s", output_path);
    int result = system(compile_cmd);

    if (result != 0) {
        fprintf(stderr, "Hata: Derleme basarisiz oldu\n");
        return 1;
    }

    printf("Basariyla derlendi! Calistiriliyor...\n\n");
    system("/tmp/plan8s_program");

    codegen_free(codegen);
    ast_node_free(program);
    free(source);

    return 0;
}
