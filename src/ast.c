#include "ast.h"

ASTNode* ast_node_new(NodeType type, int line, int col) {
    ASTNode* node = calloc(1, sizeof(ASTNode));
    node->type = type;
    node->line = line;
    node->col = col;
    return node;
}

void ast_node_free(ASTNode* node) {
    if (!node) return;

    switch (node->type) {
        case NODE_PROGRAM:
            for (int i = 0; i < node->as.program.count; i++)
                ast_node_free(node->as.program.stmts[i]);
            free(node->as.program.stmts);
            break;
        case NODE_FUNC_DEF:
            free(node->as.func_def.name);
            for (int i = 0; i < node->as.func_def.param_count; i++) {
                free(node->as.func_def.params[i]);
                free(node->as.func_def.param_types[i]);
            }
            free(node->as.func_def.params);
            free(node->as.func_def.param_types);
            free(node->as.func_def.return_type);
            ast_node_free(node->as.func_def.body);
            break;
        case NODE_STRUCT_DEF:
            free(node->as.struct_def.name);
            for (int i = 0; i < node->as.struct_def.field_count; i++) {
                free(node->as.struct_def.fields[i]);
                free(node->as.struct_def.field_types[i]);
            }
            free(node->as.struct_def.fields);
            free(node->as.struct_def.field_types);
            break;
        case NODE_IF:
            ast_node_free(node->as.if_stmt.cond);
            ast_node_free(node->as.if_stmt.body);
            ast_node_free(node->as.if_stmt.else_body);
            break;
        case NODE_FOR:
            free(node->as.for_stmt.var);
            ast_node_free(node->as.for_stmt.start);
            ast_node_free(node->as.for_stmt.end);
            ast_node_free(node->as.for_stmt.body);
            break;
        case NODE_WHILE:
            ast_node_free(node->as.while_stmt.cond);
            ast_node_free(node->as.while_stmt.body);
            break;
        case NODE_RETURN:
            ast_node_free(node->as.return_stmt.value);
            break;
        case NODE_ASSIGN:
            free(node->as.assign.name);
            ast_node_free(node->as.assign.value);
            break;
        case NODE_BINARY_OP:
            free(node->as.binary_op.op);
            ast_node_free(node->as.binary_op.left);
            ast_node_free(node->as.binary_op.right);
            break;
        case NODE_UNARY_OP:
            free(node->as.unary_op.op);
            ast_node_free(node->as.unary_op.operand);
            break;
        case NODE_CALL:
            free(node->as.call.name);
            for (int i = 0; i < node->as.call.arg_count; i++)
                ast_node_free(node->as.call.args[i]);
            free(node->as.call.args);
            break;
        case NODE_IDENT:
            free(node->as.ident.value);
            break;
        case NODE_INT_LIT:
            free(node->as.int_lit.value);
            break;
        case NODE_FLOAT_LIT:
            free(node->as.float_lit.value);
            break;
        case NODE_STRING_LIT:
            free(node->as.string_lit.value);
            break;
        case NODE_BOOL_LIT:
            free(node->as.bool_lit.value);
            break;
        case NODE_RANGE:
            ast_node_free(node->as.range.start);
            ast_node_free(node->as.range.end);
            break;
        case NODE_PRINT:
            for (int i = 0; i < node->as.print_stmt.arg_count; i++)
                ast_node_free(node->as.print_stmt.args[i]);
            free(node->as.print_stmt.args);
            break;
        case NODE_LEN:
            ast_node_free(node->as.len_expr.expr);
            break;
        case NODE_TYPE_OF:
            ast_node_free(node->as.type_expr.expr);
            break;
        case NODE_BLOCK:
            for (int i = 0; i < node->as.block.count; i++)
                ast_node_free(node->as.block.stmts[i]);
            free(node->as.block.stmts);
            break;
    }

    free(node);
}
