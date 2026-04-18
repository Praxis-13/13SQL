/*
 * Simple SQL statement splitter for MVP commands.
 * Takes an input stream or source and returns the allowed SQL statements as strings.
 * Emits typed errors (syntax/unsupported/io) with statement line numbers for higher-level handling.
 */

#ifndef SIMPLE_PARSER_H
#define SIMPLE_PARSER_H

#include <cstdlib>
#include <cctype>
#include <fstream>
#include <iostream>
#include <istream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
typedef enum SqlErrorType {
	SQL_ERROR_SYNTAX,
	SQL_ERROR_UNSUPPORTED,
	SQL_ERROR_IO,
	SQL_ERROR_INTERNAL
} SqlErrorType;

class SqlError : public std::runtime_error {
  public:
	// Constructs a typed SQL error with an optional 1-based line number.
	// Input: error type, line number (0 if unknown), and message; Output: exception object to
	// throw/catch. Line number refers to the start of the failing statement when available.
	SqlError(SqlErrorType type, int line, const std::string& message)
	    : std::runtime_error(message), type(type), line(line) {}

	SqlErrorType type;
	int          line;
};

std::vector<std::string> parse_sql_stream(std::istream& in);

std::vector<std::string> parse_sql_file(const std::string& path);

std::vector<std::string> parse_sql_stdin();

/* Tokenizer-based command parsing: structure only, no execution or schema access. */

#include "ast.h"
#include "tokenizer.h"

typedef enum CommandType { CMD_CREATE_TABLE, CMD_INSERT_INTO, CMD_SELECT_FROM } CommandType;

struct ParsedCommand {
	CommandType              type;
	std::string              table_name;
	std::vector<std::string> values; /* only for CMD_INSERT_INTO */
	std::vector<Token>       tokens; /* full token list for downstream stages (AST, etc.) */
};

ParsedCommand parse_statement(const std::string& stmt, int line);

std::vector<ParsedCommand> parse_sql_stream_commands(std::istream& in);

std::vector<ParsedCommand> parse_sql_file_commands(const std::string& path);

std::vector<ParsedCommand> parse_sql_stdin_commands();

/* SqlCommand API: produces the AST-lite representation consumed by the executor. */

/// Parses a single statement string into an SqlCommand.
/// Input: statement text + 1-based line number; Output: SqlCommand or throws SqlError.
SqlCommand parse_command(const std::string& stmt, int line);

/// Parses all statements from a stream into SqlCommands.
/// Input: open istream with SQL text; Output: ordered vector of SqlCommands.
std::vector<SqlCommand> parse_commands(std::istream& in);

/// Parses all statements from a file into SqlCommands.
/// Input: filesystem path; Output: ordered vector of SqlCommands. Throws SqlError on I/O failure.
std::vector<SqlCommand> parse_commands_file(const std::string& path);

/// Parses all statements from stdin into SqlCommands.
/// Input: reads std::cin until EOF; Output: ordered vector of SqlCommands.
std::vector<SqlCommand> parse_commands_stdin();

#endif /* SIMPLE_PARSER_H */
