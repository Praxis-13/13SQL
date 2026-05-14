/*
 * ast.h — Command representation (AST-lite) for 13SQL.
 *
 * Pure data structures that form the contract between the parser and executor.
 * Shaped for the MVP (CREATE TABLE, INSERT, SELECT) but designed for extension.
 *
 * Depends on: sql_defs.h (SqlStatementKind), tokenizer.h (Token)
 */

#ifndef AST_H
#define AST_H

#include "ast_node.h"
#include "sql_defs.h"
#include "tokenizer.h"

#include <string>
#include <variant>
#include <vector>

/* ---------------------------------------------------------------------------
 * Literal values
 * Future: LIT_FLOAT, LIT_BOOL, LIT_NULL, LIT_BLOB.
 * -------------------------------------------------------------------------*/
struct SqlLiteral {
	enum Tag { LIT_INTEGER, LIT_STRING } tag;
	std::string value; /* parsed text: "42" for ints, unquoted content for strings */
};

/* ---------------------------------------------------------------------------
 * CREATE TABLE <name>;
 * Future: column definitions, IF NOT EXISTS, PRIMARY/FOREIGN KEY.
 * -------------------------------------------------------------------------*/
struct CreateTableCmd {
	std::string table_name;
};

/* ---------------------------------------------------------------------------
 * INSERT INTO <name> VALUES (v1, v2, ...);
 * Future: explicit column list, multi-row VALUES, ON CONFLICT action.
 * -------------------------------------------------------------------------*/
struct InsertCmd {
	std::string             table_name;
	std::vector<SqlLiteral> values;
};

/* ---------------------------------------------------------------------------
 * SELECT * FROM <name>;
 * Future: column/expression list, WHERE, JOIN, ORDER BY, LIMIT/OFFSET.
 * -------------------------------------------------------------------------*/
struct SelectCmd {
	std::string table_name;
	bool        select_all; /* true for SELECT *, false once column lists are added */
};

/* ---------------------------------------------------------------------------
 * SHOW TABLES or SHOW TABLE <name>;
 * -------------------------------------------------------------------------*/
struct ShowCmd {
	bool        show_tables;
	std::string table_name;
};

/* ---------------------------------------------------------------------------
 * Top-level command — contract between parser and executor.
 * `kind` discriminates the active variant inside `data`.
 * `tokens` carries the full token stream for downstream stages (AST, debug).
 * -------------------------------------------------------------------------*/
struct SqlCommand {
	SqlStatementKind                                             kind;
	std::variant<CreateTableCmd, InsertCmd, SelectCmd, ShowCmd>  data;
	std::vector<Token>                                           tokens;
	int                                                line = 0; /* 1-based source line */
	std::string                                        source; /* statement text after split/trim (for display) */
	AstNodePtr                                         ast;    /* typed AST root; nullptr if not built */
};

#endif /* AST_H */
