/*
 * Simple SQL statement splitter for MVP commands.
 * Takes an input stream or source and returns the allowed SQL statements as strings.
 * Emits typed errors (syntax/unsupported/io) with statement line numbers for higher-level handling.
 */

#ifndef SIMPLE_PARSER_H
#define SIMPLE_PARSER_H

#include <istream>
#include <stdexcept>
#include <string>
#include <vector>
#include <cctype>
#include <fstream>
#include <iostream>
#include <sstream>
typedef enum SqlErrorType
{
    SQL_ERROR_SYNTAX,
    SQL_ERROR_UNSUPPORTED,
    SQL_ERROR_IO,
    SQL_ERROR_INTERNAL
} SqlErrorType;

class SqlError : public std::runtime_error
{
  public:
    // Constructs a typed SQL error with an optional 1-based line number.
    // Input: error type, line number (0 if unknown), and message; Output: exception object to
    // throw/catch. Line number refers to the start of the failing statement when available.
    SqlError(SqlErrorType type, int line, const std::string& message)
        : std::runtime_error(message), type(type), line(line)
    {
    }

    SqlErrorType type;
    int          line;
};

std::vector<std::string> parse_sql_stream(std::istream& in);

std::vector<std::string> parse_sql_file(const std::string& path);

std::vector<std::string> parse_sql_stdin();

#endif /* SIMPLE_PARSER_H */
