/*
 * Command representation (AST-lite) for 13SQL.
 * Pure data structures that bridge the parser and the executor.
 * Each struct captures what the user wants to do, without execution or storage details.
 * Designed for the MVP (CREATE TABLE, INSERT, SELECT) but shaped for future extension
 * (WHERE, JOINs, column definitions, constraints, etc.).
 */

#ifndef AST_H
#define AST_H

#include "sql_grammar.h"
#include "tokenizer.h"

#include <string>
#include <variant>
#include <vector>

/*
 * Tagged literal value produced by the parser.
 * MVP supports integer and string literals.
 * Future: LIT_FLOAT, LIT_BOOL, LIT_NULL, LIT_BLOB.
 */
struct SqlLiteral {
	enum Tag { LIT_INTEGER, LIT_STRING } tag;
	std::string value; /* parsed text: "42" for ints, unquoted content for strings */
};

/*
 * CREATE TABLE <name>;
 * Future: column definitions (name + type + constraints), IF NOT EXISTS flag,
 *         primary/foreign key declarations.
 */
struct CreateTableCmd {
	std::string table_name;
};

/*
 * INSERT INTO <name> VALUES (v1, v2, ...);
 * Future: explicit column list, multi-row VALUES, sub-select source, ON CONFLICT action.
 */
struct InsertCmd {
	std::string             table_name;
	std::vector<SqlLiteral> values; /* one row of literal values */
};

/*
 * SELECT * FROM <name>;
 * Future: column/expression list, WHERE clause (SqlExpr), JOIN clauses,
 *         ORDER BY, LIMIT/OFFSET, GROUP BY / HAVING, aliases.
 */
struct SelectCmd {
	std::string table_name;
	bool        select_all; /* true for SELECT *, false once column lists are supported */
};

/*
 * Top-level command: the contract between parser and executor.
 * `kind` discriminates which variant inside `data` is active.
 * The executor switches on `kind` and std::get<>s the matching struct.
 */
struct SqlCommand {
	SqlStatementKind                                   kind;
	std::variant<CreateTableCmd, InsertCmd, SelectCmd> data;
	std::vector<Token>                                 tokens;
};

#endif /* AST_H */
