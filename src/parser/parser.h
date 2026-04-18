/*
 * parser.h — Public parsing API for 13SQL.
 *
 * Three abstraction levels are exposed:
 *
 *   1. Raw string splitting   — parse_sql_stream / parse_sql_file / parse_sql_stdin
 *      Returns normalized statement strings; useful for validation passes.
 *
 *   2. ParsedCommand          — parse_statement / parse_sql_stream_commands / …
 *      Tokenizes + validates structure; returns token list alongside simple fields.
 *      Used while the AST layer is being built.
 *
 *   3. SqlCommand (AST-lite)  — parse_command / parse_commands / parse_commands_file / …
 *      Full pipeline: split → tokenize → build AST node. Primary output for the executor.
 *
 * Error reporting uses SqlError (typed, with 1-based line number).
 *
 * Depends on: ast.h (SqlCommand, SqlLiteral, …), tokenizer.h (Token)
 */

#ifndef SIMPLE_PARSER_H
#define SIMPLE_PARSER_H

#include "ast.h"

#include <cstdlib>
#include <cctype>
#include <fstream>
#include <iostream>
#include <istream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

/* ---------------------------------------------------------------------------
 * Error type
 * -------------------------------------------------------------------------*/
typedef enum SqlErrorType {
	SQL_ERROR_SYNTAX,
	SQL_ERROR_UNSUPPORTED,
	SQL_ERROR_IO,
	SQL_ERROR_INTERNAL
} SqlErrorType;

class SqlError : public std::runtime_error {
  public:
	/* Constructs a typed SQL error with an optional 1-based line number. */
	SqlError(SqlErrorType type, int line, const std::string& message)
	    : std::runtime_error(message), type(type), line(line) {}

	SqlErrorType type;
	int          line;
};

/* ---------------------------------------------------------------------------
 * Level 1 — raw statement strings
 * -------------------------------------------------------------------------*/
std::vector<std::string> parse_sql_stream(std::istream& in);
std::vector<std::string> parse_sql_file(const std::string& path);
std::vector<std::string> parse_sql_stdin();

/* ---------------------------------------------------------------------------
 * Level 2 — ParsedCommand (token-based, pre-AST)
 * -------------------------------------------------------------------------*/
typedef enum CommandType { CMD_CREATE_TABLE, CMD_INSERT_INTO, CMD_SELECT_FROM } CommandType;

struct ParsedCommand {
	CommandType              type;
	std::string              table_name;
	std::vector<std::string> values; /* only for CMD_INSERT_INTO */
	std::vector<Token>       tokens; /* full token list for downstream stages */
};

ParsedCommand              parse_statement(const std::string& stmt, int line);
std::vector<ParsedCommand> parse_sql_stream_commands(std::istream& in);
std::vector<ParsedCommand> parse_sql_file_commands(const std::string& path);
std::vector<ParsedCommand> parse_sql_stdin_commands();

/* ---------------------------------------------------------------------------
 * Level 3 — SqlCommand (AST-lite, primary executor input)
 * -------------------------------------------------------------------------*/
/// Parses a single statement string into an SqlCommand.
SqlCommand parse_command(const std::string& stmt, int line);

/// Parses all statements from an open stream.
std::vector<SqlCommand> parse_commands(std::istream& in);

/// Parses all statements from a file path. Throws SqlError on I/O failure.
std::vector<SqlCommand> parse_commands_file(const std::string& path);

/// Parses all statements from stdin until EOF.
std::vector<SqlCommand> parse_commands_stdin();

#endif /* SIMPLE_PARSER_H */
