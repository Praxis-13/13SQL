/*
 * ast_parser.h — Token-stream to AST conversion for 13SQL.
 *
 * `build_ast` is the single entry point: it receives the flat token list
 * produced by the tokenizer and walks through it to construct a typed AST.
 *
 * The returned AstNodePtr is always a statement node (STMT_*); the caller
 * can inspect node->kind and ast_cast<> to the concrete type.
 *
 * Error handling: throws SqlError (from parser.h) with a 1-based line number
 * when the token stream does not match the expected grammar.
 *
 * Depends on: ast_node.h (AstNode hierarchy), tokenizer.h (Token)
 */

#ifndef AST_PARSER_H
#define AST_PARSER_H

#include "ast_node.h"
#include "tokenizer.h"

#include <vector>

/*
 * build_ast — parse a flat token list into a typed AST.
 *
 * Parameters:
 *   tokens  — output of tokenize() for one SQL statement
 *   line    — 1-based source line of the statement (for error messages)
 *
 * Returns:
 *   AstNodePtr owning a concrete statement node (AstSelectStmt,
 *   AstInsertStmt, AstCreateTableStmt, …).
 *   Returns nullptr only when the token list is empty.
 *
 * Throws:
 *   SqlError on any syntax or unsupported-feature error.
 */
AstNodePtr build_ast(const std::vector<Token>& tokens, int line);

/*
 * print_ast — pretty-print an AST node to stdout.
 *
 * Walks the node tree and prints a structured, indented representation.
 * Useful for debugging and for the MVP display pipeline.
 *
 * Parameters:
 *   node   — root node to print (may be nullptr, which prints "<null>")
 *   indent — current indentation depth (default 0 for top-level calls)
 */
void print_ast(const AstNode* node, int indent = 0);

#endif /* AST_PARSER_H */
