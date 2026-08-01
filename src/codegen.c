#define _POSIX_C_SOURCE 200809L
#include "codegen.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char* name;
    char* type;
} VarEntry;

typedef struct {
    VarEntry entries[256];
    int count;
} VarTable;

Codegen* codegen_new(FILE* output) {
    Codegen* codegen = malloc(sizeof(Codegen));
    codegen->output = output;
    codegen->indent = 0;
    codegen->current_func = NULL;
    return codegen;
}

void codegen_free(Codegen* codegen) {
    free(codegen->current_func);
    free(codegen);
}

static void emit_indent(Codegen* codegen) {
    for (int i = 0; i < codegen->indent; i++) {
        fprintf(codegen->output, "    ");
    }
}

static void codegen_node(Codegen* codegen, ASTNode* node);
static void codegen_block(Codegen* codegen, ASTNode* block, VarTable* vars);

static char* get_expr_type(ASTNode* node, VarTable* vars) {
    switch (node->type) {
        case NODE_INT_LIT: return "int";
        case NODE_FLOAT_LIT: return "double";
        case NODE_STRING_LIT: return "char*";
        case NODE_BOOL_LIT: return "int";
        case NODE_IDENT:
            for (int i = vars->count - 1; i >= 0; i--) {
                if (strcmp(vars->entries[i].name, node->as.ident.value) == 0)
                    return vars->entries[i].type;
            }
            return "int";
        case NODE_BINARY_OP: return "int";
        case NODE_CALL: return "int";
        default: return "int";
    }
}

static void add_var(VarTable* vars, char* name, char* type) {
    vars->entries[vars->count].name = strdup(name);
    vars->entries[vars->count].type = strdup(type);
    vars->count++;
}

static void codegen_block(Codegen* codegen, ASTNode* block, VarTable* vars) {
    codegen->indent++;
    for (int i = 0; i < block->as.block.count; i++) {
        ASTNode* stmt = block->as.block.stmts[i];
        emit_indent(codegen);

        if (stmt->type == NODE_ASSIGN) {
            char* type = get_expr_type(stmt->as.assign.value, vars);
            int found = 0;
            for (int j = vars->count - 1; j >= 0; j--) {
                if (strcmp(vars->entries[j].name, stmt->as.assign.name) == 0) {
                    found = 1;
                    break;
                }
            }
            if (!found) {
                add_var(vars, stmt->as.assign.name, type);
                fprintf(codegen->output, "%s %s = ", type, stmt->as.assign.name);
            } else {
                fprintf(codegen->output, "%s = ", stmt->as.assign.name);
            }
            codegen_node(codegen, stmt->as.assign.value);
            fprintf(codegen->output, ";\n");
        } else if (stmt->type == NODE_IF) {
            codegen_node(codegen, stmt);
            fprintf(codegen->output, "\n");
        } else if (stmt->type == NODE_FOR) {
            codegen_node(codegen, stmt);
            fprintf(codegen->output, "\n");
        } else if (stmt->type == NODE_WHILE) {
            codegen_node(codegen, stmt);
            fprintf(codegen->output, "\n");
        } else {
            codegen_node(codegen, stmt);
            fprintf(codegen->output, ";\n");
        }
    }
    codegen->indent--;
}

static void codegen_func_def(Codegen* codegen, ASTNode* node) {
    char* return_type = node->as.func_def.return_type ? node->as.func_def.return_type : "int";
    fprintf(codegen->output, "%s %s(", return_type, node->as.func_def.name);

    for (int i = 0; i < node->as.func_def.param_count; i++) {
        if (i > 0) fprintf(codegen->output, ", ");
        fprintf(codegen->output, "%s %s", node->as.func_def.param_types[i], node->as.func_def.params[i]);
    }

    fprintf(codegen->output, ") {\n");

    VarTable vars = {0};
    for (int i = 0; i < node->as.func_def.param_count; i++) {
        add_var(&vars, node->as.func_def.params[i], node->as.func_def.param_types[i]);
    }

    codegen->current_func = strdup(node->as.func_def.name);
    codegen_block(codegen, node->as.func_def.body, &vars);

    if (strcmp(return_type, "void") == 0) {
        emit_indent(codegen);
        fprintf(codegen->output, "return 0;\n");
    }

    free(codegen->current_func);
    codegen->current_func = NULL;

    for (int i = 0; i < vars.count; i++) {
        free(vars.entries[i].name);
        free(vars.entries[i].type);
    }

    fprintf(codegen->output, "}\n\n");
}

static void codegen_struct_def(Codegen* codegen, ASTNode* node) {
    fprintf(codegen->output, "typedef struct {\n");
    for (int i = 0; i < node->as.struct_def.field_count; i++) {
        fprintf(codegen->output, "    %s %s;\n", node->as.struct_def.field_types[i], node->as.struct_def.fields[i]);
    }
    fprintf(codegen->output, "} %s;\n\n", node->as.struct_def.name);
}

static void codegen_if(Codegen* codegen, ASTNode* node) {
    fprintf(codegen->output, "if (");
    codegen_node(codegen, node->as.if_stmt.cond);
    fprintf(codegen->output, ") {\n");

    VarTable vars = {0};
    codegen_block(codegen, node->as.if_stmt.body, &vars);

    if (node->as.if_stmt.else_body) {
        emit_indent(codegen);
        if (node->as.if_stmt.else_body->type == NODE_IF) {
            fprintf(codegen->output, "} else ");
            codegen_node(codegen, node->as.if_stmt.else_body);
        } else {
            fprintf(codegen->output, "} else {\n");
            codegen_block(codegen, node->as.if_stmt.else_body, &vars);
            emit_indent(codegen);
            fprintf(codegen->output, "}");
        }
    } else {
        emit_indent(codegen);
        fprintf(codegen->output, "}");
    }

    for (int i = 0; i < vars.count; i++) {
        free(vars.entries[i].name);
        free(vars.entries[i].type);
    }
}

static void codegen_for(Codegen* codegen, ASTNode* node) {
    fprintf(codegen->output, "for (int %s = ", node->as.for_stmt.var);
    codegen_node(codegen, node->as.for_stmt.start);
    fprintf(codegen->output, "; %s < ", node->as.for_stmt.var);
    codegen_node(codegen, node->as.for_stmt.end);
    fprintf(codegen->output, "; %s++) {\n", node->as.for_stmt.var);

    VarTable vars = {0};
    add_var(&vars, node->as.for_stmt.var, "int");
    codegen_block(codegen, node->as.for_stmt.body, &vars);

    emit_indent(codegen);
    fprintf(codegen->output, "}");

    for (int i = 0; i < vars.count; i++) {
        free(vars.entries[i].name);
        free(vars.entries[i].type);
    }
}

static void codegen_while(Codegen* codegen, ASTNode* node) {
    fprintf(codegen->output, "while (");
    codegen_node(codegen, node->as.while_stmt.cond);
    fprintf(codegen->output, ") {\n");

    VarTable vars = {0};
    codegen_block(codegen, node->as.while_stmt.body, &vars);

    emit_indent(codegen);
    fprintf(codegen->output, "}");

    for (int i = 0; i < vars.count; i++) {
        free(vars.entries[i].name);
        free(vars.entries[i].type);
    }
}

static void codegen_binary_op(Codegen* codegen, ASTNode* node) {
    fprintf(codegen->output, "(");
    codegen_node(codegen, node->as.binary_op.left);
    fprintf(codegen->output, " %s ", node->as.binary_op.op);
    codegen_node(codegen, node->as.binary_op.right);
    fprintf(codegen->output, ")");
}

static void codegen_unary_op(Codegen* codegen, ASTNode* node) {
    fprintf(codegen->output, "%s", node->as.unary_op.op);
    codegen_node(codegen, node->as.unary_op.operand);
}

static void codegen_call(Codegen* codegen, ASTNode* node) {
    fprintf(codegen->output, "%s(", node->as.call.name);
    for (int i = 0; i < node->as.call.arg_count; i++) {
        if (i > 0) fprintf(codegen->output, ", ");
        codegen_node(codegen, node->as.call.args[i]);
    }
    fprintf(codegen->output, ")");
}

static void codegen_print(Codegen* codegen, ASTNode* node) {
    if (node->as.print_stmt.arg_count == 0) {
        fprintf(codegen->output, "printf(\"\\n\")");
        return;
    }

    for (int i = 0; i < node->as.print_stmt.arg_count; i++) {
        ASTNode* arg = node->as.print_stmt.args[i];
        if (arg->type == NODE_STRING_LIT) {
            fprintf(codegen->output, "printf(\"%%s\\n\", \"%s\")", arg->as.string_lit.value);
        } else if (arg->type == NODE_INT_LIT) {
            fprintf(codegen->output, "printf(\"%%d\\n\", %s)", arg->as.int_lit.value);
        } else if (arg->type == NODE_FLOAT_LIT) {
            fprintf(codegen->output, "printf(\"%%f\\n\", %s)", arg->as.float_lit.value);
        } else if (arg->type == NODE_IDENT) {
            fprintf(codegen->output, "printf(\"%%d\\n\", %s)", arg->as.ident.value);
        } else {
            fprintf(codegen->output, "printf(\"%%d\\n\", ");
            codegen_node(codegen, arg);
            fprintf(codegen->output, ")");
        }
    }
}

static void codegen_return(Codegen* codegen, ASTNode* node) {
    fprintf(codegen->output, "return");
    if (node->as.return_stmt.value) {
        fprintf(codegen->output, " ");
        codegen_node(codegen, node->as.return_stmt.value);
    }
}

static void codegen_node(Codegen* codegen, ASTNode* node) {
    switch (node->type) {
        case NODE_FUNC_DEF: codegen_func_def(codegen, node); break;
        case NODE_STRUCT_DEF: codegen_struct_def(codegen, node); break;
        case NODE_IF: codegen_if(codegen, node); break;
        case NODE_FOR: codegen_for(codegen, node); break;
        case NODE_WHILE: codegen_while(codegen, node); break;
        case NODE_BINARY_OP: codegen_binary_op(codegen, node); break;
        case NODE_UNARY_OP: codegen_unary_op(codegen, node); break;
        case NODE_CALL: codegen_call(codegen, node); break;
        case NODE_PRINT: codegen_print(codegen, node); break;
        case NODE_RETURN: codegen_return(codegen, node); break;
        case NODE_IDENT: fprintf(codegen->output, "%s", node->as.ident.value); break;
        case NODE_INT_LIT: fprintf(codegen->output, "%s", node->as.int_lit.value); break;
        case NODE_FLOAT_LIT: fprintf(codegen->output, "%s", node->as.float_lit.value); break;
        case NODE_STRING_LIT: fprintf(codegen->output, "\"%s\"", node->as.string_lit.value); break;
        case NODE_BOOL_LIT: fprintf(codegen->output, "%s", node->as.bool_lit.value); break;
        case NODE_LEN: fprintf(codegen->output, "strlen("); codegen_node(codegen, node->as.len_expr.expr); fprintf(codegen->output, ")"); break;
        case NODE_TYPE_OF: fprintf(codegen->output, "typeof("); codegen_node(codegen, node->as.type_expr.expr); fprintf(codegen->output, ")"); break;
        case NODE_BLOCK: break;
        case NODE_PROGRAM:
            fprintf(codegen->output, "#include <stdio.h>\n");
            fprintf(codegen->output, "#include <string.h>\n");
            fprintf(codegen->output, "#include <stdlib.h>\n\n");
            for (int i = 0; i < node->as.program.count; i++) {
                codegen_node(codegen, node->as.program.stmts[i]);
            }
            break;
        case NODE_RANGE: break;
        default: break;
    }
}

void codegen_generate(Codegen* codegen, ASTNode* program) {
    codegen_node(codegen, program);
}
