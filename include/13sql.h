/*
 * 13sql.h — Top-level public API for 13SQL.
 *
 * Include this single header to access everything the project exposes:
 *   sql_keywords.h  — SQL keyword strings + tokenizer set (SQL::Keywords namespace)
 *   sql_defs.h      — Statement kinds, operators, join types, conflict actions
 *   ast.h           — AST-lite command structs (SqlCommand, InsertCmd, …)
 *   parser.h        — Parsing pipeline (SqlError, parse_commands, …)
 *
 * Internal layers (tokenizer, split_statements) are not re-exported here;
 * include their headers directly when needed inside the parser subsystem.
 */

#ifndef THIRTEEN_SQL_H
#define THIRTEEN_SQL_H

#include "parser/sql_keywords.h"
#include "parser/sql_defs.h"
#include "parser/ast_node.h"
#include "parser/ast.h"
#include "parser/ast_parser.h"
#include "parser/parser.h"

#endif /* THIRTEEN_SQL_H */
